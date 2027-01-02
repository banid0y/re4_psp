/* samp.c: SELECT + Triangle starts a 10 s CPU measurement on the console (samp.prx, port/devtest/samp): the PCs go to
 * samp_N.bin in the game folder, and the log gets what port/tools/device/samp.py needs to name the functions. */
#include <pspkernel.h>
#include <stdio.h>
#include "samp.h"

void glue_log(const char *fmt, ...);
void glue_log_flush(void);
void glue_note(const char *text); /* gx/on_screen_display.inl */
extern char glue_root[128];
extern unsigned char *pG;

static SampRequest request;
static SceUID module = -1;
static int runs, active;

/* once per pad read (io.c PADRead); start: the combo was pressed */
void glue_samp_poll(int start)
{
    if (active) {
        if (!request.done) {
            glue_note("MEDINDO CPU: 10 s");
            return;
        }
        int st = 0;
        sceKernelStopModule(module, 0, 0, &st, 0);
        sceKernelUnloadModule(module);
        glue_log("samp: run %d done, %d bytes\n", runs, request.result);
        glue_log_flush();
        module = -1;
        active = 0;
        return;
    }
    if (!start || runs >= 20) {
        return;
    }
    char path[160];
    SampRequest *arg = &request;
    int st = 0;
    runs++;
    snprintf(path, sizeof path, "%ssamp.prx", glue_root);
    snprintf(request.path, sizeof request.path, "%ssamp_%d.bin", glue_root, runs);
    request.done = 0;
    request.result = -1;
    module = sceKernelLoadModule(path, 0, 0);
    int r = module < 0 ? module : sceKernelStartModule(module, sizeof arg, &arg, &st, 0);
    /* the address of a function of the game image: samp.py takes the image's base from it */
    glue_log("samp: run %d room r%03x module %08x start %08x ref glue_samp_poll %p thread %08x\n", runs,
             pG ? *(unsigned short *)(pG + 0x4F9C) : 0u, (unsigned)module, (unsigned)r, (void *)glue_samp_poll,
             (unsigned)sceKernelGetThreadId());
    if (r < 0 || st) {
        if (module >= 0) {
            sceKernelUnloadModule(module);
        }
        module = -1;
        return;
    }
    active = 1;
}

/* the hang watchdog (thread.c glue_thread_dump): 10 s of PCs to hang_N.bin, so the loop the game is stuck in can be
 * named (samp.py, as for samp_N.bin). Called on the vblank thread, which has nothing else to do in a hang. */
void glue_samp_hang(void)
{
    static int hangs;
    char path[160];
    SampRequest *arg = &request;
    int st = 0;
    if (active || hangs >= 3) {
        return;
    }
    hangs++;
    snprintf(path, sizeof path, "%ssamp.prx", glue_root);
    snprintf(request.path, sizeof request.path, "%shang_%d.bin", glue_root, hangs);
    request.done = 0;
    request.result = -1;
    SceUID m = sceKernelLoadModule(path, 0, 0);
    int r = m < 0 ? m : sceKernelStartModule(m, sizeof arg, &arg, &st, 0);
    glue_log("samp: hang %d room r%03x module %08x start %08x ref glue_samp_poll %p thread %08x\n", hangs,
             pG ? *(unsigned short *)(pG + 0x4F9C) : 0u, (unsigned)m, (unsigned)r, (void *)glue_samp_poll,
             (unsigned)sceKernelGetThreadId());
    glue_log_flush();
    if (r < 0 || st) {
        if (m >= 0) {
            sceKernelUnloadModule(m);
        }
        return;
    }
    for (int i = 0; i < 300 && !request.done; i++) {
        sceKernelDelayThread(50 * 1000);
    }
    sceKernelStopModule(m, 0, 0, &st, 0);
    sceKernelUnloadModule(m);
    glue_log("samp: hang %d done, %d bytes\n", hangs, request.result);
    glue_log_flush();
}
