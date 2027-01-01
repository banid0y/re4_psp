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
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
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
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "emdoor.h"
#include "emwindow.h"
#include "act_btn.h"
#include "TexRender.h"
#include "rnd.h"
#include "mes.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced


// Room 5-17, Separate Ways (r317's map). Written from the PS2's st5_0.rel (R517Init 2D570): the ending of the
// chapter on area 10: event r517s01 with its button action, then r317s05 (passed) or the r317s06 death demo,
// and the mission end.

struct R517Work {
    u8 dummy;
};

static R517Work* r517_work;

static void r517_checkSeAt();
static void r517_execEvent();
static void Evt_R517S01_Func(Event* e);
static void r517_succeedAction();

void R517Init()
{
    Vec pos = {0.0f, 10825.0f, 0.0f};

    r517_work = (R517Work*) MEM_CALLOC(sizeof(R517Work), 1, 0xd);
    SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r517_execEvent, 0, 1);
    EvtMgr.SetFunc("evt_r617s01_func", (void*) Evt_R517S01_Func);
    SmdGetObjPtr(0x2A)->setPos(&pos);
    SceExec(0x12, (TaskFunc) r517_checkSeAt, 0, 0, SCE_PRIO_DEF_2, 0);
    SeAtSetOnOff(1, 0);
}

void R517Main()
{
}

// Sound area 1 follows Room_flg[0] bit 9 (0x00400000) whenever that bit changes (2D650).
static void r517_checkSeAt()
{
    u32 prev = pG->Room_flg[0] & 0x00400000;

    for (;;) {
        u32 now = pG->Room_flg[0] & 0x00400000;

        if (prev != now) {
            if (now != 0) {
                SeAtSetOnOff(1, 1);
            } else {
                SeAtSetOnOff(1, 0);
            }
        }
        prev = pG->Room_flg[0] & 0x00400000;
        SceSleep(1);
    }
}

// Area 10 (2D6D8): the pad is held off for 125 frames, then event r517s01 (r517s01c too once it was seen),
// r317s05 when the button action was passed, else the death demo r317s06; the mission ends.
static void r517_execEvent()
{
    int i;

    for (i = 0; i < 125; i++) {
        SpfFlagOn(pG, SPF_KEY);
        SceSleep(1);
    }
    SndSeStopDoor();
    SceSleep(10);
    SeAtSetOnOff(1, 0);
    SpfFlagOff(pG, SPF_KEY);
    if (Rnd() & 0x80) {
        pG->Room_flg[0] |= 0x04000000;
    } else {
        pG->Room_flg[0] &= ~0x04000000;
    }
    SceEventStart(0);
    SysFlagOn(pG, SYS_SCREEN_STOP);
    EvtMgr.EvtReadExec("event/evd/r517s01.evd", 0, EvtReadFlagPlPosNoSet);
    if (pG->Room_flg[0] & 0x00800000) {
        EvtMgr.EvtReadExec("event/evd/r517s01c.evd", 0, EvtReadFlagPlPosNoSet);
    }
    SysFlagOn(pG, SYS_SCREEN_STOP);
    if (pG->Room_flg[0] & 0x80000000) {
        EvtMgr.EvtReadExec("event/evd/r317s05.evd", 0, EvtReadFlagPlPosNoSet | EvtReadFlagFadeOut);
    } else {
        SysFlagOff(pG, SYS_START_EVT_SKIP);
        EvtMgr.EvtReadExec("event/evd/r317s06.evd", 0, EvtReadFlagMissionFailed | EvtReadFlagDiedemo);
        for (;;) {
            SceSleep(1);
        }
    }
    sw_EvtDivEvent(0);
    SceEventEnd(0);
    SceSetMissionEnd(23, 1);
    SceExit();
}

// Event r517s01 callback (2D8C8): once the event was seen (Room_flg[0] 0x00800000) it starts cancelled to cut
// 16; cut 19 from frame 81 asks for the button action (A+B or L+R by Room_flg[0] 0x04000000); the end marks
// the event as seen unless it was cancelled.
static void Evt_R517S01_Func(Event* e)
{
    switch (e->GetFuncType()) {
    case 0:
        if (pG->Room_flg[0] & 0x00800000) {
            sw_EventFlgOnStatus(e, 3);
            e->SetEvtCancelCut(0x10);
            e->RunEvtCancel();   // PS2: RunEvtCancel(1)
            e->CancelNoSet();
        }
        break;
    case 1:
        switch (e->GetNowCut()) {
        case 0x10:
            e->CancelNoSet();
            break;
        case 0x13:
            if (e->GetNowFrame() < 81) {
                break;
            }
            SpfFlagOff(pG, SPF_ACTBTN);
            if (!(pG->Room_flg[0] & 0x80000000)) {
                sw_EventActBtnInit(e);
                if (!(pG->Room_flg[0] & 0x04000000)) {
                    ActBtn.set(ACT_FIRE, 5, (void*) r517_succeedAction, 0, ACTCTR_ENFORCE_EXEC | ACTCTR_EXACT_KEY, DISP_A_B, ACT_FUNC_NORMAL, 0);
                } else {
                    ActBtn.set(ACT_FIRE, 5, (void*) r517_succeedAction, 0, ACTCTR_ENFORCE_EXEC | ACTCTR_EXACT_KEY, DISP_L_R, ACT_FUNC_NORMAL, 0);
                }
            } else {
                e->CancelSet();
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        if (!e->FlgCkStatus(EvtStfEvtCancelSet)) {
            pG->Room_flg[0] |= 0x00800000;
        }
        break;
    }
}

// Action-button success callback (2DA98): Room_flg[0] bit 0.
static void r517_succeedAction()
{
    pG->Room_flg[0] |= 0x80000000;
}
