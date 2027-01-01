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

// Room 5-0E, Separate Ways: the start of the third mission (r20b's map, the village at night). Written from the
// PS2's st5_0.rel (R50eInit 1D6C0): the mission start screen and the events r50es00 / r50es01, the first wave
// of Ganados shown by camera cut 13 on area 30, the second wave through the unlocked doors 3 and 8 (cut 14),
// five item boxes and the battle music.

// PS2-only, not written yet (class AdaMissionStart of the PS2 program, 16 bytes, made with new and no
// constructor call; the mission title screen):
void* sw_AdaMissionStartNew();                        // __builtin_new(16)
void sw_AdaMissionStartDelete(void* m);               // __builtin_delete
void sw_AdaMissionStartRead(void* m);                 // read__15AdaMissionStart
void sw_AdaMissionStartInit(void* m, int chapter);    // init__15AdaMissionStart10CHAPTER_NO
int sw_AdaMissionStartMove(void* m);                  // move__15AdaMissionStart
void sw_AdaMissionStartQuit(void* m);                 // quit__15AdaMissionStart
void sw_AdaMissionStartDump(void* m);                 // dump__15AdaMissionStart

struct R50eWork {
    cEmWrap em[648];    // 0x0000  [0..8] the first wave (list entries 0..8), [10..14] the second (10..14)
    void* mission;      // 0x1E60  AdaMissionStart
    u8 pad_1E64[0xc];
};

static R50eWork* r50e_work;

static void r50e_initAt();
static void r50e_setSmd(int on);
static void r50e_startEvent();
static void r50e_openedBox(int id);
static void r50e_openBox(int id);
static void r50e_showEm();
static void r50e_showEm_end();
static void r50e_doorLocked();
static void r50e_save();
static void r50e_waitEm2();
static void r50e_showEm2();
static void r50e_showEm2_end();
static void r50e_checkBattleBgm();
static void r50e_evtS00Func(Event* e, u32);
static void r50e_evtS01Func(Event* e, u32);

void R50eInit()
{
    cEmDoor* door;
    cEmDoor* door3;
    cEmDoor* door8;
    cEmDoor* doorA;
    cEmDoor* doorB;
    Vec pos;

    r50e_work = (R50eWork*) MEM_CALLOC(sizeof(R50eWork), 1, 0xd);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        r50e_work->mission = sw_AdaMissionStartNew();
        sw_AdaMissionStartRead(r50e_work->mission);
    }
    EmReadSearch(GetEmIdFromList(0) & 0xff, 0, 0);
    if (RsfCheck(G_ROOM_ID, 3) == 0) {
        SceAtDataSet_exec(30, SCE_LEVEL10, 0, (TaskFunc) r50e_showEm, 0, 1);
    }
    SceAtSetEnable(28, 0);
    SmdSetTrans(166, 0);
    pG->Room_flg[0] &= ~0x80000000;
    r50e_setSmd(1);
    getRoomEtcDoor(6, &door, 1);
    pos.x = 17000.0f;
    pos.y = 87.0f;
    pos.z = -3600.0f;
    if (door != 0) {
        door->setOpen(&pos, 0, 1, 1);
    }
    getRoomEtcDoor(7, &door, 1);
    pos.x = -1100.0f;
    pos.y = 0.0f;
    pos.z = -39000.0f;
    if (door != 0) {
        door->setOpen(&pos, 0, 1, 1);
    }
    SmdSetTrans(81, 0);
    SmdSetTrans(82, 1);
    SmdSetTrans(83, 1);
    SceAtSetEnable(27, 0);
    SceSetItemEvent(18, 134, 13, 6, (TaskFunc) r50e_openBox, (TaskFunc) r50e_openedBox, (void*) 134, 0);
    SceSetItemEvent(19, 137, 14, 9, (TaskFunc) r50e_openBox, (TaskFunc) r50e_openedBox, (void*) 137, 0);
    SceSetItemEvent(20, 132, 15, 8, (TaskFunc) r50e_openBox, (TaskFunc) r50e_openedBox, (void*) 132, 0);
    SceSetItemEvent(21, 135, 16, 7, (TaskFunc) r50e_openBox, (TaskFunc) r50e_openedBox, (void*) 135, 0);
    SceSetItemEvent(24, 144, 19, 11, (TaskFunc) r50e_openBox, (TaskFunc) r50e_openedBox, (void*) 144, 0);
    SmdSetTrans(161, 0);
    SetSstAddAreaFlag(0x800);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SeAtSetOnOff(0, 0);
        SeAtSetOnOff(1, 0);
        EvtMgr.SetFunc("evt_r60es00_func", (void*) r50e_evtS00Func);
        EvtMgr.SetFunc("evt_r60es01_func", (void*) r50e_evtS01Func);
        SceExec(0x12, (TaskFunc) r50e_startEvent, 0, 0, SCE_PRIO_DEF_2, 0);
    } else {
        SndBgmTblSet(0x50e, 1);
        SceExec(0x12, (TaskFunc) r50e_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        getRoomEtcDoor(3, &door3, 1);
        getRoomEtcDoor(8, &door8, 1);
        door3->setCloseLock();
        door8->setCloseLock();
        SceAtDataSet_exec(31, SCE_LEVEL10, 0, (TaskFunc) r50e_doorLocked, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 5) == 0) {
        SceAtDataSet_exec(32, SCE_LEVEL10, 0, (TaskFunc) r50e_save, 0, 1);
    }
    if (getRoomEtcDoor(3, &doorA, 1) && getRoomEtcDoor(8, &doorB, 1)) {
        doorA->setDoor(doorB);
    }
    r50e_initAt();
}

void R50eMain()
{
}

// Areas 4, 5 and 2 off, map part 143 hidden, Room_flg bit 0 (1DB70).
static void r50e_initAt()
{
    SceAtSetEnable(4, 0);
    SceAtSetEnable(5, 0);
    SmdSetTrans(143, 0);
    RsfSet(G_ROOM_ID, 0);
    SceAtSetEnable(2, 0);
}

// Map parts of the night village shown or hidden (1DBE0).
static void r50e_setSmd(int on)
{
    int i;

    SmdSetTrans(51, on);
    SmdSetTrans(52, on);
    SmdSetTrans(70, on);
    SmdSetTrans(75, on);
    SmdSetTrans(80, on);
    SmdSetTrans(84, on);
    SmdSetTrans(85, on);
    SmdSetTrans(86, on);
    SmdSetTrans(89, on);
    SmdSetTrans(90, on);
    for (i = 92; i < 97; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 99; i < 103; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 104; i < 107; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 109; i < 115; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 118; i < 127; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 128; i < 131; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 145; i < 148; i++) {
        SmdSetTrans(i, on);
    }
    for (i = 156; i < 161; i++) {
        SmdSetTrans(i, on);
    }
}

// Start of the mission (1DD88): the mission start screen of chapter 22, events r50es00 and r50es01 (the second
// unless the first was cancelled, Room_flg bit 2), the player placed, area 149 executed, the room music and
// the map screen; the sound areas 0 and 1 come back once the sub screen is allowed again.
static void r50e_startEvent()
{
    SceSleep(1);
    SceEventStart(0);
    sw_AdaMissionStartInit(r50e_work->mission, 22);
    while (sw_AdaMissionStartMove(r50e_work->mission) != 0) {
        SceSleep(1);
    }
    FadeSetW(1, 0, 0, 0);
    SceSleep(2);
    sw_AdaMissionStartQuit(r50e_work->mission);
    sw_AdaMissionStartDump(r50e_work->mission);
    sw_AdaMissionStartDelete(r50e_work->mission);
    FadeKill(1);
    SceEventEnd(0);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r50es00.evd", 0, EvtReadFlagNone);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        EvtMgr.EvtReadExec("event/evd/r50es01.evd", 0, EvtReadFlagNone);
    }
    sw_EvtPosSet(37424.0f, 0.0f, -37641.0f, -1.11f);
    SceEventEnd(0);
    FadeSetW(1, 0, 0, 0);
    SceAtExecute(149);
    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    SndBgmTblSet(0x50e, 1);
    SndRoomBgmStart(0, 0);
    SndRoomBgmStart(1, 0);
    SubScreenOpen(SS_OPEN_MAP, SS_ATTR_EVENT);
    SceSleep(1);
    while (!StaFlagChk(pG, STA_SSCRN_ENABLE)) {
        SceSleep(1);
    }
    SeAtSetOnOff(0, 1);
    SeAtSetOnOff(1, 1);
    SceExit();
}

// Item event "already opened" (1E058): the box of item `id` posed open.
static void r50e_openedBox(int id)
{
    if (id == 134) {
        OpenBoxMain(OpenBoxUpXP, 1, 91, 135, -1, -1);
    }
    if (id == 137) {
        OpenBoxMain(OpenBoxUpXP, 1, 91, 136, -1, -1);
    }
    if (id == 132) {
        OpenBoxMain(OpenBoxUpZM, 1, 91, 137, -1, -1);
    }
    if (id == 135) {
        OpenBoxMain(OpenBoxUpXP, 1, 91, 138, -1, -1);
    }
    if (id == 144) {
        OpenBoxMain(OpenBoxLR2, 1, 25, 158, 159, -1);
    }
    SceExit();
}

// Item event (1E140): the box of item `id` opens.
static void r50e_openBox(int id)
{
    if (id == 134) {
        OpenBoxMain(OpenBoxUpXP, 0, 91, 135, -1, -1);
    }
    if (id == 137) {
        OpenBoxMain(OpenBoxUpXP, 0, 91, 136, -1, -1);
    }
    if (id == 132) {
        OpenBoxMain(OpenBoxUpZM, 0, 91, 137, -1, -1);
    }
    if (id == 135) {
        OpenBoxMain(OpenBoxUpXP, 0, 91, 138, -1, -1);
    }
    if (id == 144) {
        OpenBoxMain(OpenBoxLR2, 0, 25, 158, 159, -1);
    }
}

// Area 30 once (1E228, Room_flg bit 3): the first wave (list entries 0..8, entry 1 walks to a point), the
// battle stream and camera cut 13; the cut can be cancelled.
static void r50e_showEm()
{
    cEm* em;
    Vec pos = {27253.0f, 3215.0f, -24624.0f};

    SceEventStart(1);
    RsfSet(G_ROOM_ID, 3);
    r50e_work->em[0].setEm(0, -1, 1, 1, 1);
    r50e_work->em[0].setNoSuspend(1);
    r50e_work->em[1].setEm(1, -1, 1, 1, 1);
    r50e_work->em[1].setNoSuspend(1);
    em = r50e_work->em[1].getPtr();
    ((cEmGanado*) em)->setGoto(&pos, 1);
    r50e_work->em[2].setEm(2, -1, 1, 1, 1);
    r50e_work->em[2].setNoSuspend(1);
    r50e_work->em[3].setEm(3, -1, 1, 1, 1);
    r50e_work->em[3].setNoSuspend(1);
    r50e_work->em[4].setEm(4, -1, 1, 1, 1);
    r50e_work->em[4].setNoSuspend(1);
    r50e_work->em[5].setEm(5, -1, 1, 1, 1);
    r50e_work->em[5].setNoSuspend(1);
    r50e_work->em[6].setEm(6, -1, 1, 1, 1);
    r50e_work->em[6].setNoSuspend(1);
    r50e_work->em[7].setEm(7, -1, 1, 1, 1);
    r50e_work->em[7].setNoSuspend(1);
    r50e_work->em[8].setEm(8, -1, 1, 1, 1);
    r50e_work->em[8].setNoSuspend(1);
    SndRoomStrStart(1, 0, 1);
    SceSetEventCancel(1, (TaskFunc) r50e_showEm_end, 0, -1, 1);
    CamCtrl.CutCall(13);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50e_showEm_end();
    SceExit();
}

// End of cut 13 (1E510, also its cancel function): the wave runs again, the task that waits for the second
// wave, the camera back.
static void r50e_showEm_end()
{
    r50e_work->em[0].setNoSuspend(0);
    r50e_work->em[1].setNoSuspend(0);
    r50e_work->em[2].setNoSuspend(0);
    r50e_work->em[3].setNoSuspend(0);
    r50e_work->em[4].setNoSuspend(0);
    r50e_work->em[5].setNoSuspend(0);
    r50e_work->em[6].setNoSuspend(0);
    r50e_work->em[7].setNoSuspend(0);
    r50e_work->em[8].setNoSuspend(0);
    SceExec(0x12, (TaskFunc) r50e_waitEm2, 0, 0, SCE_PRIO_DEF_2, 0);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Area 31, the locked doors 3 and 8 (1E600): the lock sound and message 1.
static void r50e_doorLocked()
{
    SndCall(6, 6, 0, 0, 0, 0);
    SceMesSet(1, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 32 once (1E670, Room_flg bit 5): the game is saved.
static void r50e_save()
{
    if (RsfCheck(G_ROOM_ID, 5)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 5);
    GameSave.save(pSaveData, -1);
    SceExit();
}

// Waits for the second wave (1E700): fewer than 5 Ganados (ids 0x10..0x20) alive and pG->Room_flg[2] bit 6
// off, and either 5400 frames passed or Item_flg bits 118..121 (word 3: 0x200, 0x100, 0x80, 0x40) all set.
static void r50e_waitEm2()
{
    int timer = 5400;

    for (;;) {
        if (timer != 0) {
            timer--;
        }
        if (!(pG->Room_flg[2] & 0x02000000) && SceCountEmAlive(0x10, 0x20) < 5) {
            if (timer == 0) {
                break;
            }
            if (ItfFlagChk(pG, 118) && ItfFlagChk(pG, 119) && ItfFlagChk(pG, 120) && ItfFlagChk(pG, 121)) {
                break;
            }
        }
        SceSleep(1);
    }
    SceExec(0x12, (TaskFunc) r50e_showEm2, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// The second wave (1E7E8), as soon as an event may start: doors 3 and 8 unlocked (Room_flg bit 1), list entry
// 10 walks to a point under camera cut 14, entries 11..14 follow 15 frames later; when entry 10 arrives it
// finds the player. The cut can be cancelled.
static void r50e_showEm2()
{
    cEmDoor* door3;
    cEmDoor* door8;
    cEm* em;
    Vec pos = {35340.0f, 0.0f, -23422.0f};

    while (SceCheckEventStart() == 0) {
        SceSleep(1);
    }
    SceEventStart(1);
    getRoomEtcDoor(3, &door3, 1);
    getRoomEtcDoor(8, &door8, 1);
    door3->setNormal();
    door8->setNormal();
    SceAtSetEnable(31, 0);
    RsfSet(G_ROOM_ID, 1);
    r50e_work->em[10].setEm(10, -1, 1, 1, 1);
    r50e_work->em[10].setNoSuspend(1);
    em = r50e_work->em[10].getPtr();
    ((cEmGanado*) em)->setGoto(&pos, 1);
    SceSetEventCancel(1, (TaskFunc) r50e_showEm2_end, 0, -1, 1);
    CamCtrl.CutCall(14);
    SceSleep(15);
    pG->Room_flg[0] |= 0x40000000;
    r50e_work->em[11].setEm(11, -1, 1, 1, 1);
    r50e_work->em[11].setNoSuspend(1);
    r50e_work->em[12].setEm(12, -1, 1, 1, 1);
    r50e_work->em[12].setNoSuspend(1);
    r50e_work->em[13].setEm(13, -1, 1, 1, 1);
    r50e_work->em[13].setNoSuspend(1);
    r50e_work->em[14].setEm(14, -1, 1, 1, 1);
    r50e_work->em[14].setNoSuspend(1);
    while (((cEmGanado*) em)->ckGoto() != 0) {
        SceSleep(1);
    }
    SndCall(6, 5, 0, 0, 0, 0);
    ((cEmGanado*) em)->setFindPL();
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50e_showEm2_end();
    SceExit();
}

// End of cut 14 (1EAD8, also its cancel function): entry 10 finds the player, entries 11..14 are set if the
// cut was cancelled before them (pG->Room_flg[0] bit 1 off), the wave runs again, the camera back, the battle
// music task.
static void r50e_showEm2_end()
{
    cEm* em;

    em = r50e_work->em[10].getPtr();
    ((cEmGanado*) em)->setFindPL();
    if (!(pG->Room_flg[0] & 0x40000000)) {
        r50e_work->em[11].setEm(11, -1, 1, 1, 1);
        r50e_work->em[12].setEm(12, -1, 1, 1, 1);
        r50e_work->em[13].setEm(13, -1, 1, 1, 1);
        r50e_work->em[14].setEm(14, -1, 1, 1, 1);
    }
    r50e_work->em[10].setNoSuspend(0);
    r50e_work->em[11].setNoSuspend(0);
    r50e_work->em[12].setNoSuspend(0);
    r50e_work->em[13].setNoSuspend(0);
    r50e_work->em[14].setNoSuspend(0);
    CamCtrl.Comeback(0);
    SceExec(0x12, (TaskFunc) r50e_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    SceEventEnd(0);
    SceExit();
}

// Battle music (1EC48): the stream plays while an active, living Ganado (ids 0x10..0x20) exists.
static void r50e_checkBattleBgm()
{
    int on;

    SceSleep(1);
    on = 0;
    for (;;) {
        u32 i;
        int found = 0;

        for (i = 0; i < EmMgr.getArrayNum(); i++) {
            cEm* em = EmMgr.fastAt(i);

            if (IsGanado(em->id) && em->checkStatus(EM_STATUS_ACTIVE) != 0 && em->hp > 0 && em->isAlive()) {
                found = 1;
            }
        }
        if (found == 1) {
            if (on == 0) {
                SndRoomStrStart(1, 0, 1);
                on = 1;
            }
        } else if (on == 1) {
            SndRoomStrStop(3);
            on = 0;
        }
        SceSleep(1);
    }
}

// Event callback "evt_r60es00_func" (1ED48): the end (type 3) sets Room_flg bit 2.
static void r50e_evtS00Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        RsfSet(G_ROOM_ID, 2);
        break;
    }
}

// Event callback "evt_r60es01_func" (1EDA0): type 2 leaves the screen black (fade 1).
static void r50e_evtS01Func(Event* e, u32)
{
    if (e->GetFuncType() == 2) {
        FadeSetW(1, 0, 0, 0);
    }
}
