#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <taihen.h>

#define OVERLAY_ARCHIVE "ux0:data/mgs3cw.psp2arc"
#define OVERLAY_MTAR "/cw/assets/mtar/us/006891cc.mtar"
#define SNAKE_MTAR "/archive/assets/mtar/us/006891cc.mtar"

#define ACTION_SQUAT_STILL_OFFSET 0x000C8E04
#define CROUCH_HANDLER_POINTER    0x810C941B
#define CROUCH_WALK_POINTER       0x810C8E05

#define STICK_ENTER_THRESHOLD 30
#define STICK_EXIT_THRESHOLD  20
#define HANDLER_SETTLE_FRAMES 10

typedef long long (*fios_get_size_t)(const void *, const char *, const void *);
typedef int (*fios_mount_t)(const void *, void *, const char *, const char *,
                            void *, int, const void *);

static SceUID g_mount_hook = -1;
static tai_hook_ref_t g_mount_ref;
static SceUID g_open_hook = -1;
static tai_hook_ref_t g_open_ref;
static SceUID g_squat_hook = -1;
static tai_hook_ref_t g_squat_ref;

static volatile int g_archive_ready;
static volatile int g_mount_started;
static volatile int g_crouch_walking;
static unsigned int g_handler_frames;
static int g_overlay_file_handle;
static char g_overlay_buffer[131072] __attribute__((aligned(64)));

static int string_equals(const char *left, const char *right) {
    while (*left && *right) {
        if (*left != *right) return 0;
        ++left;
        ++right;
    }
    return *left == *right;
}

static int absolute(int value) {
    return value < 0 ? -value : value;
}

static int squat_hook(unsigned int work, unsigned int player_work,
                      unsigned int arg2, unsigned int arg3) {
    SceCtrlData pad;
    unsigned int current_handler;
    int horizontal;
    int vertical;
    int result;

    sceCtrlPeekBufferPositive(0, &pad, 1);
    horizontal = absolute((int)pad.lx - 128);
    vertical = absolute((int)pad.ly - 128);

    if (g_crouch_walking) {
        g_crouch_walking = horizontal > STICK_EXIT_THRESHOLD && horizontal > vertical;
    } else {
        g_crouch_walking = horizontal > STICK_ENTER_THRESHOLD && horizontal > vertical;
    }

    result = TAI_CONTINUE(int, g_squat_ref, work, player_work, arg2, arg3);

    current_handler = *(volatile unsigned int *)(player_work + 0x30);
    if (current_handler == CROUCH_HANDLER_POINTER) {
        if (g_handler_frames != 0xFFFFFFFFu) ++g_handler_frames;

        if (g_crouch_walking && g_handler_frames >= HANDLER_SETTLE_FRAMES) {
            *(volatile unsigned int *)(player_work + 0x30) = CROUCH_WALK_POINTER;
            g_handler_frames = 0;
        }
    } else {
        g_handler_frames = 0;
    }

    return result;
}

static int open_hook(void *arg0, void *arg1, const char *path, void *arg3,
                     void *arg4) {
    if (g_archive_ready && path && string_equals(path, SNAKE_MTAR)) {
        path = OVERLAY_MTAR;
    }
    return TAI_CONTINUE(int, g_open_ref, arg0, arg1, path, arg3, arg4);
}

static int mount_overlay_thread(SceSize argc, void *argv) {
    uintptr_t get_size_address = 0;
    uintptr_t mount_address = 0;
    long long archive_size;
    int result;

    (void)argc;
    (void)argv;

    if (taiGetModuleExportFunc("SceLibFios2", 0x3AD4D630, 0xDF3352FC,
                               &get_size_address) < 0 ||
        taiGetModuleExportFunc("SceLibFios2", 0x3AD4D630, 0xC4822276,
                               &mount_address) < 0) {
        return 0;
    }

    archive_size = ((fios_get_size_t)get_size_address)(0, OVERLAY_ARCHIVE, 0);
    if (archive_size <= 0 || archive_size > (long long)sizeof(g_overlay_buffer)) {
        return 0;
    }

    result = ((fios_mount_t)mount_address)(0, &g_overlay_file_handle,
                                            OVERLAY_ARCHIVE, "/cw",
                                            g_overlay_buffer, (int)archive_size,
                                            0);
    if (result >= 0) g_archive_ready = 1;
    return 0;
}

static int mount_hook(void *file_handle, void *attributes, const char *path,
                      const char *mount_point, void *buffer, int size,
                      void *parameters) {
    int result = TAI_CONTINUE(int, g_mount_ref, file_handle, attributes, path,
                              mount_point, buffer, size, parameters);
    if (result >= 0 && mount_point && string_equals(mount_point, "/archive") &&
        !g_mount_started) {
        SceUID thread = sceKernelCreateThread("mgs3cw_mount", mount_overlay_thread,
                                              0x40, 0x2000, 0, 0, 0);
        if (thread >= 0) {
            g_mount_started = 1;
            sceKernelStartThread(thread, 0, 0);
        }
    }
    return result;
}

int _start(SceSize argc, const void *args)
    __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    tai_module_info_t info;
    (void)argc;
    (void)args;

    info.size = sizeof(info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &info) < 0) {
        return SCE_KERNEL_START_SUCCESS;
    }

    g_mount_hook = taiHookFunctionImport(&g_mount_ref, info.name, 0x3AD4D630,
                                         0xC4822276, mount_hook);
    g_open_hook = taiHookFunctionImport(&g_open_ref, info.name, 0x3AD4D630,
                                        0xC3E7C3DB, open_hook);
    g_squat_hook = taiHookFunctionOffset(&g_squat_ref, info.modid, 0,
                                         ACTION_SQUAT_STILL_OFFSET, 1, squat_hook);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;

    if (g_mount_hook >= 0) taiHookRelease(g_mount_hook, g_mount_ref);
    if (g_open_hook >= 0) taiHookRelease(g_open_hook, g_open_ref);
    if (g_squat_hook >= 0) taiHookRelease(g_squat_hook, g_squat_ref);
    return SCE_KERNEL_STOP_SUCCESS;
}
