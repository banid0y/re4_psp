#include "types.h"
#include "main_mem.h"
#include "main.h"
#include "main_sub.h"
#include "st_room.h"
#include "atari.h"
#include "event.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "game.h"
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
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em.h"
#include "em_set.h"
#include "em_sub.h"
#include "em_wrap.h"
#include "emhit.h"
#include "etc_model.h"
#include "wep_mod.h"
#include "motion.h"
#include "model.h"
#include "rnd.h"
#include "mes.h"
#include "dvd.h"
#include "card.h"
#include "option.h"
#include "sofdec.h"
#include "cockpit.h"
#include "cDataSwap.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "st5_ps2.h"

// Room 5-1e, Separate Ways: the last room, against the clock. Written from the PS2's st5_0.rel (R51eInit 34518):
// event r51es00, two animated set pieces made of room models and driven by the task r51e_machine (called "crane",
// with five hit boxes, and "gun" here: the names are only labels, the code does not say what they show), the two
// minute count-down that starts at area 20 and ends in the death cut, the enemies of areas 21..26, the jump of
// area 27, and at area 145 the ending: event r51es10, the movie r332s41, event r51es20 and Ada's result screen.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1FF0):
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap
// PS2-only: the real function takes 8 motions (st5_ps2.h declares 7, one short of the mangled name):
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi
// ? PS2 global `palger` (SLUS_211.34 325328; no header of ours has it). It is read once, to show the second
// unlock page; taken as 0 here.
static int palger = 0;

// The room's count-down (the cockpit's timer with the room's own state), as r31c's.
class cR51ECountDown {
public:
    int running;     // 0x00
    int state;       // 0x04  1 running, 2 paused, 0 stopped

    void countStart();
    void countEnd();
    void setPause(int on);
    void setDisp(int on);
    int isTimeOut();
};

struct R51eWork {
    cEmWrap em[18];             // 0x00  the EmFarDelete handles
    cR51ECountDown countDown;   // 0xD8
    cObj* crane;                // 0xE0  room models 76..82
    cObj* craneSub;             // 0xE4  room model 83, on the crane's parts 10
    cObj* gun;                  // 0xE8  room models 94, 96
    cObj* gunSub;               // 0xEC  room model 95, on the gun's parts 1
    cEmHit* hit[5];             // 0xF0  the crane's hit boxes
    u32 str;                    // 0x104 SndStrReq handle of the time-out cut
};

static R51eWork* r51e_work;
#define W r51e_work

// The crane's hit boxes (3E898): the parts they follow, offset, radius, height.
struct R51eHit {
    int parts;
    f32 x;
    f32 y;
    f32 z;
    f32 r;
    f32 h;
};

#define ROOM_MOT(no) ((u32) ROOM_ARC_PTR(pG->pRoom, no))

static void r51e_start();
static void r51e_ending();
static void r51e_jump();
static void r51e_countDown();
static void r51e_countStart();
static void r51e_timeOut();
static void r51e_timeOutEnd();
static void r51e_area20();
static void r51e_area21();
static void r51e_area22();
static void r51e_area23();
static void r51e_area24();
static void r51e_area25();
static void r51e_area26();
static void r51e_machine();
static void r51e_evtS10Func(Event* e, u32);
static void r51e_result();

static void r51e_seAtOnOff(int sw)
{
    SeAtSetOnOff(0, sw);
    SeAtSetOnOff(1, sw);
    SeAtSetOnOff(2, sw);
    SeAtSetOnOff(3, sw);
    SeAtSetOnOff(4, sw);
    SeAtSetOnOff(5, sw);
    SeAtSetOnOff(6, sw);
    SeAtSetOnOff(7, sw);
    SeAtSetOnOff(8, sw);
}

void R51eInit()
{
    r51e_work = (R51eWork*) MEM_CALLOC(sizeof(R51eWork), 1, 0xd);
    WireSetMot(7, ROOM_MOT(70), ROOM_MOT(66), ROOM_MOT(71), ROOM_MOT(67), ROOM_MOT(72), ROOM_MOT(68), ROOM_MOT(73),
               ROOM_MOT(69));
    WireSetMot(8, ROOM_MOT(74), ROOM_MOT(75), 0, 0, 0, 0, 0, 0);
    EmReadSearch((u8) GetEmIdFromList(98), 0, 0);
    SceAtDataSet_exec(20, SCE_LEVEL10, 0, (TaskFunc) r51e_area20, 0, 1);
    SceAtDataSet_exec(21, SCE_LEVEL10, 0, (TaskFunc) r51e_area21, 0, 1);
    SceAtDataSet_exec(22, SCE_LEVEL10, 0, (TaskFunc) r51e_area22, 0, 1);
    SceAtDataSet_exec(23, SCE_LEVEL10, 0, (TaskFunc) r51e_area23, 0, 1);
    SceAtDataSet_exec(24, SCE_LEVEL10, 0, (TaskFunc) r51e_area24, 0, 1);
    SceAtDataSet_exec(25, SCE_LEVEL10, 0, (TaskFunc) r51e_area25, 0, 1);
    SceAtDataSet_exec(26, SCE_LEVEL10, 0, (TaskFunc) r51e_area26, 0, 1);
    SceExec(0x12, (TaskFunc) r51e_start, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(145, SCE_LEVEL10, 0, (TaskFunc) r51e_ending, 0, 1);
    SceAtDataSet_exec(27, SCE_LEVEL10, 0, (TaskFunc) r51e_jump, 0, 1);
    EvtMgr.SetFunc("evt_r61es10_func", (void*) r51e_evtS10Func);   // "r61e": the PS2's own name
    r51e_seAtOnOff(0);
}

void R51eMain()
{
}

// Room start (347D0): event r51es00 unless the start event is skipped, the machines' task, the room effects 9,
// 10, 12 and 26, the room stream and music.
static void r51e_start()
{
    if (!SysFlagChk(pG, SYS_START_EVT_SKIP)) {
        SceSleep(1);
        EvtMgr.EvtReadExec("event/evd/r51es00.evd", 0, EvtReadFlagNone);
    }
    SceExec(0x12, (TaskFunc) r51e_machine, 0, 0, SCE_PRIO_DEF_2, 0);
    EstSet(pPL, -1, 0, 0, EFF_ROOM, 9, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 10, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 12, 1, ESP_CORE_KIND_ROOM03, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 26, 1, ESP_CORE_KIND_ROOM01, 0, 0);
    SndRoomStrStart(1, 0, 1);
    SndRoomBgmStart(0, 0);
    SceExit();
}

// Area 145 (34928), the ending: the count-down goes, event r51es10, the movie r332s41 and event r51es20 (both
// skipped once Room_flg bit 10 is on: the event's callback or the movie's cancel set it), then the result.
static void r51e_ending()
{
    SndRoomStrStop(3);
    r51e_seAtOnOff(0);
    W->countDown.countEnd();
    SndRoomBgmStop(0, 3);
    EvtMgr.EvtReadExec("event/evd/r51es10.evd", 0, EvtReadFlagNone);
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        StaFlagOff(pG, STA_73);   // PS2 STA_SCREEN_STOP_RESERVE
        Sofdec.Initialize("movie/r332s41.sfd", 0x2000);
        SceSleep(1);
        if (Sofdec.isCancel()) {
            RsfSet(G_ROOM_ID, 10);
        }
    }
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        EvtMgr.EvtReadExec("event/evd/r51es20.evd", 0, EvtReadFlagNone);
    }
    StaFlagOn(pG, STA_73);
    SetGameTime();
    SceExec(0x12, (TaskFunc) r51e_result, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Area 27 (34B20): the jump down (room motion 106, sound 5/20 on its 36th frame), the count-down keeps running.
static void r51e_jump()
{
    Vec pos;
    Vec ang;
    int i;

    SceEventStart(0);
    StaFlagOn(pG, STA_TIMER_NO_PAUSE);
    pPL->beginEvent(0);
    pPL->setNoSuspend(1);
    pos.x = -71831.47f;
    pos.y = 26282.19f;
    pos.z = 71039.39f;
    pPL->setPos(&pos);
    ang.x = 0.0f;
    ang.y = 1.570796f;
    ang.z = 0.0f;
    pPL->setAng(&ang);
    pPL->motionSet(ROOM_ARC_PTR(pG->pRoom, 106), 0, 0, 1, 0);
    i = 0;
    while (MotionGetState(pPL) != 4) {
        if (i == 36) {
            SndCall(5, 20, &pPL->pos, 0, 0, pPL);
        }
        i++;
        SceSleep(1);
    }
    pPL->setNoSuspend(0);
    SceEventEnd(0);
    StaFlagOff(pG, STA_TIMER_NO_PAUSE);
    SceExit();
}

// The count-down task (34CE0): two minutes, then the time-out cut.
static void r51e_countDown()
{
    SceCTask()->setNoSuspend(0);
    W->countDown.countStart();
    while (W->countDown.isTimeOut() != 1) {
        SceSleep(1);
    }
    W->countDown.countEnd();
    SndEventStrStop(0);
    SceExec(0x12, (TaskFunc) r51e_timeOut, 0, 0, SCE_PRIO_DEF_2, 0);
    StaFlagOff(pG, STA_TIMER_NO_PAUSE);
    SceExit();
}

// Area 20 (34DA8): the sound areas come on, room effect 23, cuts 15 and 16, then the count-down starts and the
// first two enemies (list entries 98, 99) come.
static void r51e_countStart()
{
    while (SceCheckEventStart() == 0) {
        SceSleep(1);
    }
    SceEventStart(0);
    r51e_seAtOnOff(1);
    EstSet(0, -1, 0, 0, EFF_ROOM, 23, 1, ESP_CORE_KIND_ROOM01, 0, 0);
    CamCtrl.CutCall(15);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    CamCtrl.CutCall(16);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSleep(15);
    SceEventEnd(0);
    SceExec(0x12, (TaskFunc) r51e_countDown, 0, 0, SCE_PRIO_DEF_2, 0);
    W->em[1].setEm(98, -1, 1, 1, 1);
    W->em[2].setEm(99, -1, 1, 1, 1);
    SceExit();
}

// Time out (34F68): cut 13 with room effect 22 and stream 280, cancellable, then the death.
static void r51e_timeOut()
{
    SceEventStart(0);
    SmdSetTrans(73, 0);
    SmdSetTrans(90, 0);
    SmdSetTrans(92, 0);
    SmdSetTrans(98, 0);
    SmdSetTrans(109, 0);
    SmdSetTrans(111, 0);
    SmdSetTrans(114, 0);
    SmdSetTrans(117, 0);
    SmdSetTrans(118, 0);
    SmdSetTrans(124, 0);
    SmdSetTrans(125, 0);
    r51e_seAtOnOff(0);
    CamCtrl.CutCall(13);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM01, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM01, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM01, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 22, 1, ESP_CORE_KIND_ROOM00, 0, 0);
    W->str = SndStrReq(1, 280, 0x80000003, 0, 0, 0.0f);
    pG->Room_flg[0] &= ~0x40000000;
    SceSetEventCancel(1, (TaskFunc) r51e_timeOutEnd, 0, 1, 1);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r51e_timeOutEnd();
    SceExit();
}

// End of the time-out cut, also its cancel (351A0): when cancelled (Room_flg[0] bit 1) its effects and stream
// stop; the player dies.
static void r51e_timeOutEnd()
{
    if (pG->Room_flg[0] & 0x40000000) {
        EffectEspDelete(1, ESP_CORE_KIND_ROOM00, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM00, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM00, 0);
        SndStop(W->str, 0);
    }
    pPL->be_flag &= ~2;
    DiedemoExec(0, 0);
    SceExit();
}

// Area 20 (35248).
static void r51e_area20()
{
    SceExec(0x12, (TaskFunc) r51e_countStart, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Area 21 (35288): list entries 102, 108.
static void r51e_area21()
{
    W->em[4].setEm(102, -1, 1, 1, 1);
    W->em[6].setEm(108, -1, 1, 1, 1);
    SceExit();
}

// Area 22 (352F0): list entry 110.
static void r51e_area22()
{
    W->em[8].setEm(110, -1, 1, 1, 1);
    SceExit();
}

// Area 23 (35330): the enemies so far go, list entries 112..115 and 117 come.
static void r51e_area23()
{
    W->em[1].destroy();
    W->em[2].destroy();
    W->em[4].destroy();
    W->em[6].destroy();
    W->em[8].destroy();
    W->em[10].setEm(112, -1, 1, 1, 1);
    W->em[11].setEm(113, -1, 1, 1, 1);
    W->em[12].setEm(114, -1, 1, 1, 1);
    W->em[13].setEm(115, -1, 1, 1, 1);
    W->em[15].setEm(117, -1, 1, 1, 1);
    SceExit();
}

// Area 24 (35438): the far enemies beyond four go; list entry 118 when fewer than five Ganados are left.
static void r51e_area24()
{
    EmFarDelete(4, 18, 1, W->em);
    if (SceCountEmAlive(0x10, 0x20) < 5) {
        W->em[16].setEm(118, -1, 1, 1, 1);
    }
    SceExit();
}

// Area 25 (354A8): the same with list entry 4, sent into its routine 1 / 0x43.
static void r51e_area25()
{
    cEm* em;

    EmFarDelete(4, 18, 1, W->em);
    if (SceCountEmAlive(0x10, 0x20) < 5) {
        W->em[0].setEm(4, -1, 1, 1, 1);
        em = W->em[0].getPtr();
        em->r_no_0 = 1;
        em->r_no_1 = 0x43;
        em->r_no_2 = 0;
        em->r_no_3 = 0;
    }
    SceExit();
}

// Area 26 (35538): the same with list entry 119.
static void r51e_area26()
{
    cEm* em;

    EmFarDelete(4, 18, 1, W->em);
    if (SceCountEmAlive(0x10, 0x20) < 5) {
        W->em[17].setEm(119, -1, 1, 1, 1);
        em = W->em[17].getPtr();
        em->r_no_0 = 1;
        em->r_no_1 = 0x43;
        em->r_no_2 = 0;
        em->r_no_3 = 0;
    }
    SceExit();
}

// ---- cR51ECountDown (355D0 .. 3579C) ----

// Two minutes, warning from ten seconds, shown.
void cR51ECountDown::countStart()
{
    Cckpt.startCountDownTimer(2, 0, 0);
    Cckpt.setWarningTime(0, 10, 0);
    setDisp(1);
    state = 1;
    running = 1;
}

void cR51ECountDown::countEnd()
{
    Cckpt.endCountDownTimer();
    setDisp(0);
    state = 0;
    running = 0;
}

void cR51ECountDown::setPause(int on)
{
    if (on == 1) {
        Cckpt.pauseCountDownTimer();
        state = 2;
    } else {
        Cckpt.playCountDownTimer();
        state = 1;
    }
}

void cR51ECountDown::setDisp(int on)
{
    Cckpt.transCountDownTimer(on);
}

// 1 when the count-down runs and its frame count reached 0.
int cR51ECountDown::isTimeOut()
{
    if (running == 1) {
        return Cckpt.isZeroCountDownTimer();
    }
    return 0;
}

// The machines (357A0). The crane (room models 76..82, sub model 83 on its parts 10, five hit boxes) and the gun
// (room models 94 / 96, sub model 95 on its parts 1) are built, then every frame: a hit on the crane sends it
// into its damage motion (mode 4); the crane idles (mode 0), attacks (mode 1) or turns to a side (mode 2 / 3)
// when the gun's swing asks for it; the gun idles (0), swings (1) or recoils (2).
static void r51e_machine()
{
    Vec cranePos;
    Vec craneAng;
    Vec gunPos;
    Vec gunAng;
    Vec pos;
    Vec ang;
    R51eHit tbl[5] = {
        {1, 0.0f, -30.0f, 0.0f, 200.0f, 100.0f},
        {2, 0.0f, 0.0f, 0.0f, 210.0f, 130.0f},
        {4, 0.0f, 0.0f, 0.0f, 120.0f, 80.0f},
        {18, -20.0f, -300.0f, 0.0f, 170.0f, 300.0f},
        {22, 20.0f, -300.0f, 0.0f, 170.0f, 300.0f},
    };
    cModelInfo* info;
    cEmHit* hit;
    u32 mode;
    u32 step;
    int gunMode;
    int gunStep;
    int side;
    int i;

    cranePos.x = -51500.0f;
    cranePos.y = 17311.0f;
    cranePos.z = 75300.0f;
    craneAng.x = 0.0f;
    craneAng.y = 3.14f;
    craneAng.z = 0.0f;
    gunPos.x = -53500.0f;
    gunPos.y = 17311.0f;
    gunPos.z = 71800.0f;
    gunAng.x = 0.0f;
    gunAng.y = 0.0f;
    gunAng.z = 0.0f;
    W->crane = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 76), ROOM_ARC_PTR(pG->pRoom, 77), &cranePos, &craneAng, 0x10, 1);
    if (W->crane == 0) {
        SceExit();
    }
    info = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 78), ROOM_ARC_PTR(pG->pRoom, 79));
    if (info == 0) {
        SceExit();
    }
    W->crane->addModel(info);
    info = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 80), ROOM_ARC_PTR(pG->pRoom, 82));
    if (info == 0) {
        SceExit();
    }
    W->crane->addModel(info);
    info = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 81), ROOM_ARC_PTR(pG->pRoom, 82));
    if (info == 0) {
        SceExit();
    }
    W->crane->addModel(info);
    W->crane->be_flag |= 0x1000;
    W->crane->LightInfo.EnableMask = 2;
    W->crane->be_flag |= 0x10;
    W->crane->setNoSuspend(0);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    ang.x = 0.0f;
    ang.y = 0.0f;
    ang.z = 0.0f;
    W->craneSub = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 83), ROOM_ARC_PTR(pG->pRoom, 84), &pos, &ang, 0x10, 1);
    if (W->craneSub == 0) {
        SceExit();
    }
    W->craneSub->be_flag |= 0x1000;
    W->craneSub->LightInfo.EnableMask = 2;
    W->craneSub->be_flag |= 0x10;
    W->craneSub->setNoSuspend(0);
    AtariFlagsAndV(&W->craneSub->atari, 0xFCFF);
    W->craneSub->pList->pParent = W->crane->getPartsPtr(10);
    for (i = 0; i < 5; i++) {
        W->hit[i] = 0;
        hit = SetEmHit(CORE_ARC(8), CORE_ARC(9), 0, 0, 1);
        if (hit != 0) {
            hit->setParent(W->crane, tbl[i].parts, 0);
            YarareInit(hit, tbl[i].x, tbl[i].y, tbl[i].z, tbl[i].r, tbl[i].h, 0, YAT_FLAG_ON);
            W->hit[i] = hit;
        }
    }
    W->gun = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 94), ROOM_ARC_PTR(pG->pRoom, 97), &gunPos, &gunAng, 0x10, 1);
    if (W->gun == 0) {
        SceExit();
    }
    info = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 96), ROOM_ARC_PTR(pG->pRoom, 97));
    if (info == 0) {
        SceExit();
    }
    W->gun->addModel(info);
    W->gun->be_flag |= 0x1000;
    W->gun->LightInfo.EnableMask = 2;
    W->gun->be_flag |= 0x10;
    W->gun->setNoSuspend(0);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    ang.x = 0.0f;
    ang.y = 0.0f;
    ang.z = 0.0f;
    W->gunSub = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 95), ROOM_ARC_PTR(pG->pRoom, 97), &pos, &ang, 0x10, 1);
    if (W->gun == 0) {   // the PS2 tests the gun again here, not the new model
        SceExit();
    }
    W->gunSub->be_flag |= 0x1000;
    W->gunSub->LightInfo.EnableMask = 2;
    W->gunSub->be_flag |= 0x10;
    W->gunSub->setNoSuspend(0);
    W->gunSub->pList->pParent = W->gun->getPartsPtr(1);
    W->gunSub->pList->pList->pParent = W->gun->getPartsPtr(1);
    W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 85), 0, 0, 4, 0);
    W->craneSub->motionSet(ROOM_ARC_PTR(pG->pRoom, 92), 10, 0, 1, 0);
    W->gun->motionSet(ROOM_ARC_PTR(pG->pRoom, 98), 0, 0, 4, 0);
    W->gunSub->motionSet(ROOM_ARC_PTR(pG->pRoom, 99), 10, 0, 1, 0);
    mode = 0;
    step = 0;
    gunMode = 0;
    gunStep = 0;
    side = 1;
    for (;;) {
        if (mode < 2) {
            for (i = 0; i < 5; i++) {
                hit = W->hit[i];
                if (hit != 0 && hit->ckStatus() == 1) {
                    EmDmBloodSet2(hit, 0, 1, 0, 0, 0);
                    mode = 4;
                    step = 0;
                }
            }
        }
        switch (mode) {
        case 0:
            if (step == 0) {
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 85), 3, 0, 4, 0);
                step++;
            } else if (step == 1) {
                if (gunMode == 0) {
                    if ((u32) Rnd() % 10 < 5) {
                        mode = 1;
                        step = 0;
                    } else {
                        gunMode = 1;
                        gunStep = 0;
                        step++;
                    }
                }
            }
            break;
        case 1:
            switch (step) {
            case 0:
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 86), 3, 0, 0, 0);
                step++;
                break;
            case 1:
                if (W->crane->Motion.Mot_state & 4) {
                    W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 87), 3, 0, 4, 0);
                    step++;
                }
                break;
            case 2:
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 88), 3, 0, 0, 0);
                SndCall(6, 0, &W->crane->pList->world, 0, 0, 0);
                EstSet(W->craneSub, -1, 0, 0, EFF_ROOM, 27, 0, ESP_CORE_KIND_PL_WEP, 0, 0);
                gunMode = 2;
                gunStep = 0;
                step++;
                if ((Rnd() & 1) == 0) {
                    step = 1;
                }
                break;
            case 3:
                if (W->crane->Motion.Mot_state & 4) {
                    W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 87), 3, 0, 4, 0);
                    step++;
                }
                break;
            case 4:
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 89), 3, 3, 0, 0);
                step++;
                break;
            case 5:
                if (W->crane->Motion.Mot_state & 4) {
                    mode = 0;
                    step = 0;
                }
                break;
            }
            break;
        case 2:
            if (step == 0) {
                side = 1;
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 90), 3, 0, 1, 0);
                step++;
            } else if (step == 1) {
                if (W->crane->Motion.Mot_state & 4) {
                    mode = 0;
                    step = 0;
                }
            }
            break;
        case 3:
            if (step == 0) {
                side = 0;
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 91), 3, 0, 1, 0);
                step++;
            } else if (step == 1) {
                if (W->crane->Motion.Mot_state & 4) {
                    mode = 0;
                    step = 0;
                }
            }
            break;
        case 4:
            if (step == 0) {
                W->crane->motionSet(ROOM_ARC_PTR(pG->pRoom, 105), 3, 0, 0, 0);
                step++;
            } else if (step == 1) {
                if (W->crane->Motion.Mot_state & 4) {
                    mode = 0;
                    step = 0;
                }
            }
            break;
        }
        switch (gunMode) {
        case 0:
            if (gunStep == 0) {
                W->gun->motionSet(ROOM_ARC_PTR(pG->pRoom, 98), 10, 0, 4, 0);
                W->gunSub->motionSet(ROOM_ARC_PTR(pG->pRoom, 99), 10, 0, 4, 0);
                gunStep++;
            }
            break;
        case 1:
            switch (gunStep) {
            case 0:
                W->gun->motionSet(ROOM_ARC_PTR(pG->pRoom, 100), 10, 20, 0, 0);
                W->gunSub->motionSet(ROOM_ARC_PTR(pG->pRoom, 102), 10, 20, 0, 0);
                SndCall(6, 2, &W->gun->pList->world, 0, 0, 0);
                gunStep++;
                break;
            case 1:
                if (50.0f <= W->gun->Motion.Seq_frame) {
                    if (mode == 0) {
                        mode = side == 0 ? 2 : 3;
                        step = 0;
                    }
                    gunStep++;
                }
                break;
            case 2:
                if (MotionCheckCrossFrame(&W->gun->Motion, 65.0f) != 0
                    || MotionCheckCrossFrame(&W->gun->Motion, 72.0f) != 0) {
                    SndCall(6, 1, &W->gun->pList->world, 0, 0, 0);
                }
                if (MotionCheckCrossFrame(&W->gun->Motion, 130.0f) != 0 || (W->gun->Motion.Mot_state & 4)) {
                    gunMode = 0;
                    gunStep = 0;
                }
                break;
            }
            break;
        case 2:
            if (gunStep == 0) {
                W->gun->motionSet(ROOM_ARC_PTR(pG->pRoom, 101), 5, 0, 0, 0);
                W->gunSub->motionSet(ROOM_ARC_PTR(pG->pRoom, 103), 5, 0, 0, 0);
                gunStep++;
            } else if (gunStep == 1) {
                if (MotionCheckCrossFrame(&W->gun->Motion, 70.0f) != 0 || (W->gun->Motion.Mot_state & 4)) {
                    gunMode = 0;
                    gunStep = 0;
                }
            }
            break;
        }
        W->gun->setPos(&gunPos);
        SceSleep(1);
    }
}

// Event r51es10's callback (365C8, registered under the PS2's name "evt_r61es10_func"): the skip sets Room_flg
// bit 10.
static void r51e_evtS10Func(Event* e, u32)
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

// The result (36620): the room archive is swapped out for SS/<lang>/ada_res.dat, Ada's result screen until a
// key, the unlock pages when earned, the save question, then the soft reset.
static void r51e_result()
{
    static int FADE_TIME = 15;
    static char data_name[] = "SS/___/ada_res.dat";
    static u32 MARGIN = 0x20000;
    static int sel;
    static u32 stop_bak;
    static u32 disp_bak;
    cDataSwap swap;
    u32 size = 0;       // both stay 0 when the file is missing
    void* data = 0;
    void* res;
    void* report;
    int i;

    SceEventStart(0);
    disp_bak = pG->Disp_flg;
    pG->Disp_flg = 0xFFFFFFFF;
    DpfFlagOff(pG, DPF_ID_SYSTEM);
    DpfFlagOff(pG, DPF_MESSAGE);
    DpfFlagOff(pG, DPF_COCKPIT);
    stop_bak = pG->Stop_flg;
    pG->Stop_flg = 0xFFFFFFFF;
    SpfFlagOff(pG, SPF_SCE);
    SpfFlagOff(pG, SPF_ID_SYSTEM);
    SceSleep(2);
    SceEventStart(0);
    setLangExt3(data_name + 3);
    Dvd.FileExistCheck(data_name, &size);
    size += 12;
    size += MARGIN;
    swap.SwapOut((u32) pG->pRoom, size, 0);
    res = sw_IDAdaResultNew();
    Dvd.ReadCheck(DvdReadN(data_name, 0, 0, 0, 0, 5, "D:/ps2/Bio4/Prog/r51e.cpp", 1597), 0, 0, &data);
    sw_IDAdaResultInit(res, data);
    FadeKillAll();
    FadeSetW(0x80000002, FADE_TIME, 0, 0);
    while (sw_IDAdaResultMove(res) == 0) {
        SceSleep(1);
    }
    if ((Key.trg & 0xC0010000) == 0) {
        do {
            SceSleep(1);
        } while ((Key.trg & 0xC0010000) == 0);
    }
    FadeSetW(2, FADE_TIME, 0, 0);
    while (Fade[2].flags & 1) {
        SceSleep(1);
    }
    report = sw_AdasReportNew();
    sw_AdasReportSetNo(report, 4);
    if (!ExtFlagChk(pSys, EXT_GET_TOMPSON)) {
        sw_IDAdaResultOmakeInit(res, data, 0);
        FadeSetW(0x80000002, FADE_TIME, 0, 0);
        while (Fade[2].flags & 1) {
            SceSleep(1);
        }
        cMes.MesSet(4, 100, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1, 0x1000052, 0, 0, 4);
        while (sw_IDAdaResultOmakeMove(res) == 0) {
            SceSleep(1);
        }
        for (i = 0; i < 16; i++) {
            cMes.Delete(i);
        }
        FadeSetW(2, FADE_TIME, 0, 0);
        while (Fade[2].flags & 1) {
            SceSleep(1);
        }
    }
    if (palger != 0 && !ExtFlagChk(pSys, EXT_0e)) {
        ExtFlagOn(pSys, EXT_0e);
        sw_IDAdaResultOmakeInit(res, data, 1);
        FadeSetW(0x80000002, FADE_TIME, 0, 0);
        while (Fade[2].flags & 1) {
            SceSleep(1);
        }
        cMes.MesSet(6, 100, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1, 0x1000052, 0, 0, 4);
        while (sw_IDAdaResultOmakeMove(res) == 0) {
            SceSleep(1);
        }
        for (i = 0; i < 16; i++) {
            cMes.Delete(i);
        }
        FadeSetW(2, FADE_TIME, 0, 0);
        while (Fade[2].flags & 1) {
            SceSleep(1);
        }
    }
    SceMesSet(MES_CORE(0x80), 1, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    sel = SceMesGetSelection();
    sw_IDAdaResultQuit(res);
    sw_IDAdaResultDelete(res);
    swap.SwapIn();
    pG->game_cnt = pG->game_cnt + 1;
    if (pG->game_cnt >= 100) {
        pG->game_cnt = 99;
    }
    if (!ExtFlagChk(pSys, EXT_GET_TOMPSON)) {
        pSys->dummy32[0] |= 0x00800000;   // ? PS2 pSys +40 (our SYSTEM_SAVE_WORK::dummy32[0])
    }
    ExtFlagOn(pSys, EXT_GET_TOMPSON);
    if (!ExtFlagChk(pSys, EXT_0c)) {
        pSys->dummy32[0] |= 0x20000000;   // ? PS2 pSys +40
    }
    ExtFlagOn(pSys, EXT_0c);
    if (sel == 1) {
        CardSave(0, 0x12);
        SceSleep(1);
    }
    SysFlagOn(pG, SYS_SOFT_RESET);
    SceExit();
}
