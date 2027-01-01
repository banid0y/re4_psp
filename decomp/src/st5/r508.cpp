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
#include "main.h"
#include "game.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "obj00.h"
#include "objGondola.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "emwindow.h"
#include "etc_model.h"
#include "esp.h"
#include "est.h"
#include "player.h"
#include "pl_sub.h"
#include "motion.h"
#include "item.h"
#include "mes.h"
#include "cam_ctrl.h"
#include "act_btn.h"
#include "sscrn.h"
#include "fade.h"
#include "snd.h"
#include "rnd.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced

// Room 5-08, Separate Ways: the cable car (r10f's map). Written from the PS2's st5_0.rel (R508Init 182C0): the
// arrival event with its action button (r508s00 / s00c / s01 / s02), the ten gondolas that stand still until
// item 142 starts them (Room_flg bit 8), getting on / off, the locked door and item 129, the lockers, the
// battle music.

// PS2-only: the real function takes 8 motions (st5_ps2.h declares 7, one short of the mangled name):
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi

// ? PS2 pG + 0x8230 |= 0x10000000 (19E08). The PS2's Key_flg seems to have 8 words (0x8220 .. 0x823F, Frame_cnt
// follows at 0x8240): this would be key flag 131 (word 4). Our GLOBAL_WK has Key_flg[2], the word has no place
// in it yet, so nothing is written until it has one.
#define R508_PS2_KEY_FLG_131_ON() SwKeyOn(131)

struct R508Work {
    u32 timer;                 // 0x00  frames since the room started (the gondolas stop at 60)
    cObjGondola* gondola[10];  // 0x04
    int idx;                   // 0x2C  gondola the player rides
    int pad_30[2];
};

static R508Work* r508_work;

// Scroll objects / groups that move with the cable (stopped with the gondolas), -1 ends each table (3BFF0, 3C010).
static u32 r508_cableObj[] = {9, 0x18, 0x25, 0x28, 0x2B, 0x2C, 0x2E, 0xFFFFFFFF};
static u32 r508_cableGroup[] = {0xA, 0x29, 0x2A, 0x2D, 0xFFFFFFFF};

static void r508_GondolaGetOn(int side);
static void r508_GondolaGetOff(int side);
static void r508_execEvent00();
static void r508_succeedAction();
static void Evt_R608S00_Func(Event* e);
static void Evt_R608S01_Func(Event* e);
static void r508_GondolaStart();
static void r508_checkStartUse();
static void r508_execStart_end(int done);
static void r508_checkKeyGet();
static void r508_SwitchMes();
static void r508_DoorClose();
static void r508_LockerOpen(int id);
static void r508_LockerOpened(int id);
static void r508_TreasureBoxOpen(int id);
static void r508_TreasureBoxOpened(int id);
static void r508_GondolaStop();
static void r508_waitAt25();
static void r508_DoorMes(int no);
static void r508_checkBgm();
static void r508_setEm();
static void r508_checkItemFlag();

// Room init (182C0).
void R508Init()
{
    Vec pos;
    Vec rot;
    cEmWindow* win;
    MOTION_INFO* m;
    u32 i;

    r508_work = (R508Work*) MEM_CALLOC(sizeof(R508Work), 1, 0xd);

    pos.x = 0.0f;
    pos.y = -1000.0f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    WireSetMot(2, 0, 0, 0, 0, 0, 0, (u32) ROOM_ARC_PTR(pG->pRoom, 0x36), (u32) PL_ARC_PTR(pG->pPlayer, 0x92));
    m = (MOTION_INFO*) MEM_CALLOC(sizeof(MOTION_INFO) * 10, 1, 0xd);
    for (i = 0; i < 10; i++) {
        r508_work->gondola[i] = (cObjGondola*) SetGondola(ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x24), &pos, &rot);
        if (r508_work->gondola[i] != 0) {
            r508_work->gondola[i]->setMoveMotion(ROOM_ARC_PTR(pG->pRoom, 0x26), (u16) (i * 0x1C2));
            if (m != 0) {
                r508_work->gondola[i]->setSubMotion(m, ROOM_ARC_PTR(pG->pRoom, 0x32), ROOM_ARC_PTR(pG->pRoom, 0x33));
                m++;
            }
        }
    }
    SceExec(0x12, (TaskFunc) r508_checkItemFlag, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetActColor(0x14, 1);
    SceAtSetEnable(0x19, 0);
    SceAtDataSet_exec(0x18, SCE_LEVEL10, 0, (TaskFunc) r508_waitAt25, 0, 1);
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r508_DoorMes, 0, 1);
    SceAtDataSet_exec(2, SCE_LEVEL10, 0, (TaskFunc) r508_DoorMes, (void*) 1, 1);
    SceAtDataSet_exec(3, SCE_LEVEL10, 0, (TaskFunc) r508_DoorMes, (void*) 2, 1);
    SceAtSetEnable(7, 1);
    SceAtSetEnable(8, 1);
    SceAtDataSet_exec(7, SCE_LEVEL10, 0, (TaskFunc) r508_GondolaGetOn, 0, 1);
    SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r508_GondolaGetOn, (void*) 1, 1);
    if (RsfCheck(G_ROOM_ID, 8)) {
        r508_GondolaStart();
        SceAtSetEnable(0xF, 0);
        SceAtSetEnable(0x10, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, ESP_CORE_KIND_ROOM00, 0, 0);
    } else {
        SceExec(0x12, (TaskFunc) r508_GondolaStop, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(0xF, SCE_LEVEL10, 0, (TaskFunc) r508_SwitchMes, 0, 1);
        SceAtDataSet_exec(0x10, SCE_LEVEL10, 0, (TaskFunc) r508_SwitchMes, 0, 1);
        SceExec(0x12, (TaskFunc) r508_checkStartUse, 0, 0, SCE_PRIO_DEF_2, 0);
        SceExec(0x12, (TaskFunc) r508_checkKeyGet, 0, 0, SCE_PRIO_DEF_2, 0);
        SeAtSetOnOff(0, 0);
        SeAtSetOnOff(1, 0);
        SeAtSetOnOff(2, 0);
        SeAtSetOnOff(3, 0);
        SeAtSetOnOff(4, 0);
    }
    SceAtSetEnable(0x16, 0);
    if (RsfCheck(G_ROOM_ID, 9)) {
        SceAtSetEnable(1, 1);
        if (ItemMgr.num(0x8E) == 1) {
            SceExec(0x12, (TaskFunc) r508_setEm, 0, 0, SCE_PRIO_DEF_2, 0);
        }
    } else {
        SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r508_DoorClose, 0, 1);
    }
    if (DebugTrg(1) == 1) {
        RsfSet(G_ROOM_ID, 7);
    }
    EvtMgr.SetFunc("evt_r608s00_func", (void*) Evt_R608S00_Func);
    EvtMgr.SetFunc("evt_r608s01_func", (void*) Evt_R608S01_Func);
    SceExec(0x12, (TaskFunc) r508_execEvent00, 0, 0, SCE_PRIO_DEF_2, 0);
    SceSetItemEvent(0xA, 0x81, 1, 0xD, (TaskFunc) r508_LockerOpen, (TaskFunc) r508_LockerOpened, (void*) 0x35, 0);
    SceSetItemEvent(0xB, 0x8E, 2, 0xF, (TaskFunc) r508_LockerOpen, (TaskFunc) r508_LockerOpened, (void*) 0x36, 0);
    SceSetItemEvent(0xC, 0x8D, 3, 0xE, (TaskFunc) r508_LockerOpen, (TaskFunc) r508_LockerOpened, (void*) 0x38, 0);
    if (getRoomEtcWindow(0xC, &win, 1)) {
        win->SetBreakModel();
    }
    SceSetItemEvent(0xE, 0x87, 4, 0x10, (TaskFunc) r508_TreasureBoxOpen, (TaskFunc) r508_TreasureBoxOpened, (void*) 0x5E, 0);
}

// Per-frame room main (188B0): nothing.
void R508Main()
{
}

// Areas 7 / 8 (188B8): get on the cable car at `side` (0: this side, 1: the far side). Message 5 while the
// gondolas stand still (Room_flg bit 8 not set). The ride itself is a camera cut and a fade, then the player
// gets off at the other side.
static void r508_GondolaGetOn(int side)
{
    void* mot[2][3] = {
        {ROOM_ARC_PTR(pG->pRoom, 0x29), ROOM_ARC_PTR(pG->pRoom, 0x28), ROOM_ARC_PTR(pG->pRoom, 0x2A)},
        {ROOM_ARC_PTR(pG->pRoom, 0x29), ROOM_ARC_PTR(pG->pRoom, 0x28), ROOM_ARC_PTR(pG->pRoom, 0x2E)},
    };
    Vec posA[2] = {{22720.64f, 10254.28f, -35939.13f}, {22720.64f, -18215.59f, -150858.2f}};
    Vec ang;
    Vec zero;
    Vec p;
    cObj* obj;
    int cut;
    u32 i;

    if (RsfCheck(G_ROOM_ID, 8) == 0) {
        SceMesSet(5, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        SceExit();
    }
    if (side != 0) {
        RsfSet(G_ROOM_ID, 10);
    }
    SpfFlagOn(pG, SPF_KEY);
    SceSleep(1);
    SpfFlagOff(pG, SPF_KEY);
    SceEventStart(0);
    SndStrReq(1, 0xE1, 0x80000003, 0, 0, 0.0f);
    pPL->setNoSuspend(1);
    pPL->setPos(&posA[side]);
    ang.x = 0.0f;
    ang.y = 1.570796f;
    ang.z = 0.0f;
    pPL->setAng(&ang);
    pPL->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x29), 3, 0, 0x201, 0);
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    obj = SetObj00(ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x24), &zero, &p);
    obj->setNoSuspend(1);
    MotSetObj00(obj, mot[side][2], 1, 0);
    while (!(MotionGetState(pPL) & 4)) {
        SceSleep(1);
    }
    for (i = 0; i < 10; i++) {
        if (r508_work->gondola[i] != 0) {
            int f;

            if (side == 0) {
                f = (150 + i * 450) % 4500;
            } else {
                f = (400 + i * 450) % 4500;
            }
            if (i == 0) {
                r508_work->gondola[i]->setMoveMotion(ROOM_ARC_PTR(pG->pRoom, 0x25), (u16) f);
            } else {
                r508_work->gondola[i]->setMoveMotion(ROOM_ARC_PTR(pG->pRoom, 0x26), (u16) f);
            }
            r508_work->gondola[i]->setNoSuspend(1);
        }
    }
    if (side == 0) {
        r508_work->idx = 1;
        p.x = 0.0f;
        p.y = 1.570796f;
        p.z = 0.0f;
        SeAtSetOnOff(4, 1);
        cut = 6;
    } else {
        r508_work->idx = 4;
        p.x = 0.0f;
        p.y = -1.570796f;
        p.z = 0.0f;
        cut = 5;
    }
    r508_work->gondola[r508_work->idx]->setRidePL();
    pPL->setAng(&p);
    CamCtrl.CutCall(cut);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    FadeSetW(0, 10, 0, 0);
    while (Fade[0].flags & 1) {
        SceSleep(1);
    }
    for (i = 0; i < 10; i++) {
        if (r508_work->gondola[i] != 0) {
            r508_work->gondola[i]->setNoSuspend(0);
        }
    }
    CamCtrl.Comeback(0);
    obj->setNoSuspend(0);
    ObjMgr.destroy(obj);
    SeAtSetOnOff(4, 0);
    pPL->setNoSuspend(0);
    SceEventEnd(0);
    r508_GondolaGetOff(side == 0);
    SceExit();
}

// (18EC8) Get off at `side`: Room_flg bit 0, the first time (bit 5) the game is saved; on the far side Room_flg
// bit 10 is cleared and the battle music task starts.
static void r508_GondolaGetOff(int side)
{
    void* mot[2][3] = {
        {ROOM_ARC_PTR(pG->pRoom, 0x2D), ROOM_ARC_PTR(pG->pRoom, 0x2C), ROOM_ARC_PTR(pG->pRoom, 0x2A)},
        {ROOM_ARC_PTR(pG->pRoom, 0x2D), ROOM_ARC_PTR(pG->pRoom, 0x2C), ROOM_ARC_PTR(pG->pRoom, 0x2E)},
    };
    Vec posA[2] = {{24750.64f, 10254.28f, -35129.55f}, {24892.95f, -18215.59f, -149970.9f}};
    Vec ang;
    Vec zero;
    Vec p;
    cObj* obj;

    SceAtSetEnable(9, 0);
    SceEventStart(0);
    SndStrReq(1, 0xE2, 0x80000003, 0, 0, 0.0f);
    pPL->setNoSuspend(1);
    pPL->setPos(&posA[side]);
    ang.x = 0.0f;
    ang.y = -1.570796f;
    ang.z = 0.0f;
    pPL->setAng(&ang);
    pPL->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x2D), 3, 0, 0x201, 0);
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    obj = SetObj00(ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x24), &zero, &p);
    obj->setNoSuspend(1);
    MotSetObj00(obj, mot[side][2], 1, 0);
    FadeSetW(0x80000000, 10, 0, 0);
    while (!(MotionGetState(pPL) & 4)) {
        SceSleep(1);
    }
    obj->setNoSuspend(0);
    ObjMgr.destroy(obj);
    pPL->setNoSuspend(0);
    if (side == 0) {
        ang.x = 0.0f;
        ang.y = -0.35f;
        ang.z = 0.0f;
        pPL->setAng(&ang);
    }
    SceEventEnd(0);
    r508_work->gondola[r508_work->idx]->setGetOffPL();
    RsfSet(G_ROOM_ID, 0);
    if (RsfCheck(G_ROOM_ID, 5) == 0) {
        RsfSet(G_ROOM_ID, 5);
        GameSave.save(pSaveData, -1);
    }
    if (side != 0) {
        RsfClear(G_ROOM_ID, 10);
        SceExec(0x12, (TaskFunc) r508_checkBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    }
}

// (192E0) The arrival, once (Room_flg bit 7): the player is placed, a coin toss picks the buttons of the action
// (Room_flg[0] 0x04000000), then event r508s00 (r508s00c when it was cancelled before), and r508s01 when the
// action succeeded (Room_flg[0] 0x80000000) or r508s02 (the death) when not. Later visits: the BGM table by
// r50b's Room_flg bit 1. Coming from r50a sets Room_flg bit 10 instead of starting the battle music task.
static void r508_execEvent00()
{
    Vec v;

    if (RsfCheck(G_ROOM_ID, 7)) {
        if (RsfCheck(0x50B, 1)) {
            SndBgmTblSet(0x508, 2);
        } else {
            SndBgmTblSet(0x508, 1);
        }
        if (pG->room_id_prev != 0x50A) {
            SceExec(0x12, (TaskFunc) r508_checkBgm, 0, 0, SCE_PRIO_DEF_2, 0);
        } else {
            RsfSet(G_ROOM_ID, 10);
        }
        SceExit();
    }
    SceSleep(1);
    RsfSet(G_ROOM_ID, 7);
    v.x = 4100.0f;
    v.y = -16741.0f;
    v.z = -109100.0f;
    pPL->setPos(&v);
    v.x = 0.0f;
    v.y = 2.07f;
    v.z = 0.0f;
    pPL->setAng(&v);
    if (Rnd() & 0x80) {
        pG->Room_flg[0] |= 0x04000000;
    } else {
        pG->Room_flg[0] &= ~0x04000000;
    }
    if (!SysFlagChk(pG, SYS_START_EVT_SKIP)) {
        SceEventStart(0);
        SysFlagOn(pG, SYS_SCREEN_STOP);
        sw_EvtDivEvent(1);
        EvtMgr.EvtReadExec("event/evd/r508s00.evd", 0, EvtReadFlagPlPosNoSet);
        if (pG->Room_flg[0] & 0x00800000) {
            EvtMgr.EvtReadExec("event/evd/r508s00c.evd", 0, EvtReadFlagPlPosNoSet);
        }
        SysFlagOn(pG, SYS_SCREEN_STOP);
        if (pG->Room_flg[0] & 0x80000000) {
            EvtMgr.EvtReadExec("event/evd/r508s01.evd", 0, EvtReadFlagPlPosNoSet);
        } else {
            SysFlagOff(pG, SYS_START_EVT_SKIP);
            EvtMgr.EvtReadExec("event/evd/r508s02.evd", 0, EvtReadFlagDiedemo);
            for (;;) {
                SceSleep(1);
            }
        }
        sw_EvtDivEvent(0);
        FadeSetW(1, 0, 0, 0);
        FadeSetW(0x80000001, 15, 0, 0);
        SceEventEnd(0);
    }
    SndBgmTblSet(0x508, 1);
    if (pG->room_id_prev != 0x50A) {
        SceExec(0x12, (TaskFunc) r508_checkBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    } else {
        RsfSet(G_ROOM_ID, 10);
    }
    SceExit();
}

// Action button callback of the arrival event (19720).
static void r508_succeedAction()
{
    pG->Room_flg[0] |= 0x80000000;
}

// Event r508s00 callback (19740, registered as "evt_r608s00_func"). Begin: when the event was cancelled before
// (Room_flg[0] 0x00800000) it is run to cut 2 at once. Cuts 3 / 4: the action button (the variant by the coin
// toss) until it succeeded. Cancel: remembers the cancel.
static void Evt_R608S00_Func(Event* e)
{
    switch (e->GetFuncType()) {
    case 0:
        if (pG->Room_flg[0] & 0x00800000) {
            sw_EventFlgOnStatus(e, 3);
            e->SetEvtCancelCut(2);
            e->RunEvtCancel();   // PS2: RunEvtCancel__5EventUi(e, 1)
            e->CancelNoSet();
        }
        break;
    case 1:
        switch (e->GetNowCut()) {
        case 3:
            e->CancelNoSet();
            // falls through
        case 4:
            SpfFlagOff(pG, SPF_ACTBTN);
            if (!(pG->Room_flg[0] & 0x80000000)) {
                sw_EventActBtnInit(e);
                if (!(pG->Room_flg[0] & 0x04000000)) {
                    ActBtn.set(ACT_GUARD, 5, (void*) r508_succeedAction, 0, ACTCTR_ENFORCE_EXEC | ACTCTR_EXACT_KEY, DISP_A_B, ACT_FUNC_NORMAL, 0);
                } else {
                    ActBtn.set(ACT_GUARD, 5, (void*) r508_succeedAction, 0, ACTCTR_ENFORCE_EXEC | ACTCTR_EXACT_KEY, DISP_L_R, ACT_FUNC_NORMAL, 0);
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
        if (e->FlgCkStatus(EvtStfEvtCancelSet) == 0) {
            pG->Room_flg[0] |= 0x00800000;
        }
        break;
    }
}

// Event callback registered as "evt_r608s01_func" (19900): nothing.
static void Evt_R608S01_Func(Event* e)
{
}

// (19908) The cable runs (Room_flg bit 8): the gondolas, the cable's scroll objects and groups move, object 9's
// uv scroll is on.
static void r508_GondolaStart()
{
    int i;
    cObj* obj;

    RsfSet(G_ROOM_ID, 8);
    for (i = 0; i < 10; i++) {
        r508_work->gondola[i]->be_flag |= 0x20;
    }
    for (i = 0; r508_cableObj[i] != 0xFFFFFFFF; i++) {
        SmdGetObjPtr(r508_cableObj[i])->be_flag |= 0x20;
    }
    for (i = 0; r508_cableGroup[i] != 0xFFFFFFFF; i++) {
        obj = SmdGetGroupObjPtr(r508_cableGroup[i]);
        while (obj != 0) {
            obj->be_flag |= 0x20;
            obj = SmdGetGroupNext(obj);
        }
    }
    SmdGetObjPtr(9)->pModelInfo->flagsDC = 1;
}

// (19A78) Waits until item 142 is used: the switch areas 15 / 16 go, the get-on areas 7 / 8 come, and the
// start is shown (camera cuts 19 and 20, message 4; can be cancelled).
static void r508_checkStartUse()
{
    int i;

    while (ItemMgr.check((ITEM_ID) 0x8E) != 1) {
        SceSleep(1);
    }
    SceAtSetEnable(0xF, 0);
    SceAtSetEnable(0x10, 0);
    SceAtSetEnable(7, 1);
    SceAtSetEnable(8, 1);
    SceAtDataSet_exec(7, SCE_LEVEL10, 0, (TaskFunc) r508_GondolaGetOn, 0, 1);
    SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r508_GondolaGetOn, (void*) 1, 1);
    SceSetEventCancel(1, (TaskFunc) r508_execStart_end, 0, -1, 1);
    SceEventStart(1);
    ScfFlagOn(pG, SCF_c0);   // bit 192: PS2 Scenario_flg[6] |= 0x80000000
    for (i = 0; i < 10; i++) {
        r508_work->gondola[i]->setNoSuspend(1);
    }
    CamCtrl.CutCall(0x13);
    SceSleep(20);
    EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, ESP_CORE_KIND_ROOM00, 0, 0);
    SceSleep(1);
    RoomSeCall(0x10, 0, 0, 0, 0);
    SceMesSet(4, 0x20, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceMesWait();
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    CamCtrl.CutCall(0x14);
    SceSleep(30);
    r508_GondolaStart();
    SeAtSetOnOff(0, 1);
    SeAtSetOnOff(1, 1);
    SeAtSetOnOff(2, 1);
    SeAtSetOnOff(3, 1);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r508_execStart_end(1);
    SceExit();
}

// (19D18) End of the start's show; as the cancel function (done 0) it first does what was skipped.
static void r508_execStart_end(int done)
{
    int i;

    if (done == 0) {
        EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        r508_GondolaStart();
        SeAtSetOnOff(0, 1);
        SeAtSetOnOff(1, 1);
        SeAtSetOnOff(2, 1);
        SeAtSetOnOff(3, 1);
    }
    CamCtrl.Comeback(0);
    for (i = 0; i < 10; i++) {
        r508_work->gondola[i]->setNoSuspend(0);
    }
    SceEventEnd(0);
    SceExit();
}

// (19E08) Waits until item 129 is used on the door of area 1: the PS2's flag word, Room_flg bit 9, the area is
// the plain door again, message 3.
static void r508_checkKeyGet()
{
    while (ItemMgr.check((ITEM_ID) 0x81) != 1) {
        SceSleep(1);
    }
    R508_PS2_KEY_FLG_131_ON();   // ? PS2 pG + 0x8230 |= 0x10000000
    RsfSet(G_ROOM_ID, 9);
    SceAtDataReset(1);
    RoomSeCall(1, 0, 0, 0, 0);
    SceMesSet(3, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Areas 15 / 16 (19EF8), the switch without power: message 1, and the item screen when item 142 is owned.
static void r508_SwitchMes()
{
    SceMesSet(1, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    if (ItemMgr.num(0x8E) == 1) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    SceExit();
}

// Area 1 (19FC8), the locked door: message 2, and the item screen when item 129 is owned.
static void r508_DoorClose()
{
    RoomSeCall(0, 0, 0, 0, 0);
    SceMesSet(2, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    if (ItemMgr.num(0x81) == 1) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    SceExit();
}

// Item event opener (1A0B0): the locker of item `id`.
static void r508_LockerOpen(int id)
{
    OpenBoxMain(0, 0, 0x1C, 0xFFFFFFFF, id, -1);
}

// Item event "already opened" (1A0E0).
static void r508_LockerOpened(int id)
{
    OpenBoxMain(0, 1, 0x1C, 0xFFFFFFFF, id, -1);
    SceExit();
}

// Item event opener (1A118): the treasure chest.
static void r508_TreasureBoxOpen(int id)
{
    OpenBoxMain(OpenBoxUpXP, 0, 0x5B, id, 0xFFFFFFFF, -1);
}

// Item event "already opened" (1A148).
static void r508_TreasureBoxOpened(int id)
{
    OpenBoxMain(OpenBoxUpXP, 1, 0x5B, id, 0xFFFFFFFF, -1);
    SceExit();
}

// (1A180) Without power: after 60 frames the gondolas, the cable's scroll objects and groups stand still and
// object 9's uv scroll is off.
static void r508_GondolaStop()
{
    int i;
    cObj* obj;

    for (;;) {
        if (r508_work->timer == 60) {
            for (i = 0; i < 10; i++) {
                r508_work->gondola[i]->be_flag &= ~0x20;
            }
            for (i = 0; r508_cableObj[i] != 0xFFFFFFFF; i++) {
                SmdGetObjPtr(r508_cableObj[i])->be_flag &= ~0x20;
            }
            for (i = 0; r508_cableGroup[i] != 0xFFFFFFFF; i++) {
                obj = SmdGetGroupObjPtr(r508_cableGroup[i]);
                while (obj != 0) {
                    obj->be_flag &= ~0x20;
                    obj = SmdGetGroupNext(obj);
                }
            }
            SmdGetObjPtr(9)->pModelInfo->flagsDC = 0;
            break;
        }
        r508_work->timer++;
        SceSleep(1);
    }
    SceExit();
}

// Area 24 (1A338): 86 frames later area 25 is on.
static void r508_waitAt25()
{
    int i;

    for (i = 0; i < 86; i++) {
        SceSleep(1);
    }
    SceAtSetEnable(0x19, 1);
    SceExit();
}

// Areas 0 / 2 / 3 (1A380): the doors that do not open, sound and message by `no`.
static void r508_DoorMes(int no)
{
    if (no == 1) {
        RoomSeCall(7, 0, 0, 0, 0);
        SceMesSet(8, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    } else if (no == 0) {
        RoomSeCall(0x11, 0, 0, 0, 0);
        SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    } else if (no == 2) {
        RoomSeCall(0x11, 0, 0, 0, 0);
        SceMesSet(7, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    }
    SceExit();
}

// Battle music (1A498): from the moment an enemy sees the player until no Ganado is alive; Room_flg bit 10
// (the player took the cable car to the far side) ends the task.
static void r508_checkBgm()
{
    int i;

    for (;;) {
        while (SceCkFindPL(0) == 0) {
            if (RsfCheck(G_ROOM_ID, 10)) {
                SceExit();
            }
            SceSleep(1);
        }
        SndRoomStrStart(1, 3, 1);
        while (SceCountEmAliveGanado() != 0 && !RsfCheck(G_ROOM_ID, 10)) {
            SceSleep(1);
        }
        SndRoomStrStop(3);
        for (i = 0; i < 90; i++) {
            if (RsfCheck(G_ROOM_ID, 10)) {
                SceExit();
            }
            SceSleep(1);
        }
    }
}

// (1A5C8) Coming back with item 142: of the seven enemies of the first visit at most four stay, and five more
// are set.
static void r508_setEm()
{
    cEmWrap e;
    cEmWrap em[7];
    u32 tbl[7] = {2, 0, 1, 0x1D, 0x20, 0x21, 0x33};
    int n = 0;
    u32 i;

    for (i = 0; i < 7; i++) {
        em[i].setEm(tbl[i], -1, 1, 1, 1);
        if (em[i].isActive()) {
            n++;
        }
    }
    n -= 4;
    for (i = 0; n > 0 && i < 7; i++) {
        if (em[i].isActive()) {
            em[i].destroy();
            n--;
        }
    }
    e.setEm(0x35, -1, 0, 1, 1);
    e.setEm(0x3B, -1, 0, 1, 1);
    e.setEm(0x27, -1, 0, 1, 1);
    e.setEm(0x26, -1, 0, 1, 1);
    e.setEm(0x25, -1, 0, 1, 1);
    SceExit();
}

// (1A7F0) Once Item_flg bit 122 is set (PS2 Item_flg[3] & 0x20): Scenario_flg bit 191 (PS2 Scenario_flg[5] |= 1),
// and the task ends on the next frame.
static void r508_checkItemFlag()
{
    int done = 0;

    for (;;) {
        if (done == 0) {
            if (ItfFlagChk(pG, ITF_7a)) {
                ScfFlagOn(pG, SCF_bf);
                done = 1;
            }
        } else {
            SceExit();
        }
        SceSleep(1);
    }
}
