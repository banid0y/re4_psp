/* samp.prx: the PC sampler of cpusamp.prx for a PSP without PSPLink (kernel module). The game loads it on SELECT +
 * Triangle (port/glue/samp.c). A kernel alarm every 300 us records the PC the timer interrupt stopped (COP0 EPC), the
 * interrupted thread and the game's phase tag (scratchpad 0x00013FFC, gx glue_prof_mark); after 32768 samples (9.8 s)
 * the pairs go to the file named in the request and `done` is set. Map them with port/tools/device/samp.py. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include "../../glue/samp.h"

PSP_MODULE_INFO("samp", PSP_MODULE_KERNEL, 1, 0);

#define NS 32768
static u32 buf[NS * 2];
static volatile u32 n;
static volatile int stop;

static SceUInt on_alarm(void *arg)
{
    (void)arg;
    if (stop || n >= NS) {
        return 0;
    }
    u32 epc;
    __asm__ volatile("mfc0 %0, $14" : "=r"(epc));
    buf[n * 2] = epc;
    buf[n * 2 + 1] = (*(volatile u32 *)0x00013FFC << 24) | ((u32)sceKernelGetThreadId() & 0xFFFFFF);
    n++;
    return 300;
}

static int worker(SceSize args, void *argp)
{
    (void)args;
    SampRequest *r = *(SampRequest **)argp;
    sceKernelSetAlarm(300, on_alarm, 0);
    for (int i = 0; i < 300 && n < NS; i++) {
        sceKernelDelayThread(50 * 1000);
    }
    stop = 1;
    sceKernelDelayThread(10000);
    SceUID f = sceIoOpen(r->path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    r->result = f;
    if (f >= 0) {
        r->result = sceIoWrite(f, buf, n * 8);
        sceIoClose(f);
    }
    r->done = 1;
    return sceKernelExitDeleteThread(0);
}

int module_start(SceSize args, void *argp)
{
    if (args < sizeof(SampRequest *)) {
        return 1;
    }
    SceUID t = sceKernelCreateThread("samp", worker, 0x10, 0x2000, 0, 0);
    return t < 0 || sceKernelStartThread(t, args, argp) < 0;
}

int module_stop(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
    stop = 1;
    return 0;
}
