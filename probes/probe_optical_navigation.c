#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PROBE_NAME
#error "PROBE_NAME is required"
#endif
#ifndef PROBE_BUILD_ID
#define PROBE_BUILD_ID "unknown"
#endif
#ifndef PROBE_TREE_STATE
#define PROBE_TREE_STATE "unknown"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH is required"
#endif
#ifndef PROBE_FALLBACK_REPORT_PATH
#error "PROBE_FALLBACK_REPORT_PATH is required"
#endif

#define MAX_ROOTS 64
#define MAX_DVD_FILES 64
#define MAX_MPLS_FILES 128

struct totals { unsigned roots, dvd, bd, dvd_valid, dvd_bad, bd_valid, bd_bad, mpls, mpls_valid, mpls_bad; };

static FILE *open_report(char *path, size_t size)
{
    char preferred[256], fallback[256];
    snprintf(preferred, sizeof(preferred), "%s_%d.txt", PROBE_REPORT_PATH, (int)getpid());
    snprintf(fallback, sizeof(fallback), "%s_%d.txt", PROBE_FALLBACK_REPORT_PATH, (int)getpid());
    FILE *f = fopen(preferred, "w");
    if (f) { snprintf(path, size, "%s", preferred); return f; }
    int first_errno = errno;
    f = fopen(fallback, "w");
    if (f) { snprintf(path, size, "%s", fallback); return f; }
    snprintf(path, size, "stdout");
    fprintf(stdout, "report_open preferred_errno=%d fallback_errno=%d\n", first_errno, errno);
    return stdout;
}

static int is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int inspect_header(FILE *out, const char *kind, const char *name,
                          const char *path, const char *magic)
{
    unsigned char buf[16] = {0};
    errno = 0;
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    int saved_errno = errno;
    if (fd < 0) {
        fprintf(out, "file kind=%s name=%s rc=-1 errno=%d signature=unavailable\n", kind, name, saved_errno);
        return 0;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        saved_errno = errno ? errno : EINVAL;
        close(fd);
        fprintf(out, "file kind=%s name=%s rc=-1 errno=%d signature=unavailable\n", kind, name, saved_errno);
        return 0;
    }
    errno = 0;
    ssize_t n = read(fd, buf, sizeof(buf));
    saved_errno = errno;
    close(fd);
    int valid = n >= (ssize_t)strlen(magic) && memcmp(buf, magic, strlen(magic)) == 0;
    fprintf(out, "file kind=%s name=%s rc=%d errno=%d bytes_read=%ld size=%lld signature=%s\n",
            kind, name, n < 0 ? -1 : 0, saved_errno, n < 0 ? 0L : (long)n,
            (long long)st.st_size, valid ? "valid" : "invalid");
    return valid;
}

static int valid_mpls_name(const char *n)
{
    if (strlen(n) != 10 || strcmp(n + 5, ".mpls") != 0) return 0;
    for (int i = 0; i < 5; i++) if (n[i] < '0' || n[i] > '9') return 0;
    return 1;
}

static void inspect_dvd(FILE *out, const char *root, struct totals *t)
{
    char dirpath[512], path[768];
    snprintf(dirpath, sizeof(dirpath), "%s/VIDEO_TS", root);
    if (!is_dir(dirpath)) return;
    t->dvd++;
    fprintf(out, "structure kind=dvd_video_ts present=yes\n");
    snprintf(path, sizeof(path), "%s/VIDEO_TS.IFO", dirpath);
    if (inspect_header(out, "dvd_ifo", "VIDEO_TS.IFO", path, "DVDVIDEO-VMG")) t->dvd_valid++;
    else t->dvd_bad++;

    DIR *d = opendir(dirpath);
    if (!d) { fprintf(out, "directory kind=dvd_video_ts rc=-1 errno=%d\n", errno); return; }
    unsigned count = 0;
    struct dirent *e;
    while ((e = readdir(d)) && count < MAX_DVD_FILES) {
        if (strlen(e->d_name) != 12 || strncmp(e->d_name, "VTS_", 4) ||
            e->d_name[6] != '_' || e->d_name[7] != '0' ||
            strcmp(e->d_name + 8, ".IFO") ||
            e->d_name[4] < '0' || e->d_name[4] > '9' ||
            e->d_name[5] < '0' || e->d_name[5] > '9') continue;
        snprintf(path, sizeof(path), "%s/%s", dirpath, e->d_name);
        if (inspect_header(out, "dvd_title_ifo", "VTS_title_set.IFO", path, "DVDVIDEO-VTS")) t->dvd_valid++;
        else t->dvd_bad++;
        count++;
    }
    fprintf(out, "directory kind=dvd_title_sets inspected=%u capped=%s\n", count, count == MAX_DVD_FILES ? "yes" : "no");
    closedir(d);
}

static void inspect_bd(FILE *out, const char *root, struct totals *t)
{
    char dirpath[512], path[768];
    snprintf(dirpath, sizeof(dirpath), "%s/BDMV", root);
    if (!is_dir(dirpath)) return;
    t->bd++;
    fprintf(out, "structure kind=bdmv present=yes\n");
    snprintf(path, sizeof(path), "%s/index.bdmv", dirpath);
    if (inspect_header(out, "bd_metadata", "index.bdmv", path, "INDX")) t->bd_valid++;
    else t->bd_bad++;
    snprintf(path, sizeof(path), "%s/MovieObject.bdmv", dirpath);
    if (inspect_header(out, "bd_metadata", "MovieObject.bdmv", path, "MOBJ")) t->bd_valid++;
    else t->bd_bad++;

    char playlist[768];
    snprintf(playlist, sizeof(playlist), "%s/PLAYLIST", dirpath);
    DIR *d = opendir(playlist);
    if (!d) { fprintf(out, "directory kind=bdmv_playlist rc=-1 errno=%d\n", errno); return; }
    unsigned count = 0;
    struct dirent *e;
    while ((e = readdir(d)) && count < MAX_MPLS_FILES) {
        if (!valid_mpls_name(e->d_name)) continue;
        snprintf(path, sizeof(path), "%s/%s", playlist, e->d_name);
        if (inspect_header(out, "bd_mpls", "playlist.mpls", path, "MPLS")) t->mpls_valid++;
        else t->mpls_bad++;
        count++;
    }
    t->mpls += count;
    fprintf(out, "directory kind=bdmv_playlists inspected=%u capped=%s\n", count, count == MAX_MPLS_FILES ? "yes" : "no");
    closedir(d);
}

static void scan_mounts(FILE *out, struct totals *t)
{
    DIR *d = opendir("/mnt");
    if (!d) { fprintf(out, "mount_scan path=/mnt rc=-1 errno=%d\n", errno); return; }
    struct dirent *e;
    unsigned scanned = 0;
    while ((e = readdir(d)) && scanned < MAX_ROOTS) {
        scanned++;
        if (e->d_name[0] == '.') continue;
        char root[512];
        snprintf(root, sizeof(root), "/mnt/%s", e->d_name);
        if (!is_dir(root)) continue;
        unsigned before_dvd = t->dvd, before_bd = t->bd;
        inspect_dvd(out, root, t);
        inspect_bd(out, root, t);
        if (before_dvd != t->dvd || before_bd != t->bd) t->roots++;
    }
    fprintf(out, "mount_scan path=/mnt optical_roots=%u capped=%s\n", t->roots, scanned == MAX_ROOTS ? "yes" : "no");
    closedir(d);
}

int main(void)
{
    char report[256];
    struct totals t = {0};
    FILE *out = open_report(report, sizeof(report));
    fprintf(out, "probe=%s version=01.09 build=%s tree=%s pid=%d\n", PROBE_NAME, PROBE_BUILD_ID, PROBE_TREE_STATE, (int)getpid());
    fprintf(out, "scope=mounted_dvd_bluray_structure_read_only raw_sector_read=no disc_content_logged=no bdj_started=no\n");
    scan_mounts(out, &t);
    fprintf(out, "summary roots=%u dvd_roots=%u bd_roots=%u dvd_ifo_valid=%u dvd_ifo_invalid=%u bd_fixed_valid=%u bd_fixed_invalid=%u mpls_seen=%u mpls_valid=%u mpls_invalid=%u\n",
            t.roots, t.dvd, t.bd, t.dvd_valid, t.dvd_bad, t.bd_valid, t.bd_bad, t.mpls, t.mpls_valid, t.mpls_bad);
    fprintf(out, "limitation=filesystem_structure_only; does_not_prove_vlc_navigation_or_menu_playback\nreport_path=%s\n", report);
    if (out != stdout) {
        fflush(out); rewind(out);
        char line[512]; while (fgets(line, sizeof(line), out)) fputs(line, stdout);
        fclose(out);
    } else fflush(stdout);
    printf("GH-PROBE %s: report complete at %s\n", PROBE_NAME, report);
    fflush(stdout);
    return 0;
}
