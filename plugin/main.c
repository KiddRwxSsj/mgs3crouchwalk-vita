#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/ctrl.h>
#include <taihen.h>

#define EXTRA "ux0:data/mgs3cw.psp2arc"

static SceUID g_hook = -1;
static tai_hook_ref_t g_ref;
static SceUID g_hMot = -1;
static tai_hook_ref_t g_rMot;
static volatile int g_ready = 0;
static char g_buf[131072] __attribute__((aligned(64)));
static int g_fh = 0;
static unsigned int g_seen[64];
static int g_nseen = 0;

typedef long long (*getsz_t)(const void *, const char *, const void *);
typedef int (*mount_t)(const void *, void *, const char *, const char *, void *, int, const void *);

static int slen(const char *s) {
    int n = 0;
    while (s && s[n]) n++;
    return n;
}

static void wlog(const char *a, const char *b, const char *c) {
    SceUID fd = sceIoOpen("ux0:data/mgs3cw.log", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0777);
    if (fd < 0) return;
    if (a) sceIoWrite(fd, a, slen(a));
    if (b) sceIoWrite(fd, b, slen(b));
    if (c) sceIoWrite(fd, c, slen(c));
    sceIoWrite(fd, "\n", 1);
    sceIoClose(fd);
}

static void hex8(unsigned int v, char *out) {
    const char *d = "0123456789ABCDEF";
    int i;
    for (i = 0; i < 8; i++) out[i] = d[(v >> ((7 - i) * 4)) & 0xF];
    out[8] = 0;
}

typedef int (*setmot_t)(unsigned int, unsigned int);
static SceUID g_hPS = -1;
static tai_hook_ref_t g_rPS;
static volatile int g_cw = 0;

static SceUID g_hSM = -1;
static tai_hook_ref_t g_rSM;

static int setmot_hook(unsigned int work, unsigned int id) {
    {
        static unsigned int pk = 0xFFFFFFFF;
        unsigned int key = (id << 4) | (g_cw ? 1 : 0);
        if (key != pk) {
            char x[9];
            pk = key;
            hex8(id, x);
            wlog("SM id=0x", x, g_cw ? "  cw=1" : "  cw=0");
        }
    }
    if (0) id = 199;
    return TAI_CONTINUE(int, g_rSM, work, id);
}
#define NC 8
static unsigned int g_off[NC] = {0x006C62D8, 0x006C6462, 0x006C66E0, 0x006C670A, 0x006C679C, 0x006C67C2, 0x006C68BC, 0x006C6B72};
static SceUID g_hc[NC];
static tai_hook_ref_t g_rc[NC];
static int g_hit[NC];

static int probe(int n, unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    if (g_cw && !g_hit[n]) {
        unsigned int v[4];
        int i;
        v[0] = a; v[1] = b; v[2] = c; v[3] = d;
        for (i = 0; i < 4; i++) {
            if (v[i] == 11 || v[i] == 12 || v[i] == 13 || v[i] == 199) {
                char x[9];
                char y[9];
                g_hit[n] = 1;
                hex8(0x81000000 + g_off[n], x);
                hex8(v[i], y);
                wlog("HIT fn=0x", x, 0);
                wlog("    arg=0x", y, 0);
                break;
            }
        }
    }
    return 0;
}

static int pr0(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(0, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[0], a, b, c, d);
}

static int pr1(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(1, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[1], a, b, c, d);
}

static int pr2(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(2, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[2], a, b, c, d);
}

static int pr3(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(3, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[3], a, b, c, d);
}

static int pr4(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(4, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[4], a, b, c, d);
}

static int pr5(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(5, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[5], a, b, c, d);
}

static int pr6(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(6, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[6], a, b, c, d);
}

static int pr7(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    probe(7, a, b, c, d);
    return TAI_CONTINUE(int, g_rc[7], a, b, c, d);
}
static int pset_hook(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    if (a == 0xC1 && b == 0xBF) {
        static int shown = 0;
        if (shown < 8) {
            char x[9];
            shown++;
            hex8((unsigned int)g_cw, x);
            wlog("PSET C1/BF g_cw=0x", x, 0);
        }
        if (g_cw) return 0;
    }
    return TAI_CONTINUE(int, g_rPS, a, b, c, d);
}
static SceUID g_hSQ = -1;
static tai_hook_ref_t g_rSQ;

static int squat_hook(unsigned int work, unsigned int plw, unsigned int c, unsigned int d) {
    SceCtrlData pad;
    int dx;
    int dy;
    int mag;
    int r;
    sceCtrlPeekBufferPositive(0, &pad, 1);
    dx = (int)pad.lx - 128;
    dy = (int)pad.ly - 128;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    mag = dx > dy ? dx : dy;
    g_cw = (mag > 30);
    r = TAI_CONTINUE(int, g_rSQ, work, plw, c, d);
    if (g_cw && *(volatile unsigned int *)(plw + 0x30) == 0x810C941B)
        *(volatile unsigned int *)(plw + 0x30) = 0x810C8E05;
    return r;
}
static int worker(SceSize argc, void *argv) {
    char h[9];
    uintptr_t a1 = 0;
    uintptr_t a2 = 0;
    while (!g_ready) sceKernelDelayThread(100000);
    sceKernelDelayThread(1000000);
    if (taiGetModuleExportFunc("SceLibFios2", 0x3AD4D630, 0xDF3352FC, &a1) < 0) return 0;
    if (taiGetModuleExportFunc("SceLibFios2", 0x3AD4D630, 0xC4822276, &a2) < 0) return 0;
    long long need = ((getsz_t)a1)(0, EXTRA, 0);
    if (need <= 0 || need > (long long)sizeof(g_buf)) return 0;
    int e = ((mount_t)a2)(0, &g_fh, EXTRA, "/cw", g_buf, (int)need, 0);
    hex8((unsigned int)e, h);
    wlog("extra mount=0x", h, 0);
    return 0;
}

static int mount_hook(void *fh, void *attr, const char *path, const char *mp, void *buf, int sz, void *params) {
    int r = TAI_CONTINUE(int, g_ref, fh, attr, path, mp, buf, sz, params);
    if (r >= 0 && mp && mp[1] == 97) g_ready = 1;
    return r;
}

static SceUID g_hOpen = -1;
static tai_hook_ref_t g_rOpen;

static const char g_cwpath[] = "/cw/assets/mtar/us/006891cc.mtar";


static int cmp30(const char *a, const char *b) {
    int i;
    for (i = 0; i < 30; i++) {
        if (a[i] != b[i]) return 0;
        if (!a[i]) return 1;
    }
    return 1;
}

static int open_hook(void *a, void *b, const char *path, void *c, void *d) {
    static int shown = 0;
    if (path && cmp30(path, "/archive/assets/mtar/us/006891cc.mtar")) {
        if (shown < 3) {
            shown++;
            wlog("SNAKE MTAR -> ", g_cwpath, 0);
        }
        path = g_cwpath;
    }
    return TAI_CONTINUE(int, g_rOpen, a, b, path, c, d);
}

int _start(SceSize argc, const void *args) __attribute__ ((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    tai_module_info_t info;
    info.size = sizeof(info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &info) < 0) return SCE_KERNEL_START_SUCCESS;
    wlog("=== start ===", 0, 0);
    g_hook = taiHookFunctionImport(&g_ref, info.name, 0x3AD4D630, 0xC4822276, mount_hook);
    g_hOpen = taiHookFunctionImport(&g_rOpen, info.name, 0x3AD4D630, 0xC3E7C3DB, open_hook);
    g_hSQ = taiHookFunctionOffset(&g_rSQ, info.modid, 0, 0x000C8E04, 1, squat_hook);
    g_hPS = taiHookFunctionOffset(&g_rPS, info.modid, 0, 0x000AF5AC, 1, pset_hook);
    g_hSM = taiHookFunctionOffset(&g_rSM, info.modid, 0, 0x000EFDEC, 1, setmot_hook);
    {
        void *fns[NC];
        int i;
        fns[0]=pr0; fns[1]=pr1; fns[2]=pr2; fns[3]=pr3;
        fns[4]=pr4; fns[5]=pr5; fns[6]=pr6; fns[7]=pr7;
        for (i = 0; i < NC; i++)
            g_hc[i] = taiHookFunctionOffset(&g_rc[i], info.modid, 0, g_off[i], 1, fns[i]);
    }
    SceUID th = sceKernelCreateThread("mgs3cw", worker, 0x40, 0x2000, 0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    if (g_hook >= 0) taiHookRelease(g_hook, g_ref);
    if (g_hSQ >= 0) taiHookRelease(g_hSQ, g_rSQ);
    if (g_hPS >= 0) taiHookRelease(g_hPS, g_rPS);
    if (g_hSM >= 0) taiHookRelease(g_hSM, g_rSM);
    return SCE_KERNEL_STOP_SUCCESS;
}
