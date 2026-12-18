#include <stdarg.h>
#include <psp2/kernel/modulemgr.h>
#include "pace.h"
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/ctrl.h>
#include <taihen.h>

#define EXTRA "ux0:data/mgs3cw.psp2arc"
#define LOGF "ux0:data/mgs3cw.log"
#define SNAKE_MTAR "/archive/assets/mtar/us/006891cc.mtar"
#define CW_MTAR "/cw/v2/assets/mtar/us/006891cc.mtar"
#define SNAKE_MTSQ "/archive/assets/mtsq/us/006891cc.mtsq"
#define CW_MTSQ "/cw/v2/assets/mtsq/us/006891cc.mtsq"

#define FIOS2_LIB 0x3AD4D630
#define NID_MOUNT 0xC4822276
#define NID_GETSZ 0xDF3352FC
#define NID_FHOPEN 0xC3E7C3DB

#define OFF_SQUAT_IDLE 0x000C7E70
#define ACT_SQUAT_IDLE 0x810C7E71
#define FN_SET_FLAGS 0x810AFAED
#define PL_WALK 0x0B
#define PL_STALK 0x0D
#define PL_MOVE 0x0E
#define GAME_TICK 0x82948F18
#define PL_NEED_FOOT_SE 0x10C
#define SQUAT_MOVE 0x00C8
#define SQUAT_STALK 0x00C9
#define FIELD(type, base, offset) (*(volatile type *)((base) + (offset)))

typedef void (*set_flags_t)(int, ...);

typedef long long (*getsz_t)(const void *, const char *, const void *);
typedef int (*mount_t)(const void *, void *, const char *, const char *, void *, int, const void *);

static char g_buf[131072] __attribute__((aligned(64)));
static int g_fh;
static volatile int g_mounted;
static volatile int g_redirected, g_sequence;
static SceUID g_hMount = -1, g_hOpen = -1, g_hSQ = -1;
static tai_hook_ref_t g_rMount, g_rOpen, g_rSQ;

static void wlog(const char *fmt, ...)
{
    /* Own formatter: Vita3K HLE vsnprintf returns empty output. */
    static const char hx[] = "0123456789ABCDEF";
    char b[256];
    va_list ap;
    SceUID fd;
    int n = 0, i;
    unsigned int ms = sceKernelGetProcessTimeLow() / 1000;
    for (i = 7; i >= 0; i--, ms /= 10) b[i] = '0' + ms % 10;
    n = 8;
    b[n++] = ' ';
    va_start(ap, fmt);
    for (; *fmt && n < (int)sizeof(b) - 12; fmt++) {
        if (*fmt != '%') {
            b[n++] = *fmt;
            continue;
        }
        fmt++;
        while (*fmt == '0' || (*fmt >= '1' && *fmt <= '9')) fmt++;
        if (*fmt == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s && n < (int)sizeof(b) - 2) b[n++] = *s++;
        } else if (*fmt == 'X') {
            unsigned int v = va_arg(ap, unsigned int);
            for (i = 7; i >= 0; i--) b[n++] = hx[(v >> (i * 4)) & 15];
        } else if (*fmt == 'd' || *fmt == 'u') {
            unsigned int v = va_arg(ap, unsigned int);
            char t[12];
            int k = 0;
            if (*fmt == 'd' && (int)v < 0) {
                b[n++] = '-';
                v = 0u - v;
            }
            do t[k++] = '0' + v % 10; while ((v /= 10) && k < 11);
            while (k) b[n++] = t[--k];
        } else if (*fmt) {
            b[n++] = *fmt;
        } else {
            break;
        }
    }
    va_end(ap);
    b[n++] = '\n';
    fd = sceIoOpen(LOGF, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd < 0) return;
    sceIoWrite(fd, b, n);
    sceIoClose(fd);
}

static int streq(const char *a, const char *b)
{
    return a && b && sceClibStrcmp(a, b) == 0;
}

static void mount_extra(void)
{
    uintptr_t fsz = 0, fmount = 0;
    long long need;
    int e;
    if (taiGetModuleExportFunc("SceLibFios2", FIOS2_LIB, NID_GETSZ, &fsz) < 0 ||
        taiGetModuleExportFunc("SceLibFios2", FIOS2_LIB, NID_MOUNT, &fmount) < 0) {
        wlog("extra: FIOS2 exports missing");
        return;
    }
    need = ((getsz_t)fsz)(0, EXTRA, 0);
    if (need <= 0 || need > (long long)sizeof(g_buf)) {
        wlog("extra: buffer size %d, not mounted", (int)need);
        return;
    }
    e = ((mount_t)fmount)(0, &g_fh, EXTRA, "/cw", g_buf, (int)need, 0);
    wlog("extra: mount=0x%08X", e);
    if (e >= 0) g_mounted = 1;
}

static int mount_hook(void *attr, void *fh, const char *path, const char *mp,
                      void *buf, int sz, void *params)
{
    int r = TAI_CONTINUE(int, g_rMount, attr, fh, path, mp, buf, sz, params);
    wlog("mount %s -> %s = 0x%08X", path ? path : "-", mp ? mp : "-", r);
    if (r >= 0 && streq(mp, "/archive") && !g_mounted) mount_extra();
    return r;
}

static int open_hook(void *attr, void *fh, const char *path, void *op, void *x)
{
    static int shown;
    int r;
    if (g_mounted && streq(path, SNAKE_MTSQ)) {
        r = TAI_CONTINUE(int, g_rOpen, attr, fh, CW_MTSQ, op, x);
        wlog("open sequence = %d", r);
        if (r >= 0) {
            g_sequence = 1;
            return r;
        }
    }
    if (g_mounted && streq(path, SNAKE_MTAR)) {
        r = TAI_CONTINUE(int, g_rOpen, attr, fh, CW_MTAR, op, x);
        wlog("open redirect %s = 0x%08X", CW_MTAR, r);
        if (r >= 0) {
            g_redirected = 1;
            return r;
        }
    }
    r = TAI_CONTINUE(int, g_rOpen, attr, fh, path, op, x);
    if (shown < 32 && path && sceClibStrncmp(path, "/archive/assets/mtar/", 21) == 0) {
        shown++;
        wlog("open %s = 0x%08X", path, r);
    }
    return r;
}


static int squat_hook(unsigned work, unsigned plw, unsigned c, unsigned d)
{
    static enum gait previous;
    static float pace;
    static unsigned last;
    unsigned now = sceKernelGetProcessTimeLow();
    unsigned flags = FIELD(unsigned, plw, 0x3c);
    int input = FIELD(short, work, 0x2520);
    int prone = FIELD(short, plw, 0x62) < 0 || (flags & 0x10);
    int cross = FIELD(unsigned, work, 0x2528) & SCE_CTRL_CROSS;
    short threshold = FIELD(short, plw, 0x60);
    short facing = FIELD(short, work, 0x13a);
    int allow = g_redirected && g_sequence && !prone && !cross;
    enum gait gait = IDLE;

    if (now - last > 150000) previous = IDLE;
    last = now;

    /* Only suppress stick-triggered prone transitions. */
    if (allow) FIELD(short, plw, 0x60) = 32767;
    int result = TAI_CONTINUE(int, g_rSQ, work, plw, c, d);
    if (allow && FIELD(short, plw, 0x60) == 32767)
        FIELD(short, plw, 0x60) = threshold;

    if (allow && FIELD(unsigned, plw, 0x30) == ACT_SQUAT_IDLE) {
        SceCtrlData pad;
        int shoulder = input && sceCtrlPeekBufferPositive(0, &pad, 1) > 0 &&
                       (pad.buttons & SCE_CTRL_LTRIGGER);
        gait = next_gait(previous, input, shoulder);
    }
    if (gait != IDLE) {
        /* Ease sharp turns without changing the camera. */
        short delta = (short)(FIELD(short, work, 0x13a) - facing);
        if (delta > 4096) FIELD(short, work, 0x13a) = facing + 4096;
        if (delta < -4096) FIELD(short, work, 0x13a) = facing - 4096;
        if (previous == IDLE) pace = 0.30f;
        pace = pace < 0.86f ? pace + 0.14f : 1.0f;
        FIELD(unsigned, plw, 0x34) = gait == STALK ? SQUAT_STALK : SQUAT_MOVE;
        FIELD(float, plw, 0x38) = pace * FIELD(int, GAME_TICK, 0);
        ((set_flags_t)FN_SET_FLAGS)(gait == STALK ? PL_STALK : PL_WALK,
                                    PL_MOVE, PL_NEED_FOOT_SE, -1);
    }
    if (gait != previous) wlog("gait=%d strength=%d", gait, input);
    previous = gait;
    return result;
}

static int find_main(tai_module_info_t *info)
{
    info->size = sizeof(*info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, info) >= 0) return 0;
    /* Vita3K taiHEN rejects TAI_MAIN_MODULE; use its name. */
    info->size = sizeof(*info);
    return taiGetModuleInfo("main", info);
}

int _start(SceSize argc, const void *args) __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args)
{
    tai_module_info_t info;
    wlog("=== start ===");
    if (find_main(&info) < 0) {
        wlog("main module not found");
        return SCE_KERNEL_START_SUCCESS;
    }
    wlog("main %s modid=0x%08X nid=0x%08X", info.name, info.modid, info.module_nid);
    if (info.module_nid != 0xDB0CBD8F) return SCE_KERNEL_START_SUCCESS;
    g_hMount = taiHookFunctionImport(&g_rMount, info.name, FIOS2_LIB, NID_MOUNT, mount_hook);
    g_hOpen = taiHookFunctionImport(&g_rOpen, info.name, FIOS2_LIB, NID_FHOPEN, open_hook);
    g_hSQ = taiHookFunctionOffset(&g_rSQ, info.modid, 0, OFF_SQUAT_IDLE, 1, squat_hook);
    wlog("hooks mount=0x%08X open=0x%08X idle=0x%08X", g_hMount, g_hOpen, g_hSQ);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args)
{
    if (g_hMount >= 0) taiHookRelease(g_hMount, g_rMount);
    if (g_hOpen >= 0) taiHookRelease(g_hOpen, g_rOpen);
    if (g_hSQ >= 0) taiHookRelease(g_hSQ, g_rSQ);
    return SCE_KERNEL_STOP_SUCCESS;
}
