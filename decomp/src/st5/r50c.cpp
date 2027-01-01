#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "event.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "arc/core.h"
#include "game.h"
#include "rnd.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "model.h"
#include "obj.h"
#include "obj00.h"
#include "item.h"
#include "em.h"
#include "em_set.h"
#include "emhit.h"
#include "esp.h"
#include "est.h"
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "pl_sub.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "emdoor.h"
#include "mes.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced

// Room 5-0C, Separate Ways: the end of the second mission (r206's map, the church tower where Ashley is held).
// Written from the PS2's st5_0.rel (R50cInit 1CA08): Ashley (the sub character) posed in the room with her
// voices, and area 12 = the events r50cs00 / r206s00 / r50cs01 and the mission end.

struct R50cWork {
    u32 snd;      // 0x00  SndCall handle of Ashley's voice
    u32 timer;    // 0x04  frames until the next voice
    u32 x8;
    u32 cnt;      // 0x0C  voices since the last long one (never counted here: the r206 code without its increment)
};

static R50cWork* r50c_work;

static void r50c_event();
static void r50c_ashleyVoice();
static void r50c_evtS00Func(Event* e, u32);
static void r50c_evtR206S00Func(Event* e, u32);
static void r50c_evtS01Func(Event* e, u32);

void R50cInit()
{
    Vec pos = {0.0f, 0.0f, 900.0f};

    r50c_work = (R50cWork*) MEM_CALLOC(sizeof(R50cWork), 1, 0xd);
    SceAtDataSet_exec(12, SCE_LEVEL10, 0, (TaskFunc) r50c_event, 0, 1);
    EvtMgr.SetFunc("evt_r206s00_func", (void*) r50c_evtR206S00Func);
    EvtMgr.SetFunc("evt_r60cs00_func", (void*) r50c_evtS00Func);
    EvtMgr.SetFunc("evt_r60cs01_func", (void*) r50c_evtS01Func);
    SubCharInit(1, &pos, -3.14f);
    SubCharCtrl(SCC_AUX_MOT, 0);
    pSUB->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x20), 0, 0, 5, 0);
    pSUB->dmg.m_Timer = 0x80;
    pSUB->setPos(&pos);
    SceExec(0x12, (TaskFunc) r50c_ashleyVoice, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetEnable(10, 0);
    SceAtSetEnable(11, 0);
}

void R50cMain()
{
}

// Area 12 (1CB78): the door sounds and sound blocks 0 and 1 stopped, event r50cs00, then r206s00 and r50cs01
// (faded out) unless Room_flg bit 10 was set by a cancelled event, and the end of mission 22.
static void r50c_event()
{
    SceEventStart(0);
    SndSeStopDoor();
    SndBlkStop(0);
    SndBlkStop(1);
    EvtMgr.EvtReadExec("event/evd/r50cs00.evd", 0, EvtReadFlagNone);
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        EvtMgr.EvtReadExec("event/evd/r206s00.evd", 0, EvtReadFlagNone);
    }
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        EvtMgr.EvtReadExec("event/evd/r50cs01.evd", 0, EvtReadFlagFadeOut);
    }
    SceSetMissionEnd(22, 20);
    SceSleep(1);
    SceExit();
}

// Ashley's voice (1CC78): the first after 240 frames, then every 60..119 frames; room sound 6, or 5 once the
// counter passes 8.
static void r50c_ashleyVoice()
{
    r50c_work->timer = 240;
    for (;;) {
        r50c_work->timer--;
        if (r50c_work->timer == 0) {
            r50c_work->timer = (u32) (fRand0_1() * 60.0f) + 60;
            if (r50c_work->cnt < 9) {
                r50c_work->snd = SndCall(6, 6, &pSUB->pos, 0, 0, 0);
            } else {
                r50c_work->cnt = 0;
                r50c_work->snd = SndCall(6, 5, &pSUB->pos, 0, 0, 0);
            }
        }
        SceSleep(1);
    }
}

// Event callback "evt_r60cs00_func" (1CD50): the end (type 3) sets Room_flg bit 10.
static void r50c_evtS00Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        RsfSet(G_ROOM_ID, 10);
        break;
    }
}

// Event callback "evt_r206s00_func" (1CDA8): the same.
static void r50c_evtR206S00Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        RsfSet(G_ROOM_ID, 10);
        break;
    }
}

// Event callback "evt_r60cs01_func" (1CE00): type 2 leaves the screen black (fade 1).
static void r50c_evtS01Func(Event* e, u32)
{
    if (e->GetFuncType() == 2) {
        FadeSetW(1, 0, 0, 0);
    }
}
