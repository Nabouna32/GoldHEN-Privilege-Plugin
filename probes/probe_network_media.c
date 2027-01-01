#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <orbis/NetCtl.h>
#include <orbis/Sysmodule.h>
#include <orbis/_types/sysmodule.h>

#ifndef PROBE_NAME
#error "PROBE_NAME must identify the probe variant"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the preferred report path"
#endif
#ifndef PROBE_FALLBACK_REPORT_PATH
#error "PROBE_FALLBACK_REPORT_PATH must name the fallback report path"
#endif

#define DNS_SD_GROUP "224.0.0.251"
#define DNS_SD_PORT 5353
#define SSDP_GROUP "239.255.255.250"
#define SSDP_PORT 1900

static FILE *open_report(char *actual_path, size_t actual_size)
{
    FILE *out = fopen(PROBE_REPORT_PATH, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_size, "%s", PROBE_REPORT_PATH);
        return out;
    }

    int preferred_errno = errno;
    out = fopen(PROBE_FALLBACK_REPORT_PATH, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_size, "%s", PROBE_FALLBACK_REPORT_PATH);
        return out;
    }

    snprintf(actual_path, actual_size, "stdout");
    fprintf(stdout, "report_open preferred_errno=%d fallback_errno=%d\n",
            preferred_errno, errno);
    return stdout;
}

static void report_netctl(FILE *out)
{
    int init_rc = sceNetCtlInit();
    fprintf(out, "netctl_init rc=%d\n", init_rc);
    if (init_rc != 0)
        return;

    const int codes[] = {
        ORBIS_NET_CTL_INFO_DEVICE,
        ORBIS_NET_CTL_INFO_LINK,
        ORBIS_NET_CTL_INFO_IP_ADDRESS,
        ORBIS_NET_CTL_INFO_DEFAULT_ROUTE,
        ORBIS_NET_CTL_INFO_PRIMARY_DNS,
        ORBIS_NET_CTL_INFO_SECONDARY_DNS
    };
    const char *names[] = {"device", "link", "ip", "route", "dns_primary", "dns_secondary"};
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i) {
        OrbisNetCtlInfo info;
        memset(&info, 0, sizeof(info));
        int rc = sceNetCtlGetInfo(codes[i], &info);
        fprintf(out, "netctl_info name=%s code=%d rc=%d value_logged=no\n",
                names[i], codes[i], rc);
    }
    sceNetCtlTerm();
    fprintf(out, "netctl_term called=yes\n");
}

static int join_group(int fd, const char *group)
{
    struct ip_mreq membership;
    memset(&membership, 0, sizeof(membership));
    membership.imr_multiaddr.s_addr = inet_addr(group);
    membership.imr_interface.s_addr = htonl(INADDR_ANY);
    return setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership));
}

static int bind_udp(int fd, uint16_t port)
{
    struct sockaddr_in local;
    memset(&local, 0, sizeof(local));
    local.sin_len = sizeof(local);
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    return bind(fd, (struct sockaddr *)&local, sizeof(local));
}

static int send_dns_sd_query(int fd)
{
    /* DNS-SD PTR query for the service-type enumeration name. */
    static const unsigned char query[] = {
        0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        9, '_','s','e','r','v','i','c','e','s',
        7, '_','d','n','s','-','s','d',
        4, '_','u','d','p',
        5, 'l','o','c','a','l',
        0,
        0x00, 0x0c, /* PTR */
        0x80, 0x01  /* IN, unicast-response bit */
    };
    struct sockaddr_in destination;
    memset(&destination, 0, sizeof(destination));
    destination.sin_len = sizeof(destination);
    destination.sin_family = AF_INET;
    destination.sin_port = htons(DNS_SD_PORT);
    destination.sin_addr.s_addr = inet_addr(DNS_SD_GROUP);
    return (int)sendto(fd, query, sizeof(query), 0,
                       (struct sockaddr *)&destination, sizeof(destination));
}

static int send_ssdp_search(int fd)
{
    static const char request[] =
        "M-SEARCH * HTTP/1.1\r\n"
        "HOST: 239.255.255.250:1900\r\n"
        "MAN: \"ssdp:discover\"\r\n"
        "MX: 1\r\n"
        "ST: ssdp:all\r\n\r\n";
    struct sockaddr_in destination;
    memset(&destination, 0, sizeof(destination));
    destination.sin_len = sizeof(destination);
    destination.sin_family = AF_INET;
    destination.sin_port = htons(SSDP_PORT);
    destination.sin_addr.s_addr = inet_addr(SSDP_GROUP);
    return (int)sendto(fd, request, sizeof(request) - 1, 0,
                       (struct sockaddr *)&destination, sizeof(destination));
}

static unsigned collect_reply_count(int fd, unsigned first_wait_ms)
{
    unsigned replies = 0;
    unsigned wait_ms = first_wait_ms;
    unsigned char packet[2048];
    while (replies < 32) {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(fd, &read_set);
        struct timeval timeout;
        timeout.tv_sec = (long)(wait_ms / 1000);
        timeout.tv_usec = (long)(wait_ms % 1000) * 1000;
        int ready = select(fd + 1, &read_set, NULL, NULL, &timeout);
        if (ready <= 0 || !FD_ISSET(fd, &read_set))
            break;
        ssize_t count = recvfrom(fd, packet, sizeof(packet), 0, NULL, NULL);
        if (count > 0) {
            ++replies;
            wait_ms = 200;
        } else {
            break;
        }
    }
    return replies;
}

static void report_multicast_query(FILE *out, const char *name, const char *group,
                                   uint16_t port, int use_dns_sd)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    int socket_errno = errno;
    if (fd < 0) {
        fprintf(out, "multicast_query name=%s socket_rc=-1 errno=%d\n", name, socket_errno);
        return;
    }

    int enabled = 1;
    errno = 0;
    int reuseaddr_rc = setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
    int reuseaddr_errno = errno;
    errno = 0;
    int reuseport_rc = setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &enabled, sizeof(enabled));
    int reuseport_errno = errno;

    errno = 0;
    int bind_rc = bind_udp(fd, port);
    int bind_errno = errno;
    int fallback_bind_rc = -2;
    int fallback_bind_errno = 0;
    if (bind_rc != 0 && bind_errno != EADDRINUSE && bind_errno != EACCES) {
        close(fd);
        fprintf(out, "multicast_query name=%s bind_rc=%d errno=%d fallback=skipped\n",
                name, bind_rc, bind_errno);
        return;
    }
    if (bind_rc != 0) {
        /* An ephemeral source port still tests outbound multicast and possible unicast replies. */
        errno = 0;
        fallback_bind_rc = bind_udp(fd, 0);
        fallback_bind_errno = errno;
    }

    int join_rc = -2;
    int join_errno = 0;
    if (bind_rc == 0 || fallback_bind_rc == 0) {
        errno = 0;
        join_rc = join_group(fd, group);
        join_errno = errno;
    }

    errno = 0;
    int sent = use_dns_sd ? send_dns_sd_query(fd) : send_ssdp_search(fd);
    int send_errno = errno;
    unsigned replies = 0;
    if (sent >= 0)
        replies = collect_reply_count(fd, use_dns_sd ? 1800 : 2200);

    fprintf(out,
            "multicast_query name=%s reuseaddr_rc=%d reuseaddr_errno=%d reuseport_rc=%d reuseport_errno=%d bind_rc=%d bind_errno=%d fallback_bind_rc=%d fallback_bind_errno=%d join_rc=%d join_errno=%d send_bytes=%d send_errno=%d replies=%u payload_logged=no\n",
            name, reuseaddr_rc, reuseaddr_errno, reuseport_rc, reuseport_errno,
            bind_rc, bind_errno, fallback_bind_rc, fallback_bind_errno,
            join_rc, join_errno, sent, send_errno, replies);
    close(fd);
}

static void report_optical_signatures(FILE *out)
{
    int fd = open("/dev/cd0", O_RDONLY | O_NONBLOCK);
    int open_errno = errno;
    if (fd < 0) {
        fprintf(out, "optical open_rc=-1 errno=%d\n", open_errno);
        return;
    }

    const off_t offsets[] = {16 * 2048, 256 * 2048};
    const char *names[] = {"sector16_iso9660", "sector256_udf_anchor"};
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        unsigned char sector[2048];
        memset(sector, 0, sizeof(sector));
        errno = 0;
        ssize_t count = pread(fd, sector, sizeof(sector), offsets[i]);
        int saved_errno = errno;
        int iso9660 = count >= 7 && memcmp(sector + 1, "CD001", 5) == 0 && sector[6] == 1;
        unsigned tag_id = count >= 2 ? ((unsigned)sector[0] | ((unsigned)sector[1] << 8)) : 0xffffu;
        fprintf(out, "optical_probe name=%s offset=%lld read_bytes=%ld errno=%d iso9660_signature=%s udf_tag_id=%u content_logged=no\n",
                names[i], (long long)offsets[i], (long)count, saved_errno,
                iso9660 ? "yes" : "no", tag_id);
    }
    close(fd);
}

static void report_stat_paths(FILE *out)
{
    const char *paths[] = {"/mnt/usb0", "/system_data", "/dev/cd0"};
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        struct stat st;
        errno = 0;
        int rc = fstatat(AT_FDCWD, paths[i], &st, 0);
        int saved_errno = errno;
        fprintf(out, "fstatat path=%s rc=%d errno=%d type=%s\n", paths[i], rc,
                saved_errno, rc == 0 ? (S_ISDIR(st.st_mode) ? "dir" : S_ISREG(st.st_mode) ? "file" : "other") : "unknown");
    }
}

static void report_bluetooth_module_state(FILE *out)
{
    int rc = sceSysmoduleIsLoaded(ORBIS_SYSMODULE_BLUETOOTH_HID);
    fprintf(out, "bluetooth_sysmodule id=0x00fb is_loaded_rc=%d result_interpreted=no\n", rc);
}

static void copy_report_to_stdout(FILE *out)
{
    if (out == stdout) {
        fflush(stdout);
        return;
    }
    fflush(out);
    rewind(out);
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), out) != NULL)
        fputs(buffer, stdout);
    fflush(stdout);
    fclose(out);
}

int main(void)
{
    char actual_path[256];
    FILE *out = open_report(actual_path, sizeof(actual_path));
    fprintf(out, "probe=%s\nuid=%u euid=%u gid=%u egid=%u pid=%d\nreport_path=%s\n",
            PROBE_NAME, (unsigned)getuid(), (unsigned)geteuid(),
            (unsigned)getgid(), (unsigned)getegid(), (int)getpid(), actual_path);

    report_netctl(out);
    report_multicast_query(out, "dns_sd_mdns", DNS_SD_GROUP, DNS_SD_PORT, 1);
    report_multicast_query(out, "ssdp_m_search", SSDP_GROUP, SSDP_PORT, 0);
    report_optical_signatures(out);
    report_stat_paths(out);
    report_bluetooth_module_state(out);

    copy_report_to_stdout(out);
    printf("GH-PROBE %s: report complete at %s\n", PROBE_NAME, actual_path);
    fflush(stdout);
    return 0;
}
