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
#include "em.h"
#include "emdoor.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "read.h"
#include "player.h"
#include "pl_npc.h"
#include "snd.h"
#include "rnd.h"
#include "mes.h"

// Room 5-10, Separate Ways. Written from the PS2's st5_0.rel (R510Init 21128): three collision pieces that are
// swapped at entry, the r510s00 event of area 3 with the character of enemy id 2 and the shooting heard from
// two places before and after it, the Ganados that come in by the areas the player stands in, the message of
// the locked way and the lock of door 15.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1F30):
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);   // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap

// PS2-only, declared in st5_ps2.h:
void sw_EvtPosSet(f32 x, f32 y, f32 z, f32 ry);   // EvtPosSet__8EventMgrffff

struct R510Work {
    cEmWrap em[11];    // 0x00  [0..2] the three of the event (list 220..222), [3..10] EmSetSub handles
    cSat* sat[3];      // 0x84
    cSat* eat[3];      // 0x90  ([0] stays empty)
    u8 pad_9c[4];
    cEm* chr;          // 0xA0  the character of enemy id 2 (EmMgr.create)
    u8 pad_a4[4];
};

static R510Work* r510_work;

static void r510_emSet();
static void r510_checkMes();
static void r510_shotSe(int place);
static void r510_beforeEvent();
static void r510_afterEvent();
static void r510_event();

// ? PS2 +1740 (a byte, bit 2) of the id-2 character. On the PS2's partner characters (cSubChar) this is the
// byte after m_MotTbl2[1] (the one SetSubDamage sets 0x40 in), which is the first byte of m_MotBase in our
// header; the class of enemy id 2 itself is not in the GameCube code.
static inline int r510_chrCheck(cEm* em)
{
    return *(u8*) &((cSubChar*) em)->m_MotBase & 4;
}

// Room init (21128): the three collision pieces (the first off, the others on), objects 24 and 25 put in
// place, the event and the shooting before it, or (Room_flg bit 0) the shooting after it; the enemy task,
// the lock of door 15, the message task.
void R510Init()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec rot = {0.0f, 0.0f, 0.0f};
    cObj* obj24;
    cObj* obj25;
    cEmDoor* door;
    int i;

    r510_work = (R510Work*) MEM_CALLOC(sizeof(R510Work), 1, 0xd);
    EmReadSearch((u8) GetEmIdFromList(0xE1), 0, 0);
    for (i = 0; i < 3; i++) {
        r510_work->sat[i] = NULL;
        r510_work->eat[i] = NULL;
    }
    r510_work->sat[0] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &pos, &rot, 1);
    r510_work->sat[1] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &pos, &rot, 2);
    r510_work->sat[2] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &pos, &rot, 3);
    r510_work->eat[1] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x12), 0, &pos, &rot, 1);
    r510_work->eat[2] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x12), 0, &pos, &rot, 2);
    obj24 = SmdGetObjPtr(0x18);
    obj25 = SmdGetObjPtr(0x19);
    if (obj24) {
        obj24->setPos(obj24->pos.x, 3500.0f, obj24->pos.z);
    }
    if (obj25) {
        obj25->setAng(obj25->ang.x, obj25->ang.y, 1.570796f);
    }
    if (r510_work->sat[0]) {
        r510_work->sat[0]->setDisable();
    }
    if (r510_work->sat[1]) {
        r510_work->sat[1]->setEnable();
    }
    if (r510_work->sat[2]) {
        r510_work->sat[2]->setEnable();
    }
    if (r510_work->eat[1]) {
        r510_work->eat[1]->setEnable();
    }
    if (r510_work->eat[2]) {
        r510_work->eat[2]->setEnable();
    }
    if (!RsfCheck(G_ROOM_ID, 0)) {
        EmReadSearch(2, 0, 0);
        SceExec(0x12, (TaskFunc) r510_beforeEvent, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(3, SCE_LEVEL10, 0, (TaskFunc) r510_event, 0, 1);
    } else {
        SceExec(0x12, (TaskFunc) r510_afterEvent, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceExec(0x12, (TaskFunc) r510_emSet, 0, 0, SCE_PRIO_DEF_2, 0);
    getRoomEtcDoor(0xF, &door, 1);
    if (door) {
        door->setLock(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), 0, 0);
    }
    SceExec(0x12, (TaskFunc) r510_checkMes, 0, 0, SCE_PRIO_DEF_2, 0);
}

// Per frame (21510): nothing.
void R510Main()
{
}

// The Ganados (21518): while the player stands in the area of Room_flg[2] 0x80000000, list 225, 233, 234, 245
// once (Room_flg bit 1) and 229, 230 once the player faces 0 .. 3.14 rad (Room_flg bit 2); in the area of
// Room_flg[2] 0x40000000, list 237 and 246 once (Room_flg bit 3).
static void r510_emSet()
{
    for (;;) {
        if (pG->Room_flg[2] & 0x80000000) {
            if (!RsfCheck(G_ROOM_ID, 1)) {
                RsfSet(G_ROOM_ID, 1);
                EmSetSub(3, 0xE1, 0, r510_work->em);
                SceSleep(1);
                EmSetSub(6, 0xE9, 0, r510_work->em);
                SceSleep(1);
                EmSetSub(7, 0xEA, 0, r510_work->em);
                SceSleep(1);
                EmSetSub(8, 0xF5, 0, r510_work->em);
                SceSleep(1);
            }
            if (!RsfCheck(G_ROOM_ID, 2) && 0.0f < pPL->ang.y && pPL->ang.y < 3.14f) {
                RsfSet(G_ROOM_ID, 2);
                EmSetSub(4, 0xE5, 0, r510_work->em);
                SceSleep(1);
                EmSetSub(5, 0xE6, 0, r510_work->em);
                SceSleep(1);
            }
        }
        if ((pG->Room_flg[2] & 0x40000000) && !RsfCheck(G_ROOM_ID, 3)) {
            RsfSet(G_ROOM_ID, 3);
            EmSetSub(9, 0xED, 0, r510_work->em);
            SceSleep(1);
            EmSetSub(0xA, 0xF6, 0, r510_work->em);
            SceSleep(1);
        }
        SceSleep(1);
    }
}

// Message 0 (21770): once each time the player enters the area of Room_flg[2] 0x10000000 during an event
// start check (Room_flg[0] 0x80000000 = shown), again after leaving the area of Room_flg[2] 0x20000000.
static void r510_checkMes()
{
    for (;;) {
        if (!(pG->Room_flg[0] & 0x80000000)) {
            if (SceCheckEventStart() == 1 && (pG->Room_flg[2] & 0x10000000)) {
                pG->Room_flg[0] |= 0x80000000;
                SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
            }
        } else if (!(pG->Room_flg[2] & 0x20000000)) {
            pG->Room_flg[0] &= ~0x80000000;
        }
        SceSleep(1);
    }
}

// A burst of 5 to 7 shots (21858), one every 3 frames, heard from place 0 or 1.
static void r510_shotSe(int place)
{
    int wait = 0;
    int cnt = 0;
    int num;
    Vec pos0 = {63880.0f, 0.0f, 16750.0f};
    Vec pos1 = {52460.0f, 3500.0f, 10250.0f};

    num = (u8) (Rnd() % 3) + 5;
    for (;;) {
        wait--;
        if (wait <= 0) {
            if (place == 0) {
                SndCall(6, 6, &pos0, 0, 0, 0);
            }
            if (place == 1) {
                SndCall(6, 6, &pos1, 0, 0, 0);
            }
            wait = 3;
            cnt++;
        }
        if (cnt >= num) {
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// Before the event (219B0, Ada only): bursts from place 0 every 50 to 79 frames until the event ran (Room_flg[0]
// 0x40000000); then the character of enemy id 2 is made and placed, the three enemies of list 220..222 get flag
// 0x40, and once the character's bit is set (Room_flg[0] 0x20000000) the bursts come from place 1 with the
// character kept there.
static void r510_beforeEvent()
{
    int wait;
    cEm* em;
    Vec pos;
    Vec ang;

    if (pG->pl_type != 2) {
        SceExit();
    }
    SceSleep(10);
    wait = 0;
    for (;;) {
        wait--;
        if (wait <= 0) {
            SceExec(0x12, (TaskFunc) r510_shotSe, 0, 0, SCE_PRIO_DEF_2, 0);
            wait = (u8) (Rnd() % 30) + 50;
        }
        if (pG->Room_flg[0] & 0x40000000) {
            break;
        }
        SceSleep(1);
    }
    EmReadSearch(2, 0, 0);
    r510_work->chr = EmMgr.create(2);
    pos.x = 63955.0f;
    pos.y = 0.0f;
    pos.z = 16521.0f;
    if (r510_work->chr == 0) {
        return;
    }
    r510_work->chr->setPos(&pos);
    ang.x = 0.0f;
    ang.y = -2.41f;
    ang.z = 0.0f;
    r510_work->chr->setAng(&ang);
    r510_work->em[0].setPtr(0xDC, -1, 0);
    r510_work->em[1].setPtr(0xDD, -1, 0);
    r510_work->em[2].setPtr(0xDE, -1, 0);
    em = r510_work->em[0].getPtr();
    if (em) {
        em->flag |= 0x40;
    }
    em = r510_work->em[1].getPtr();
    if (em) {
        em->flag |= 0x40;
    }
    em = r510_work->em[2].getPtr();
    if (em) {
        em->flag |= 0x40;
    }
    while (r510_work->chr != 0 && !r510_chrCheck(r510_work->chr)) {   // ? PS2 +1740 & 4
        SceSleep(1);
    }
    pG->Room_flg[0] |= 0x20000000;
    wait = 0;
    for (;;) {
        wait--;
        if (wait <= 0) {
            SceExec(0x12, (TaskFunc) r510_shotSe, (void*) 1, 0, SCE_PRIO_DEF_2, 0);
            wait = (u8) (Rnd() % 30) + 50;
        }
        ang.x = 53360.0f;
        ang.y = 3500.0f;
        ang.z = 10540.0f;
        if (r510_work->chr != 0) r510_work->chr->setPos(&ang);
        SceSleep(1);
    }
}

// After the event (21CB0, Room_flg bit 0 at entry): the three enemies of list 220..222 are removed; bursts from
// place 1 every 50 to 79 frames.
static void r510_afterEvent()
{
    int wait;

    r510_work->em[0].setPtr(0xDC, -1, 0);
    r510_work->em[1].setPtr(0xDD, -1, 0);
    r510_work->em[2].setPtr(0xDE, -1, 0);
    r510_work->em[0].destroy();
    r510_work->em[1].destroy();
    r510_work->em[2].destroy();
    SceSleep(10);
    wait = 0;
    for (;;) {
        wait--;
        if (wait <= 0) {
            SceExec(0x12, (TaskFunc) r510_shotSe, (void*) 1, 0, SCE_PRIO_DEF_2, 0);
            wait = (u8) (Rnd() % 30) + 50;
        }
        SceSleep(1);
    }
}

// Area 3 (21D98, once: Room_flg bit 0): event r510s00, the player put back at its end, Room_flg[0] 0x40000000,
// the room stream.
static void r510_event()
{
    if (RsfCheck(G_ROOM_ID, 0)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 0);
    SceAtSetEnable(3, 0);
    EvtMgr.EvtReadExec((char*) "event/evd/r510s00.evd", 0, 0);
    sw_EvtPosSet(57134.0f, 3500.0f, 24884.0f, 2.46f);
    pG->Room_flg[0] |= 0x40000000;
    SndRoomStrStart(1, 0, 1);
    SceExit();
}
