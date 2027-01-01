#include "types.h"
#include "main.h"
#include "main_mem.h"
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
#include "obj02.h"
#include "esp.h"
#include "est.h"
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "cockpit.h"
#include "em_wrap.h"
#include "em_set.h"
#include "etc_model.h"
#include "embox.h"
#include "emdoor.h"
#include "mes.h"
#include "item.h"
#include "pad.h"
#include "rnd.h"
#include "motion.h"
#include "math_sub_decl.h"
#include "wep_mod.h"
#include "st5_ps2.h"
#include "em4e.h"

// Room 5-13, Separate Ways: the battleship. Written from the PS2's st5_0.rel (R513Init 22E20 .. 2BE2C): the
// lifts ("gon") the player rides between the decks, the two gun batteries the player fires, the gatling men
// (em4e) on the towers who snipe at the player, the enemy waves, the count-down and the sinking of the ship.
//
// Room_flg bits (RsfCheck): 3 first gatling event seen, 4 second gatling event seen, 5 sinking event seen,
// 6 gatling man 66 dead, 7 battery 0 destroyed, 8 battery 0 used once, 9 battery 0 key used, 10 battery 1 key
// used, 11 lifts running, 12 saved once, 13 battery 1 used once, 14 the ship sank, 15..20 the wave counter.

// PS2-only, not written yet:
void sw_Em4eSetBreak(cEm* em);                              // setBreak__5cEm4e
void sw_ObjBatterySetBreak(cObj* obj);                      // setBreak__11cObjBattery
void sw_ObjGonSetWork28(cObj* obj, u32 v);                  // ? PS2 cObjGon +1008+28 (u32 of the object's own work), a field store

#define ARC(n) ROOM_ARC_PTR(pG->pRoom, n)

struct R513Work {
    cEmWrap em[68];        // 0x000
    cObj* gon[4];          // 0x330  the lifts
    u32 x340;
    cObj* battery[2];      // 0x344
    cSat* sat[4];          // 0x34C
    cSat* eat[9];          // 0x35C
    u8 espKind;            // 0x380  effect core of the item marker
    u8 lastEmNo;           // 0x381  the last gatling man of the first three (he shoots battery 0)
    u8 pad_382[2];
    SCE_TASK* sinkTask;    // 0x384
    SCE_TASK* snipeATask;  // 0x388
    SCE_TASK* snipeBTask;  // 0x38C
    SCE_TASK* gatlingBTask;   // 0x390
    SCE_TASK* effAreaTask;    // 0x394
    s32 snipeMode;         // 0x398
    u32 strId;             // 0x39C
    u32 seId;              // 0x3A0
    u8 pad_3A4[0x3B0 - 0x3A4];
    Vec plPos;             // 0x3B0  where the player stood when he took the battery
    u32 x3BC;
    u32 frame;             // 0x3C0
    s32 emCntA;            // 0x3C4  enemies sent while battery 0 is used (kept in Room_flg bits 15..20)
    s32 emCntB;            // 0x3C8  the same for battery 1 (not kept)
    u32 x3CC;
};

typedef char r513_work_size[sizeof(R513Work) == 976 ? 1 : -1];

static R513Work* r513_work;

// module data (3C120 ..)
static Vec r513_batteryPos[2] = {{-14618.0f, -4176.0f, -13778.0f}, {12931.0f, 2024.0f, 1088.0f}};
static Vec r513_batteryAng[2] = {{0.0f, 2.356194f, 0.0f}, {0.0f, 3.141593f, 0.0f}};
static int r513_emMax = 8;
static u32 r513_snipeADelay[3][2] = {{150, 150}, {150, 150}, {150, 150}};
static int r513_snipeAStart[3] = {15, 30, 0};
static Vec r513_snipeAPos[3][3] = {
    {{10750.0f, -11000.0f, -1750.0f}, {-9852.0f, -5800.0f, -1869.0f}, {0.0f, 0.0f, 0.0f}},
    {{14505.0f, -5000.0f, -1817.0f}, {-9852.0f, -5800.0f, -1869.0f}, {0.0f, 0.0f, 0.0f}},
    {{19000.0f, 1000.0f, 2670.0f}, {-9852.0f, -5800.0f, -1869.0f}, {0.0f, 0.0f, 0.0f}},
};
static u32 r513_snipeB1Delay[5][2] = {{90, 90}, {90, 90}, {90, 90}, {90, 90}, {90, 90}};
static int r513_snipeB1Start[5] = {15, 15, 30, 0, 0};
static Vec r513_snipeB1Pos[5] = {
    {25365.0f, 5345.0f, -25850.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {34380.0f, 0.0f, -11560.0f}, {25715.0f, 5345.0f, -32810.0f},
};
static u32 r513_snipeB2Delay[5][2] = {{90, 90}, {90, 90}, {90, 90}, {90, 90}, {90, 90}};
static int r513_snipeB2Start[5] = {15, 30, 15, 0, 0};
static Vec r513_snipeB2Pos[5] = {
    {0.0f, 0.0f, 0.0f}, {13730.0f, 400.0f, -12050.0f}, {0.0f, 0.0f, 0.0f}, {16150.0f, 400.0f, -480.0f}, {0.0f, 0.0f, 0.0f},
};
static u32 r513_snipeB3Delay[5][2] = {{90, 90}, {90, 90}, {90, 90}, {90, 90}, {90, 90}};
static int r513_snipeB3Start[5] = {0, 30, 0, 15, 15};
static Vec r513_snipeB3Pos[5] = {
    {0.0f, 0.0f, 0.0f}, {36750.0f, -2000.0f, -32610.0f}, {9745.0f, -5600.0f, -5420.0f}, {1300.0f, -5000.0f, -30240.0f}, {0.0f, 0.0f, 0.0f},
};
static u32 r513_snipeB4Delay[5][2] = {{90, 90}, {90, 90}, {90, 90}, {90, 90}, {90, 90}};
static int r513_snipeB4Start[5] = {15, 15, 30, 0, 0};
static Vec r513_snipeB4Pos[5] = {
    {25365.0f, 5345.0f, -25850.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {34380.0f, 0.0f, -11560.0f}, {0.0f, 0.0f, 0.0f},
};
static u32 r513_batteryADelay[3][2] = {{120, 45}, {150, 45}, {120, 60}};
static f32 r513_batteryARnd = 300.0f;
static u32 r513_batteryBDelay[5][2] = {{120, 45}, {120, 45}, {120, 45}, {120, 45}, {120, 45}};
static f32 r513_batteryBRnd = 300.0f;
static Vec r513_supplyAPos[4] = {
    {1600.0f, -5000.0f, -23540.0f}, {4995.0f, -5000.0f, -24325.0f}, {8300.0f, -5000.0f, -24890.0f}, {-6050.0f, -8000.0f, -28320.0f},
};
static int r513_supplyAIdx = 0;
static Vec r513_supplyBPos[4] = {
    {1600.0f, -5000.0f, -23540.0f}, {3850.0f, -5000.0f, -29700.0f}, {-9115.0f, -8000.0f, -32545.0f}, {-9675.0f, -13000.0f, -25250.0f},
};
static int r513_supplyBIdx = 0;
static f32 r513_sinkShake = 5.0f;
static f32 r513_sinkMoveX = -110.0f;
static f32 r513_sinkMoveY = -180.0f;
static f32 r513_sinkStartX = -12000.0f;
static f32 r513_sinkRotX = -8000.0f;
static f32 r513_sinkRotZ = 500.0f;
static f32 r513_sinkRotZAdd = 2.0f;
static int r513_alarmWait = 33;

// the gatling men (enemy wrap numbers)
static const int r513_gatlingA[3] = {61, 62, 64};
static const int r513_gatlingB[5] = {59, 60, 63, 65, 66};
// the scroll objects of the ship that sinks
static const u8 r513_shipSmd[36] = {
    0x03, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x14, 0x20, 0x29, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3E, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xAC, 0xAD, 0xAE,
};

void R513Last();
int r513_em_near_delete(f32 dist, int num);
static void r513_emResetCheck();
static void r513_satInit();
static void r513_satSink();
static void r513_eatInit();
static void r513_eatAllOff();
static void r513_atariGatlingAOff();
static void r513_eatBatteryOff();
static void r513_eatGatlingAOn();
static void r513_eatGatlingBOn();
static void r513_setGatling();
static void r513_gatlingAStart();
static void r513_setBattery();
static void r513_setGon(int on);
static void r513_gonAtCheck();
static void r513_rideGon(int no);
static void r513_EmSet(int wrapNo, int listNo, int mode);
static void r513_setEmStart();
static void r513_setEmAt9();
static void r513_setEmAt10();
static void r513_setEmAt11();
static void r513_setEmAt15();
static void r513_setEmAt12();
static void r513_setEmAt13();
static void r513_setEmAt14();
static void r513_setEmBattery0();
static void r513_delEmBattery0();
static void r513_setEmBattery1();
static void r513_boxOpened(int item);
static void r513_boxOpen(int item);
static void r513_batteryStart(int no);
static void r513_batteryEnd(int no);
static void r513_snipeA(int mode);
static void r513_snipeB1();
static void r513_snipeB2();
static void r513_snipeB3();
static void r513_snipeB4();
static void r513_snipeACheck();
static void r513_snipeBCheck();
static void r513_snipeBatteryA();
static void r513_snipeBatteryB();
static void r513_saveEmCnt(int n);
static void r513_loadEmCnt(s32* p);
static void r513_emSupplyA();
static void r513_useBattery0();
static void r513_emSupplyB();
static void r513_emSupplyBDelete();
static void r513_useBattery1();
static void r513_gatlingShootBattery();
static void r513_batteryBreakEnd();
static void r513_batteryBreak();
static void r513_gatlingACheck();
static void r513_gatlingBCheck();
static void r513_checkKeyAt28();
static void r513_gonSeStart();
static void r513_gonStartEnd();
static void r513_gonOn();
static void r513_gonStart();
static void r513_setEmEvtA();
static void r513_setEmAfterEvtA();
static void r513_evtAInit();
static void r513_evtAEnd();
static void r513_evtA();
static void r513_farDeleteCheck();
static void r513_evtBInit();
static void r513_evtBEnd();
static void r513_evtB();
static void r513_shipReset();
static void r513_shipHide();
static void r513_shipSink();
static void r513_evtSinkInit();
static void r513_evtSinkEnd();
static void r513_evtSink();
static void r513_mesBattery0();
static void r513_checkKey0();
static void r513_mesBattery1();
static void r513_checkKey1();
static void r513_alarmSe();
static void r513_evtCountStart();
static void r513_evtCountCancel();
static void r513_evtCountEnd();
static void r513_countDown();
static void r513_saveCheck();
static void r513_atAllOff();
static void r513_clearShip();
static void r513_effAreaCheck();

// Room init (22E20).
void R513Init()
{
    cEmBox* box;
    cObj* obj;
    Vec pos;

    r513_work = (R513Work*) MEM_CALLOC(sizeof(R513Work), 1, 0xd);
    r513_loadEmCnt(&r513_work->emCntA);
    // ? PS2 pG+32368 = ARC(48): a pointer GLOBAL_WK does not have here (r532 sets it too); not stored.
    SceExec(0x11, (TaskFunc) R513Last, 0, 0, SCE_PRIO_DEF_2, 0);   // ? PS2 level 19 (20 is our 0x12)
    WireSetMot(5, (u32) ARC(47), (u32) ARC(46), 0, 0, 0, 0, 0, 0);
    WireSetMot(10, (u32) ARC(83), (u32) ARC(82), 0, 0, 0, 0, 0, 0);
    WireSetMot(11, (u32) ARC(85), (u32) ARC(84), 0, 0, 0, 0, 0, 0);
    WireSetMot(6, (u32) ARC(71), (u32) ARC(67), (u32) ARC(72), (u32) ARC(68), (u32) ARC(73), (u32) ARC(69), (u32) ARC(74), (u32) ARC(70));
    if (RsfCheck(G_ROOM_ID, 11)) {
        r513_setGon(1);
        r513_gonOn();
    } else {
        r513_setGon(0);
        SeAtSetOnOff(0, 0);
        SeAtSetOnOff(1, 0);
        SeAtSetOnOff(2, 0);
    }
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r513_rideGon, (void*) 0, 1);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r513_rideGon, (void*) 1, 1);
    SceAtDataSet_exec(17, SCE_LEVEL10, 0, (TaskFunc) r513_rideGon, (void*) 2, 1);
    if (!RsfCheck(G_ROOM_ID, 5)) {
        SceExec(0x12, (TaskFunc) r513_setEmStart, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(9, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt9, 0, 1);
        SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt10, 0, 1);
        SceAtDataSet_exec(11, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt11, 0, 1);
        SceAtDataSet_exec(15, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt15, 0, 1);
        SceAtDataSet_exec(12, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt12, 0, 1);
        SceAtDataSet_exec(13, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt13, 0, 1);
        SceAtDataSet_exec(14, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt14, 0, 1);
    } else {
        r513_work->em[67].setEm(32, -1, 1, 1, 1);
    }
    SceSetItemEvent(8, 173, 2, 27, (TaskFunc) r513_boxOpen, (TaskFunc) r513_boxOpened, (void*) 173, 0);
    r513_satInit();
    r513_eatInit();
    if (RsfCheck(G_ROOM_ID, 11)) {
        r513_atariGatlingAOff();
    }
    r513_setBattery();
    r513_setGatling();
    SmdGetObjPtr(174)->be_flag |= 2;
    SmdGetObjPtr(175)->be_flag |= 2;
    SceAtDataSet_exec(21, SCE_LEVEL10, 0, (TaskFunc) r513_useBattery0, 0, 1);
    if (!RsfCheck(G_ROOM_ID, 9)) {
        SceAtSetEnable(21, 0);
        SceExec(0x12, (TaskFunc) r513_checkKey0, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(23, SCE_LEVEL10, 0, (TaskFunc) r513_mesBattery0, 0, 1);
    } else {
        SceAtSetEnable(23, 0);
        pos.x = -14942.52f;
        pos.y = -4104.86f;
        pos.z = -12725.28f;
        obj = SmdGetObjPtr(167);
        obj->pos = pos;
        obj->be_flag |= 0x22;
        MotionSetCore(obj, &obj->Motion, ARC(75), 0, 0, 1, 0);
        obj = SmdGetObjPtr(165);
        obj->be_flag |= 0x22;
        MotionSetCore(obj, &obj->Motion, ARC(76), 0, 0, 1, 0);
    }
    SceAtDataSet_exec(22, SCE_LEVEL10, 0, (TaskFunc) r513_useBattery1, 0, 1);
    if (!RsfCheck(G_ROOM_ID, 10)) {
        SceAtSetEnable(22, 0);
        SceExec(0x12, (TaskFunc) r513_checkKey1, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(24, SCE_LEVEL10, 0, (TaskFunc) r513_mesBattery1, 0, 1);
    } else {
        SceAtSetEnable(24, 0);
    }
    if (RsfCheck(G_ROOM_ID, 7)) {
        SceAtSetEnable(21, 0);
        SceAtSetEnable(23, 0);
        SmdGetObjPtr(161)->be_flag &= ~2;
        SmdGetObjPtr(159)->be_flag &= ~2;
        SmdGetObjPtr(165)->be_flag &= ~2;
        SmdGetObjPtr(167)->be_flag &= ~2;
        EstSet(0, -1, 0, 0, EFF_ROOM, 29, 1, 0, 0, 0);
        SceAtSetEnable(31, 1);
        SceAtSetEnable(32, 1);
        SeAtSetOnOff(3, 1);
    } else {
        SceAtSetEnable(31, 0);
        SceAtSetEnable(32, 0);
        SeAtSetOnOff(3, 0);
    }
    if (!RsfCheck(G_ROOM_ID, 3)) {
        SceAtDataSet_exec(18, SCE_LEVEL10, 0, (TaskFunc) r513_evtA, 0, 1);
    } else if (!RsfCheck(G_ROOM_ID, 11)) {
        r513_gatlingAStart();
        SceExec(0x12, (TaskFunc) r513_gatlingACheck, 0, 0, SCE_PRIO_DEF_2, 0);
        r513_work->snipeMode = -1;
        r513_work->snipeATask = SceExec(0x12, (TaskFunc) r513_snipeACheck, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    if (!RsfCheck(G_ROOM_ID, 4)) {
        SceAtSetEnable(27, 0);
        SceAtSetEnable(28, 0);
        SceAtSetEnable(35, 0);
        SceAtSetEnable(36, 0);
        SceAtSetEnable(37, 0);
        SceAtDataSet_exec(19, SCE_LEVEL10, 0, (TaskFunc) r513_evtB, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 5)) {
        r513_shipHide();
        r513_clearShip();
        getRoomEtcBox(4, &box, 1);
        box->pos.y -= 1000000.0f;
        getRoomEtcBox(5, &box, 1);
        box->pos.y -= 1000000.0f;
        getRoomEtcBox(6, &box, 1);
        box->pos.y -= 1000000.0f;
        SmdGetObjPtr(175)->be_flag &= ~2;
    } else {
        SceAtDataSet_exec(20, SCE_LEVEL10, 0, (TaskFunc) r513_evtSink, 0, 1);
        EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, 2, 0, 0);
    }
    if (!RsfCheck(G_ROOM_ID, 12)) {
        SceExec(0x12, (TaskFunc) r513_saveCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    if (RsfCheck(G_ROOM_ID, 3) && !RsfCheck(G_ROOM_ID, 5)) {
        SndRoomStrStart(1, 0, 1);
    }
}

// Room main (238F0): the lifts' action areas every frame; every 151 frames the enemies that may be reset go.
void R513Main()
{
    r513_gonAtCheck();
    r513_work->frame++;
    if (r513_work->frame >= 151) {
        r513_work->frame = 0;
        if (!RsfCheck(G_ROOM_ID, 14)) {
            r513_emResetCheck();
        }
    }
}

// Task (23970): the last of the frame, clears the "on a lift" status bit.
void R513Last()
{
    for (;;) {
        pG->Status_flg[0] &= ~0x20;
        SceSleep(1);
    }
}

// (239B0) alive, not active and resettable: destroyed.
static void r513_emResetCheck()
{
    int i;

    for (i = 0; i < 68; i++) {
        if (r513_work->em[i].isAlive() == 1 && !r513_work->em[i].isActive() && r513_work->em[i].ckResetEnable()) {
            r513_work->em[i].destroy();
        }
    }
}

// (23A58) the four extra collision pieces.
static void r513_satInit()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    int i;

    for (i = 0; i < 4; i++) {
        r513_work->sat[i] = 0;
    }
    r513_work->sat[0] = SatMgr.create(ARC(5), 0, &pos, &ang, 9);
    r513_work->sat[1] = SatMgr.create(ARC(5), 0, &pos, &ang, 10);
    r513_work->sat[2] = SatMgr.create(ARC(5), 0, &pos, &ang, 11);
    r513_work->sat[3] = SatMgr.create(ARC(5), 0, &pos, &ang, 12);
    for (i = 0; i < 4; i++) {
        if (r513_work->sat[i]) {
            r513_work->sat[i]->setEnable();
        }
    }
}

// (23BC8) after the ship sank: only piece 3 stays.
static void r513_satSink()
{
    int i;

    for (i = 0; i < 4; i++) {
        if (r513_work->sat[i]) {
            r513_work->sat[i]->setDisable();
        }
    }
    r513_work->sat[3]->setEnable();
}

// (23C20) the nine extra hit-attribute pieces: 2, 3, 5 and 8 on.
static void r513_eatInit()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    int i;

    for (i = 0; i < 9; i++) {
        r513_work->eat[i] = 0;
    }
    r513_work->eat[0] = EatMgr.create(ARC(18), 0, &pos, &ang, 2);
    r513_work->eat[1] = EatMgr.create(ARC(18), 0, &pos, &ang, 3);
    r513_work->eat[2] = EatMgr.create(ARC(18), 0, &pos, &ang, 4);
    r513_work->eat[3] = EatMgr.create(ARC(18), 0, &pos, &ang, 5);
    r513_work->eat[4] = EatMgr.create(ARC(18), 0, &pos, &ang, 6);
    r513_work->eat[5] = EatMgr.create(ARC(18), 0, &pos, &ang, 1);
    r513_work->eat[6] = EatMgr.create(ARC(18), 0, &pos, &ang, 7);
    r513_work->eat[7] = EatMgr.create(ARC(18), 0, &pos, &ang, 8);
    r513_work->eat[8] = EatMgr.create(ARC(18), 0, &pos, &ang, 9);
    for (i = 0; i < 9; i++) {
        if (r513_work->eat[i]) {
            switch (i) {
            case 0:
            case 1:
            case 4:
            case 6:
            case 7:
                r513_work->eat[i]->setDisable();
                break;
            default:
                r513_work->eat[i]->setEnable();
                break;
            }
        }
    }
}

// (23ED8)
static void r513_eatAllOff()
{
    int i;

    for (i = 0; i < 9; i++) {
        if (r513_work->eat[i]) {
            r513_work->eat[i]->setDisable();
        }
    }
}

// (23F20) the pieces of the first three gatling men off.
static void r513_atariGatlingAOff()
{
    int satNo[3] = {1, 0, 2};
    int eatNo[3] = {3, 2, 5};
    int i;

    for (i = 0; i < 3; i++) {
        r513_work->sat[satNo[i]]->setDisable();
        r513_work->eat[eatNo[i]]->setDisable();
    }
}

// (23FD8) while a battery is used: hit pieces 0..7 off.
static void r513_eatBatteryOff()
{
    int eatNo[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    int i;

    for (i = 0; i < 8; i++) {
        r513_work->eat[eatNo[i]]->setDisable();
    }
}

// (24078) back on for the first three gatling men still alive.
static void r513_eatGatlingAOn()
{
    int emNo[3] = {61, 62, 64};
    int eatNo[3] = {3, 2, 5};
    int i;

    for (i = 0; i < 3; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            if (em->hp > 0) {
                r513_work->eat[eatNo[i]]->setEnable();
            }
        }
    }
}

// (24170) the same for the other five.
static void r513_eatGatlingBOn()
{
    int emNo[5] = {59, 60, 63, 65, 66};
    int eatNo[5] = {1, 0, 4, 6, 7};
    int i;

    for (i = 0; i < 5; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            if (em->hp > 0) {
                r513_work->eat[eatNo[i]]->setEnable();
            }
        }
    }
}

// (24288) the eight gatling men (every second one of type 0 with the gatling sound); the five of the second
// group hidden.
static void r513_setGatling()
{
    int emNo[8] = {59, 60, 61, 62, 63, 64, 65, 66};
    int listNo[8] = {23, 25, 26, 27, 28, 29, 30, 31};
    int emNoB[5] = {59, 60, 63, 65, 66};
    int n = 0;
    int i;

    for (i = 0; i < 8; i++) {
        cEm* em;

        r513_work->em[emNo[i]].setEm(listNo[i], -1, 0, 1, 1);
        em = r513_work->em[emNo[i]].getPtr();
        if (em) {
            if (em->type == 0) {
                if (n & 1) {
                    sw_Em4eSetGatlingSound(em, 1);
                }
                n++;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        r513_work->em[emNoB[i]].setTrans(0);
    }
}

// (24478) the first three gatling men start.
static void r513_gatlingAStart()
{
    int emNo[3] = {61, 62, 64};
    int i;

    for (i = 0; i < 3; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            em->flag |= 1;
            em->setNoSuspend(0);
        }
    }
}

// (24540) the two batteries.
static void r513_setBattery()
{
    u32 no[2] = {0, 1};
    void* bin[2];
    void* tpl[2];
    int i;

    bin[0] = ARC(51);
    bin[1] = ARC(49);
    tpl[0] = ARC(52);
    tpl[1] = ARC(50);
    for (i = 0; i < 2; i++) {
        r513_work->battery[i] = SetObjBattery((u32) bin[i], (u32) tpl[i], &r513_batteryPos[i], &r513_batteryAng[i], no[i]);
        r513_work->battery[i]->be_flag &= ~0x20;
        r513_work->battery[i]->be_flag &= ~2;
    }
    SmdGetObjPtr(167)->be_flag &= ~2;
    SmdGetObjPtr(168)->be_flag &= ~2;
}

// (246F0) the four lifts, running (`on`) or stopped.
static void r513_setGon(int on)
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    int i;

    for (i = 0; i < 4; i++) {
        cObj* gon;

        r513_work->gon[i] = SetObjGon((u32) ARC(31), (u32) ARC(32), &pos, &ang, i);
        gon = r513_work->gon[i];
        if (gon) {
            gon->be_flag |= 0x1000;
            gon->setNoSuspend(1);
            MotionSetCore(gon, &gon->Motion, ARC(36), 0, 0, 4, (i * 250) & 0xffff);
            if (on) {
                sw_ObjGonSetWork28(gon, 1);
            } else {
                sw_ObjGonSetWork28(gon, 0);
            }
        }
    }
    SmdGetObjPtr(64)->pModelInfo->flagsDC = 0;
    SmdGetObjPtr(65)->type = 0;
    SmdGetObjPtr(66)->type = 0;
}

// (24840) every frame: the lifts' three action areas, on while the lifts run; "get off" (36) while riding.
static void r513_gonAtCheck()
{
    int atNo[3] = {0, 1, 17};
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        SceAtSetEnable(atNo[i], 0);
    }
    if (RsfCheck(G_ROOM_ID, 11)) {
        for (i = 0; i < 4; i++) {
            if (r513_work->gon[i]) {
                r513_work->gon[i]->getPartsPtr(1);
                for (j = 0; j < 3; j++) {
                    SceAtSetEnable(atNo[j], 1);
                    if (pG->Status_flg[0] & 0x20) {
                        SceAtSetActType(atNo[j], 36);
                    } else {
                        SceAtSetActType(atNo[j], 35);
                    }
                }
            }
        }
    }
}

// Areas 0, 1, 17 (24990): the player gets on the nearest lift, or off it at stop `no`.
static void r513_rideGon(int no)
{
    static const Vec posTbl[2][3] = {
        {{12200.0f, -13000.0f, -21600.0f}, {12200.0f, -5600.0f, -5050.0f}, {12200.0f, -11000.0f, -5400.0f}},
        {{12200.0f, -11000.0f, -5400.0f}, {12200.0f, -13000.0f, -21600.0f}, {12200.0f, -5600.0f, -5050.0f}},
    };
    static const Vec angTbl[2][3] = {
        {{0.0f, -3.14f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, -3.14f, 0.0f}},
        {{0.0f, 0.0f, 0.0f}, {0.0f, -2.29f, 0.0f}, {0.0f, 0.0f, 0.0f}},
    };
    void* plMot[2][3];
    void* gonMot[2][3];
    Vec pos[2][3];
    Vec ang[2][3];
    Vec zeroPos = {0.0f, 0.0f, 0.0f};
    Vec zeroAng = {0.0f, 0.0f, 0.0f};
    Vec v;
    int ride;
    int near;
    f32 best;
    cObj* obj;
    int i;

    plMot[0][0] = ARC(40);
    plMot[0][1] = ARC(41);
    plMot[0][2] = ARC(42);
    plMot[1][0] = ARC(43);
    plMot[1][1] = ARC(44);
    plMot[1][2] = ARC(45);
    gonMot[0][0] = ARC(33);
    gonMot[0][1] = ARC(34);
    gonMot[0][2] = ARC(35);
    gonMot[1][0] = ARC(37);
    gonMot[1][1] = ARC(38);
    gonMot[1][2] = ARC(39);
    for (i = 0; i < 6; i++) {
        pos[0][i] = posTbl[0][i];
        ang[0][i] = angTbl[0][i];
    }
    SceEventStart(0);
    for (i = 0; i < 4; i++) {
        if (r513_work->gon[i]) {
            r513_work->gon[i]->setNoSuspend(0);
        }
    }
    ride = (pG->Status_flg[0] & 0x20) != 0;
    // ? PS2 pPL+1172 &= ~1: a cEm field our cEm does not have (cObjGon::SatMoveSub sets bit 0 on what it carries); not stored.
    best = 1e+12f;
    near = 4;
    if (!ride) {
        for (i = 0; i < 4; i++) {
            if (r513_work->gon[i]) {
                f32 d = GetDistance(&pPL->pos, &r513_work->gon[i]->getPartsPtr(1)->world);

                if (d <= best) {
                    near = i;
                    best = d;
                }
            }
        }
    }
    obj = SetObjSmd(ARC(31), ARC(32), &zeroPos, &zeroAng, 16, 1);
    if (obj) {
        obj->be_flag |= 0x1000;
        obj->setNoSuspend(1);
        MotionSetCore(obj, &obj->Motion, gonMot[ride][no], 0, 0, 1, 0);
    }
    pPL->beginEvent(0);
    AtariFlagsAndV(&pPL->atari, 0xFEFF);
    pPL->setNoSuspend(1);
    pPL->setPos(&zeroPos);
    pPL->setAng(&zeroAng);
    MotionSetCore(pPL, &pPL->Motion, plMot[ride][no], 0, 0, 513, 0);
    while (MotionGetState(pPL) == 0) {
        SceSleep(1);
    }
    if (obj) {
        ObjMgr.destroy(obj);
    }
    if (!ride) {
        if (near != 4) {
            if (r513_work->gon[near]) {
                pPL->setPos(&r513_work->gon[near]->getPartsPtr(1)->world);
            }
        }
    } else {
        pPL->setPos(&pos[ride][no]);
    }
    if (RsfCheck(G_ROOM_ID, 6) && ride == 1 && no == 1) {
        v = ang[1][1];
        v.y = -2.8f;
        pPL->setAng(&v);
    } else {
        pPL->setAng(&ang[ride][no]);
    }
    MotionClear(pPL, 0);
    pPL->move();
    AtariFlagsOr(&pPL->atari, 0x100);
    for (i = 0; i < 4; i++) {
        if (r513_work->gon[i]) {
            r513_work->gon[i]->setNoSuspend(1);
        }
    }
    SceEventEnd(0);
    SceExit();
}

// (24F80) enemy list entry `listNo` into handle `wrapNo`; `mode` 16: it has found the player, another one: it
// goes to the player, 0: nothing.
static void r513_EmSet(int wrapNo, int listNo, int mode)
{
    cEm* em = EmSetEvent(&pG->Em_list[listNo]);

    if (em == errEm) {
        return;
    }
    em->emset_no = listNo;
    r513_work->em[wrapNo].setPtr(em, 1);
    r513_work->em[wrapNo].setFlag(1);
    if (mode == 0) {
        return;
    }
    if (mode == 16) {
        r513_work->em[wrapNo].setFindPL();
    } else {
        r513_work->em[wrapNo].setGoto(&pPL->pos, mode);
    }
}

// Task (25068): the first enemies.
static void r513_setEmStart()
{
    SceSleep(1);
    r513_EmSet(0, 93, 16);
    r513_EmSet(1, 94, 8);
    r513_EmSet(3, 96, 16);
    SceDestroyEm(16, 32);
    SceExit();
}

// Area 9 (250C8).
static void r513_setEmAt9()
{
    EmFarDelete(r513_emMax - 2, 68, 0, r513_work->em);
    SceSleep(1);
    SceExit();
}

// Area 10, and 33 after the second gatling event (25110).
static void r513_setEmAt10()
{
    if (RsfCheck(G_ROOM_ID, 6)) {
        EmFarDelete(r513_emMax - 2, 68, 0, r513_work->em);
        r513_EmSet(40, 133, 16);
        SceSleep(1);
        r513_EmSet(41, 133, 16);
    } else {
        EmFarDelete(r513_emMax - 5, 68, 0, r513_work->em);
        r513_EmSet(11, 104, 15);
        SceSleep(1);
        r513_EmSet(12, 105, 15);
        SceSleep(1);
        r513_EmSet(13, 106, 15);
        SceSleep(1);
        r513_EmSet(16, 109, 16);
        SceSleep(1);
        r513_EmSet(29, 122, 16);
    }
    SceExit();
}

// Area 11, and 34 after the second gatling event (25230).
static void r513_setEmAt11()
{
    if (RsfCheck(G_ROOM_ID, 6)) {
        EmFarDelete(r513_emMax - 4, 68, 0, r513_work->em);
        r513_EmSet(25, 118, 16);
        SceSleep(1);
        r513_EmSet(45, 138, 16);
        SceSleep(1);
        r513_EmSet(46, 139, 16);
        SceSleep(1);
        r513_EmSet(47, 140, 16);
    } else {
        EmFarDelete(r513_emMax - 5, 68, 0, r513_work->em);
        r513_EmSet(15, 108, 16);
        SceSleep(1);
        r513_EmSet(17, 110, 16);
        SceSleep(1);
        r513_EmSet(19, 112, 16);
    }
    SceExit();
}

// Area 15 (25350).
static void r513_setEmAt15()
{
    EmFarDelete(r513_emMax - 1, 68, 0, r513_work->em);
    r513_EmSet(38, 131, 15);
    SceExit();
}

// Area 12 (253A0).
static void r513_setEmAt12()
{
    EmFarDelete(r513_emMax - 2, 68, 0, r513_work->em);
    r513_EmSet(22, 115, 15);
    SceSleep(1);
    r513_EmSet(23, 116, 8);
    SceExit();
}

// Area 13 (25408): once gatling man 66 is dead.
static void r513_setEmAt13()
{
    if (!RsfCheck(G_ROOM_ID, 6)) {
        SceExit();
    }
    EmFarDelete(r513_emMax - 4, 68, 0, r513_work->em);
    r513_EmSet(32, 125, 16);
    SceSleep(1);
    r513_EmSet(33, 126, 16);
    SceSleep(1);
    r513_EmSet(34, 127, 16);
    SceSleep(1);
    r513_EmSet(35, 128, 16);
    SceExit();
}

// Area 14 (254D0).
static void r513_setEmAt14()
{
    EmFarDelete(r513_emMax - 2, 68, 0, r513_work->em);
    r513_EmSet(30, 123, 16);
    SceSleep(1);
    r513_EmSet(31, 124, 16);
    SceExit();
}

// (25538) the first time battery 0 is used.
static void r513_setEmBattery0()
{
    SceDestroyEm(16, 32);
    r513_EmSet(48, 141, 16);
    r513_EmSet(49, 142, 16);
    r513_EmSet(50, 143, 16);
}

// (25588)
static void r513_delEmBattery0()
{
    if (r513_work->em[48].isAlive()) {
        r513_work->em[48].destroy();
    }
    if (r513_work->em[49].isAlive()) {
        r513_work->em[49].destroy();
    }
    if (r513_work->em[50].isAlive()) {
        r513_work->em[50].destroy();
    }
}

// (25610) the first time battery 1 is used.
static void r513_setEmBattery1()
{
    SceDestroyEm(16, 32);
    r513_EmSet(20, 113, 16);
    r513_EmSet(36, 129, 16);
    r513_EmSet(37, 130, 16);
    r513_EmSet(39, 132, 16);
}

// Item event of area 8, item 173 (25670): the box already open.
static void r513_boxOpened(int item)
{
    if (item == 173) {
        OpenBoxMain(5, 1, 91, 2, -1, -1);
    }
    SceExit();
}

// (256B0) the box opens.
static void r513_boxOpen(int item)
{
    if (item == 173) {
        OpenBoxMain(5, 0, 91, 2, -1, -1);
    }
}

// (256E8) the active enemies closer than `dist` (squared distance against it, as the PS2 does) are destroyed;
// never ids 75 and 78, types 2, 5, 6, 10, 13, 22 and the ones with flag 0x10000000. Returns how many went.
int r513_em_near_delete(f32 dist, int num)
{
    int cnt = 0;
    int i;

    SceCountEmAliveGanado();
    for (i = 0; i < num; i++) {
        cEm* em;
        f32 dx;
        f32 dy;
        f32 dz;
        int skip;

        if (r513_work->em[i].isActive() != 1) {
            continue;
        }
        if (r513_work->em[i].getPtr()->id == 75) {
            continue;
        }
        if (r513_work->em[i].getPtr()->id == 78) {
            continue;
        }
        skip = 0;
        switch (r513_work->em[i].getPtr()->type) {   // PS2 cEmWrap::getType
        case 2:
        case 5:
        case 6:
        case 10:
        case 13:
        case 22:
            skip = 1;
            break;
        }
        if (skip) {
            continue;
        }
        em = r513_work->em[i].getPtr();
        if (em) {
            if (em->flag & 0x10000000) {
                continue;
            }
        }
        em = r513_work->em[i].getPtr();
        dx = em->pos.x - pPL->pos.x;
        dy = em->pos.y - pPL->pos.y;
        dz = em->pos.z - pPL->pos.z;
        if (dx * dx + dy * dy + dz * dz < dist) {
            r513_work->em[i].destroy();
            cnt++;
        }
    }
    return cnt;
}

// (25920) the player takes battery `no`: its parts shown, the player hidden below it, the battery camera.
static void r513_batteryStart(int no)
{
    cObj* obj = r513_work->battery[no];
    Vec pos;

    obj->r_no_0 = 0;
    obj->r_no_1 = 0;
    obj->r_no_2 = 0;
    obj->be_flag |= 0x1022;
    switch (no) {
    case 1:
        SmdGetObjPtr(163)->be_flag |= 0x20;
        SmdGetObjPtr(163)->be_flag &= ~2;
        SmdGetObjPtr(162)->be_flag |= 0x20;
        SmdGetObjPtr(162)->be_flag &= ~2;
        SmdGetObjPtr(166)->be_flag |= 0x20;
        SmdGetObjPtr(166)->be_flag &= ~2;
        SmdGetObjPtr(168)->be_flag |= 0x20;
        SmdGetObjPtr(168)->be_flag &= ~2;
        SceAtSetEnable(22, 0);
        break;
    default:
        SmdGetObjPtr(161)->be_flag |= 0x20;
        SmdGetObjPtr(161)->be_flag &= ~2;
        SmdGetObjPtr(160)->be_flag |= 0x20;
        SmdGetObjPtr(160)->be_flag &= ~2;
        SmdGetObjPtr(159)->be_flag |= 0x20;
        SmdGetObjPtr(159)->be_flag &= ~2;
        SmdGetObjPtr(165)->be_flag |= 0x20;
        SmdGetObjPtr(165)->be_flag &= ~2;
        SmdGetObjPtr(167)->be_flag |= 0x20;
        SmdGetObjPtr(167)->be_flag &= ~2;
        SceAtSetEnable(21, 0);
        break;
    }
    SpfFlagOn(pG, SPF_PL);
    pG->Disp_flg |= 0x40000000;
    SpfFlagOn(pG, SPF_ACTBTN);
    pPL->dmg.set(0, 0x80);
    sw_ObjBatteryYarareOnOff(obj, 1);
    obj->matUpdate();
    pos = obj->pos;
    pos.y -= 1000.0f;
    pPL->setPos(&pos);
    switch (no) {
    case 0:
        sw_CamStartBattery(sw_ObjBatteryGetBarrelMtx(obj), 0, 0);
        break;
    case 1:
        sw_CamStartBattery(sw_ObjBatteryGetBarrelMtx(obj), 1, 1);
        break;
    }
    KeyClear(0x2FCF0000ULL);   // PS2 0x2fcf1000: its bit 0x1000 is not a key here (as KeyStop in r10c)
}

// (25C58) the player leaves battery `no`.
static void r513_batteryEnd(int no)
{
    cObj* obj = r513_work->battery[no];

    obj->be_flag = (obj->be_flag & ~0x20) & ~2;
    switch (no) {
    case 1:
        SmdGetObjPtr(163)->be_flag |= 2;
        SmdGetObjPtr(162)->be_flag |= 2;
        SmdGetObjPtr(166)->be_flag |= 2;
        SmdGetObjPtr(168)->be_flag |= 2;
        SceAtSetEnable(22, 1);
        break;
    default:
        SmdGetObjPtr(161)->be_flag |= 2;
        SmdGetObjPtr(160)->be_flag |= 2;
        SmdGetObjPtr(159)->be_flag |= 2;
        SmdGetObjPtr(165)->be_flag |= 2;
        SmdGetObjPtr(167)->be_flag |= 2;
        if (!RsfCheck(G_ROOM_ID, 7)) {
            SceAtSetEnable(21, 1);
        } else {
            SceAtSetEnable(21, 0);
        }
        if ((u32) (obj->r_no_2 - 2) < 2) {
            SndCall(6, 17, &obj->pos, 0, 0, 0);
        }
        break;
    }
    SpfFlagOff(pG, SPF_PL);
    pG->Disp_flg &= ~0x40000000;
    SpfFlagOff(pG, SPF_ACTBTN);
    pPL->dmg.clear();
    sw_ObjBatteryYarareOnOff(obj, 0);
    sw_CamEndBattery();
}

// Task (25E60): the first three gatling men aim at the points of the player's zone `mode`, each from its frame on.
static void r513_snipeA(int mode)
{
    int emNo[3] = {61, 62, 64};
    int done[3];
    int frame;
    int all;
    int i;

    memset(done, 0, sizeof(done));
    SceSleep(1);
    frame = 0;
    for (;;) {
        for (i = 0; i < 3; i++) {
            cEm* em;

            if (done[i] == 1) {
                continue;
            }
            if (frame != r513_snipeAStart[i]) {
                continue;
            }
            em = r513_work->em[emNo[i]].getPtr();
            if (em) {
                Vec* p = &r513_snipeAPos[mode][i];

                sw_Em4eSniperModeEnd(em);
                if (RsfCheck(G_ROOM_ID, 8) || (p->x == 0.0f && p->y == 0.0f && p->z == 0.0f)) {
                    sw_Em4eSetSnipePos(em, 0, 0);
                } else {
                    sw_Em4eSetSnipePos(em, p, 0);
                }
                sw_Em4eSetDelay(em, r513_snipeADelay[i][0], r513_snipeADelay[i][1]);
            }
            done[i] = 1;
        }
        all = 1;
        for (i = 0; i < 3; i++) {
            if (done[i] == 0) {
                all = 0;
                break;
            }
        }
        if (all) {
            break;
        }
        frame++;
        SceSleep(1);
    }
    switch (mode) {
    case 0:
        r513_work->snipeMode = 0;
        break;
    case 1:
        r513_work->snipeMode = 5;
        break;
    case 2:
        r513_work->snipeMode = 6;
        break;
    }
    SceExit();
}

// The four tasks below share this: the other five gatling men aim at `pos[i]` (none: at the player) from
// frame `start[i]` on; `noPosArg` is what SetSnipePos gets with no point (90 in the fourth task).
static void r513_snipeBSub(Vec* pos, int* start, u32 (*delay)[2], u32 noPosArg)
{
    int emNo[5] = {59, 60, 63, 65, 66};
    int done[5];
    int frame;
    int all;
    int i;

    memset(done, 0, sizeof(done));
    SceSleep(1);
    frame = 0;
    for (;;) {
        for (i = 0; i < 5; i++) {
            cEm* em;

            if (done[i] == 1) {
                continue;
            }
            if (frame != start[i]) {
                continue;
            }
            em = r513_work->em[emNo[i]].getPtr();
            if (em) {
                sw_Em4eSniperModeEnd(em);
                if (pos[i].x == 0.0f && pos[i].y == 0.0f && pos[i].z == 0.0f) {
                    sw_Em4eSetSnipePos(em, 0, noPosArg);
                } else {
                    sw_Em4eSetSnipePos(em, &pos[i], 0);
                }
                sw_Em4eSetDelay(em, delay[i][0], delay[i][1]);
            }
            done[i] = 1;
        }
        all = 1;
        for (i = 0; i < 5; i++) {
            if (done[i] == 0) {
                all = 0;
                break;
            }
        }
        if (all) {
            break;
        }
        frame++;
        SceSleep(1);
    }
}

// Task (26128): zone 1.
static void r513_snipeB1()
{
    r513_snipeBSub(r513_snipeB1Pos, r513_snipeB1Start, r513_snipeB1Delay, 0);
    r513_work->snipeMode = 1;
    SceExit();
}

// Task (26368): zone 2.
static void r513_snipeB2()
{
    r513_snipeBSub(r513_snipeB2Pos, r513_snipeB2Start, r513_snipeB2Delay, 0);
    r513_work->snipeMode = 2;
    SceExit();
}

// Task (265A8): zone 3.
static void r513_snipeB3()
{
    r513_snipeBSub(r513_snipeB3Pos, r513_snipeB3Start, r513_snipeB3Delay, 0);
    r513_work->snipeMode = 3;
    SceExit();
}

// Task (267E8): zone 4.
static void r513_snipeB4()
{
    r513_snipeBSub(r513_snipeB4Pos, r513_snipeB4Start, r513_snipeB4Delay, 90);
    r513_work->snipeMode = 4;
    SceExit();
}

// Task (26A28): the player's zone for the first three gatling men, every 45 frames.
static void r513_snipeACheck()
{
    for (;;) {
        int old = r513_work->snipeMode;

        if (-500.0f < pPL->pos.x) {
            if (200.0f < pPL->pos.y) {
                r513_work->snipeMode = 6;
            } else if (-5600.0f < pPL->pos.y) {
                r513_work->snipeMode = 5;
            } else {
                r513_work->snipeMode = 0;
            }
        } else {
            r513_work->snipeMode = 0;
        }
        if (old != r513_work->snipeMode) {
            switch (r513_work->snipeMode) {
            case 5:
                SceExec(0x12, (TaskFunc) r513_snipeA, (void*) 1, 0, SCE_PRIO_DEF_2, 0);
                break;
            case 6:
                SceExec(0x12, (TaskFunc) r513_snipeA, (void*) 2, 0, SCE_PRIO_DEF_2, 0);
                break;
            default:
                SceExec(0x12, (TaskFunc) r513_snipeA, (void*) 0, 0, SCE_PRIO_DEF_2, 0);
                break;
            }
        }
        SceSleep(45);
    }
}

// Task (26B50): the same for the other five.
static void r513_snipeBCheck()
{
    for (;;) {
        int old = r513_work->snipeMode;

        if (pPL->pos.z < -17800.0f) {
            if (5300.0f < pPL->pos.y) {
                r513_work->snipeMode = 1;
            } else {
                r513_work->snipeMode = 4;
            }
        } else {
            if (300.0f < pPL->pos.y) {
                r513_work->snipeMode = 2;
            } else {
                r513_work->snipeMode = 3;
            }
        }
        if (old != r513_work->snipeMode) {
            r513_snipeBatteryB();
            switch (r513_work->snipeMode) {
            case 2:
                SceExec(0x12, (TaskFunc) r513_snipeB2, 0, 0, SCE_PRIO_DEF_2, 0);
                break;
            case 3:
                SceExec(0x12, (TaskFunc) r513_snipeB3, 0, 0, SCE_PRIO_DEF_2, 0);
                break;
            case 4:
                SceExec(0x12, (TaskFunc) r513_snipeB4, 0, 0, SCE_PRIO_DEF_2, 0);
                break;
            default:
                SceExec(0x12, (TaskFunc) r513_snipeB1, 0, 0, SCE_PRIO_DEF_2, 0);
                break;
            }
        }
        SceSleep(45);
    }
}

// (26CD0) the first three gatling men aim next to battery 0 (at least 200 beside it).
static void r513_snipeBatteryA()
{
    int emNo[3] = {61, 62, 64};
    int i;

    for (i = 0; i < 3; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            Vec pos = r513_work->battery[0]->pos;
            f32 f = fRand1_1() * r513_batteryARnd;

            if (0.0f < f) {
                f += 200.0f;
            } else {
                f -= 200.0f;
            }
            pos.x += f;
            sw_Em4eSetSnipePos(em, &pos, 0);
            sw_Em4eSetDelay(em, r513_batteryADelay[i][0], r513_batteryADelay[i][1]);
        }
    }
}

// (26E40) the other five aim around battery 1.
static void r513_snipeBatteryB()
{
    int emNo[5] = {59, 60, 63, 65, 66};
    int i;

    for (i = 0; i < 5; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            if (EM4E_WK(em)->snipeOn == 0) {
                Vec pos = r513_work->battery[1]->pos;

                pos.x += fRand1_1() * r513_batteryBRnd;
                sw_Em4eSetSnipePos(em, &pos, 0);
            }
            sw_Em4eSetDelay(em, r513_batteryBDelay[i][0], r513_batteryBDelay[i][1]);
        }
    }
}

// (26FA8) the wave counter into Room_flg bits 15..20.
static void r513_saveEmCnt(int n)
{
    int flagNo[6] = {15, 16, 17, 18, 19, 20};
    int i;

    for (i = 0; i < 6; i++) {
        if (n & 1) {
            RsfSet(G_ROOM_ID, flagNo[i]);
        } else {
            RsfClear(G_ROOM_ID, flagNo[i]);
        }
        n >>= 1;
    }
}

// (27138) and back.
static void r513_loadEmCnt(s32* p)
{
    int flagNo[6] = {15, 16, 17, 18, 19, 20};
    int i;

    *p = 0;
    for (i = 0; i < 6; i++) {
        if (RsfCheck(G_ROOM_ID, flagNo[i])) {
            *p |= 1 << i;
        }
    }
}

// (27270) while battery 0 is used: up to four enemies alive, fifty in all.
static void r513_emSupplyA()
{
    int emNo[4] = {51, 52, 53, 58};
    int listNo[4] = {144, 145, 146, 151};
    int alive;
    int need;
    int made;
    int i;

    if (r513_work->emCntA >= 50) {
        return;
    }
    alive = SceCountEmAlive(16, 32);
    if (alive >= 4) {
        return;
    }
    need = 4 - alive;
    made = 0;
    for (i = 0; i < 4; i++) {
        if (!r513_work->em[emNo[r513_supplyAIdx]].isAlive()) {
            cEm* em;

            r513_EmSet(emNo[r513_supplyAIdx], listNo[r513_supplyAIdx], 0);
            r513_work->em[emNo[r513_supplyAIdx]].setGoto(&r513_supplyAPos[r513_supplyAIdx], 1);
            em = r513_work->em[emNo[r513_supplyAIdx]].getPtr();
            if (em) {
                em->Character = 1;
            }
            r513_work->emCntA++;
            r513_saveEmCnt(r513_work->emCntA);
            made++;
        }
        if (r513_work->emCntA >= 50) {
            return;
        }
        if (made >= need) {
            return;
        }
        r513_supplyAIdx = (r513_supplyAIdx + 1) % 4;
    }
}

// Area 21 (27470): the player fires battery 0 until the cancel button.
static void r513_useBattery0()
{
    r513_work->plPos = pPL->pos;
    if (!RsfCheck(G_ROOM_ID, 8)) {
        r513_setEmBattery0();
    }
    RsfSet(G_ROOM_ID, 8);
    r513_batteryStart(0);
    r513_snipeBatteryA();
    if (r513_work->snipeATask) {
        SceKill(r513_work->snipeATask);
        r513_work->snipeATask = 0;
    }
    r513_eatBatteryOff();
    for (;;) {
        if (pG->Room_flg[0] & 0x800000) {
            SceExit();
        }
        SubScreenWait(5);
        r513_em_near_delete(3000.0f, 68);
        r513_emSupplyA();
        if (Key.trg & 0x40000000) {
            break;
        }
        SceSleep(1);
    }
    r513_eatGatlingAOn();
    r513_work->snipeMode = -1;
    r513_work->snipeATask = SceExec(0x12, (TaskFunc) r513_snipeACheck, 0, 0, SCE_PRIO_DEF_2, 0);
    pPL->setPos(&r513_work->plPos);
    r513_batteryEnd(0);
    SceExit();
}

// (27638) while battery 1 is used: its four enemies kept active, fifty in all.
static void r513_emSupplyB()
{
    int emNo[4] = {54, 55, 56, 57};
    int listNo[4] = {147, 148, 149, 150};
    int active = 0;
    int need;
    int made;
    int i;

    if (r513_work->emCntB >= 50) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (r513_work->em[emNo[i]].isActive()) {
            active++;
        }
    }
    if (active >= 4) {
        return;
    }
    need = 4 - active;
    made = 0;
    for (i = 0; i < 4; i++) {
        if (!r513_work->em[emNo[r513_supplyBIdx]].isAlive()) {
            cEm* em;

            r513_EmSet(emNo[r513_supplyBIdx], listNo[r513_supplyBIdx], 0);
            r513_work->em[emNo[r513_supplyBIdx]].setGoto(&r513_supplyBPos[r513_supplyBIdx], 1);
            em = r513_work->em[emNo[r513_supplyBIdx]].getPtr();
            if (em) {
                em->Character = 1;
            }
            r513_work->emCntB++;
            made++;
        }
        if (r513_work->emCntB >= 50) {
            return;
        }
        if (made >= need) {
            return;
        }
        r513_supplyBIdx = (r513_supplyBIdx + 1) % 4;
    }
}

// (27868)
static void r513_emSupplyBDelete()
{
    int emNo[4] = {54, 55, 56, 57};
    int i;

    for (i = 0; i < 4; i++) {
        if (r513_work->em[emNo[i]].isAlive() == 1) {
            r513_work->em[emNo[i]].destroy();
        }
    }
}

// Area 22 (27930): the player fires battery 1 until the cancel button or the five gatling men are dead.
static void r513_useBattery1()
{
    int i;

    r513_work->plPos = pPL->pos;
    pG->Status_flg[2] |= 0x20000;
    if (!RsfCheck(G_ROOM_ID, 13)) {
        r513_setEmBattery1();
    }
    RsfSet(G_ROOM_ID, 13);
    pG->Room_flg[0] |= 0x400000;
    r513_batteryStart(1);
    if (r513_work->snipeBTask) {
        SceKill(r513_work->snipeBTask);
        r513_work->snipeBTask = 0;
    }
    r513_snipeBatteryB();
    if (!(pG->Room_flg[0] & 0x8000000)) {
        pG->Room_flg[0] |= 0x8000000;
        r513_work->gatlingBTask = SceExec(0x12, (TaskFunc) r513_gatlingBCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    r513_eatBatteryOff();
    for (;;) {
        SubScreenWait(5);
        r513_em_near_delete(3000.0f, 68);
        r513_emSupplyB();
        if (Key.trg & 0x40000000) {
            break;
        }
        if (pG->Room_flg[0] & 0x4000000) {
            break;
        }
        SceSleep(1);
    }
    r513_eatGatlingBOn();
    r513_emSupplyBDelete();
    if (pG->Room_flg[0] & 0x4000000) {
        for (i = 0; i < 45; i++) {
            SubScreenWait(5);
            SceSleep(1);
        }
        SubScreenWait(1);
    }
    pG->Status_flg[2] &= ~0x20000;
    r513_work->snipeMode = -1;
    r513_work->snipeBTask = SceExec(0x12, (TaskFunc) r513_snipeBCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    pPL->setPos(&r513_work->plPos);
    r513_batteryEnd(1);
    if (pG->Room_flg[0] & 0x4000000) {
        SceAtSetEnable(22, 0);
        SceAtSetEnable(24, 0);
    }
    pG->Room_flg[0] &= ~0x400000;
    SceExit();
}

// An angle brought back between -pi and pi (inline in 27C10).
static inline f32 r513_angNorm(f32 a)
{
    int n = (int) (a * 0.3183099f);

    n = (n + (a > 0.0f ? 1 : 0)) & ~1;
    return a - (f32) n * 3.141593f;
}

// (27C10) the last of the first three gatling men turns to battery 0 and shoots it until the camera cut ends.
static void r513_gatlingShootBattery()
{
    cEm* em = r513_work->em[r513_work->lastEmNo].getPtr();
    Vec target;
    cParts* parts;
    cEsp* esp;
    int cnt;
    int i;

    if (em == 0) {
        return;
    }
    r513_work->em[r513_work->lastEmNo].setNoSuspend(1);
    switch (r513_work->lastEmNo) {
    case 61:
        CamCtrl.CutCall(31);
        break;
    case 62:
        CamCtrl.CutCall(30);
        break;
    case 64:
        CamCtrl.CutCall(32);
        break;
    default:
        return;
    }
    target.x = -15680.0f;
    target.y = -5800.0f;
    target.z = -12830.0f;
    cnt = 0;
    parts = em->getPartsPtr(4);
    i = 0;
    do {
        f32 d = Muku(&em->pos, &target, r513_angNorm(parts->ang.y + em->ang.y), 0.1963495f);

        parts->ang.y = r513_angNorm(d + parts->ang.y);
        SceSleep(1);
        i++;
        if (__builtin_fabsf(d) < 0.01745329f) {
            break;
        }
    } while (i < 10);
    while (!CamCtrl.IsMotionEnd()) {
        if (em->type == 0) {
            if (cnt % 3 == 0) {
                sw_Em4eSetMotionNo(em, (u32) PL_ARC_PTR(em->subArc, 15));
                EstSet(em, -1, 0, 0, EM4E_EFF_GATLING, 0, 1, 0, 0, 0);   // PS2 owner 53
                SndCall(6, 9, &em->pos, 0, 0, 0);
                if (EspEstSetSelect(EM4E_EFF_GATLING, 3, 0, &esp, 0)) {
                    Vec from;
                    Vec to;
                    Vec dir;
                    cParts* muzzle;

                    from.x = 0.0f;
                    from.y = 375.0f;
                    from.z = 5000.0f;
                    to.x = fRand1_1() * 1000.0f;
                    to.y = fRand1_1() * 1000.0f;
                    to.z = 50000.0f;
                    muzzle = em->getPartsPtr(5);
                    PSMTXMultVec(muzzle->mat, &from, &from);
                    PSMTXMultVec(muzzle->mat, &to, &to);
                    PSVECSubtract(&to, &from, &dir);
                    PSVECScale(&dir, &dir, 3000.0f / PSVECMag(&dir));
                    esp->m_Pos = from;
                    esp->m_Speed = dir;
                    esp->info.Core_flg |= 1;
                }
            }
        } else {
            if (cnt % 20 == 0) {
                sw_Em4eSetMotionNo(em, (u32) PL_ARC_PTR(em->subArc, 20));
                EstSet(em, -1, 0, 0, EM4E_EFF_CANNON, 0, 1, 0, 0, 0);   // PS2 owner 54
                SndCall(6, 4, &em->pos, 0, 0, 0);
            }
        }
        cnt++;
        SceSleep(1);
    }
    em->flag &= ~0x10;
    sw_Em4eSetBreak(em);
    SceSleep(10);
}

// (28168) end, and cancel, of the event below: battery 0 is a wreck, the player stands next to it.
static void r513_batteryBreakEnd()
{
    Vec v;

    CamCtrl.Comeback(0);
    if (!RsfCheck(G_ROOM_ID, 7)) {
        cEm* em = r513_work->em[r513_work->lastEmNo].getPtr();

        if (em) {
            em->flag &= ~0x10;
            sw_Em4eSetBreak(em);
            em->r_no_2 = 1;
            em->be_flag &= ~2;
            AtariFlagsAndV(&em->atari, 0xFCFF);
            em->r_no_2++;
        }
    }
    RsfSet(G_ROOM_ID, 7);
    r513_batteryEnd(0);
    if (r513_work->snipeATask) {
        SceKill(r513_work->snipeATask);
        r513_work->snipeATask = 0;
    }
    v.x = -13550.0f;
    v.y = -5800.0f;
    v.z = -11070.0f;
    pPL->setPos(&v);
    v.x = 0.0f;
    v.y = 1.44f;
    v.z = 0.0f;
    pPL->setAng(&v);
    AtariFlagsOr(&pPL->atari, 0x100);
    pPL->setNoSuspend(0);
    pG->Status_flg[2] &= ~0x2000000;
    SmdGetObjPtr(161)->be_flag &= ~2;
    SmdGetObjPtr(159)->be_flag &= ~2;
    SmdGetObjPtr(165)->be_flag &= ~2;
    SmdGetObjPtr(167)->be_flag &= ~2;
    sw_ObjBatterySetBreak(r513_work->battery[0]);
    EffectEspDelete(1, 6, 0, 0);
    EffectEspgenDelete(1, 6, 0);
    EffectEfmDelete(1, 6, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 29, 1, 0, 0, 0);
    SeAtSetOnOff(3, 1);
    SceAtSetEnable(31, 1);
    SceAtSetEnable(32, 1);
    SceEventEnd(0);
    pG->Room_flg[0] |= 0x2000000;
    SceExit();
}

// Task (28468): the last gatling man destroys battery 0; the player is thrown off it.
static void r513_batteryBreak()
{
    cPlayer* pl;
    Vec v;
    int i;

    SceEventStart(0);
    SceSetEventCancel(1, (TaskFunc) r513_batteryBreakEnd, 0, -1, 1);
    pG->Status_flg[2] |= 0x2000000;
    r513_gatlingShootBattery();
    RsfSet(G_ROOM_ID, 7);
    r513_batteryEnd(0);
    pl = pPL;
    v.x = -15450.0f;
    v.y = -5350.0f;
    v.z = -12980.0f;
    pl->setPos(&v);
    v.x = 0.0f;
    v.y = 2.3f;
    v.z = 0.0f;
    pl->setAng(&v);
    AtariFlagsAndV(&pl->atari, 0xFEFF);
    pl->setNoSuspend(1);
    pl->motionSet(pl->m_MotTbl[0], pl->m_MotTbl[1], pl->m_MotTbl[0x5F], pl->m_MotTbl[0x60], 0, 0);
    CamCtrl.Comeback(0);
    CamCtrl.CutCall(33);
    for (i = 0; i < 20; i++) {
        SceSleep(1);
    }
    pl->pos.y = -5000.0f;
    pl->motionSet(ARC(80), 0, 0, 513, ARC(81));
    SndCall(1, 72, &pl->pos, 0, 0, pl);
    SndCall(1, 17, &pl->getPartsPtr(4)->world, 0, 0, pl);
    SmdGetObjPtr(161)->be_flag &= ~2;
    SmdGetObjPtr(159)->be_flag &= ~2;
    SmdGetObjPtr(165)->be_flag &= ~2;
    SmdGetObjPtr(167)->be_flag &= ~2;
    EstSet(0, -1, 0, 0, EFF_ROOM, 14, 1, 6, 0, 0);
    SndCall(6, 19, 0, 0, 0, 0);
    SeAtSetOnOff(3, 1);
    for (i = 0; i < 20; i++) {
        f32 f = pl->Motion.Seq_frame;

        if (11.7f < f) {
            if (f < 12.3f) {
                EstSet(0, -1, &pl->pos, 0, 3, 19, 0, 0, 0, 0);
                SndCall(5, 5, &pl->pos, 0, 0, pl);
            }
        }
        pl->pos.y += -40.0f;
        if (i == 15) {
            SndCall(1, 73, &pl->pos, 0, 0, pl);
        }
        SceSleep(1);
    }
    pl->pos.y = -5800.0f;
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_batteryBreakEnd();
}

// Task (28878): the first three gatling men. A dead one's pieces go; the last one alive is marked (he will
// shoot battery 0: the event above starts once all are dead); then the lifts start.
static void r513_gatlingACheck()
{
    int emNo[3] = {61, 62, 64};
    int marked = 0;
    int last = 0;
    int i;

    for (;;) {
        int allDead = 1;
        int alive = 0;

        for (i = 0; i < 3; i++) {
            cEm* em = r513_work->em[emNo[i]].getPtr();
            int satNo;
            int eatNo;

            if (em) {
                if (em->hp > 0) {
                    allDead = 0;
                    alive++;
                    last = i;
                    continue;
                }
            }
            switch (emNo[i]) {
            case 62:
                satNo = 0;
                break;
            case 64:
                satNo = 2;
                break;
            default:
                satNo = 1;
                break;
            }
            switch (emNo[i]) {
            case 62:
                eatNo = 2;
                break;
            case 64:
                eatNo = 5;
                break;
            default:
                eatNo = 3;
                break;
            }
            r513_work->sat[satNo]->setDisable();
            r513_work->eat[eatNo]->setDisable();
        }
        if (allDead) {
            break;
        }
        if (marked == 0 && alive == 1) {
            cEm* em;

            r513_work->lastEmNo = emNo[last];
            em = r513_work->em[r513_work->lastEmNo].getPtr();
            if (em) {
                em->flag |= 0x10;
                marked = 1;
            }
        }
        SceSleep(1);
    }
    if (marked) {
        pG->Room_flg[0] |= 0x800000;
        SceExec(0x12, (TaskFunc) r513_batteryBreak, 0, 0, SCE_PRIO_DEF_2, 0);
        while (!(pG->Room_flg[0] & 0x2000000)) {
            SceSleep(1);
        }
    }
    SceExec(0x12, (TaskFunc) r513_gonStart, 0, 0, SCE_PRIO_DEF_2, 0);
    if (marked == 0) {
        r513_batteryEnd(0);
    }
    r513_delEmBattery0();
    SceExit();
}

// Task (28B40): the other five gatling men. The first one killed starts the count-down event; number 66 dead
// closes the way back; a dead one's pieces go; all dead: Room_flg[0] 0x4000000 (battery 1 is left).
static void r513_gatlingBCheck()
{
    int emNo[5] = {59, 60, 63, 65, 66};
    int done[5];
    int all;
    int i;

    memset(done, 0, sizeof(done));
    for (;;) {
        cEm* em;

        if (!(pG->Room_flg[0] & 0x40000000)) {
            for (i = 0; i < 5; i++) {
                em = r513_work->em[emNo[i]].getPtr();
                if (em) {
                    if (em->hp <= 0) {
                        pG->Room_flg[0] |= 0x40000000;
                        KeyStop(0x20000000);
                        SceSleep(30);
                        SceExec(0x12, (TaskFunc) r513_evtCountStart, 0, 0, SCE_PRIO_DEF_2, 0);
                        break;
                    }
                }
            }
        }
        em = r513_work->em[66].getPtr();
        if (em) {
            if (em->hp <= 0) {
                SceAtSetEnable(27, 0);
                SceAtSetEnable(35, 0);
                SceAtSetEnable(36, 0);
                SceAtSetEnable(37, 0);
                pG->Scenario_flg[6] |= 0x4000000;
                RsfSet(G_ROOM_ID, 6);
            }
        }
        all = 1;
        for (i = 0; i < 5; i++) {
            int dead = 1;

            em = r513_work->em[emNo[i]].getPtr();
            if (em) {
                if (em->hp > 0) {
                    dead = 0;
                }
            }
            if (dead && done[i] == 0) {
                int satNo = (emNo[i] == 66) ? 3 : 4;
                int eatNo;

                switch (emNo[i]) {
                case 60:
                    eatNo = 0;
                    break;
                case 63:
                    eatNo = 4;
                    break;
                case 65:
                    eatNo = 6;
                    break;
                case 66:
                    eatNo = 7;
                    break;
                default:
                    eatNo = 1;
                    break;
                }
                if (satNo != 4) {
                    r513_work->sat[satNo]->setDisable();
                }
                r513_work->eat[eatNo]->setDisable();
                switch (emNo[i]) {
                case 66:
                    SmdGetObjPtr(174)->be_flag |= 2;
                    break;
                }
                done[i] = 1;
            }
            if (done[i] == 0) {
                all = 0;
            }
        }
        if (all) {
            break;
        }
        SceSleep(1);
    }
    pG->Room_flg[0] |= 0x4000000;
    for (;;) {
        SceSleep(1);
    }
}

// Task (28EB0): with item 51 area 28 opens.
static void r513_checkKeyAt28()
{
    while (ItemMgr.num(51) == 0) {
        SceSleep(1);
    }
    SceAtSetEnable(28, 1);
    pG->Scenario_flg[6] |= 0x8000000;
    SceExit();
}

// (28F28)
static void r513_gonSeStart()
{
    r513_work->seId = SndCall(6, 24, 0, 0, 0, 0);
}

// (28F68) end, and cancel, of the lifts' start.
static void r513_gonStartEnd()
{
    if (r513_work->seId) {
        SndStop(r513_work->seId, 0);
    }
    r513_gonOn();
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    r513_EmSet(21, 114, 16);
    SceExit();
}

// (28FD0) the lifts and their machinery run.
static void r513_gonOn()
{
    cObj* obj;
    int i;

    SeAtSetOnOff(0, 1);
    SeAtSetOnOff(1, 1);
    SeAtSetOnOff(2, 1);
    for (i = 0; i < 4; i++) {
        cObj* gon = r513_work->gon[i];

        if (gon) {
            MotionPlay(gon);
            gon->Motion.Mot_attr &= ~2;
        }
    }
    SmdGetObjPtr(64)->pModelInfo->flagsDC = 1;
    obj = SmdGetObjPtr(65);
    obj->be_flag |= 0x20;
    obj->type = 1;
    ((cObjScr*) obj)->free[0x10] = 1;              // PS2 +1024: the rotation work's flag
    *(f32*) &((cObjScr*) obj)->free[0] = 0.01f;    // PS2 +1008: the rotation speed x
    obj = SmdGetObjPtr(66);
    obj->be_flag |= 0x20;
    obj->type = 1;
    ((cObjScr*) obj)->free[0x10] = 1;
    *(f32*) &((cObjScr*) obj)->free[0] = 0.01f;
}

// Task (290D8): the lifts start (camera cut 22).
static void r513_gonStart()
{
    int i;

    if (RsfCheck(G_ROOM_ID, 11)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 11);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r513_gonStartEnd, 0, -1, 1);
    r513_gonSeStart();
    CamCtrl.CutCall(22);
    SceSleep(15);
    for (i = 0; i < 4; i++) {
        cObj* gon = r513_work->gon[i];

        if (gon) {
            MotionPlay(gon);
            gon->Motion.Mot_attr |= 2;
        }
    }
    SceSleep(2);
    r513_gonOn();
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_gonStartEnd();
}

// Task (29238): the enemies that walk in during the first gatling event.
static void r513_setEmEvtA()
{
    Vec pos = {14800.0f, -11000.0f, -3040.0f};

    r513_EmSet(5, 98, 16);
    r513_work->em[5].setNoSuspend(1);
    r513_work->em[5].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(6, 99, 0);
    r513_work->em[6].setNoSuspend(1);
    r513_work->em[6].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(7, 100, 16);
    r513_work->em[7].setNoSuspend(1);
    r513_work->em[7].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(8, 101, 16);
    r513_work->em[8].setNoSuspend(1);
    r513_work->em[8].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(9, 102, 16);
    r513_work->em[9].setNoSuspend(1);
    r513_work->em[9].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(10, 103, 16);
    r513_work->em[10].setNoSuspend(1);
    r513_work->em[10].setGoto(&pos, 12);
    SceSleep(1);
    r513_EmSet(21, 114, 16);
    r513_work->em[21].setNoSuspend(1);
    r513_work->em[21].setGoto(&pos, 12);
    SceSleep(1);
    SceExit();
}

// (29448)
static void r513_setEmAfterEvtA()
{
    SceDestroyEm(16, 32);
    r513_EmSet(14, 107, 16);
    r513_EmSet(28, 121, 16);
    r513_EmSet(42, 135, 16);
    r513_EmSet(43, 136, 16);
    r513_EmSet(44, 137, 16);
}

// (294B8)
static void r513_evtAInit()
{
    cModel* m;

    SceAtSetEnable(18, 0);
    pG->Status_flg[2] |= 0x2000000;
    m = SceAtItemModelPtr(129);
    if (m) {
        m->setNoSuspend(1);
        r513_work->espKind = EspPullCoreKind();
        EstSet(m, -1, 0, 0, 0, 45, 3073, r513_work->espKind, 0, 0);
    }
    SceExec(0x12, (TaskFunc) r513_gatlingACheck, 0, 0, SCE_PRIO_DEF_2, 0);
    pPL->beginEvent(0);
    pPL->setNoSuspend(1);
    pPL->be_flag |= 0x200000;
    if (pG->pl_type == 2 && pG->pl_costume == 3) {
        sw_PlAdaDressMotReset();
    }
    SndRoomStrStart(1, 0, 1);
}

// (29618) end, and cancel, of the first gatling event.
static void r513_evtAEnd()
{
    cModel* m;

    r513_setEmAfterEvtA();
    pG->Status_flg[2] &= ~0x2000000;
    m = SceAtItemModelPtr(129);
    if (m) {
        m->setNoSuspend(0);
        EffectEspDelete(0, r513_work->espKind, 0, 0);
        EffectEspgenDelete(0, r513_work->espKind, 0);
        EffectEfmDelete(0, r513_work->espKind, 0);
    }
    r513_gatlingAStart();
    r513_work->snipeMode = -1;
    r513_work->snipeATask = SceExec(0x12, (TaskFunc) r513_snipeACheck, 0, 0, SCE_PRIO_DEF_2, 0);
    pPL->endEvent(0);
    pPL->setNoSuspend(0);
    sw_EvtPosSet(6530.0f, -11000.0f, -2810.0f, 1.570796f);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Area 18 (297A0): the first three gatling men show up (camera cuts 26, 9, 10, 12, 28).
static void r513_evtA()
{
    int emNo[3] = {61, 62, 64};
    int cut[3] = {9, 10, 12};
    void* mot[3];
    Vec pos;
    Vec ang;
    cEm* em;
    int i;

    mot[0] = ARC(64);
    mot[1] = ARC(59);
    mot[2] = ARC(63);
    if (RsfCheck(G_ROOM_ID, 3)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 3);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r513_evtAEnd, 0, -1, 1);
    r513_evtAInit();
    CamCtrl.CutCall(26);
    SceSleep(75);
    SceExec(0x12, (TaskFunc) r513_setEmEvtA, 0, 0, SCE_PRIO_DEF_2, 0);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    for (i = 0; i < 3; i++) {
        em = r513_work->em[emNo[i]].getPtr();
        if (em) {
            em->setNoSuspend(1);
        }
    }
    for (i = 0; i < 3; i++) {
        em = r513_work->em[emNo[i]].getPtr();
        if (em) {
            sw_Em4eSetMotionNo(em, (u32) mot[i]);
        }
        CamCtrl.CutCall(cut[i]);
        while (!CamCtrl.IsMotionEnd()) {
            SceSleep(1);
        }
    }
    em = r513_work->em[61].getPtr();
    if (em) {
        sw_Em4eSetSnipePos(em, 0, 0);
        sw_Em4eSniperModeStart(em, 0);
    }
    CamCtrl.CutCall(28);
    r513_work->em[5].setNoSuspend(0);
    r513_work->em[6].setNoSuspend(0);
    r513_work->em[7].setNoSuspend(0);
    r513_work->em[8].setNoSuspend(0);
    r513_work->em[9].setNoSuspend(0);
    r513_work->em[10].setNoSuspend(0);
    r513_work->em[21].setNoSuspend(0);
    pos.x = 2840.0f;
    pos.y = -11000.0f;
    pos.z = -2720.0f;
    ang.x = 0.0f;
    ang.y = -3.141593f;
    ang.z = 0.0f;
    pPL->setPos(&pos);
    pPL->setAng(&ang);
    MotionSetCore(pPL, &pPL->Motion, ARC(79), 0, 0, 257, 0);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    em = r513_work->em[61].getPtr();
    if (em) {
        sw_Em4eSniperModeEnd(em);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_evtAEnd();
}

// Task (29C18): once the player is up and past z -2500 only four enemies stay.
static void r513_farDeleteCheck()
{
    for (;;) {
        if (-2500.0f < pPL->pos.z) {
            if (300.0f < pPL->pos.y) {
                break;
            }
        }
        SceSleep(1);
    }
    EmFarDelete(4, 68, 0, r513_work->em);
    SceExit();
}

// (29CB8)
static void r513_evtBInit()
{
    int eatNo[5] = {1, 0, 4, 6, 7};   // loaded and not used: the loop below takes pieces 0..4
    int emNo[5] = {59, 60, 63, 65, 66};
    Vec lim;
    cModel* m;
    int i;

    (void) eatNo;
    pG->Scenario_flg[6] |= 0x10000000;
    SceAtSetEnable(19, 0);
    SceAtSetEnable(27, 1);
    SceAtSetEnable(35, 1);
    SceAtSetEnable(36, 1);
    SceAtSetEnable(37, 1);
    pPL->setNoSuspend(1);
    sw_EvtPosSet(29000.0f, -2000.0f, -32510.0f, 1.570796f);
    pG->Status_flg[2] |= 0x2000000;
    m = SceAtItemModelPtr(130);
    if (m) {
        m->setNoSuspend(1);
        r513_work->espKind = EspPullCoreKind();
        EstSet(m, -1, 0, 0, 0, 45, 3073, r513_work->espKind, 0, 0);
    }
    for (i = 0; i < 5; i++) {
        r513_work->eat[i]->setEnable();
    }
    SmdGetObjPtr(174)->be_flag &= ~2;
    SmdGetObjPtr(175)->be_flag &= ~2;
    for (i = 0; i < 5; i++) {
        r513_work->em[emNo[i]].setTrans(1);
    }
    lim.x = 30170.0f;
    lim.y = -2200.0f;
    lim.z = -17800.0f;
    for (i = 0; i < 68; i++) {
        cEm* em;

        if (!r513_work->em[i].isActive()) {
            continue;
        }
        em = r513_work->em[i].getPtr();
        if (IsGanado(em->id) != 1) {
            continue;
        }
        if (lim.x <= em->pos.x) {
            if (lim.y <= em->pos.y) {
                if (em->pos.z <= lim.z) {
                    r513_work->em[i].destroy();
                }
            }
        }
    }
}

// (2A040) end, and cancel, of the second gatling event.
static void r513_evtBEnd()
{
    int emNo[5] = {59, 60, 63, 65, 66};
    cModel* m;
    int i;

    pG->Status_flg[2] &= ~0x2000000;
    m = SceAtItemModelPtr(130);
    if (m) {
        m->setNoSuspend(0);
        EffectEspDelete(0, r513_work->espKind, 0, 0);
        EffectEspgenDelete(0, r513_work->espKind, 0);
        EffectEfmDelete(0, r513_work->espKind, 0);
    }
    for (i = 0; i < 5; i++) {
        cEm* em = r513_work->em[emNo[i]].getPtr();

        if (em) {
            em->flag |= 1;
            em->setNoSuspend(0);
        }
    }
    r513_work->snipeMode = -1;
    r513_work->snipeBTask = SceExec(0x12, (TaskFunc) r513_snipeBCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    pPL->setNoSuspend(0);
    SceExec(0x12, (TaskFunc) r513_checkKeyAt28, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(33, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt10, 0, 1);
    SceAtDataSet_exec(34, SCE_LEVEL10, 0, (TaskFunc) r513_setEmAt11, 0, 1);
    SceExec(0x12, (TaskFunc) r513_farDeleteCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Area 19 (2A2A0): the other five gatling men show up (camera cuts 36, 8, 7, 11, 13).
static void r513_evtB()
{
    int emNo[5] = {59, 60, 63, 65, 66};
    int cut[5] = {8, 7, 11, 13, 36};
    void* mot[5];
    cEm* em;
    int i;

    mot[0] = ARC(65);
    mot[1] = ARC(62);
    mot[2] = ARC(60);
    mot[3] = ARC(61);
    mot[4] = ARC(66);
    if (RsfCheck(G_ROOM_ID, 4)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 4);
    while (!SceCheckEventStart()) {
        SceSleep(1);
    }
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r513_evtBEnd, 0, -1, 1);
    r513_evtBInit();
    for (i = 0; i < 5; i++) {
        em = r513_work->em[emNo[i]].getPtr();
        if (em) {
            em->setNoSuspend(1);
        }
    }
    CamCtrl.CutCall(cut[4]);
    SceSleep(30);
    em = r513_work->em[emNo[4]].getPtr();
    if (em) {
        sw_Em4eSetMotionNo(em, (u32) mot[4]);
    }
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    for (i = 0; i < 4; i++) {
        em = r513_work->em[emNo[i]].getPtr();
        if (em) {
            sw_Em4eSetMotionNo(em, (u32) mot[i]);
        }
        CamCtrl.CutCall(cut[i]);
        while (!CamCtrl.IsMotionEnd()) {
            SceSleep(1);
        }
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_evtBEnd();
}

// (2A610) the ship's objects hidden and back at the origin.
static void r513_shipReset()
{
    int i;

    for (i = 0; i < 36; i++) {
        cObj* obj = SmdGetObjPtr(r513_shipSmd[i]);

        obj->be_flag |= 2;
        obj->pos.x = 0.0f;
        obj->pos.y = 0.0f;
        obj->pos.z = 0.0f;
        obj->ang.x = 0.0f;
        obj->ang.y = 0.0f;
        obj->ang.z = 0.0f;
        obj->matUpdate();
    }
}

// (2A6A0) the ship gone: its objects and collision off.
static void r513_shipHide()
{
    int i;

    for (i = 0; i < 36; i++) {
        SmdGetObjPtr(r513_shipSmd[i])->be_flag &= ~2;
    }
    r513_satSink();
    r513_eatAllOff();
}

// Task (2A728): the ship sinks (shaking, heeling over, going down).
static void r513_shipSink()
{
    int cnt;
    int i;

    for (i = 0; i < 36; i++) {
        cObj* obj = SmdGetObjPtr(r513_shipSmd[i]);

        obj->be_flag |= 0x20;
        obj->pos.x += r513_sinkStartX;
    }
    cnt = 0;
    for (;;) {
        f32 z = fRand1_1() * r513_sinkShake;

        for (i = 0; i < 36; i++) {
            cObj* obj = SmdGetObjPtr(r513_shipSmd[i]);
            f32 t;

            obj->pos.z = z;
            t = (f32) cnt * r513_sinkRotZAdd + r513_sinkRotZ;
            obj->ang.x = 3.141593f / r513_sinkRotX + obj->ang.x;
            obj->ang.z = 3.141593f / t + obj->ang.z;
            if (obj->ang.z < 2.513274f) {
                obj->pos.x += r513_sinkMoveX;
                obj->pos.y += r513_sinkMoveY;
            }
        }
        SceSleep(1);
        cnt++;
    }
}

// (2A8B0)
static void r513_evtSinkInit()
{
    pG->Scenario_flg[6] |= 0x2000000;
    SceAtSetEnable(20, 0);
    if (!(pG->Room_flg[0] & 0x20000000)) {
        pG->Room_flg[0] |= 0x20000000;
    }
    if (r513_work->gatlingBTask) {
        SceKill(r513_work->gatlingBTask);
    }
    if (r513_work->effAreaTask) {
        SceKill(r513_work->effAreaTask);
    }
    if (r513_work->snipeBTask) {
        SceKill(r513_work->snipeBTask);
        r513_work->snipeBTask = 0;
    }
    SceDestroyEm(16, 32);
    r513_clearShip();
    SceAtItemEmItemDelete();
    r513_shipReset();
    pPL->beginEvent(0);
    sw_EvtPosSet(41580.0f, -2000.0f, -33075.0f, -1.78f);
    EffectEspDelete(1, 5, 0, 0);
    EffectEspgenDelete(1, 5, 0);
    EffectEfmDelete(1, 5, 0);
    EffectEspDelete(1, 2, 0, 0);
    EffectEspgenDelete(1, 2, 0);
    EffectEfmDelete(1, 2, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 2, 1, 3, 0, 0);
    r513_work->strId = SndStrReq(1, 276, 0x80000003, 0, 0, 0.0f);
    SndRoomStrStop(1);
}

// (2AAB8) end, and cancel, of the sinking event; with the count-down at zero the player dies instead.
static void r513_evtSinkEnd()
{
    cEsp* esp;
    Vec v;

    if (pG->Room_flg[0] & 0x10000000) {
        if (pG->Room_flg[0] & 0x1000000) {
            FadeKillAll();
            EspEstSetSelect(1, 2, 14, &esp, 1);
        }
        DiedemoExec(0, 0);
        SceExit();
    }
    EffectEspDelete(1, 3, 0, 0);
    EffectEspgenDelete(1, 3, 0);
    EffectEfmDelete(1, 3, 0);
    SndStrReq(r513_work->strId, 8, 0, 0);
    if (r513_work->sinkTask) {
        SceKill(r513_work->sinkTask);
        r513_work->sinkTask = 0;
    }
    r513_shipHide();
    EstSet(0, -1, 0, 0, EFF_ROOM, 22, 0, 4, 0, 0);
    pPL->endEvent(0);
    FadeSetW(1, 0, 0, 0);
    pG->Em_list[32].be_flag &= ~2;
    r513_work->em[67].setEm(32, -1, 1, 1, 1);
    FadeKill(1);
    RsfSet(G_ROOM_ID, 14);
    CamCtrl.Comeback(0);
    v.x = 42558.0f;
    v.y = -2000.0f;
    v.z = -33038.0f;
    pPL->setPos(&v);
    v.x = 0.0f;
    v.y = 1.43f;
    v.z = 0.0f;
    pPL->setAng(&v);
    SceEventEnd(0);
    SceExit();
}

// Area 20, and the count-down at zero (2AD60): the ship sinks (camera cuts 23, 24, 21).
static void r513_evtSink()
{
    if (RsfCheck(G_ROOM_ID, 5)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 5);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r513_evtSinkEnd, 0, 7, 1);
    r513_evtSinkInit();
    CamCtrl.CutCall(23);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    r513_work->sinkTask = SceExec(0x12, (TaskFunc) r513_shipSink, 0, 0, SCE_PRIO_DEF_2, 0);
    CamCtrl.CutCall(24);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    CamCtrl.CutCall(21);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_evtSinkEnd();
}

// Area 23 (2AEE0): battery 0 needs its key (message 0; the item screen with item 49).
static void r513_mesBattery0()
{
    SceEventStart(1);
    CamCtrl.CutCall(16);
    SceSleep(1);
    SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    if (ItemMgr.num(49)) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Task (2AFE0): item 49 used: battery 0 comes up (camera cut 17) and is taken.
static void r513_checkKey0()
{
    Vec pos;
    cObj* obj;

    while (!ItemMgr.check((ITEM_ID) 49)) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 9);
    SceEventStart(0);
    CamCtrl.CutCall(17);
    pos.x = -14942.52f;
    pos.y = -4104.86f;
    pos.z = -12725.28f;
    obj = SmdGetObjPtr(167);
    obj->pos = pos;
    obj->be_flag |= 0x22;
    MotionSetCore(obj, &obj->Motion, ARC(75), 0, 0, 1, 0);
    obj = SmdGetObjPtr(165);
    obj->be_flag |= 0x22;
    MotionSetCore(obj, &obj->Motion, ARC(76), 0, 0, 1, 0);
    SceSleep(15);
    SndCall(6, 14, 0, 0, 0, 0);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceAtSetEnable(21, 1);
    SceAtSetEnable(23, 0);
    SceEventEnd(0);
    SceExec(0x12, (TaskFunc) r513_useBattery0, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Area 24 (2B1E0): battery 1 needs its key (message 2; the item screen with item 51).
static void r513_mesBattery1()
{
    SceEventStart(1);
    CamCtrl.CutCall(18);
    SceSleep(1);
    SceMesSet(2, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    if (ItemMgr.num(51)) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Task (2B2E0): item 51 used: battery 1 comes up (camera cut 19) and is taken.
static void r513_checkKey1()
{
    Vec pos;
    cObj* obj;

    while (!ItemMgr.check((ITEM_ID) 51)) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 10);
    SceEventStart(0);
    CamCtrl.CutCall(19);
    pos.x = 13490.06f;
    pos.y = 2095.15f;
    pos.z = -158.77f;
    obj = SmdGetObjPtr(168);
    obj->pos = pos;
    obj->be_flag |= 0x22;
    MotionSetCore(obj, &obj->Motion, ARC(77), 0, 0, 1, 0);
    obj = SmdGetObjPtr(166);
    obj->be_flag |= 0x22;
    MotionSetCore(obj, &obj->Motion, ARC(78), 0, 0, 1, 0);
    SceSleep(15);
    SndCall(6, 14, 0, 0, 0, 0);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceAtSetEnable(22, 1);
    SceAtSetEnable(24, 0);
    SceEventEnd(0);
    SceExec(0x12, (TaskFunc) r513_useBattery1, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Task (2B4E0): the alarm, four times.
static void r513_alarmSe()
{
    int i = 0;
    int n = 0;

    SndCall(6, 38, 0, 0, 0, 0);
    for (;;) {
        i++;
        if (i >= r513_alarmWait) {
            SndCall(6, 38, 0, 0, 0, 0);
            i = 0;
            n++;
        }
        if (n >= 3) {
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// Task (2B590): the first of the five gatling men is dead: the ship starts to blow up (camera cut 35).
static void r513_evtCountStart()
{
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r513_evtCountCancel, 0, -1, 1);
    EstSet(0, -1, 0, 0, EFF_ROOM, 30, 1, 5, 0, 0);
    r513_work->strId = SndStrReq(1, 277, 0x80000003, 0, 0, 0.0f);
    CamCtrl.CutCall(35);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r513_evtCountEnd();
}

// (2B680)
static void r513_evtCountCancel()
{
    r513_evtCountEnd();
}

// (2B6A0) the alarm, the count-down and the fire areas start; back to the battery camera if it is in use.
static void r513_evtCountEnd()
{
    EstSet(0, -1, 0, 0, EFF_ROOM, 28, 0, 0, 0, 0);
    SceExec(0x12, (TaskFunc) r513_alarmSe, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r513_countDown, 0, 0, SCE_PRIO_DEF_2, 0);
    r513_work->effAreaTask = SceExec(0x12, (TaskFunc) r513_effAreaCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    if (r513_work->strId) {
        SndStrReq(r513_work->strId, 8, 0, 0);
    }
    if (pG->Room_flg[0] & 0x400000) {
        sw_CamStartBattery(sw_ObjBatteryGetBarrelMtx(r513_work->battery[1]), 1, 1);
    } else {
        CamCtrl.Comeback(0);
    }
    SceEventEnd(0);
    SceExit();
}

// Task (2B7D8): the three minute count-down (warning at 45 s). Stopped by the sinking event; at zero the
// sinking event starts with the "time over" flag.
static void r513_countDown()
{
    int step = 0;
    int run = 1;

    do {
        switch (step) {
        case 0:
            if (pG->Room_flg[0] & 0x40000000) {
                Cckpt.transCountDownTimer(1);
                Cckpt.startCountDownTimer(3, 0, 0);
                Cckpt.setWarningTime(0, 45, 0);
                step++;
            }
            break;
        case 1:
            if (pG->Room_flg[0] & 0x20000000) {
                Cckpt.endCountDownTimer();
                Cckpt.transCountDownTimer(0);
                run = 0;
            } else if (Cckpt.isZeroCountDownTimer() == 1) {
                SndEventStrStop(0);
                pG->Room_flg[0] |= 0x10000000;
                Cckpt.endCountDownTimer();
                Cckpt.transCountDownTimer(0);
                SceExec(0x12, (TaskFunc) r513_evtSink, 0, 0, SCE_PRIO_DEF_2, 0);
                run = 0;
            }
            break;
        }
        SceSleep(1);
    } while (run);
    SceExit();
}

// Task (2B9A0): the game is saved once when Room_flg[2] bit 0 comes on.
static void r513_saveCheck()
{
    while (!(pG->Room_flg[2] & 0x80000000)) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 12);
    GameSave.save(pSaveData, -1);
    SceExit();
}

// (2BA38) the ship's 42 action areas off.
static void r513_atAllOff()
{
    int atNo[42] = {
        129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 145, 146, 148, 149, 150, 151,
        152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172,
    };
    int i;

    for (i = 0; i < 42; i++) {
        SceAtSetEnable(atNo[i], 0);
    }
}

// (2BB38) the gatling men, the three boxes of the ship (and the objects at their places) and the areas go.
static void r513_clearShip()
{
    int emNo[8] = {59, 60, 61, 62, 63, 64, 65, 66};
    Vec* boxPos[3];
    cEmBox* box;
    cObj* obj;
    int i;

    for (i = 0; i < 8; i++) {
        if (r513_work->em[emNo[i]].isAlive()) {
            r513_work->em[emNo[i]].destroy();
        }
    }
    getRoomEtcBox(4, &box, 1);
    box->be_flag &= ~2;
    box->be_flag &= ~0x20;
    boxPos[0] = &box->pos;
    getRoomEtcBox(5, &box, 1);
    box->be_flag &= ~2;
    box->be_flag &= ~0x20;
    boxPos[1] = &box->pos;
    getRoomEtcBox(6, &box, 1);
    box->be_flag &= ~2;
    box->be_flag &= ~0x20;
    boxPos[2] = &box->pos;
    obj = ObjMgr.pAlive;
    while (obj) {
        cObj* hit = 0;

        for (i = 0; i < 3; i++) {
            if (obj->pos.x == boxPos[i]->x && obj->pos.y == boxPos[i]->y && obj->pos.z == boxPos[i]->z) {
                hit = obj;
            }
        }
        obj = ObjMgr.getNext(obj);
        if (hit) {
            ObjMgr.destroy(hit);
        }
    }
    r513_atAllOff();
}

// Task (2BD78): effect 32 while the player stands in effect area 0.
static void r513_effAreaCheck()
{
    int prev = 0;

    for (;;) {
        int in = EffAreaCheckNo(&pPL->pos, 0) != 0;

        if (in != prev) {
            if (in) {
                EstSet(0, -1, 0, 0, EFF_ROOM, 32, 0, 5, 0, 0);
            } else {
                EffectEspDelete(0, 5, 0, 0);
                EffectEspgenDelete(0, 5, 0);
                EffectEfmDelete(0, 5, 0);
            }
        }
        SceSleep(1);
        prev = in;
    }
}
