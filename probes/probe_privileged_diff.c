#include <arpa/inet.h>
#include <dirent.h>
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
        0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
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

typedef struct { unsigned responses; unsigned other; } receive_result;

static int is_protocol_response(const unsigned char *packet, size_t size, int dns_sd)
{
    if (dns_sd)
        return size >= 12 && (packet[2] & 0x80) != 0;
    return (size >= 12 && memcmp(packet, "HTTP/1.1 200", 12) == 0) ||
           (size >= 12 && memcmp(packet, "HTTP/1.0 200", 12) == 0);
}

static receive_result collect_protocol_responses(int fd, unsigned first_wait_ms, int dns_sd)
{
    receive_result result = {0, 0};
    unsigned wait_ms = first_wait_ms;
    unsigned char packet[2048];
    while (result.responses < 32) {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(fd, &read_set);
        struct timeval timeout = {(long)(wait_ms / 1000), (long)(wait_ms % 1000) * 1000};
        int ready = select(fd + 1, &read_set, NULL, NULL, &timeout);
        if (ready <= 0 || !FD_ISSET(fd, &read_set))
            break;
        ssize_t count = recvfrom(fd, packet, sizeof(packet), 0, NULL, NULL);
        if (count <= 0)
            break;
        if (is_protocol_response(packet, (size_t)count, dns_sd)) {
            ++result.responses;
            wait_ms = 200;
        } else {
            ++result.other;
        }
    }
    return result;
}

static void report_multicast_query(FILE *out, const char *name, const char *group,
                                   uint16_t port, int use_dns_sd)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    int socket_errno = errno;
    if (fd < 0) {
        fprintf(out, "query name=%s socket_rc=-1 errno=%d\n", name, socket_errno);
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
    int fallback_rc = -2;
    int fallback_errno = 0;
    if (bind_rc != 0) {
        errno = 0;
        fallback_rc = bind_udp(fd, 0);
        fallback_errno = errno;
    }
    int join_rc = -2;
    int join_errno = 0;
    if (bind_rc == 0 || fallback_rc == 0) {
        errno = 0;
        join_rc = join_group(fd, group);
        join_errno = errno;
    }
    errno = 0;
    int sent = use_dns_sd ? send_dns_sd_query(fd) : send_ssdp_search(fd);
    int send_errno = errno;
    receive_result received = {0, 0};
    if (sent >= 0)
        received = collect_protocol_responses(fd, use_dns_sd ? 1800 : 2200, use_dns_sd);
    fprintf(out,
            "query name=%s bind_rc=%d bind_errno=%d fallback_bind_rc=%d fallback_bind_errno=%d join_rc=%d join_errno=%d send_bytes=%d send_errno=%d valid_responses=%u ignored_datagrams=%u parser=%s\n",
            name, bind_rc, bind_errno, fallback_rc, fallback_errno, join_rc,
            join_errno, sent, send_errno, received.responses, received.other,
            use_dns_sd ? "dns_qr" : "ssdp_http_200");
    close(fd);
}

static unsigned le16(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static int udf_tag_checksum_valid(const unsigned char *sector)
{
    unsigned sum = 0;
    for (unsigned i = 0; i < 16; ++i)
        if (i != 4) sum += sector[i];
    return (sum & 0xff) == sector[4];
}

static unsigned udf_crc16(const unsigned char *data, size_t size)
{
    unsigned crc = 0;
    for (size_t i = 0; i < size; ++i) {
        crc ^= (unsigned)data[i] << 8;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xffff : (crc << 1) & 0xffff;
    }
    return crc;
}

static int udf_descriptor_crc_valid(const unsigned char *sector, ssize_t count)
{
    if (count < 16) return 0;
    unsigned length = le16(sector + 10);
    if (length > (unsigned)(count - 16)) return 0;
    return udf_crc16(sector + 16, length) == le16(sector + 8);
}

static void report_optical_and_udf(FILE *out)
{
    int fd = open("/dev/cd0", O_RDONLY | O_NONBLOCK);
    int open_errno = errno;
    if (fd < 0) {
        fprintf(out, "optical open_rc=-1 errno=%d\n", open_errno);
        return;
    }
    unsigned char sector[2048];
    errno = 0;
    ssize_t count = pread(fd, sector, sizeof(sector), (off_t)16 * 2048);
    int saved_errno = errno;
    int iso9660 = count >= 7 && memcmp(sector + 1, "CD001", 5) == 0 && sector[6] == 1;
    fprintf(out, "iso9660_probe read_bytes=%ld errno=%d signature=%s content_logged=no\n",
            (long)count, saved_errno, iso9660 ? "yes" : "no");

    errno = 0;
    count = pread(fd, sector, sizeof(sector), (off_t)256 * 2048);
    saved_errno = errno;
    unsigned anchor_id = count >= 2 ? le16(sector) : 0xffff;
    int tag_ok = count >= 16 && udf_tag_checksum_valid(sector);
    int crc_ok = count >= 16 && udf_descriptor_crc_valid(sector, count);
    unsigned long extent_bytes = count >= 24 ? le32(sector + 16) : 0;
    unsigned long extent_lba = count >= 24 ? le32(sector + 20) : 0;
    fprintf(out, "udf_anchor read_bytes=%ld errno=%d tag_id=%u tag_checksum_ok=%s descriptor_crc_ok=%s main_vds_bytes=%lu main_vds_lba=%lu\n",
            (long)count, saved_errno, anchor_id, tag_ok ? "yes" : "no",
            crc_ok ? "yes" : "no", extent_bytes, extent_lba);
    if (count != 2048 || anchor_id != 2 || !tag_ok || extent_bytes == 0 ||
        extent_bytes > 32UL * 2048 || extent_lba > 0x7fffffffUL) {
        fprintf(out, "udf_vds parsed=no reason=anchor_or_extent_invalid\n");
        close(fd);
        return;
    }

    unsigned blocks = (unsigned)((extent_bytes + 2047) / 2048);
    unsigned pvd = 0, partition = 0, logical = 0, terminating = 0, invalid = 0;
    for (unsigned i = 0; i < blocks; ++i) {
        unsigned char descriptor[2048];
        errno = 0;
        ssize_t got = pread(fd, descriptor, sizeof(descriptor), (off_t)(extent_lba + i) * 2048);
        int read_errno = errno;
        if (got != 2048) {
            fprintf(out, "udf_vds read_block=%u read_bytes=%ld errno=%d\n", i, (long)got, read_errno);
            break;
        }
        unsigned id = le16(descriptor);
        if (!udf_tag_checksum_valid(descriptor) || !udf_descriptor_crc_valid(descriptor, got))
            ++invalid;
        if (id == 1) ++pvd;
        else if (id == 5) ++partition;
        else if (id == 6) ++logical;
        else if (id == 8) { ++terminating; break; }
    }
    fprintf(out, "udf_vds blocks_read=%u primary=%u partition=%u logical=%u terminating=%u invalid_tag_or_crc=%u\n",
            blocks, pvd, partition, logical, terminating, invalid);
    close(fd);
}

static void report_user_app_directory(FILE *out)
{
    errno = 0;
    DIR *dir = opendir("/user/app");
    int open_errno = errno;
    if (dir == NULL) {
        fprintf(out, "user_app opendir_rc=-1 errno=%d\n", open_errno);
        return;
    }
    unsigned entries = 0;
    errno = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            ++entries;
    int read_errno = errno;
    closedir(dir);
    fprintf(out, "user_app opendir_rc=0 entries=%u read_errno=%d names_logged=no\n",
            entries, read_errno);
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

    report_multicast_query(out, "dns_sd_mdns", DNS_SD_GROUP, DNS_SD_PORT, 1);
    report_multicast_query(out, "ssdp_m_search", SSDP_GROUP, SSDP_PORT, 0);
    report_optical_and_udf(out);
    report_user_app_directory(out);

    copy_report_to_stdout(out);
    printf("GH-PROBE %s: report complete at %s\n", PROBE_NAME, actual_path);
    fflush(stdout);
    return 0;
}
