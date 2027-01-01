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
#include "obj13.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "emdoor.h"
#include "emwindow.h"
#include "embarrel.h"
#include "player.h"
#include "pl_sub.h"
#include "pl_wep.h"
#include "motion.h"
#include "cam_ctrl.h"
#include "snd.h"
#include "est.h"
#include "esp.h"
#include "fade.h"
#include "etc_model.h"
#include "room_data.h"
#include "game.h"
#include "sscrn.h"
#include "read.h"
#include "model.h"
#include "rnd.h"
#include "mes.h"

// Room 5-18, Separate Ways chapter 4 start: the island landing site (r320's map). Written from the PS2's
// st5_0.rel (R518Init 2DAB8): the mission start screen and the r518s00 event, the enemy appearance areas
// 5 / 6 / 7 / 8 / 10 / 11 / 12, the three levers with their two gates, the cable slide, the falling drum,
// the last waves and the tower door.

// PS2-only, not written yet:
void sw_AdaMissionStartRead(void* p);                // read__15AdaMissionStart
void sw_AdaMissionStartInit(void* p, int chapter);   // init__15AdaMissionStart10CHAPTER_NO
int sw_AdaMissionStartMove(void* p);                 // move__15AdaMissionStart
void sw_AdaMissionStartQuit(void* p);                // quit__15AdaMissionStart
void sw_AdaMissionStartDump(void* p);                // dump__15AdaMissionStart

// The em_wrap part of st5_0.rel (lift_st5_0/misc.c 1F30 / 1FF0), written in another file:
extern void EmSetSub(int wrapNo, int listNo, u32 mode, cEmWrap* wrap);    // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap
extern int EmFarDelete(int max, int wrapNum, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

struct R518Work {
    cEmWrap boss;           // 0x000  list 0x83 (area 8)
    cEmWrap x0C;            // 0x00C  never used
    cEmWrap emG;            // 0x018  list 0x84 (area 12)
    cEmWrap emF;            // 0x024  list 0x85 (area 11)
    cEmWrap sub[10];        // 0x030  the EmSetSub enemies
    cEmWrap wave[15];       // 0x0A8  the last waves: 4 at once, then 11 one by one
    cObj* smd;              // 0x15C  the cable's model
    u32 x160;
    s16 waveCnt;            // 0x164  wave enemies added so far (0..11)
    u16 waveMask;           // 0x166  wave[] slots in use
    f32 dramSpd;            // 0x168  fall speed of drum 35
    u32 se[4];              // 0x16C  SndCall handles of the two gates closing
    void* start;            // 0x17C  AdaMissionStart (16 bytes)
};

static R518Work* r518_work;

// Lever turn acceleration per frame (3C570).
static f32 r518_revaAccel = 0.008f;

// ? PS2 (pG + 0x8220) + 16: the word after Key_flg[1], the PS2's third key word (masks 0x400 the tower door,
// 0x200 gate 1, 0x80 gate 2 = PS2 key bits 85, 86, 88). Our GLOBAL has two key words (KYF_MAX 54) and the
// word after them is Frame_cnt, so the three bits are kept here until GLOBAL gets the third word.
static u32 r518_key_flg2;

static void r518_setLadderMotion(int no);
static void r518_atInit();
static void r518_scrDelete();
static void r518_scrSet();
static void r518_slideMove();
static void r518_revaCommonMove(cObj* obj, f32 from, f32 to);
static void r518_revaBDown();
static void r518_revaCDown();
static void r518_switch1Move();
static void r518_switch2Move();
static void r518_switch3Move();
static void r518_gate1Open(int no);
static void r518_gate1Close();
static void r518_gate2Open(int no);
static void r518_gate2Close();
static void r518_doorOpen();
static void r518_doorOpened();
static void r518_missionStart();
static void r518_appearA_exit();
static void r518_appearA();
static void r518_appearB();
static void r518_appearC();
static void r518_appearD_exit();
static void r518_appearD();
static void r518_emLastSet();
static void r518_gateEvent_exit();
static void r518_gateEvent();
static void r518_appearF_exit();
static void r518_appearF();
static void r518_appearG_exit();
static void r518_appearG();
static void r518_waveCheck();
static void r518_waveSet(int no);
static void r518_dramFall();
static void r518_lastMes();

// The PS2's cEmWrap::setRno stores the four routine bytes; ours takes two.
static inline void r518_setRno(cEmWrap* w, u8 r0, u8 r1, u8 r2, u8 r3)
{
    if (w->isAlive() == 1) {
        w->pEm->setRno(r0, r1, r2, r3);
    } else {
        w->setRno(r0, r1);
    }
}

// Room init (2DAB8).
void R518Init()
{
    cEmWindow* win;
    cEmBarrel* dram;
    u32 i;

    r518_work = (R518Work*) MEM_CALLOC(sizeof(R518Work), 1, 0xd);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        r518_work->start = operator new(16);
        sw_AdaMissionStartRead(r518_work->start);
    }
    DbgFlagOn(pG, DBG_WARN_LEVEL_LOW);
    r518_atInit();
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceExec(0x12, (TaskFunc) r518_missionStart, 0, 0, SCE_PRIO_DEF_2, 0);
    } else {
        SndBgmTblSet(0x518, 1);
        SndRoomBgmStart(0, 0);
    }
    if (RsfCheck(G_ROOM_ID, 4) == 0) {
        EmSetSub(0, 0x28, 0, r518_work->sub);
    }
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        SceAtDataSet_exec(5, SCE_LEVEL10, 0, (TaskFunc) r518_appearA, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtDataSet_exec(6, SCE_LEVEL10, 0, (TaskFunc) r518_appearB, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 3) == 0) {
        SceAtDataSet_exec(7, SCE_LEVEL10, 0, (TaskFunc) r518_appearC, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 4) == 0) {
        SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r518_appearD, 0, 1);
        SeAtSetOnOff(3, 0);
    }
    if (RsfCheck(G_ROOM_ID, 6) == 0) {
        SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r518_gateEvent, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        SceAtDataSet_exec(0xB, SCE_LEVEL10, 0, (TaskFunc) r518_appearF, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 8) == 0) {
        SceAtDataSet_exec(0xC, SCE_LEVEL10, 0, (TaskFunc) r518_appearG, 0, 1);
    }
    if (getRoomEtcWindow(0x1E, &win, 1)) {
        win->SetBreakModel();
        win->be_flag &= ~2;
    }
    SmdSetTrans(0x25, 0);
    SmdSetTrans(0x27, 0);
    r518_scrDelete();
    SmdSetTrans(0x1F, 0);
    SmdSetTrans(0x15, 0);
    SceAtSetEnable(0x12, 0);
    SceAtSetEnable(0x26, 1);
    SmdSetTrans(0x21, 0);
    SmdSetTrans(9, 0);
    SmdSetTrans(0x10, 0);
    SmdSetTrans(0x16, 0);
    SceAtSetEnable(0x28, 1);
    SmdSetTrans(0x17, 0);
    SceAtSetEnable(0x29, 1);
    SmdGetObjPtr(0x2E)->be_flag |= 0x20;
    SmdGetObjPtr(0x2F)->be_flag |= 0x20;
    SmdGetObjPtr(0x30)->be_flag |= 0x20;
    if (RsfCheck(G_ROOM_ID, 11) == 0) {
        SceAtDataSet_exec(0x1B, SCE_LEVEL10, 0, (TaskFunc) r518_switch1Move, 0, 1);
        EstSet(0, -1, 0, 0, EFF_ROOM, 7, 1, ESP_CORE_KIND_ROOM01, 0, 0);
    } else if (RsfCheck(G_ROOM_ID, 6) == 0) {
        SmdGetObjPtr(0x2E)->pList->ang.z = -1.24f;
        EstSet(0, -1, 0, 0, EFF_ROOM, 8, 1, ESP_CORE_KIND_ROOM01, 0, 0);
        r518_gate1Open(1);
    }
    if (RsfCheck(G_ROOM_ID, 12) == 0) {
        SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r518_switch2Move, 0, 1);
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xA, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    if (RsfCheck(G_ROOM_ID, 13) == 0) {
        SceAtDataSet_exec(0x1D, SCE_LEVEL10, 0, (TaskFunc) r518_switch3Move, 0, 1);
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xC, 1, ESP_CORE_KIND_ROOM03, 0, 0);
    SmdGetObjPtr(0x2F)->pList->ang.z = -1.24f;
    SmdGetObjPtr(0x30)->pList->ang.z = -1.24f;
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xA, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xC, 1, ESP_CORE_KIND_ROOM03, 0, 0);
    r518_gate2Open(1);
    SceAtDataSet_exec(0x1E, SCE_LEVEL10, 0, (TaskFunc) r518_slideMove, 0, 1);
    if (RsfCheck(G_ROOM_ID, 15) == 0) {
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x13, 1, ESP_CORE_KIND_ROOM04, 0, 0);
    } else {
        r518_doorOpened();
    }
    r518_scrDelete();
    if (pG->pl_type == 2) {
        Vec smdPos = {0.0f, 0.0f, 0.0f};
        Vec smdRot = {0.0f, 0.0f, 0.0f};

        r518_work->smd = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x24), &smdPos, &smdRot, 0x10, 1);
        r518_work->smd->LightInfo.EnableMask = 4;
        r518_work->smd->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x25), 0xA, 0, 1, 0);
        r518_work->smd->Motion.Seq_speed = 0.0f;
        r518_work->smd->be_flag |= 0x1000;
    }
    SmdSetTrans(0x22, 0);
    for (i = 0; i < 0x40; i++) {
        if (getRoomEtcDram(i, &dram, 0)) {
            dram->atari.m_flag &= ~0x200;
        }
    }
    if (RsfCheck(G_ROOM_ID, 11)) {
        r518_scrSet();
        SceAtSetEnable(0x31, 0);
    }
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r518_lastMes, 0, 1);
    if (pG->room_id_prev != 0x519 && RsfCheck(G_ROOM_ID, 14) && SysFlagChk(pG, SYS_CONTINUE)) {
        cPlayer* pl = pPL;
        Vec v;

        v.x = 82984.0f;
        v.y = 10468.0f;
        v.z = 5357.0f;
        pl->setPos(&v);
        v.x = 0.0f;
        v.y = -2.28f;
        v.z = 0.0f;
        pl->setAng(&v);
        r518_scrSet();
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x16, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        SeAtSetOnOff(3, 1);
        SceAtSetEnable(0xD, 1);
        SceAtSetEnable(0xE, 1);
        SceAtSetEnable(0x13, 1);
        setEm(0x40, -1, 1, 1, 1);
        setEm(0x41, -1, 1, 1, 1);
        setEm(0x42, -1, 1, 1, 1);
        setEm(0x61, -1, 1, 1, 1);
    }
    r518_setLadderMotion(5);
    r518_setLadderMotion(0x1D);
}

void R518Main()
{
}

// Ada's climb motions on etc ladder `no` (2E548).
static void r518_setLadderMotion(int no)
{
    cObjLadder* ladder;
    void* das;

    if (getRoomEtcLadder(no, &ladder, 1)) {
        if (pG->pl_type == 2) {
            if (EtcGetDasAddr(ETC_HASIGO00, &das)) {
                void* mot[20];

                mot[0] = ROOM_ARC_PTR(pG->pRoom, 0x26);
                mot[1] = ROOM_ARC_PTR(pG->pRoom, 0x27);
                mot[2] = ROOM_ARC_PTR(pG->pRoom, 0x28);
                mot[3] = ROOM_ARC_PTR(pG->pRoom, 0x29);
                mot[4] = ROOM_ARC_PTR(pG->pRoom, 0x2A);
                mot[5] = ROOM_ARC_PTR(pG->pRoom, 0x2B);
                mot[6] = GetEtcAddr(das, "et06000.fcv");
                mot[7] = GetEtcAddr(das, "et06001.fcv");
                mot[8] = GetEtcAddr(das, "et06002.fcv");
                mot[9] = ROOM_ARC_PTR(pG->pRoom, 0x2C);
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

// The areas that start disabled, drum 35 parked out of the way, door 2 set open (2E728).
static void r518_atInit()
{
    cEmBarrel* dram;
    cEmDoor* door;
    Vec pos;

    SceAtSetEnable(0x18, 0);
    SceAtSetEnable(0x19, 0);
    SceAtSetEnable(0x1A, 0);
    SceAtSetEnable(0x24, 0);
    SceAtSetEnable(0x2D, 0);
    SceAtSetEnable(0x36, 0);
    SceAtSetEnable(0xD, 0);
    SceAtSetEnable(0xE, 0);
    SceAtSetEnable(0x13, 0);
    if (RsfCheck(G_ROOM_ID, 6)) {
        SceAtSetEnable(0xA, 0);
        SceAtSetEnable(0x27, 0);
    }
    if (getRoomEtcDram(0x23, &dram, 1)) {
        dram->hp = 0;
        dram->be_flag &= ~2;
        dram->atari.m_flag &= ~0x300;
        dram->pos.x = 73000.0f;
        dram->be_flag |= 0x10000000;
    }
    SceAtSetEnable(0xF, 0);
    SceAtSetEnable(0x10, 0);
    pos.x = 72593.0f;
    pos.y = 9390.0f;
    pos.z = 7073.0f;
    getRoomEtcDoor(2, &door, 1);
    if (door) {
        door->setOpen(&pos, 0, 1, 0);
    }
}

// Hide the scroll objects 0x16 / 0x17 / 0x18 and the yard props 0x12 / 0x32 / 0x33 (2E8E8).
static void r518_scrDelete()
{
    SmdSetTrans(0x16, 0);
    SmdSetTrans(0x17, 0);
    SmdSetTrans(0x18, 0);
    SmdSetTrans(0x12, 0);
    SmdSetTrans(0x32, 0);
    SmdSetTrans(0x33, 0);
}

// Show the yard props 0x12 / 0x32 / 0x33 (2E948).
static void r518_scrSet()
{
    SmdSetTrans(0x12, 1);
    SmdSetTrans(0x32, 1);
    SmdSetTrans(0x33, 1);
}

// The player slides down the cable to the yard (2E980, area 30).
static void r518_slideMove()
{
    cPlayer* pl = pPL;
    Vec v;
    u32 frames;
    u32 i;

    pl->beginAction();
    pPL->atari.offSca();
    pPL->atari.offOba();
    pPL->atari.setPriority(1);
    pPL->dmg.set(0, 0x80);
    pl->be_flag &= ~0x10;
    pl->setRightHand(1);
    pl->Wep->setTrans(0, 0);
    PlSetHand(1, 0);
    v.x = 58241.0f;
    v.y = 16680.2f;
    v.z = -11855.78f;
    pPL->setPos(&v);
    v.x = 0.0f;
    v.y = -0.1865321f;
    v.z = 0.0f;
    pPL->setAng(&v);
    pPL->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x22), 0, 0, 0x201, 0);
    r518_work->smd->setNoSuspend(0);
    r518_work->smd->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x25), 0xA, 0, 1, 0);
    r518_work->smd->Motion.Seq_speed = 1.0f;
    SndCall(6, 0x18, 0, 0, 0, 0);
    frames = (u32) MotionGetMaxFrame(&pPL->Motion);
    for (i = 0; i < frames; i++) {
        if (i > 0x3C && i < frames - 0x1E) {
            PlWepHitCheck2(0, &pPL->pos, &pPL->pos, 0x13, 2, 1500.0f);
        }
        SceSleep(1);
        if (i == 0x50) {
            SndCall(6, 0x19, 0, 0, 0, 0);
        }
        if (i == 0x66) {
            SndCall(5, 0x14, 0, 0, 0, 0);
        }
    }
    PlSetHand(0, 0);
    pl->setRightHand(1);
    pl->Wep->setTrans(1, 0);
    pl->endAction(5);
    pPL->dmg.clear();
    pPL->atari.onSca();
    pPL->atari.onOba();
    pPL->atari.setPriority(0);
    pl->be_flag |= 0x10;
    r518_work->smd->setNoSuspend(1);
    SceExit();
}

// A lever swings from `from` to `to` rad, accelerating (2ED08).
static void r518_revaCommonMove(cObj* obj, f32 from, f32 to)
{
    f32 spd = 0.0f;
    f32* rz;
    f32 accel;
    int up;

    obj->be_flag |= 0x20;
    SndCall(6, 0xF, &obj->pos, 0, 0, 0);
    rz = &obj->pList->ang.z;
    accel = r518_revaAccel;
    for (;;) {
        if (from < to) {
            *rz += spd;
            up = 1;
        } else {
            *rz -= spd;
            up = 0;
        }
        if (0.0f <= spd) {
            if (up) {
                if (*rz < to) {
                    spd += accel * 1.85f;
                } else {
                    *rz = to;
                    break;
                }
            } else {
                if (to < *rz) {
                    spd += accel * 1.85f;
                } else {
                    *rz = to;
                    break;
                }
            }
        }
        SceSleep(1);
    }
}

// Lever B (object 0x2F) swings back (2EE38).
static void r518_revaBDown()
{
    r518_revaCommonMove(SmdGetObjPtr(0x2F), -1.24f, -0.59f);
    SceExit();
}

// Lever C (object 0x30) swings back (2EE80).
static void r518_revaCDown()
{
    r518_revaCommonMove(SmdGetObjPtr(0x30), -1.24f, -0.59f);
    SceExit();
}

// Lever 1 (2EEC8, area 27): gate 1 opens.
static void r518_switch1Move()
{
    RsfSet(G_ROOM_ID, 11);
    SceEventStart(1);
    CamCtrl.CutCall(0x12);
    r518_revaCommonMove(SmdGetObjPtr(0x2E), -0.59f, -1.24f);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM01, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM01, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM01, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 8, 1, ESP_CORE_KIND_ROOM01, 0, 0);
    SndCall(6, 0x14, 0, 0, 0, 0);
    SceSleep(0xF);
    r518_gate1Open(0);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Lever 2 (2EFF8, area 28): gate 2 opens once lever 3 is pulled too.
static void r518_switch2Move()
{
    RsfSet(G_ROOM_ID, 12);
    SceEventStart(1);
    CamCtrl.CutCall(0x13);
    r518_revaCommonMove(SmdGetObjPtr(0x2F), -0.59f, -1.24f);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM02, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM02, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM02, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xA, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    SndCall(6, 0x14, 0, 0, 0, 0);
    SceSleep(0xF);
    if (RsfCheck(G_ROOM_ID, 13)) {
        r518_gate2Open(0);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Lever 3 (2F158, area 29).
static void r518_switch3Move()
{
    RsfSet(G_ROOM_ID, 13);
    SceEventStart(1);
    CamCtrl.CutCall(0x14);
    r518_revaCommonMove(SmdGetObjPtr(0x30), -0.59f, -1.24f);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM03, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM03, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM03, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xC, 1, ESP_CORE_KIND_ROOM03, 0, 0);
    SndCall(6, 0x14, 0, 0, 0, 0);
    SceSleep(0xF);
    if (RsfCheck(G_ROOM_ID, 12)) {
        r518_gate2Open(0);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// Gate 1 (object 0x2A) rises to y 10961 (2F2B8); no = 1: set open at once.
static void r518_gate1Open(int no)
{
    cObj* o;

    SwKeyOn(150);   // ? PS2 (pG + 0x8220) + 16
    r518_scrSet();
    o = SmdGetObjPtr(0x2A);
    o->be_flag |= 0x20;
    if (no == 0) {
        SceEventStart(1);
        CamCtrl.CutCall(0x15);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x18, 1, ESP_CORE_KIND_NONE, 0, 0);
        SndCall(6, 0x10, &o->pos, 0, 0, 0);
        while (o->pos.y < 10961.0f) {
            o->pos.y = (100.0f - fRand0_1() * 100.0f) + o->pos.y;
            SceSleep(1);
        }
        SndCall(6, 0x11, &o->pos, 0, 0, 0);
        SceSleep(0xF);
        CamCtrl.Comeback(0);
        SceEventEnd(0);
    }
    o->pos.y = 10961.0f;
    SceAtSetEnable(0x1F, 0);
    SceAtSetEnable(0x27, 0);
}

// Gate 1 drops to y 8124 under camera cut 0x17, the player kept awake (2F460).
static void r518_gate1Close()
{
    cObj* o;

    SwKeyOff(150);   // ? PS2 (pG + 0x8220) + 16
    pPL->setNoSuspend(1);
    CamCtrl.CutCall(0x17);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x19, 1, ESP_CORE_KIND_ROOM05, 0, 0);
    o = SmdGetObjPtr(0x2A);
    o->be_flag |= 0x20;
    r518_work->se[0] = SndCall(6, 0x12, &o->pos, 0, 0, 0);
    while (8124.0f < o->pos.y) {
        o->pos.y = o->pos.y - (100.0f - fRand0_1() * 100.0f);
        SceSleep(1);
    }
    r518_work->se[1] = SndCall(6, 0x13, &o->pos, 0, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xE, 1, ESP_CORE_KIND_ROOM05, 0, 0);
    SceSleep(0xF);
    SceAtSetEnable(0x1F, 1);
    pPL->setNoSuspend(0);
    CamCtrl.Comeback(0);
    RmfFlagOn(pG, 1);
}

// Gate 2 (object 0x2B) rises to y 10961 (2F668); no = 1: set open at once.
static void r518_gate2Open(int no)
{
    cObj* o;

    RmfFlagOn(pG, 36);
    SwKeyOn(152);   // ? PS2 (pG + 0x8220) + 16
    o = SmdGetObjPtr(0x2B);
    o->be_flag |= 0x20;
    if (no == 0) {
        SceEventStart(1);
        CamCtrl.CutCall(0x16);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x1B, 1, ESP_CORE_KIND_NONE, 0, 0);
        SndCall(6, 0x10, &o->pos, 0, 0, 0);
        while (o->pos.y < 10961.0f) {
            o->pos.y = (100.0f - fRand0_1() * 100.0f) + o->pos.y;
            SceSleep(1);
        }
        SndCall(6, 0x11, &o->pos, 0, 0, 0);
        SceSleep(0xF);
        CamCtrl.Comeback(0);
        SceEventEnd(0);
    }
    o->pos.y = 10961.0f;
    SceAtSetEnable(0x20, 0);
    SceAtSetEnable(0x31, 0);
}

// Gate 2 drops to y 8184 under camera cut 0x1F while levers B and C swing back (2F820).
static void r518_gate2Close()
{
    cObj* o;

    RmfFlagOn(pG, 35);
    SwKeyOff(152);   // ? PS2 (pG + 0x8220) + 16
    CamCtrl.CutCall(0x1F);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x1A, 1, ESP_CORE_KIND_ROOM05, 0, 0);
    SceExec(0x12, (TaskFunc) r518_revaBDown, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r518_revaCDown, 0, 0, SCE_PRIO_DEF_2, 0);
    SceSleep(0xF);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM02, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM02, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM02, 0);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM03, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM03, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM03, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 9, 1, ESP_CORE_KIND_ROOM02, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xB, 1, ESP_CORE_KIND_ROOM03, 0, 0);
    SndCall(6, 0x14, 0, 0, 0, 0);
    o = SmdGetObjPtr(0x2B);
    o->be_flag |= 0x20;
    r518_work->se[2] = SndCall(6, 0x10, &o->pos, 0, 0, 0);
    while (8184.0f < o->pos.y) {
        o->pos.y = o->pos.y - (100.0f - fRand0_1() * 100.0f);
        SceSleep(1);
    }
    o->pos.y = 8184.0f;
    r518_work->se[3] = SndCall(6, 0x11, &o->pos, 0, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0xF, 1, ESP_CORE_KIND_ROOM05, 0, 0);
    SceSleep(0xF);
    SceAtSetEnable(0x20, 1);
    SceAtSetEnable(0x31, 1);
    CamCtrl.Comeback(0);
    RmfFlagOn(pG, 2);
}

// The tower door (object 0x36) slides open by 1140 under camera cut 0x25, then the game is saved (2FB48).
static void r518_doorOpen()
{
    cObj* o;
    f32 to;

    SwKeyOn(149);   // ? PS2 (pG + 0x8220) + 16
    RsfSet(G_ROOM_ID, 15);
    EffectEspDelete(1, ESP_CORE_KIND_ROOM04, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM04, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM04, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x14, 1, ESP_CORE_KIND_ROOM04, 0, 0);
    SndCall(6, 0x14, 0, 0, 0, 0);
    SceAtSetEnable(0x2C, 0);
    SceAtSetEnable(0x11, 0);
    SceEventStart(1);
    CamCtrl.CutCall(0x25);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x17, 1, ESP_CORE_KIND_NONE, 0, 0);
    SceSleep(0xF);
    SndCall(6, 0x1A, &SmdGetObjPtr(0x36)->pos, 0, 0, 0);
    SndCall(6, 0x1B, &SmdGetObjPtr(0x36)->pos, 0, 0, 0);
    o = SmdGetObjPtr(0x36);
    to = o->pList->pos.x - 1140.0f;
    o->be_flag |= 0x20;
    while (to < o->pList->pos.x) {
        o->pList->pos.x = o->pList->pos.x - (38.0f - fRand0_1() * 38.0f);
        SceSleep(1);
    }
    o->pList->pos.x = to;
    SceSleep(0xF);
    CamCtrl.Comeback(0);
    r518_scrSet();
    SceEventEnd(0);
    RsfSet(G_ROOM_ID, 14);
    GameSave.save(pSaveData, -1);
}

// The tower door already open (2FDE8).
static void r518_doorOpened()
{
    SceAtSetEnable(0x2C, 0);
    SceAtSetEnable(0x11, 0);
    SmdGetObjPtr(0x36)->be_flag |= 0x20;
    SmdGetObjPtr(0x36)->pList->pos.x -= 1140.0f;
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x14, 1, ESP_CORE_KIND_ROOM04, 0, 0);
}

// First visit (2FE80): the mission start screen of chapter 24, the r518s00 event, area 188, the map screen.
static void r518_missionStart()
{
    SeAtSetOnOff(0, 0);
    SeAtSetOnOff(1, 0);
    SceSleep(1);
    RsfSet(G_ROOM_ID, 0);
    SceEventStart(0);
    sw_AdaMissionStartInit(r518_work->start, 24);
    while (sw_AdaMissionStartMove(r518_work->start)) {
        SceSleep(1);
    }
    FadeSetW(1, 0, 0, 0);
    SceSleep(2);
    sw_AdaMissionStartQuit(r518_work->start);
    sw_AdaMissionStartDump(r518_work->start);
    operator delete(r518_work->start);
    FadeKill(1);
    SceEventEnd(0);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r518s00.evd", 0, EvtReadFlagNone);
    SceEventEnd(0);
    SceAtExecute(0xBC);
    FadeSetW(1, 0, 0, 0);
    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    SndBgmTblSet(0x518, 1);
    SndRoomBgmStart(0, 0);
    SubScreenOpen(SS_OPEN_MAP, SS_ATTR_EVENT);
    FadeSetW(1, 0, 0, 0);
    SceSleep(1);
    while (!StaFlagChk(pG, STA_SSCRN_ENABLE)) {
        SceSleep(1);
    }
    SndRoomStrStart(1, 0, 1);
    SeAtSetOnOff(0, 1);
    SeAtSetOnOff(1, 1);
    SceExit();
}

// End (or cancel) of area 5's cut (30160): two more enemies.
static void r518_appearA_exit()
{
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    StaFlagOff(pG, STA_ESP_COMPULSION_NOSUSPEND);
    EmSetSub(2, 0x58, 0, r518_work->sub);
    SceSleep(1);
    EmSetSub(3, 0x54, 0, r518_work->sub);
    SceExit();
}

// Area 5 (301F8): enemy 0x29 runs in under camera cut 0x27.
static void r518_appearA()
{
    cEmGanado* em;

    RsfSet(G_ROOM_ID, 1);
    EmSetSub(1, 0x29, 0, r518_work->sub);
    em = (cEmGanado*) r518_work->sub[1].getPtr();
    if (em) {
        Vec pos = {40530.0f, 8667.0f, 31000.0f};

        em->setEvtMotion(ROOM_ARC_PTR(pG->pRoom, 0x30), ROOM_ARC_PTR(pG->pRoom, 0x31), 0, 0);
        em->setNoSuspend(1);
        em->setFindPL();
        em->setGoto(&pos, 0xB);
    }
    StaFlagOn(pG, STA_ESP_COMPULSION_NOSUSPEND);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r518_appearA_exit, 0, -1, 1);
    CamCtrl.CutCall(0x27);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r518_appearA_exit();
}

// Area 6 (303C0): the far enemies go, up to six new ones by how many Ganados are alive.
static void r518_appearB()
{
    RsfSet(G_ROOM_ID, 2);
    EmFarDelete(3, 0xA, 1, r518_work->sub);
    switch (SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
    case 3:
        EmSetSub(4, 0x2B, 0, r518_work->sub);
        SceSleep(1);
    case 4:
        EmSetSub(5, 0x4E, 0, r518_work->sub);
        SceSleep(1);
    case 5:
        EmSetSub(6, 0x50, 0, r518_work->sub);
        SceSleep(1);
    case 6:
        EmSetSub(7, 0x46, 0, r518_work->sub);
        SceSleep(1);
    case 7:
        EmSetSub(8, 0x47, 0, r518_work->sub);
        SceSleep(1);
    case 8:
        EmSetSub(9, 0x48, 0, r518_work->sub);
    }
    SceExit();
}

// Area 7 (30528): the far enemies go, up to four new ones.
static void r518_appearC()
{
    RsfSet(G_ROOM_ID, 3);
    EmFarDelete(5, 0xA, 1, r518_work->sub);
    switch (SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        setEm(0x3F, -1, 1, 1, 1);
        SceSleep(1);
    case 6:
        setEm(0x51, -1, 1, 1, 1);
        SceSleep(1);
    case 7:
        setEm(0x55, -1, 1, 1, 1);
        SceSleep(1);
    case 8:
        setEm(0x60, -1, 1, 1, 1);
    }
    SceExit();
}

// End (or cancel) of area 8's cut (30638): the cut's enemy goes, the first four of the last waves come.
static void r518_appearD_exit()
{
    EffectEspDelete(1, ESP_CORE_KIND_ROOM00, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM00, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM00, 0);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    r518_work->boss.destroy();
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x16, 1, ESP_CORE_KIND_ROOM00, 0, 0);
    SeAtSetOnOff(3, 1);
    SceAtSetEnable(0xD, 1);
    SceAtSetEnable(0xE, 1);
    SceAtSetEnable(0x13, 1);
    r518_work->wave[0].setEm(0x56, -1, 1, 1, 1);
    SceSleep(1);
    r518_work->wave[1].setEm(0x5D, -1, 1, 1, 1);
    SceSleep(1);
    r518_work->wave[2].setEm(0x5E, -1, 1, 1, 1);
    SceSleep(1);
    r518_work->wave[3].setEm(0x7E, -1, 1, 1, 1);
    r518_work->waveMask = 0xF;
    SceExec(0x12, (TaskFunc) r518_waveCheck, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Area 8 (307D8): every Ganado goes, enemy 0x83 and the falling drum under camera cut 0x28.
static void r518_appearD()
{
    cEm* em;

    RsfSet(G_ROOM_ID, 4);
    SceDestroyEm(0x10, 0x20);
    r518_work->boss.setEm(0x83, -1, 1, 1, 1);
    r518_work->boss.setNoSuspend(1);
    em = r518_work->boss.getPtr();
    if (em) {
        em->Motion.Hokan_frame = 0;
        em->Motion.Hokan_cnt = 0;
    }
    SceEventStart(0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x15, 1, ESP_CORE_KIND_ROOM00, 0, 0);
    SceSetEventCancel(1, (TaskFunc) r518_appearD_exit, 0, 0, 1);
    SceExec(0x12, (TaskFunc) r518_dramFall, 0, 0, SCE_PRIO_DEF_2, 0);
    CamCtrl.CutCall(0x28);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r518_appearD_exit();
}

// The enemies after the last waves (30930).
static void r518_emLastSet()
{
    RsfSet(G_ROOM_ID, 5);
    setEm(0x40, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x41, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x42, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x61, -1, 1, 1, 1);
}

// Area 10's event cancelled (309E8): both gates closed at once, their sounds stopped, the six enemies set.
static void r518_gateEvent_exit()
{
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    if (!RmfFlagChk(pG, 1)) {
        SmdGetObjPtr(0x2A)->pos.y = 8124.0f;
        SceAtSetEnable(0x1F, 1);
        if (r518_work->se[0]) {
            SndStop(r518_work->se[0], 0);
        }
        if (r518_work->se[1]) {
            SndStop(r518_work->se[1], 0);
        }
        RmfFlagOn(pG, 1);
    }
    if (RsfCheck(G_ROOM_ID, 6) == 0) {
        EffectEspDelete(1, ESP_CORE_KIND_ROOM00, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM00, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM00, 0);
        setEm(0x2D, -1, 1, 1, 1);
        setEm(0x2E, -1, 1, 1, 1);
        setEm(0x2F, -1, 1, 1, 1);
        setEm(0x33, -1, 1, 1, 1);
        setEm(0x36, -1, 1, 1, 1);
        setEm(0x3A, -1, 1, 1, 1);
        RsfSet(G_ROOM_ID, 6);
    }
    if (!RmfFlagChk(pG, 2)) {
        SmdGetObjPtr(0x2B)->pos.y = 8184.0f;
        SceAtSetEnable(0x20, 1);
        SceAtSetEnable(0x31, 1);
        SmdGetObjPtr(0x2F)->pList->ang.z = -0.59f;
        SmdGetObjPtr(0x30)->pList->ang.z = -0.59f;
        EffectEspDelete(1, ESP_CORE_KIND_ROOM02, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM02, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM02, 0);
        EffectEspDelete(1, ESP_CORE_KIND_ROOM03, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM03, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM03, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 9, 1, ESP_CORE_KIND_ROOM02, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0xB, 1, ESP_CORE_KIND_ROOM03, 0, 0);
        if (r518_work->se[2]) {
            SndStop(r518_work->se[2], 0);
        }
        if (r518_work->se[3]) {
            SndStop(r518_work->se[3], 0);
        }
        RmfFlagOn(pG, 2);
    }
    EffectEspDelete(1, ESP_CORE_KIND_ROOM05, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM05, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM05, 0);
    pPL->setNoSuspend(0);
    SwKeyOff(150);   // ? PS2 (pG + 0x8220) + 16
    SwKeyOff(152);    // ? PS2 (pG + 0x8220) + 16
    SceExit();
}

// Area 10 (30E00): every Ganado goes, gate 1 closes, six enemies, gate 2 closes.
static void r518_gateEvent()
{
    SceEventStart(0);
    SceDestroyEm(0x10, 0x20);
    SceSetEventCancel(1, (TaskFunc) r518_gateEvent_exit, 0, -1, 1);
    r518_gate1Close();
    EffectEspDelete(1, ESP_CORE_KIND_ROOM00, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM00, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM00, 0);
    setEm(0x2D, -1, 1, 1, 1);
    setEm(0x2E, -1, 1, 1, 1);
    setEm(0x2F, -1, 1, 1, 1);
    setEm(0x33, -1, 1, 1, 1);
    setEm(0x36, -1, 1, 1, 1);
    setEm(0x3A, -1, 1, 1, 1);
    RsfSet(G_ROOM_ID, 6);
    r518_gate2Close();
    SceSetEventCancel(0, 0, 0, -1, 1);
    SceEventEnd(0);
    SceExit();
}

// End (or cancel) of area 11's cut (30F68).
static void r518_appearF_exit()
{
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    StaFlagOff(pG, STA_ESP_COMPULSION_NOSUSPEND);
    r518_setRno(&r518_work->emF, 1, 0, 0, 0);
    r518_work->emF.setNoSuspend(0);
    SceExit();
}

// Area 11 (30FF0): enemy 0x85 under camera cut 0x29.
static void r518_appearF()
{
    while (!SceCheckEventStart()) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 7);
    r518_work->emF.setEm(0x85, -1, 1, 1, 1);
    r518_work->emF.setNoSuspend(1);
    r518_work->emF.setFindPL();
    StaFlagOn(pG, STA_ESP_COMPULSION_NOSUSPEND);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r518_appearF_exit, 0, -1, 1);
    CamCtrl.CutCall(0x29);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r518_appearF_exit();
}

// End (or cancel) of area 12's cut (31120).
static void r518_appearG_exit()
{
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    StaFlagOff(pG, STA_ESP_COMPULSION_NOSUSPEND);
    r518_work->emG.setNoSuspend(0);
    SceExit();
}

// Area 12 (31188): enemy 0x84 with its event motion under camera cut 0x2A.
static void r518_appearG()
{
    cEmGanado* em;

    RsfSet(G_ROOM_ID, 8);
    r518_work->emG.setEm(0x84, -1, 1, 1, 1);
    r518_work->emG.setNoSuspend(1);
    r518_work->emG.setFindPL();
    em = (cEmGanado*) r518_work->emG.getPtr();
    if (em) {
        em->setEvtMotion(ROOM_ARC_PTR(pG->pRoom, 0x30), ROOM_ARC_PTR(pG->pRoom, 0x31), 0, 0);
    }
    StaFlagOn(pG, STA_ESP_COMPULSION_NOSUSPEND);
    SceEventStart(1);
    SceSetEventCancel(1, (TaskFunc) r518_appearG_exit, 0, -1, 1);
    CamCtrl.CutCall(0x2A);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r518_appearG_exit();
}

// The last waves (312E8): while fewer than three wave enemies are active the next of the eleven comes;
// when all are gone the last enemies and the tower door.
static void r518_waveCheck()
{
    int list[11] = {0x3B, 0x43, 0x4A, 0x57, 0x5C, 0x7C, 0x7D, 0x7F, 0x80, 0x81, 0x82};
    int cnt;
    int i;

    cnt = 0;
    do {
        for (i = 0; i < 15; i++) {
            if ((r518_work->waveMask >> i) & 1) {
                if (r518_work->wave[i].isActive()) {
                    cnt++;
                }
            }
        }
        if (cnt < 3) {
            r518_waveSet(list[r518_work->waveCnt]);
        }
        SceSleep(1);
        cnt = 0;
    } while (r518_work->waveCnt < 11);
    for (;;) {
        for (i = 0; i < 15; i++) {
            if (r518_work->wave[i].isActive()) {
                cnt++;
            }
        }
        SceSleep(1);
        if (cnt == 0) {
            break;
        }
        cnt = 0;
    }
    r518_emLastSet();
    r518_doorOpen();
    SceExit();
}

// The next wave enemy, list entry `no`, into wave[waveCnt + 4] (31470).
static void r518_waveSet(int no)
{
    r518_work->wave[r518_work->waveCnt + 4].setEm(no, -1, 1, 1, 1);
    r518_work->waveMask |= 1 << (r518_work->waveCnt + 4);
    r518_work->waveCnt++;
}

// Drum 35 falls to y 10470, tipping over to 2.094 rad, until the cut is skipped (314F0).
static void r518_dramFall()
{
    cEmBarrel* dram;

    if (!getRoomEtcDram(0x23, &dram, 1)) {
        SceExit();
    }
    dram->be_flag |= 2;
    r518_work->dramSpd = 0.0f;
    if (10470.0f < dram->pos.y) {
        do {
            dram->pos.y -= r518_work->dramSpd;
            r518_work->dramSpd += 5.0f;
            if (dram->ang.z < 2.094395f) {
                dram->ang.z += 0.06981317f;
            }
            RotMatrix(dram->mat, &dram->ang);
            TransMatrix(dram->mat, &dram->pos);
            ScaleMatrix(dram->mat, &dram->scale);
            dram->partsMatCalc();
            dram->partsWorldCalc();
            if (RmfFlagChk(pG, 0)) {
                break;
            }
            SceSleep(1);
        } while (10470.0f < dram->pos.y);
    }
    if (!RmfFlagChk(pG, 0)) {
        SndCall(6, 0, &dram->pos, 0, 0, 0);
    }
    dram->be_flag &= ~2;
    SceExit();
}

// The message of area 0 (316D8).
static void r518_lastMes()
{
    SceMesSet(2, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}
