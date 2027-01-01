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
#include "datactrl.h"
#include "read.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "area.h"
#include "scroll.h"
#include "obj.h"
#include "obj00.h"
#include "obj01.h"
#include "obj13.h"
#include "em.h"
#include "emdoor.h"
#include "emrack.h"
#include "emwindow.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "esp.h"
#include "est.h"
#include "player.h"
#include "cam_ctrl.h"
#include "item.h"
#include "mes.h"
#include "sscrn.h"
#include "fade.h"
#include "snd.h"
#include "sofdec.h"
#include "motion.h"
#include "math_sub.h"
#include "rnd.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "st5_ps2.h"

// Room 5-00, Separate Ways: the village (r101's map), the first room of the mode. Written from the PS2's
// st5_0.rel (R500Init 5878, R500Main 6038): the opening events (r500s10 / r500s03), the siege with its seven
// spawn zones (Room_flg[2] bits) and the enemy resets, the house: Ada is let in by one of the areas around it,
// the movie r500_ev, then the Ganados break in through the doors of the house (the door model and its five
// motions), the tower's flame bottles, the item of area 148 shown by camera cut 27, the door messages and the
// key of the iron door.

// PS2-only, not written yet:
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

// ? PS2 +0x8230 bit 1 (0x40000000): the word 16 bytes after the PS2 Key_flg (pG + 0x8220), PS2 key bit 129.
// The PS2 key bits from 96 up are our KYF numbers + 66 (r300: PS2 106 = KYF_ST3_16, r307: PS2 96 = KYF_ST3_06),
// which makes this one bit 63, the last bit of our Key_flg[2].
#define R500_KYF_IRON_DOOR 129   // PS2 key number (pG + 0x8230 & 0x40000000): SwKeyChk / SwKeyOn

#define R500_EM_NUM 68

struct R500Zone {
    u32 cnt;                    // enemies set in the zone so far
    u32 max;                    // limit of the zone
};

struct R500Work {
    cObjLadder* ladder[3];      // 0x000  etc ladders 5 / 6 / 7
    cObj* obj;                  // 0x00C  the door model of the house (r500_setDoorObj), 0 = none
    cEmWrap em[R500_EM_NUM];    // 0x010  enemy handles
    u32 resetCnt;               // 0x340  frames since the last reset pass (300)
    u32 time;                   // 0x344  frames of the siege (Room_flg[0] 0x400000), up to 0x2A30
    R500Zone zone[7];           // 0x348  the spawn zones (Room_flg[2] bits 6 .. 12)
    u32 emMin;                  // 0x380  the zones spawn while no more than this many Ganados live (0, 1 after the house)
    u32 wait;                   // 0x384  frames between two spawns while emMin is 0 (150)
    u32 house;                  // 0x388  1 after the house event
    u32 setNum;                 // 0x38C  zone enemies set after the house event
    u8 effKind;                 // 0x390  EspPullCoreKind of the item's effect
    u8 pad_391[3];
};

static R500Work* r500_work;

// the two Ganados sent away after the opening event (PS2 data 3BF10)
static Vec r500_gotoPos[2] = {
    {-1673.0f, 0.0f, -11091.0f},
    {-3709.0f, 0.0f, -7346.0f},
};

// where the Ganados shout from, by zone (PS2 data 3BF30)
static Vec r500_voicePos[7] = {
    {-6400.0f, 0.0f, -20274.0f},
    {-8165.0f, 0.0f, 16478.0f},
    {16611.0f, 0.0f, -1563.0f},
    {28778.0f, 2151.0f, -22141.0f},
    {-15897.0f, 0.0f, -8607.0f},
    {956.0f, 0.0f, 2907.0f},
    {-40052.0f, 114.0f, 12523.0f},
};

static void r500_setLadderMotion(int no);
static void r500_Event10();
static void r500_startSiege();
static void r500_DoorCk();
static void r500_EventHouse();
static void r500_downLadder();
static void r500_breakRack();
static void r500_endHouseAreas();
static void r500_doorAreaA_in();
static void r500_doorAreaE_in();
static void r500_doorAreaC_in();
static void r500_doorAreaA_break();
static void r500_doorAreaE_break();
static void r500_doorAreaC_break();
static void r500_doorAreaB_in();
static void r500_doorAreaB_break();
static void r500_doorAreaD_in();
static void r500_doorAreaD_break();
static void r500_setBreakEm(int area);
static void r500_gotoPlayer(int slot);
static int r500_setEmSub(int list, int slot, u32* cnt, u32 max, u32 limit);
static void r500_setZone0();
static void r500_setZone1();
static void r500_setZone2();
static void r500_setZone3();
static void r500_setZone4();
static void r500_setZone5();
static void r500_setZone6();
static void r500_initZone();
static void r500_initZone2();
static void r500_resetEm();
static void r500_setDoorObj();
static void r500_setDoorMotion(void* mot);
static void r500_checkDoorMotion();
static void r500_doorAreaA_out();
static void r500_DoorDontOpen100();
static void r500_DoorDontOpen103();
static void r500_DoorDontOpen3();
static void r500_checkDoor102KeyUse();
static void r500_checkDoor102();
static void r500_execArea32();
static void r500_setEmPtr();
static void r500_mesArea138();
static int r500_getVoicePos(Vec* pos);
static void r500_callGanadoVoice();
static void r500_setFlameBottle(Vec* from, Vec* to);
static void r500_checkTowerBesieged();
static void r500_waitItemEvent();
static void r500_itemEvent();
static void r500_itemEvent_cancel();
static void r500_itemEvent_end();
static void Evt_R600S03_Func(Event* e, u32);
static void Evt_R600S10_Func(Event* e, u32);
static void r500_destroyEm();

// Room init (5878).
void R500Init()
{
    cEmDoor* door;
    cEmRack* rack;
    Vec pos;

    r500_work = (R500Work*) MEM_CALLOC(sizeof(R500Work), 1, 0xd);
    StaFlagOn(pG, STA_53);   // PS2 STA_LOWPOLY_USE
    SceExec(0x12, (TaskFunc) r500_setEmPtr, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(32, SCE_LEVEL10, 0, (TaskFunc) r500_execArea32, 0, 1);
    if (getRoomEtcDoor(11, &door, 1)) {
        door->setLock(ROOM_ARC_PTR(pG->pRoom, 30), ROOM_ARC_PTR(pG->pRoom, 31), 0, 0);
    }
    if (getRoomEtcRack(13, &rack, 1)) {
        rack->setRange(0.0f, 1000.0f, 0.0f, 2000.0f);
    }
    if (getRoomEtcRack(15, &rack, 1)) {
        rack->setRange(2000.0f, 2000.0f, 0.0f, 2600.0f);
        if (RsfCheck(G_ROOM_ID, 2) == 0) {
            rack->flag |= 0x80000000;
        }
    }
    if (getRoomEtcRack(17, &rack, 1)) {
        rack->pos.x = 6656.0f;
        rack->pos.y = 902.0f;
        rack->pos.z = 8925.0f;
        rack->setRange(2000.0f, 800.0f, 0.0f, 4400.0f);
    }
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        if (getRoomEtcLadder(5, &r500_work->ladder[0], 1)) {
            r500_work->ladder[0]->setOff();
        }
        if (getRoomEtcLadder(6, &r500_work->ladder[1], 1)) {
            r500_work->ladder[1]->setOff();
        }
        if (getRoomEtcLadder(7, &r500_work->ladder[2], 1)) {
            r500_work->ladder[2]->setOff();
        }
    }
    if (RsfCheck(G_ROOM_ID, 0)) {
        SndBgmTblSet(0x500, 1);
        SndRoomBgmStart(0, 0);
        pos.x = -2880.0f;
        pos.y = 1550.0f;
        pos.z = 2810.0f;
        SndCall(6, 88, &pos, 0, 0, 0);
    } else {
        EvtMgr.SetFunc("evt_r600s03_func", (void*) Evt_R600S03_Func);
        EvtMgr.SetFunc("evt_r600s10_func", (void*) Evt_R600S10_Func);
        SceExec(0x12, (TaskFunc) r500_Event10, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        SceExec(0x12, (TaskFunc) r500_DoorCk, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(31, SCE_LEVEL10, 0, (TaskFunc) r500_breakRack, 0, 1);
        SceAtDataSet_exec(33, SCE_LEVEL10, 0, (TaskFunc) r500_downLadder, 0, 1);
        SceAtDataSet_exec(44, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(45, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(46, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(47, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(48, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(49, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(68, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(69, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtDataSet_exec(70, SCE_LEVEL10, 0, (TaskFunc) r500_EventHouse, 0, 1);
        SceAtSetEnable(148, 0);
        SceAtSetEnable(28, 0);
        SceAtDataSet_exec(138, SCE_LEVEL10, 0, (TaskFunc) r500_mesArea138, 0, 1);
    } else {
        SceAtSetEnable(138, 0);
    }
    r500_initZone();
    SceAtDataSet_exec(41, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaB_in, 0, 1);
    SceAtDataSet_exec(51, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaB_break, 0, 1);
    SceAtSetEnable(51, 0);
    SceAtDataSet_exec(42, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaD_in, 0, 1);
    SceAtDataSet_exec(50, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaD_break, 0, 1);
    SceAtSetEnable(50, 0);
    SceAtDataSet_exec(53, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaE_in, 0, 1);
    SceAtDataSet_exec(54, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaE_break, 0, 1);
    SceAtSetEnable(54, 0);
    r500_setLadderMotion(5);
    r500_setLadderMotion(6);
    r500_setLadderMotion(7);
    EvtMgr.SetEmWindowFcv(ROOM_ARC_PTR(pG->pRoom, 48), ROOM_ARC_PTR(pG->pRoom, 49), ROOM_ARC_PTR(pG->pRoom, 50));
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r500_DoorDontOpen100, 0, 1);
    SceAtDataSet_exec(2, SCE_LEVEL10, 0, (TaskFunc) r500_DoorDontOpen103, 0, 1);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r500_DoorDontOpen3, 0, 1);
    if (!SwKeyChk(R500_KYF_IRON_DOOR)) {
        SceAtDataSet_exec(25, SCE_LEVEL10, 0, (TaskFunc) r500_checkDoor102, 0, 1);
        SceExec(0x12, (TaskFunc) r500_checkDoor102KeyUse, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceExec(0x12, (TaskFunc) r500_checkTowerBesieged, 0, 0, SCE_PRIO_DEF_2, 0);
    r500_work->emMin = 0;
    r500_work->wait = 150;
    // the PS2 call has one more 0 (WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi: nine arguments)
    WireSetMot(1, (u32) ROOM_ARC_PTR(pG->pRoom, 62), (u32) ROOM_ARC_PTR(pG->pRoom, 61), 0, 0, 0, 0, 0, 0);
}

// Room main (6038): scenery group 30 hidden in cameras 24 and 26, the siege clock, the enemy reset every 300
// frames and the spawn zone the player stands in.
void R500Main()
{
    int cam = CamCtrl.CurrentCameraNo();

    if (cam == 24 || cam == 26) {
        if ((pG->Room_flg[0] & 0x200000) == 0) {
            pG->Room_flg[0] |= 0x200000;
            SmdSetTrans(30, 0);
        }
    } else {
        if (pG->Room_flg[0] & 0x200000) {
            pG->Room_flg[0] &= ~0x200000;
            SmdSetTrans(30, 1);
        }
    }
    if (pG->Room_flg[0] & 0x400000) {
        if (r500_work->time < 0x2a30) {
            r500_work->time++;
        }
    }
    if ((pG->Room_flg[0] & 0x800000) == 0) {
        return;
    }
    r500_work->resetCnt++;
    if (r500_work->resetCnt >= 301) {
        r500_work->resetCnt = 1;
        r500_resetEm();
    }
    if (r500_work->emMin < (u32) SceCountEmAlive(0x10, 0x20)) {
        return;
    }
    if (r500_work->emMin == 0) {
        if (r500_work->wait != 0) {
            r500_work->wait--;
            return;
        }
        r500_work->wait = 150;
    }
    if (pG->Room_flg[2] & 0x2000000) {
        r500_setZone0();
    } else if (pG->Room_flg[2] & 0x1000000) {
        r500_setZone1();
    } else if (pG->Room_flg[2] & 0x800000) {
        r500_setZone2();
    } else if (pG->Room_flg[2] & 0x400000) {
        r500_setZone3();
    } else if (pG->Room_flg[2] & 0x200000) {
        r500_setZone4();
    } else if (pG->Room_flg[2] & 0x100000) {
        r500_setZone5();
    } else if (pG->Room_flg[2] & 0x80000) {
        r500_setZone6();
    }
}

// The ladder motions of the Ada game (62C0): her own climb set from the etc archive.
static void r500_setLadderMotion(int no)
{
    cObjLadder* ladder;
    void* das;

    if (getRoomEtcLadder(no, &ladder, 1)) {
        if (pG->pl_type == 2) {
            if (EtcGetDasAddr(ETC_HASIGO00, &das)) {
                void* mot[20];

                mot[0] = ROOM_ARC_PTR(pG->pRoom, 41);
                mot[1] = ROOM_ARC_PTR(pG->pRoom, 42);
                mot[2] = ROOM_ARC_PTR(pG->pRoom, 43);
                mot[3] = ROOM_ARC_PTR(pG->pRoom, 44);
                mot[4] = ROOM_ARC_PTR(pG->pRoom, 45);
                mot[5] = ROOM_ARC_PTR(pG->pRoom, 46);
                mot[6] = GetEtcAddr(das, "et06000.fcv");
                mot[7] = GetEtcAddr(das, "et06001.fcv");
                mot[8] = GetEtcAddr(das, "et06002.fcv");
                mot[9] = ROOM_ARC_PTR(pG->pRoom, 47);
                mot[10] = GetEtcAddr(das, "et06003.fcv");
                mot[11] = GetEtcAddr(das, "et060000.seq");
                mot[12] = GetEtcAddr(das, "et060010.seq");
                mot[13] = GetEtcAddr(das, "et060020.seq");
                mot[14] = GetEtcAddr(das, "et060030.seq");
                mot[15] = GetEtcAddr(das, "et060031.seq");
                mot[16] = GetEtcAddr(das, "pl01106.fcv");
                mot[17] = GetEtcAddr(das, "pl01107.fcv");
                mot[18] = GetEtcAddr(das, "pl01108.fcv");
                mot[19] = GetEtcAddr(das, "pl01118.fcv");
                ladder->setMotion(mot);
            }
        }
    }
}

// The opening (64A0), once (Room_flg bit 0): the shop on a new round, the events r500s10 and (unless it was
// cancelled once, Room_flg bit 3) r500s03, the save point of area 172, the four Ganados of the square, the map,
// the music, and the siege clock once the sub screen is allowed again.
static void r500_Event10()
{
    Vec pos;

    SceEventStart(0);
    SceSleep(1);
    if (pG->game_cnt != 0) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_SHOP, SS_ATTR_NULL);
        SceSleep(1);
    }
    SceEventEnd(0);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r500s10.evd", 0, EvtReadFlagNone);
    if (RsfCheck(G_ROOM_ID, 3) == 0) {
        EvtMgr.EvtReadExec("event/evd/r500s03.evd", 0, EvtReadFlagNone);
    }
    SceEventEnd(0);
    FadeSetW(1, 0, 0, 0);
    SceAtExecute(172);
    ((cEmGanado*) GetEmPtrFromList(20))->setGoto(&r500_gotoPos[0], 12);
    ((cEmGanado*) GetEmPtrFromList(21))->setGoto(&r500_gotoPos[1], 12);
    ((cEmGanado*) GetEmPtrFromList(22))->setFindPL();
    ((cEmGanado*) GetEmPtrFromList(23))->setFindPL();
    SceExec(0x12, (TaskFunc) r500_startSiege, 0, 0, SCE_PRIO_DEF_2, 0);
    RsfSet(G_ROOM_ID, 0);
    pG->Room_flg[0] |= 0x800000;
    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    SubScreenOpen(SS_OPEN_MAP, SS_ATTR_EVENT);
    SceSleep(1);
    SndBgmTblSet(0x500, 1);
    SndRoomBgmStart(0, 0);
    while (!StaFlagChk(pG, STA_SSCRN_ENABLE)) {
        SceSleep(1);
    }
    pos.x = -2880.0f;
    pos.y = 1550.0f;
    pos.z = 2810.0f;
    SndCall(6, 88, &pos, 0, 0, 0);
    SndRoomStrStart(1, 0, 1);
    pG->Room_flg[0] |= 0x400000;
    SceExit();
}

// After the opening (6838): the door of the house is slammed (motion 64), then the Ganados' voices.
static void r500_startSiege()
{
    r500_setDoorObj();
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 64));
    SceSleep(80);
    SceExec(0x12, (TaskFunc) r500_callGanadoVoice, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// The doors of the house (68A0) stay open-locked until the house event (Room_flg bit 1) or Room_flg bit 2,
// then close and lock.
static void r500_DoorCk()
{
    cEmDoor* door0;
    cEmDoor* door1;

    if (!getRoomEtcDoor(2, &door0, 1)) {
        SceExit();
    }
    if (!getRoomEtcDoor(3, &door1, 1)) {
        SceExit();
    }
    while (RsfCheck(G_ROOM_ID, 1) == 0 && RsfCheck(G_ROOM_ID, 2) == 0) {
        door0->setOpenLock(0);
        door1->setOpenLock(0);
        SceSleep(1);
    }
    SceSleep(1);
    door0->setCloseLock();
    door1->setCloseLock();
    SceSleep(30);
    door0->setNormal();
    door1->setNormal();
    SceExit();
}

// The house event (69B8; areas 44 .. 49, 68 .. 70), once (Room_flg bit 1): the rack is put in front of the door,
// every handled enemy is removed, the route data changes, the movie r500_ev, eight Ganados around the house,
// the broken window, the ladders, and the areas of the doors.
static void r500_EventHouse()
{
    cEmRack* rack;
    cEmWindow* win;

    if (RsfCheck(G_ROOM_ID, 1)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 1);
    SceAtSetEnable(44, 0);
    SceAtSetEnable(45, 0);
    SceAtSetEnable(46, 0);
    SceAtSetEnable(47, 0);
    SceAtSetEnable(48, 0);
    SceAtSetEnable(49, 0);
    SceAtSetEnable(68, 0);
    SceAtSetEnable(69, 0);
    SceAtSetEnable(70, 0);
    SceAtSetEnable(138, 0);
    r500_work->emMin = 1;
    pG->Room_flg[0] &= ~0x800000;
    SceEventStart(0);
    SysFlagOn(pG, SYS_SCREEN_STOP);
    if (getRoomEtcRack(15, &rack, 1)) {
        rack->setNoSuspend(0);
        rack->pos.x = 7201.0f;
        rack->pos.z = -7280.0f;
        rack->setPos(&rack->pos);
        rack->setAng(&rack->ang);
        rack->flag &= ~0x80000000;
    }
    r500_destroyEm();
    SceSleep(2);
    pG->Rtp = ROOM_ARC_PTR(pG->pRoom, 63);
    SysFlagOff(pG, SYS_SCREEN_STOP);
    Sofdec.Initialize("movie/r500_ev.sfd", 0);
    SceSleep(1);
    r500_work->em[48].setEm(61, -1, 1, 1, 1);
    r500_work->em[49].setEm(63, -1, 1, 1, 1);
    r500_work->em[50].setEm(64, -1, 1, 1, 1);
    r500_work->em[51].setEm(65, -1, 1, 1, 1);
    r500_work->em[52].setEm(66, -1, 1, 1, 1);
    r500_work->em[53].setEm(67, -1, 1, 1, 1);
    r500_work->em[54].setEm(69, -1, 1, 1, 1);
    r500_work->em[55].setEm(70, -1, 1, 1, 1);
    if (getRoomEtcWindow(0, &win, 1)) {
        win->SetBreakModel();
    }
    if (r500_work->ladder[0] != 0) {
        r500_work->ladder[0]->setOn();
    }
    if (r500_work->ladder[1] != 0) {
        r500_work->ladder[1]->setOn();
    }
    if (r500_work->ladder[2] != 0) {
        r500_work->ladder[2]->setOn();
    }
    r500_work->house = 1;
    pPL->cCoord::matUpdate();
    CamCtrl.m_QuasiFPS.setPlayerLocation(pPL->mat, pPL->pFloor_norm);
    CamCtrl.roomInit();
    SceEventEnd(0);
    SceExec(0x12, (TaskFunc) r500_endHouseAreas, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(40, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaA_in, 0, 1);
    SceAtDataSet_exec(52, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaA_break, 0, 1);
    SceAtDataSet_exec(58, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaA_out, 0, 1);
    SceAtDataSet_exec(67, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaA_out, 0, 1);
    SceAtSetEnable(52, 0);
    SceAtSetEnable(58, 0);
    SceAtSetEnable(67, 0);
    SceAtDataSet_exec(55, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaC_in, 0, 1);
    SceAtDataSet_exec(56, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaC_break, 0, 1);
    SceAtDataSet_exec(57, SCE_LEVEL10, 0, (TaskFunc) r500_doorAreaC_break, 0, 1);
    SceAtSetEnable(56, 0);
    SceAtSetEnable(57, 0);
    SceAtSetEnable(41, 1);
    SceAtSetEnable(42, 1);
    SceAtSetEnable(53, 1);
    r500_initZone2();
    SceExec(0x12, (TaskFunc) r500_waitItemEvent, 0, 0, SCE_PRIO_DEF_2, 0);
    pG->Room_flg[0] |= 0x800000;
    SceExit();
}

// Area 33 (6F80): area 31 off, ladder 7 falls.
static void r500_downLadder()
{
    SceAtSetEnable(31, 0);
    if (r500_work->ladder[2] != 0) {
        r500_work->ladder[2]->setDowned();
    }
    SceExit();
}

// Area 31 (6FC8): area 33 off, door 2 open-locked, rack 15 breaks.
static void r500_breakRack()
{
    cEmDoor* door;
    cEmRack* rack;

    SceAtSetEnable(33, 0);
    if (!getRoomEtcDoor(2, &door, 1)) {
        SceExit();
    }
    door->setOpenLock(0);
    if (!getRoomEtcRack(15, &rack, 1)) {
        SceExit();
    }
    rack->setBreak(&rack->pos);
    SceExit();
}

// 900 frames after the house event (7050): areas 31 and 33 off.
static void r500_endHouseAreas()
{
    SceSleep(900);
    SceAtSetEnable(31, 0);
    SceAtSetEnable(33, 0);
    SceExit();
}

// Area 40 (7090): the door model; areas 52, 58, 67 on, 56, 57 off, 55 on until its door was broken (Room_flg bit 6).
static void r500_doorAreaA_in()
{
    r500_setDoorObj();
    SceAtSetEnable(52, 1);
    SceAtSetEnable(58, 1);
    SceAtSetEnable(67, 1);
    SceAtSetEnable(56, 0);
    SceAtSetEnable(57, 0);
    if (RsfCheck(G_ROOM_ID, 6) == 0) {
        SceAtSetEnable(55, 1);
    }
    SceExit();
}

// Area 53 (7128): the door model; area 54 on.
static void r500_doorAreaE_in()
{
    r500_setDoorObj();
    SceAtSetEnable(54, 1);
    SceExit();
}

// Area 55 (7158): the door model; areas 52, 58, 67 off, 56, 57 on, 40 on until its door was broken (Room_flg bit 5).
static void r500_doorAreaC_in()
{
    r500_setDoorObj();
    SceAtSetEnable(52, 0);
    SceAtSetEnable(58, 0);
    SceAtSetEnable(67, 0);
    SceAtSetEnable(56, 1);
    SceAtSetEnable(57, 1);
    if (RsfCheck(G_ROOM_ID, 5) == 0) {
        SceAtSetEnable(40, 1);
    }
    SceExit();
}

// Area 52 (71F0): door motion 58, the Ganados of area 40 (Room_flg bit 5).
static void r500_doorAreaA_break()
{
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 58));
    EmFarDelete(4, R500_EM_NUM, 1, r500_work->em);
    r500_setBreakEm(40);
    SceAtSetEnable(52, 0);
    SceAtSetEnable(58, 0);
    SceAtSetEnable(67, 0);
    RsfSet(G_ROOM_ID, 5);
    SceExit();
}

// Area 54 (7298): door motion 60, the Ganados of area 53.
static void r500_doorAreaE_break()
{
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 60));
    EmFarDelete(4, R500_EM_NUM, 1, r500_work->em);
    r500_setBreakEm(53);
    SceExit();
}

// Areas 56 and 57 (72F0): door motion 59, the Ganados of area 55 (Room_flg bit 6).
static void r500_doorAreaC_break()
{
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 59));
    EmFarDelete(4, R500_EM_NUM, 1, r500_work->em);
    r500_setBreakEm(55);
    SceAtSetEnable(56, 0);
    SceAtSetEnable(57, 0);
    RsfSet(G_ROOM_ID, 6);
    SceExit();
}

// Area 41 (7388): the door model; area 51 on.
static void r500_doorAreaB_in()
{
    r500_setDoorObj();
    SceAtSetEnable(51, 1);
    SceExit();
}

// Area 51 (73B8): door motion 56, the Ganados of area 41.
static void r500_doorAreaB_break()
{
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 56));
    EmFarDelete(4, R500_EM_NUM, 1, r500_work->em);
    r500_setBreakEm(41);
    SceExit();
}

// Area 42 (7410): the door model; area 50 on.
static void r500_doorAreaD_in()
{
    r500_setDoorObj();
    SceAtSetEnable(50, 1);
    SceExit();
}

// Area 50 (7440): door motion 57, the Ganados of area 42.
static void r500_doorAreaD_break()
{
    r500_setDoorMotion(ROOM_ARC_PTR(pG->pRoom, 57));
    EmFarDelete(4, R500_EM_NUM, 1, r500_work->em);
    r500_setBreakEm(42);
    SceExit();
}

// The Ganados that come through a broken door (7498), by its area: each walks to a point (setGoto mode 13) and
// then goes for the player; the next one only when the one before was set.
static void r500_setBreakEm(int area)
{
    Vec pos;

    switch (area) {
    case 42:
        if (!r500_setEmSub(19, 5, 0, 0, 9)) {
            break;
        }
        pos.x = 670.0f;
        pos.y = 0.0f;
        pos.z = 3868.0f;
        r500_work->em[5].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 5, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(17, 3, 0, 0, 9)) {
            break;
        }
        pos.x = 6670.0f;
        pos.y = 0.0f;
        pos.z = 2025.0f;
        r500_work->em[3].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 3, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(18, 4, 0, 0, 7)) {
            break;
        }
        pos.x = 5057.0f;
        pos.y = 0.0f;
        pos.z = 738.0f;
        r500_work->em[4].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 4, 0, SCE_PRIO_DEF_2, 0);
        break;
    case 41:
        if (!r500_setEmSub(103, 65, 0, 0, 9)) {
            break;
        }
        pos.x = -1528.0f;
        pos.y = 0.0f;
        pos.z = -12730.0f;
        r500_work->em[65].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 65, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(106, 66, 0, 0, 9)) {
            break;
        }
        pos.x = -4971.0f;
        pos.y = 0.0f;
        pos.z = 4177.0f;
        r500_work->em[66].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 66, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(116, 67, 0, 0, 7)) {
            break;
        }
        pos.x = -4971.0f;
        pos.y = 0.0f;
        pos.z = 4177.0f;
        r500_work->em[67].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 67, 0, SCE_PRIO_DEF_2, 0);
        break;
    case 55:
        if (!r500_setEmSub(98, 63, 0, 0, 9)) {
            break;
        }
        pos.x = -6021.0f;
        pos.y = 0.0f;
        pos.z = 7963.0f;
        r500_work->em[63].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 63, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(99, 64, 0, 0, 7)) {
            break;
        }
        pos.x = -6021.0f;
        pos.y = 0.0f;
        pos.z = 7963.0f;
        r500_work->em[64].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 64, 0, SCE_PRIO_DEF_2, 0);
        break;
    case 53:
        if (!r500_setEmSub(16, 2, 0, 0, 9)) {
            break;
        }
        pos.x = -12743.0f;
        pos.y = 0.0f;
        pos.z = -5781.0f;
        r500_work->em[2].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 2, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(14, 0, 0, 0, 9)) {
            break;
        }
        pos.x = -11696.0f;
        pos.y = 0.0f;
        pos.z = 2453.0f;
        r500_work->em[0].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 0, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(15, 1, 0, 0, 7)) {
            break;
        }
        pos.x = -11696.0f;
        pos.y = 0.0f;
        pos.z = 2453.0f;
        r500_work->em[1].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 1, 0, SCE_PRIO_DEF_2, 0);
        break;
    case 40:
        if (!r500_setEmSub(81, 59, 0, 0, 9)) {
            break;
        }
        pos.x = -1274.0f;
        pos.y = 0.0f;
        pos.z = -2943.0f;
        r500_work->em[59].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 59, 0, SCE_PRIO_DEF_2, 0);
        if (!r500_setEmSub(82, 60, 0, 0, 7)) {
            break;
        }
        pos.x = -1274.0f;
        pos.y = 0.0f;
        pos.z = -2943.0f;
        r500_work->em[60].setGoto(&pos, 13);
        SceExec(0x12, (TaskFunc) r500_gotoPlayer, (void*) 60, 0, SCE_PRIO_DEF_2, 0);
        break;
    }
}

// Task of a Ganado that came through a door (7A98): once its walk is over it finds the player and goes for him.
static void r500_gotoPlayer(int slot)
{
    cEm* em;

    if (!r500_work->em[slot].isAlive()) {
        SceExit();
    }
    em = r500_work->em[slot].getPtr();
    if (em == 0) {
        SceExit();
    }
    for (;;) {
        if (!r500_work->em[slot].isAlive()) {
            SceExit();
        }
        if (((cEmGanado*) em)->ckGoto() == 0) {
            break;
        }
        SceSleep(1);
    }
    r500_work->em[slot].setFindPL();
    r500_work->em[slot].setGoto(&pPL->pos, 11);
    SceExit();
}

// Sets list entry `list` into handle `slot` (7BC0) while fewer than `limit` Ganados live; with a zone counter:
// only while it is under `max` and the entry is not set already. 1 when set.
static int r500_setEmSub(int list, int slot, u32* cnt, u32 max, u32 limit)
{
    cEm* em;

    if (cnt != 0) {
        if (!(*cnt < max)) {
            return 0;
        }
        if (pG->Em_list[list].be_flag & 2) {
            return 0;
        }
    }
    if (!((u32) SceCountEmAlive(0x10, 0x20) < limit)) {
        return 0;
    }
    em = EmSetEvent(&pG->Em_list[list]);
    if (em == 0) {
        return 0;
    }
    em->emset_no = list;
    r500_work->em[slot].setPtr(em, 1);
    if (cnt != 0) {
        if (RsfCheck(G_ROOM_ID, 1)) {
            r500_work->setNum++;
        }
        (*cnt)++;
    }
    return 1;
}

// Zone of Room_flg[2] bit 6 (7CF0).
static void r500_setZone0()
{
    r500_setEmSub(25, 13, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(26, 14, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(27, 15, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(30, 16, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(31, 17, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(32, 18, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
    r500_setEmSub(33, 19, &r500_work->zone[0].cnt, r500_work->zone[0].max, 7);
}

// Zone of Room_flg[2] bit 7 (7DD8).
static void r500_setZone1()
{
    r500_setEmSub(34, 20, &r500_work->zone[1].cnt, r500_work->zone[1].max, 7);
    r500_setEmSub(35, 21, &r500_work->zone[1].cnt, r500_work->zone[1].max, 7);
    r500_setEmSub(36, 22, &r500_work->zone[1].cnt, r500_work->zone[1].max, 7);
    r500_setEmSub(37, 23, &r500_work->zone[1].cnt, r500_work->zone[1].max, 7);
}

// Zone of Room_flg[2] bit 8 (7E68).
static void r500_setZone2()
{
    r500_setEmSub(38, 24, &r500_work->zone[2].cnt, r500_work->zone[2].max, 7);
    r500_setEmSub(39, 25, &r500_work->zone[2].cnt, r500_work->zone[2].max, 7);
    r500_setEmSub(40, 26, &r500_work->zone[2].cnt, r500_work->zone[2].max, 7);
    r500_setEmSub(41, 27, &r500_work->zone[2].cnt, r500_work->zone[2].max, 7);
    r500_setEmSub(42, 28, &r500_work->zone[2].cnt, r500_work->zone[2].max, 7);
}

// Zone of Room_flg[2] bit 9 (7F18).
static void r500_setZone3()
{
    r500_setEmSub(43, 29, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(44, 30, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(46, 31, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(47, 32, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(48, 33, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(49, 34, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
    r500_setEmSub(50, 35, &r500_work->zone[3].cnt, r500_work->zone[3].max, 7);
}

// Zone of Room_flg[2] bit 10 (8000).
static void r500_setZone4()
{
    r500_setEmSub(54, 36, &r500_work->zone[4].cnt, r500_work->zone[4].max, 7);
    r500_setEmSub(55, 37, &r500_work->zone[4].cnt, r500_work->zone[4].max, 7);
    r500_setEmSub(56, 38, &r500_work->zone[4].cnt, r500_work->zone[4].max, 7);
    r500_setEmSub(57, 39, &r500_work->zone[4].cnt, r500_work->zone[4].max, 7);
}

// Zone of Room_flg[2] bit 11 (8090).
static void r500_setZone5()
{
    r500_setEmSub(58, 40, &r500_work->zone[5].cnt, r500_work->zone[5].max, 7);
    r500_setEmSub(59, 41, &r500_work->zone[5].cnt, r500_work->zone[5].max, 7);
    r500_setEmSub(60, 42, &r500_work->zone[5].cnt, r500_work->zone[5].max, 7);
    r500_setEmSub(62, 43, &r500_work->zone[5].cnt, r500_work->zone[5].max, 7);
}

// Zone of Room_flg[2] bit 12 (8120).
static void r500_setZone6()
{
    r500_setEmSub(71, 44, &r500_work->zone[6].cnt, r500_work->zone[6].max, 7);
    r500_setEmSub(72, 45, &r500_work->zone[6].cnt, r500_work->zone[6].max, 7);
    r500_setEmSub(73, 46, &r500_work->zone[6].cnt, r500_work->zone[6].max, 7);
    r500_setEmSub(74, 47, &r500_work->zone[6].cnt, r500_work->zone[6].max, 7);
}

// The zone limits before the house event (81B0). The counter of zone 6 is not cleared (as the PS2's).
static void r500_initZone()
{
    r500_work->zone[0].max = 5;
    r500_work->zone[1].max = 2;
    r500_work->zone[2].max = 3;
    r500_work->zone[3].max = 4;
    r500_work->zone[4].max = 2;
    r500_work->zone[5].max = 3;
    r500_work->zone[6].max = 2;
    r500_work->zone[0].cnt = 0;
    r500_work->zone[1].cnt = 0;
    r500_work->zone[2].cnt = 0;
    r500_work->zone[3].cnt = 0;
    r500_work->zone[4].cnt = 0;
    r500_work->zone[5].cnt = 0;
}

// The zone limits after the house event (8230).
static void r500_initZone2()
{
    r500_work->zone[0].max = 10;
    r500_work->zone[1].max = 4;
    r500_work->zone[2].max = 6;
    r500_work->zone[3].max = 8;
    r500_work->zone[4].max = 3;
    r500_work->zone[5].max = 4;
    r500_work->zone[6].max = 3;
    r500_work->zone[0].cnt = 0;
    r500_work->zone[1].cnt = 0;
    r500_work->zone[2].cnt = 0;
    r500_work->zone[3].cnt = 0;
    r500_work->zone[4].cnt = 0;
    r500_work->zone[5].cnt = 0;
}

// Every 300 frames (82B8): the handled enemies that may be reset are removed and their list entries freed.
static void r500_resetEm()
{
    int i;

    for (i = 0; i < R500_EM_NUM; i++) {
        if (r500_work->em[i].isAlive() == 1 && r500_work->em[i].ckResetEnable()) {
            pG->Em_list[r500_work->em[i].getPtr()->emset_no].be_flag &= ~2;
            r500_work->em[i].destroy();
        }
    }
}

// The door model of the house (8398): a scenery object made of four models, not shown until a motion is set.
static void r500_setDoorObj()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    cModelInfo* mi;

    if (r500_work->obj != 0) {
        ObjMgr.destroy(r500_work->obj);
        r500_work->obj = 0;
    }
    r500_work->obj = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 51), ROOM_ARC_PTR(pG->pRoom, 52), &pos, &ang, 16, 1);
    mi = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 53), ROOM_ARC_PTR(pG->pRoom, 52));
    if (mi != 0) {
        r500_work->obj->addModel(mi);
    }
    mi = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 54), ROOM_ARC_PTR(pG->pRoom, 52));
    if (mi != 0) {
        r500_work->obj->addModel(mi);
    }
    mi = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 55), ROOM_ARC_PTR(pG->pRoom, 52));
    if (mi != 0) {
        r500_work->obj->addModel(mi);
    }
    r500_work->obj->be_flag |= 0x1000;
    r500_work->obj->LightInfo.EnableMask = 4;
    r500_work->obj->be_flag |= 0x10;
    r500_work->obj->be_flag &= ~2;
}

// Shows the door model with motion `mot` (8538) and starts the task that removes it at the motion's end.
static void r500_setDoorMotion(void* mot)
{
    if (r500_work->obj == 0) {
        SceExit();
    }
    r500_work->obj->be_flag |= 2;
    r500_work->obj->motionSet(mot, 0, 0, 1, 0);
    SceExec(0x12, (TaskFunc) r500_checkDoorMotion, 0, 0, SCE_PRIO_DEF_2, 0);
}

// Task (85C8): the door model is destroyed when its motion ends.
static void r500_checkDoorMotion()
{
    for (;;) {
        if (r500_work->obj == 0) {
            SceExit();
        }
        if (MotionGetState(r500_work->obj) != 0) {
            break;
        }
        SceSleep(1);
    }
    ObjMgr.destroy(r500_work->obj);
    r500_work->obj = 0;
    SceExit();
}

// Areas 58 and 67 (8648): the player left the door of area 40: its areas off, area 40 on, the door model removed.
static void r500_doorAreaA_out()
{
    if (r500_work->obj == 0) {
        SceExit();
    }
    SceAtSetEnable(52, 0);
    SceAtSetEnable(58, 0);
    SceAtSetEnable(67, 0);
    SceAtSetEnable(40, 1);
    ObjMgr.destroy(r500_work->obj);
    r500_work->obj = 0;
    SceExit();
}

// Area 0 (86D8): the door is barred, knock SE and message 0.
static void r500_DoorDontOpen100()
{
    SndCall(6, 38, 0, 0, 0, 0);
    SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 2 (8748): the door is barred, knock SE and message 0.
static void r500_DoorDontOpen103()
{
    SndCall(6, 41, 0, 0, 0, 0);
    SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 1 (87B8): the locked door, knock SE and message 2.
static void r500_DoorDontOpen3()
{
    SndCall(6, 39, 0, 0, 0, 0);
    SceMesSet(2, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// The player used the key (item 59) on the iron door (8828): SE, message 20, the key flag, area 25 is the door again.
static void r500_checkDoor102KeyUse()
{
    while (ItemMgr.check(59) != 1) {
        SceSleep(1);
    }
    SndCall(6, 37, 0, 0, 0, 0);
    SceMesSet(20, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SwKeyOn(R500_KYF_IRON_DOOR);
    SceAtDataReset(25);
    SceExit();
}

// Area 25 (88F8), the locked iron door: the up-cut message, or the key through the sub screen.
static void r500_checkDoor102()
{
    SceUpCut(1, 14, 40, UP_CUT_ATTR_CUT_FIX);
    if (ItemMgr.num(59) == 0) {
        CamCtrl.Comeback(0);
    } else {
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    SceExit();
}

// Area 32 (8960): its own action.
static void r500_execArea32()
{
    SceAtExecute(32);
    SceExit();
}

// The handles of the enemies that are in the room from the start (8988).
static void r500_setEmPtr()
{
    SceSleep(1);
    r500_work->em[6].setPtr(20, -1, 1);
    r500_work->em[7].setPtr(21, -1, 1);
    r500_work->em[8].setPtr(22, -1, 1);
    r500_work->em[9].setPtr(23, -1, 1);
    r500_work->em[10].setPtr(24, -1, 1);
    r500_work->em[12].setPtr(29, -1, 1);
    r500_work->em[56].setPtr(75, -1, 1);
    SceExit();
}

// Area 138 (8A60): message 4.
static void r500_mesArea138()
{
    SceMesSet(4, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// The shouting point of the zone the player stands in (8AB8); 0 when in none.
static int r500_getVoicePos(Vec* pos)
{
    if (pG->Room_flg[2] & 0x2000000) {
        *pos = r500_voicePos[0];
        return 1;
    }
    if (pG->Room_flg[2] & 0x1000000) {
        *pos = r500_voicePos[1];
        return 1;
    }
    if (pG->Room_flg[2] & 0x800000) {
        *pos = r500_voicePos[2];
        return 1;
    }
    if (pG->Room_flg[2] & 0x400000) {
        *pos = r500_voicePos[3];
        return 1;
    }
    if (pG->Room_flg[2] & 0x200000) {
        *pos = r500_voicePos[4];
        return 1;
    }
    if (pG->Room_flg[2] & 0x100000) {
        *pos = r500_voicePos[5];
        return 1;
    }
    if (pG->Room_flg[2] & 0x80000) {
        *pos = r500_voicePos[6];
        return 1;
    }
    return 0;
}

// Task (8CB8): random Ganado voices from the zone's point: SE 10 while the door model is away, and after the
// house event (Room_flg bit 1) SE 8 one time in three, never twice in a row.
static void r500_callGanadoVoice()
{
    Vec pos;
    int called = 0;
    int n;
    u8 r;
    u8 t;

    SceSleep((u8) ((u32) Rnd() % 100) + 10);
    for (;;) {
        if (RsfCheck(G_ROOM_ID, 1)) {
            r = (u32) Rnd() % 3;
            t = (u32) Rnd() % 10;
            if (r == 1) {
                if (r500_getVoicePos(&pos) == 1) {
                    SndCall(6, 8, &pos, 0, 0, 0);
                    SceSleep(t + 5);
                    called = 1;
                }
            }
        }
        for (n = Rnd() & 3; n != 0; n--) {
            if (r500_work->obj == 0) {
                if (r500_getVoicePos(&pos) == 1) {
                    SndCall(6, 10, &pos, 0, 0, 0);
                }
            }
            SceSleep((u8) ((u32) Rnd() % 10) + 5);
        }
        if (RsfCheck(G_ROOM_ID, 1)) {
            r = (u32) Rnd() % 3;
            t = (u32) Rnd() % 10;
            if (r == 1 && called == 0) {
                if (r500_getVoicePos(&pos) == 1) {
                    SndCall(6, 8, &pos, 0, 0, 0);
                    SceSleep(t + 5);
                }
            }
            called = 0;
        }
        SceSleep((u8) ((u32) Rnd() % 80) + 10);
    }
}

// A flame bottle (8F18; obj 0x01) thrown from `from` to a random point of area 21 around `to`.
static void r500_setFlameBottle(Vec* from, Vec* to)
{
    Vec dir;
    cObj* obj;

    AreaGetInsidePos(to, &SceAtPtr(21)->area);
    CalcParabolaVector(&dir, from, to, 2000.0f);
    Vec zeroVec = {0.0f, 0.0f, 0.0f};
    obj = SetObj01(ROOM_ARC_PTR(pG->pRoom, 37), ROOM_ARC_PTR(pG->pRoom, 38), from, &zeroVec, &dir, 20.0f, 50.0f, 210, 5);
    Obj01SetEst(obj, 1, 18, 2, 1, 17, 0, 20, 0, 0);
    EstSet(obj, -1, 0, 0, EFF_ROOM, 16, 0, ESP_CORE_KIND_NONE, obj, 0);
}

// Task (9020): while a Ganado lives, a flame bottle every 150 frames once the player has stayed 600 frames on
// the tower (area 24).
static void r500_checkTowerBesieged()
{
    int cnt = 0;

    for (;;) {
        if (SceCountEmAlive(0x10, 0x20) != 0) {
            if (SceAtHitCheck(24)) {
                cnt++;
                if (cnt >= 600 && cnt % 150 == 0) {
                    Vec from = {15307.0f, 2800.0f, -1931.0f};
                    Vec to = {17394.0f, 10800.0f, -4968.0f};

                    r500_setFlameBottle(&from, &to);
                }
            } else {
                cnt = 0;
            }
        }
        SceSleep(1);
    }
}

// Task after the house event (9128): the item event comes after 1800 frames (900 when the siege has lasted more
// than 3629 frames), or as soon as six zone enemies were set.
static void r500_waitItemEvent()
{
    int t = r500_work->time > 3629 ? 900 : 1800;

    while (t != 0 && r500_work->setNum < 6) {
        t--;
        SceSleep(1);
    }
    SceExec(0x12, (TaskFunc) r500_itemEvent, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// The item event (91D8): area 148 on, enemy 78 and the item's model stay awake, the item's effect, camera cut 27
// (can be cancelled).
static void r500_itemEvent()
{
    cEm* em;
    cModel* m;

    while (SceCheckEventStart() == 0) {
        SceSleep(1);
    }
    SceAtSetEnable(148, 1);
    em = setEm(78, -1, 1, 1, 1);
    if (em != 0) {
        em->setNoSuspend(1);
        em->Motion.Mot_flag &= ~0x02000000;
    }
    m = SceAtItemModelPtr(148);
    if (m != 0) {
        m->setNoSuspend(1);
        r500_work->effKind = EspPullCoreKind();
        EstSet(m, -1, 0, 0, EFF_CORE, 45, 0xC01, r500_work->effKind, 0, 0);
    }
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r500_itemEvent_cancel, 0, -1, 1);
    CamCtrl.CutCall(27);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r500_itemEvent_end();
}

// Cancel of the item event (9350).
static void r500_itemEvent_cancel()
{
    r500_itemEvent_end();
}

// End of the item event (9370): enemy 78 and the item may suspend again, the effect is removed, area 28 on.
static void r500_itemEvent_end()
{
    cEm* em;
    cModel* m;

    em = GetEmPtrFromList(78);
    if (em != 0) {
        em->setNoSuspend(0);
    }
    m = SceAtItemModelPtr(148);
    if (m != 0) {
        m->setNoSuspend(0);
        EffectEspDelete(0, r500_work->effKind, 0, 0);
        EffectEspgenDelete(0, r500_work->effKind, 0);
        EffectEfmDelete(0, r500_work->effKind, 0);
    }
    SceAtSetEnable(28, 1);
    SceEventEnd(0);
    CamCtrl.Comeback(0);
    SceExit();
}

// Event callback "evt_r600s03_func" (9458): black at the end of the event.
static void Evt_R600S03_Func(Event* e, u32)
{
    if (e->GetFuncType() == 2) {
        FadeSetW(1, 0, 0, 0);
    }
}

// Event callback "evt_r600s10_func" (94D0): cancelled: Room_flg bit 3 (r500s03 is skipped).
static void Evt_R600S10_Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 3:
        RsfSet(G_ROOM_ID, 3);
        break;
    }
}

// Every handled enemy is removed and its list entry freed (9528; the PS2 call passes 16, 32, which it ignores).
static void r500_destroyEm()
{
    int i;

    for (i = 0; i < R500_EM_NUM; i++) {
        if (r500_work->em[i].isAlive() == 1) {
            pG->Em_list[r500_work->em[i].getPtr()->emset_no].be_flag &= ~2;
            r500_work->em[i].destroy();
        }
    }
}
