#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "main.h"
#include "game.h"
#include "stage.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "em.h"
#include "emdoor.h"
#include "emBarred.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "read.h"
#include "player.h"
#include "pl_sub.h"
#include "cam_ctrl.h"
#include "motion.h"
#include "math_sub.h"
#include "snd.h"
#include "esp.h"
#include "est.h"
#include "item.h"
#include "sscrn.h"
#include "mes.h"

// Room 5-0F, Separate Ways: the cage trap room (r20c's map). Written from the PS2's st5_0.rel (R50fInit 1EFF8):
// the cage dropped on Ada and the enemy waves it releases (r20c's script), with the painting already open and
// the barred door behind it open; new here are the shutter (object 21, class cR50fDoor) that closes with the
// cage and opens again with item 27, the lever of area 12 (object 22) and the plate of object 23.

// PS2-only, declared in st5_ps2.h:
void SndSeStopDoor();   // SndSeStopDoor__Fv

// The shutter (PS2 class cR50fDoor, 80 bytes): object `objNo` of the room moved up and down by hand.
class cR50fDoor {
public:
    u8 r_no_0;        // 0x00  0 wait, 1 open, 2 close
    u8 r_no_1;        // 0x01  step of the routine
    cObj* obj;        // 0x04
    u8 pad_08[8];
    Vec pos;          // 0x10  closed position
    u8 pad_1c[4];
    f32 angY;         // 0x20
    f32 openH;        // 0x24  height of the open position above the closed one
    f32 speed;        // 0x28  closing speed
    u32 se;           // 0x2C  handle of the last RoomSeCall
    int valid;        // 0x30  1 once init found the object
    u32 objNo;        // 0x34
    int status;       // 0x38  0 closed, 1 open, 4 moving
    u8 pad_3c[0x50 - 0x3C];

    void init(u32 no);
    void move();
    void wait();
    void open();
    void close();
    void setOpen();
    void setClose();
    void setOpened();
    void setClosed();
    int getStatus();
};

struct R50fWork {
    cEmWrap em[11];       // 0x00
    int resetIdx[2];      // 0x84  em[] indices of the two enemies the reset task watches
    int resetCnt;         // 0x8C  entries of r50f_resetTbl used so far
    cSat* sat[1];         // 0x90
    cSat* eat[1];         // 0x94
    f32 cageY;            // 0x98  cage rest height
    f32 doorY[2];         // 0x9C  door rest heights
    u8 pad_a4[0xB0 - 0xA4];
    cR50fDoor door[1];    // 0xB0
};

static R50fWork* r50f_work;

static Vec r50f_emGoto0 = {35700.0f, 3500.0f, 17000.0f};   // D_3c060
static Vec r50f_emGoto1 = {34000.0f, 3500.0f, 10250.0f};
static Vec r50f_emGoto2 = {26700.0f, 3500.0f, 14400.0f};
static Vec r50f_emGoto3 = {30300.0f, 3500.0f, 18100.0f};
static Vec r50f_emGoto4 = {31890.0f, 3500.0f, 16622.0f};   // D_3c0a0, not used by the code
static Vec r50f_plPos0 = {32000.0f, 3500.0f, 16100.0f};    // D_3c0b0
static Vec r50f_plPos1 = {30380.0f, 3500.0f, 15900.0f};    // D_3c0c0
static Vec r50f_plAng0 = {0.0f, 1.27f, 0.0f};              // D_3c0d0
static Vec r50f_plAng1 = {0.0f, 1.27f, 0.0f};              // D_3c0e0
static int r50f_resetTbl[6] = {4, 9, 7, 5, 8, 6};          // D_3c0f0

static void r50f_atInit();
static void r50f_emSetMain();
static void r50f_cageUp();
static void r50f_cageDown(int lock);
static void r50f_cageMain();
static void r50f_cageEnd();
static cEmWrap* r50f_cageEmResetSub(int slot);
static void r50f_cageEmReset();
static void r50f_leverMain();
static void r50f_shutterOpenMain();
static void r50f_shutterOpenEnd();
static void r50f_leverMove(int moved);
static void r50f_kaigaMoved(int mode);
static void r50f_bgmCheck();

// ? PS2 pG+0x8230 |= 0x08000000: bit 4 of the third word of the PS2's Key_flg (0x8228, 0x822C, 0x8230; key flag
// 68, a door lock that only Separate Ways has). Our GLOBAL_WK has two Key_flg words (the third would be
// Frame_cnt), so the flag has no place yet and is not stored.
static inline void r50f_keyFlag68On()
{
}

// Room init (1EFF8): area 10 off, the painting posed open, the barred door open; the cage collision piece with
// the cage raised, or dropped (Room_flg bit 3) with its enemy placed at once; area 3 = the cage trap; the lever
// (area 12) until the shutter was opened (Room_flg bit 4); the shutter's state; the chest posed open.
void R50fInit()
{
    cEmBarred* barred;
    cObj* obj;

    r50f_work = (R50fWork*) MEM_CALLOC(sizeof(R50fWork), 1, 0xd);
    r50f_atInit();
    EmReadSearch((u8) GetEmIdFromList(0xCB), 0, 0);
    r50f_kaigaMoved(1);
    SmdSetTrans(9, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 2, 1, ESP_CORE_KIND_NONE, 0, 0);
    getRoomEtcBarred(0, &barred, 1);
    if (barred) {
        barred->setOpened();
    }
    obj = SmdGetObjPtr(6);
    if (obj) {
        Vec pos = {0.0f, 0.0f, 0.0f};
        Vec rot = {0.0f, 0.0f, 0.0f};
        int i;

        for (i = 0; i < 1; i++) {
            r50f_work->sat[i] = NULL;
            r50f_work->eat[i] = NULL;
        }
        r50f_work->sat[0] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &pos, &rot, 1);
        r50f_work->eat[0] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x12), 0, &pos, &rot, 1);
        r50f_cageUp();
        if (RsfCheck(G_ROOM_ID, 3)) {
            r50f_cageDown(0);
            SceExec(0x12, (TaskFunc) r50f_emSetMain, 0, 0, SCE_PRIO_DEF_2, 0);
            SceExec(0x12, (TaskFunc) r50f_bgmCheck, 0, 0, SCE_PRIO_DEF_2, 0);
        } else {
            SceAtDataSet_exec(3, SCE_LEVEL10, 0, (TaskFunc) r50f_cageMain, 0, 1);
        }
        obj->matUpdate();
    }
    if (!RsfCheck(G_ROOM_ID, 4)) {
        SceAtDataSet_exec(0xC, SCE_LEVEL10, 0, (TaskFunc) r50f_leverMain, 0, 1);
        if (RsfCheck(G_ROOM_ID, 0)) {
            SceExec(0x12, (TaskFunc) r50f_shutterOpenMain, 0, 0, SCE_PRIO_DEF_2, 0);
        } else {
            SceAtSetEnable(0xB, 0);
        }
        SceAtSetEnable(2, 0);
    } else {
        SceAtSetEnable(0xD, 0);
    }
    if (RsfCheck(G_ROOM_ID, 0)) {
        r50f_leverMove(1);
    }
    r50f_work->door[0].init(0x15);
    if (RsfCheck(G_ROOM_ID, 3)) {
        if (!RsfCheck(G_ROOM_ID, 4)) {
            r50f_work->door[0].setClosed();
            SmdSetTrans(0x17, 0);
        } else {
            r50f_work->door[0].setOpened();
        }
    } else {
        r50f_work->door[0].setOpened();
        SmdSetTrans(0x17, 0);
    }
    OpenBoxMain(OpenBoxUpZM, 1, 0x5B, 0x11, -1, -1);
}

// Per frame (1F3F0): the shutter.
void R50fMain()
{
    int i;

    for (i = 0; i < 1; i++) {
        r50f_work->door[i].move();
    }
}

// Area 10 off (1F450).
static void r50f_atInit()
{
    SceAtSetEnable(0xA, 0);
}

// Cage already down at entry (1F470): the enemy of the cage event is placed at once.
static void r50f_emSetMain()
{
    cEmDoor* door0;
    cEmDoor* door1;

    SceSleep(1);
    r50f_work->em[4].setEm(0xD6, -1, 0, 1, 1);
    r50f_cageEmResetSub(0);
    getRoomEtcDoor(0xD, &door0, 1);
    getRoomEtcDoor(0xE, &door1, 1);
    if (door0) {
        door0->setDowned(0);
    }
    if (door1) {
        door1->setDowned(0);
    }
    SceExit();
}

// Lifts the cage and the two doors out of sight (1F508), remembering their rest heights.
static void r50f_cageUp()
{
    cObj* obj;
    cEmDoor* door0;
    cEmDoor* door1;

    obj = SmdGetObjPtr(6);
    getRoomEtcDoor(0xD, &door0, 1);
    getRoomEtcDoor(0xE, &door1, 1);
    if (obj) {
        r50f_work->cageY = obj->pos.y;
        obj->setPos(obj->pos.x, obj->pos.y + 4000.0f, obj->pos.z);
    }
    if (door0) {
        r50f_work->doorY[0] = door0->pos.y;
        door0->setPos(door0->pos.x, door0->pos.y + 4000.0f, door0->pos.z);
        door0->Motion.Pos_world = door0->pos;
    }
    if (door1) {
        r50f_work->doorY[1] = door1->pos.y;
        door1->setPos(door1->pos.x, door1->pos.y + 4000.0f, door1->pos.z);
        door1->Motion.Pos_world = door1->pos;
    }
    if (r50f_work->sat[0]) {
        r50f_work->sat[0]->setDisable();
    }
    if (r50f_work->eat[0]) {
        r50f_work->eat[0]->setDisable();
    }
}

// Drops the cage and the doors to their rest heights (1F6B8, once: Room_flg[0] 0x80000000); `lock` also locks
// the doors.
static void r50f_cageDown(int lock)
{
    cObj* obj;
    cEmDoor* door0;
    cEmDoor* door1;

    if (pG->Room_flg[0] & 0x80000000) {
        return;
    }
    pG->Room_flg[0] |= 0x80000000;
    obj = SmdGetObjPtr(6);
    getRoomEtcDoor(0xD, &door0, 1);
    getRoomEtcDoor(0xE, &door1, 1);
    if (obj) {
        obj->setPos(obj->pos.x, r50f_work->cageY, obj->pos.z);
    }
    if (door0) {
        door0->setPos(door0->pos.x, r50f_work->doorY[0], door0->pos.z);
        door0->Motion.Pos_world = door0->pos;
    }
    if (door1) {
        door1->setPos(door1->pos.x, r50f_work->doorY[1], door1->pos.z);
        door1->Motion.Pos_world = door1->pos;
    }
    if (lock == 1) {
        if (door0) {
            door0->setLock(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), 0, 1);
        }
        if (door1) {
            door1->setLock(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), 0, 1);
        }
    }
    if (r50f_work->sat[0]) {
        r50f_work->sat[0]->setEnable();
    }
    if (r50f_work->eat[0]) {
        r50f_work->eat[0]->setEnable();
    }
}

// The cage event (1F8B0, area 3, once: Room_flg bit 3): the Ganados of the room go, the cage and doors come
// down over 20 frames, Ada is put under it, the shutter closes and the enemies of the wave are released.
static void r50f_cageMain()
{
    cObj* obj;
    cEmDoor* door0;
    cEmDoor* door1;
    int i;
    int k;
    int n;

    obj = SmdGetObjPtr(6);
    getRoomEtcDoor(0xD, &door0, 1);
    getRoomEtcDoor(0xE, &door1, 1);
    if (RsfCheck(G_ROOM_ID, 3)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 3);
    SceAtSetEnable(3, 0);
    if (pG->Game_level < 4 || pG->game_country == 0) {
        RsfSet(G_ROOM_ID, 6);
    }
    SceDestroyEm(0x10, 0x20);
    EmListSetAlive(0xD1, 0);
    EmListSetAlive(0xDF, 0);
    EmListSetAlive(0xE0, 0);
    EmListSetAlive(0xE3, 0);
    EmListSetAlive(0xE4, 0);
    r50f_work->em[1].setEm(0xCC, -1, 0, 1, 1);
    r50f_work->em[0].setEm(0xCB, -1, 0, 1, 1);
    r50f_work->em[3].setEm(0xD5, -1, 0, 1, 1);
    r50f_work->em[2].setEm(0xD2, -1, 0, 1, 1);
    r50f_work->em[4].setEm(0xD6, -1, 0, 1, 1);
    r50f_work->em[5].setEm(0xD7, -1, 0, 1, 1);
    r50f_work->em[6].setEm(0xD8, -1, 0, 1, 1);
    r50f_work->em[7].setEm(0xD9, -1, 0, 1, 1);
    r50f_work->em[8].setEm(0xDA, -1, 0, 1, 1);
    r50f_work->em[9].setEm(0xEE, -1, 0, 1, 1);
    r50f_work->em[10].setEm(0xEF, -1, 0, 1, 1);
    SndRoomStrStop(3);
    SndBgmTblSet(0x50F, 1);
    SndRoomStrStart(1, 0, 1);
    SndSeStopDoor();
    SndBlkStop(0);
    SndBlkStop(1);
    SceExec(0x12, (TaskFunc) r50f_bgmCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    SceEventStart(0);
    SceSetEventCancel(1, (TaskFunc) r50f_cageEnd, 0, -1, 1);
    CamCtrl.CutCall(6);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0, 1, ESP_CORE_KIND_NONE, 0, 0);
    pPL->beginEvent(0);
    pPL->setNoSuspend(1);
    pPL->setPos(&r50f_plPos0);
    pPL->setAng(&r50f_plAng0);
    MotionSetCore(pPL, &pPL->Motion, ROOM_ARC_PTR(pG->pRoom, 0x21), 0, 0, 1, 0);
    SndCall(6, 0, &pPL->pos, 0, 0, 0);
    for (i = 0; i < 20; i++) {
        if (obj) {
            obj->setPos(obj->pos.x, r50f_work->cageY + 4000.0f - (f32) i * 4000.0f / 20.0f, obj->pos.z);
        }
        if (door0) {
            door0->setPos(door0->pos.x, r50f_work->doorY[0] + 4000.0f - (f32) i * 4000.0f / 20.0f, door0->pos.z);
            door0->Motion.Pos_world = door0->pos;
        }
        if (door1) {
            door1->setPos(door1->pos.x, r50f_work->doorY[1] + 4000.0f - (f32) i * 4000.0f / 20.0f, door1->pos.z);
            door1->Motion.Pos_world = door1->pos;
        }
        SceSleep(1);
    }
    SndCall(6, 1, &pPL->pos, 0, 0, 0);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    pPL->setPos(&r50f_plPos1);
    pPL->setAng(&r50f_plAng1);
    MotionSetCore(pPL, &pPL->Motion, PL_ARC_PTR(pG->pPlayer, 0x33), 0, 0, 4, 0);
    r50f_cageDown(1);
    CamCtrl.CutCall(0x10);
    r50f_work->door[0].setClose();
    while (r50f_work->door[0].getStatus() != 0) {
        SceSleep(1);
    }
    CamCtrl.CutCall(7);
    r50f_work->em[1].setGoto(&r50f_emGoto1, 1);
    r50f_work->em[1].setNoSuspend(1);
    r50f_work->em[0].setGoto(&r50f_emGoto0, 1);
    r50f_work->em[0].setNoSuspend(1);
    SceSleep(50);
    CamCtrl.CutCall(8);
    r50f_work->em[2].setGoto(&r50f_emGoto2, 1);
    r50f_work->em[2].setNoSuspend(1);
    r50f_work->em[3].setGoto(&r50f_emGoto3, 1);
    r50f_work->em[3].setNoSuspend(1);
    SceSleep(50);
    CamCtrl.CutCall(9);
    r50f_work->resetCnt = 0;
    n = RsfCheck(G_ROOM_ID, 6) ? 1 : 2;
    for (k = 0; k < n; k++) {
        r50f_cageEmResetSub(k)->setNoSuspend(1);
    }
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50f_cageEnd();
}

// End of the cage drop (20090, also its cancel path): the shutter closed, the cage and doors down and locked,
// Ada put inside facing 1.27 rad, the eleven enemies may suspend again, the first four run to their posts, the
// reset counter starts.
static void r50f_cageEnd()
{
    int i;
    int n;

    r50f_work->door[0].setClosed();
    r50f_cageDown(1);
    SndCall(6, 8, &pPL->pos, 0, 0, 0);
    pPL->setPos(&r50f_plPos1);
    pPL->setAng(&r50f_plAng1);
    r50f_work->em[1].setNoSuspend(0);
    r50f_work->em[0].setNoSuspend(0);
    r50f_work->em[3].setNoSuspend(0);
    r50f_work->em[2].setNoSuspend(0);
    r50f_work->em[4].setNoSuspend(0);
    r50f_work->em[5].setNoSuspend(0);
    r50f_work->em[6].setNoSuspend(0);
    r50f_work->em[7].setNoSuspend(0);
    r50f_work->em[8].setNoSuspend(0);
    r50f_work->em[9].setNoSuspend(0);
    r50f_work->em[10].setNoSuspend(0);
    r50f_work->em[1].setGoto(&r50f_emGoto1, 1);
    r50f_work->em[0].setGoto(&r50f_emGoto0, 1);
    r50f_work->em[3].setGoto(&r50f_emGoto3, 1);
    r50f_work->em[2].setGoto(&r50f_emGoto2, 1);
    r50f_work->resetCnt = 0;
    n = RsfCheck(G_ROOM_ID, 6) ? 1 : 2;
    for (i = 0; i < n; i++) {
        r50f_cageEmResetSub(i);
    }
    if (!RsfCheck(G_ROOM_ID, 6)) {
        SceExec(0x12, (TaskFunc) r50f_cageEmReset, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceEventEnd(0);
    SceExit();
}

// Takes the next enemy of r50f_resetTbl for watch slot `slot` and releases it (202D0).
static cEmWrap* r50f_cageEmResetSub(int slot)
{
    int no = r50f_resetTbl[r50f_work->resetCnt];
    cEmWrap* em;

    em = &r50f_work->em[no];
    if (em) {
        em->setFlag(1);
    }
    r50f_work->resetIdx[slot] = no;
    r50f_work->resetCnt++;
    return em;
}

// Releases the next enemy 6 seconds after one of the two watched ones goes inactive (20368), until the table
// is used up.
static void r50f_cageEmReset()
{
    int slot;
    int wait;
    int i;

    SceSleep(1);
    for (;;) {
        wait = 1;
        slot = 0;
        do {
            for (i = 0; i < 2; i++) {
                if (r50f_work->em[r50f_work->resetIdx[i]].isActive() == 0) {
                    slot = i;
                    wait = 0;
                    break;
                }
            }
            SceSleep(1);
        } while (wait != 0);
        for (i = 0; i < 360; i++) {
            SceSleep(1);
        }
        r50f_cageEmResetSub(slot);
        if (r50f_work->resetCnt >= 6) {
            SceExit();
        }
        SceSleep(1);
    }
}

// The lever (20448, area 12): camera cut 17; the first time (Room_flg bit 0) Scenario_flg bit 199, message 4,
// the lever moves, area 11 on and the item wait starts; message 5; afterwards the item screen if item 27 is owned.
static void r50f_leverMain()
{
    SceEventStart(0);
    CamCtrl.CutCall(0x11);
    SceSleep(1);
    if (!RsfCheck(G_ROOM_ID, 0)) {
        ScfFlagOn(pG, 199);   // PS2 Scenario_flg[6] |= 0x01000000
        SceMesSet(4, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        r50f_leverMove(0);
        SceAtSetEnable(0xB, 1);
        SceExec(0x12, (TaskFunc) r50f_shutterOpenMain, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceMesSet(5, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    if (RsfCheck(G_ROOM_ID, 0)) {
        if (ItemMgr.num(0x1B) != 0) {
            SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
        }
    } else {
        RsfSet(G_ROOM_ID, 0);
    }
    SceEventEnd(0);
    SceExit();
}

// Waits for item 27 to be used (205E8), then: camera cut 17, the plate (object 23) shown, Room_flg bit 4 and
// the PS2's key flag 68, areas 12 and 13 off and 2 on, message 6, camera cut 16 while the shutter opens;
// cancellable.
static void r50f_shutterOpenMain()
{
    while (ItemMgr.check((ITEM_ID) 0x1B) != 1) {
        SceSleep(1);
    }
    SceEventStart(0);
    CamCtrl.CutCall(0x11);
    SceSleep(3);
    SmdSetTrans(0x17, 1);
    SndCall(6, 6, 0, 0, 0, 0);
    SceSleep(3);
    RsfSet(G_ROOM_ID, 4);
    SwKeyOn(132);   // ? PS2 pG+0x8230 |= 0x08000000
    SceAtSetEnable(0xC, 0);
    SceAtSetEnable(2, 1);
    SceAtSetEnable(0xD, 0);
    SceMesSet(6, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    CamCtrl.CutCall(0x10);
    r50f_work->door[0].setOpen();
    SceSetEventCancel(1, (TaskFunc) r50f_shutterOpenEnd, 0, -1, 1);
    SceSleep(100);
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50f_shutterOpenEnd();
    SceExit();
}

// End of the shutter opening (20790, also its cancel path): Scenario_flg bit 201, the shutter open.
static void r50f_shutterOpenEnd()
{
    ScfFlagOn(pG, 201);   // PS2 Scenario_flg[6] |= 0x00400000
    r50f_work->door[0].setOpened();
    SceEventEnd(0);
    SceExit();
}

// Finds object `no` and keeps its position as the closed one (207E8); object 21 opens 2700 upwards.
void cR50fDoor::init(u32 no)
{
    valid = 0;
    objNo = no;
    obj = SmdGetObjPtr(no);
    if (obj) {
        obj->be_flag |= 0x20;
        pos = obj->pos;
        angY = obj->ang.y;
        openH = 0.0f;
        if (objNo == 0x15) {
            openH = 2700.0f;
        }
        r_no_0 = 0;
        valid = 1;
    }
}

// Per frame (20898): the routine of r_no_0 (table D_3c108: wait, open, close).
void cR50fDoor::move()
{
    static void (cR50fDoor::* const func[3])() = {&cR50fDoor::wait, &cR50fDoor::open, &cR50fDoor::close};

    if (valid) {
        (this->*func[r_no_0])();
    }
}

// Routine 0 (208E0): nothing.
void cR50fDoor::wait()
{
}

// Routine 1 (208E8): room SE 36, up by 40 a frame to the open height, room SE 37, status 1.
void cR50fDoor::open()
{
    int seNo;

    switch (r_no_1) {
    case 0:
        seNo = objNo == 0x15 ? 0x24 : -1;
        if (seNo != -1) {
            se = RoomSeCall(seNo, &obj->pos, 0, 0, obj);
        }
        r_no_1++;
    case 1:
        if (objNo == 0x15) {
            obj->pos.y += 40.0f;
            if (pos.y + openH < obj->pos.y) {
                obj->pos.y = pos.y + openH;
                r_no_1++;
            }
        }
        break;
    case 2:
        seNo = objNo == 0x15 ? 0x25 : -1;
        if (seNo != -1) {
            se = RoomSeCall(seNo, &obj->pos, 0, 0, obj);
        }
        obj->pos = pos;
        obj->pos.y += openH;
        status = 1;
        r_no_0 = 0;
        r_no_1 = 0;
        break;
    }
}

// Routine 2 (20A60): room SE 38, falls (speed -40, 10 faster a frame) to the closed height, room SE 39, status 0.
void cR50fDoor::close()
{
    int seNo;

    switch (r_no_1) {
    case 0:
        seNo = -1;
        if (objNo == 0x15) {
            speed = -40.0f;
            seNo = 0x26;
        }
        if (seNo != -1) {
            se = RoomSeCall(seNo, &obj->pos, 0, 0, obj);
        }
        r_no_1++;
    case 1:
        if (objNo == 0x15) {
            speed -= 10.0f;
            obj->pos.y += speed;
            if (obj->pos.y < pos.y) {
                obj->pos.y = pos.y;
                r_no_1++;
            }
        }
        break;
    case 2:
        seNo = objNo == 0x15 ? 0x27 : -1;
        if (seNo != -1) {
            se = RoomSeCall(seNo, &obj->pos, 0, 0, obj);
        }
        status = 0;
        r_no_0 = 0;
        r_no_1 = 0;
        break;
    }
}

// Starts the opening (20BB0) unless it is open or opening.
void cR50fDoor::setOpen()
{
    if (valid && status != 1 && r_no_0 != 1) {
        status = 4;
        r_no_0 = 1;
        r_no_1 = 0;
    }
}

// Starts the closing (20BE8) unless it is closed or closing.
void cR50fDoor::setClose()
{
    if (valid && status != 0 && r_no_0 != 2) {
        status = 4;
        r_no_0 = 2;
        r_no_1 = 0;
    }
}

// Posed open (20C20), its SE stopped.
void cR50fDoor::setOpened()
{
    if (valid) {
        status = 1;
        r_no_0 = 0;
        r_no_1 = 0;
        obj->pos.y = pos.y + openH;
        SndStop(se, 0);
    }
}

// Posed closed (20C70), its SE stopped.
void cR50fDoor::setClosed()
{
    if (valid) {
        status = 0;
        r_no_0 = 0;
        r_no_1 = 0;
        obj->pos.y = pos.y;
        SndStop(se, 0);
    }
}

// 0 closed, 1 open, 4 moving, -1 without object (20CB8).
int cR50fDoor::getStatus()
{
    if (valid) {
        return status;
    }
    return -1;
}

// The lever, object 22 (20CD8): `moved` 0 = SE and 30 frames of turning, else posed turned (-1.55 rad).
static void r50f_leverMove(int moved)
{
    cObj* obj;
    int i;

    obj = SmdGetObjPtr(0x16);
    if (obj) {
        obj->be_flag |= 0x20;
    }
    if (moved == 0) {
        SndCall(6, 7, &obj->pos, 0, 0, 0);
        for (i = 0; i < 30; i++) {
            if (obj) {
                obj->ang.z += -0.05166667f;
            }
            SceSleep(1);
        }
    } else if (obj) {
        obj->ang.z += -1.55f;
    }
}

// Painting end state (20DB0): `mode` 1 = open (area 9 off), else closed.
static void r50f_kaigaMoved(int mode)
{
    cObj* obj7;
    cObj* obj9;

    obj7 = SmdGetObjPtr(7);
    obj9 = SmdGetObjPtr(9);
    if (obj7 && obj9) {
        if (mode == 1) {
            obj7->setAng(obj7->ang.x, obj7->ang.y, 0.0f);
            obj9->setAng(obj9->ang.x, obj9->ang.y, 0.0f);
            pG->Room_flg[0] |= 0x01000000;
            SceAtSetEnable(9, 0);
        } else {
            obj7->setAng(obj7->ang.x, obj7->ang.y, 3.141593f);
            obj9->setAng(obj9->ang.x, obj9->ang.y, 3.141593f);
            pG->Room_flg[0] &= ~0x01000000;
        }
    }
}

// Room stream (20EE0): on while the player is found by an enemy.
static void r50f_bgmCheck()
{
    int playing = 0;

    for (;;) {
        if (SceCkFindPL(NULL) == 1) {
            if (playing == 0) {
                SndRoomStrStart(1, 0, 1);
                playing = 1;
            }
        } else if (playing == 1) {
            SndRoomStrStop(3);
            playing = 0;
        }
        SceSleep(1);
    }
}
