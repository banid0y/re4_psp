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
#include "em_set.h"
#include "em_wrap.h"
#include "read.h"
#include "player.h"
#include "pl_sub.h"
#include "sscrn.h"
#include "fade.h"
#include "snd.h"

// Room 5-12, Separate Ways. Written from the PS2's st5_0.rel (R512Init 21FD0): the start of the mission of
// chapter 23 (the AdaMissionStart screen, the events r30as00 and r511s00, the map), the Ganados that are in the
// room at entry and the ones the six areas 11..16 bring in, counted against the ones still alive.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1F30 / 1FF0):
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);   // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

// PS2-only, not written yet (the PS2 program's class AdaMissionStart, 16 bytes, made with a plain `new`):
void* sw_AdaMissionStartNew();                      // __builtin_new(16)
void sw_AdaMissionStartDelete(void* p);             // __builtin_delete
void sw_AdaMissionStartRead(void* p);               // read__15AdaMissionStart
void sw_AdaMissionStartInit(void* p, int chapter);  // init__15AdaMissionStart10CHAPTER_NO
int sw_AdaMissionStartMove(void* p);                // move__15AdaMissionStart
void sw_AdaMissionStartQuit(void* p);               // quit__15AdaMissionStart
void sw_AdaMissionStartDump(void* p);               // dump__15AdaMissionStart

// Written in st5/st5_evt.cpp (the r30a event function this room uses):
void Evt_R30AS00_Func(Event* e, u32);

struct R512Work {
    cEmWrap em[21];   // 0x00  EmSetSub / EmFarDelete handles
    void* start;      // 0xFC  AdaMissionStart
};

static R512Work* r512_work;

static void r512_emSetInit();
static void r512_emSetArea11();
static void r512_emSetArea12();
static void r512_emSetArea13();
static void r512_emSetArea14();
static void r512_emSetArea15();
static void r512_emSetArea16();
static void r512_missionStart();

// Room init (21FD0): the first time (Room_flg bit 0) the mission start screen is read, the r30a event function
// set and the start task run, else the room's music; the player's four room motions, the Ganados of the entry
// and the six areas.
void R512Init()
{
    r512_work = (R512Work*) MEM_CALLOC(sizeof(R512Work), 1, 0xd);
    if (!RsfCheck(G_ROOM_ID, 0)) {
        r512_work->start = sw_AdaMissionStartNew();
        sw_AdaMissionStartRead(r512_work->start);
    }
    if (!RsfCheck(G_ROOM_ID, 0)) {
        EvtMgr.SetFunc((char*) "evt_r30as00_func", (void*) Evt_R30AS00_Func);
        SceExec(0x12, (TaskFunc) r512_missionStart, 0, 0, SCE_PRIO_DEF_2, 0);
    } else {
        SndBgmTblSet(0x512, 1);
        SndRoomStrStart(1, 0, 1);
    }
    PlRegistMotion(0, 0, 0, 0, 0, 0, 0, 0, ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20),
                   ROOM_ARC_PTR(pG->pRoom, 0x21), ROOM_ARC_PTR(pG->pRoom, 0x22));
    EmReadSearch(0x1F, 0, 0);
    r512_emSetInit();
    SceAtDataSet_exec(0xB, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea11, 0, 1);
    SceAtDataSet_exec(0xC, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea12, 0, 1);
    SceAtDataSet_exec(0xD, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea13, 0, 1);
    SceAtDataSet_exec(0xE, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea14, 0, 1);
    SceAtDataSet_exec(0xF, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea15, 0, 1);
    SceAtDataSet_exec(0x10, SCE_LEVEL10, 0, (TaskFunc) r512_emSetArea16, 0, 1);
}

// Per frame (22218): nothing.
void R512Main()
{
}

// The Ganados of the entry (22220): list 7..10 and 14; coming from r513 also 18..20 and 22, 21 while fewer
// than nine are alive, and area 15 off.
static void r512_emSetInit()
{
    EmSetSub(6, 7, 0, r512_work->em);
    EmSetSub(7, 8, 0, r512_work->em);
    EmSetSub(8, 9, 0, r512_work->em);
    EmSetSub(9, 0xA, 0, r512_work->em);
    EmSetSub(0xC, 0xE, 0, r512_work->em);
    if (pG->room_id_prev == 0x513) {
        EmSetSub(0x10, 0x12, 0, r512_work->em);
        EmSetSub(0x11, 0x13, 0, r512_work->em);
        EmSetSub(0x12, 0x14, 0, r512_work->em);
        EmSetSub(0x14, 0x16, 0, r512_work->em);
        if ((u32) SceCountEmAlive(0x10, 0x20) < 9) {
            EmSetSub(0x13, 0x15, 0, r512_work->em);
        }
        SceAtSetEnable(0xF, 0);
    }
}

// Area 11 (22340): the far ones go down to 8, list 12 while fewer than nine are alive.
static void r512_emSetArea11()
{
    EmFarDelete(8, 0x15, 1, r512_work->em);
    if ((u32) SceCountEmAlive(0x10, 0x20) < 9) {
        EmSetSub(0xA, 0xC, 0, r512_work->em);
    }
    SceExit();
}

// Area 12 (223A8): the far ones go down to 6; list 1, 2, 13 (from 2 with seven alive, only 13 with eight).
static void r512_emSetArea12()
{
    int n;

    EmFarDelete(6, 0x15, 1, r512_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    if (n >= 0 && n <= 8) {
        switch (n) {
        default:
            EmSetSub(0, 1, 0, r512_work->em);
            SceSleep(1);
        case 7:
            EmSetSub(1, 2, 0, r512_work->em);
            SceSleep(1);
        case 8:
            EmSetSub(0xB, 0xD, 0, r512_work->em);
        }
    }
    SceExit();
}

// Area 13 (22470): the far ones go down to 7; list 5 and 6 (only 6 with eight alive).
static void r512_emSetArea13()
{
    int n;

    EmFarDelete(7, 0x15, 1, r512_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    if (n >= 0 && n <= 8) {
        if (n < 8) {
            EmSetSub(4, 5, 0, r512_work->em);
            SceSleep(1);
        }
        EmSetSub(5, 6, 0, r512_work->em);
    }
    SceExit();
}

// Area 14 (22510): the far ones go down to 6; list 15, 16, 17 (from 16 with seven alive, only 17 with eight).
static void r512_emSetArea14()
{
    int n;

    EmFarDelete(6, 0x15, 1, r512_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    if (n >= 0 && n <= 8) {
        switch (n) {
        default:
            EmSetSub(0xD, 0xF, 0, r512_work->em);
            SceSleep(1);
        case 7:
            EmSetSub(0xE, 0x10, 0, r512_work->em);
            SceSleep(1);
        case 8:
            EmSetSub(0xF, 0x11, 0, r512_work->em);
        }
    }
    SceExit();
}

// Area 15 (225D8): the far ones go down to 4; list 18..22, one fewer for each one alive above four (jump
// table D_3ddb0).
static void r512_emSetArea15()
{
    u32 n;

    EmFarDelete(4, 0x15, 1, r512_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    if (n < 9) {
        switch (n) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            EmSetSub(0x10, 0x12, 0, r512_work->em);
            SceSleep(1);
        case 5:
            EmSetSub(0x11, 0x13, 0, r512_work->em);
            SceSleep(1);
        case 6:
            EmSetSub(0x12, 0x14, 0, r512_work->em);
            SceSleep(1);
        case 7:
            EmSetSub(0x13, 0x15, 0, r512_work->em);
            SceSleep(1);
        case 8:
            EmSetSub(0x14, 0x16, 0, r512_work->em);
        }
    }
    SceExit();
}

// Area 16 (226D8): the far ones go down to 7; list 3 and 4 (only 4 with eight alive).
static void r512_emSetArea16()
{
    int n;

    EmFarDelete(7, 0x15, 1, r512_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    if (n >= 0 && n <= 8) {
        if (n < 8) {
            EmSetSub(2, 3, 0, r512_work->em);
            SceSleep(1);
        }
        EmSetSub(3, 4, 0, r512_work->em);
    }
    SceExit();
}

// The start of the mission (22778, Room_flg bit 0): sound areas 0 and 1 off, the AdaMissionStart screen of
// chapter 23 until it ends, black, the event r30as00 and (Room_flg bit 1 clear) r511s00, area 158 run, the map
// screen; once the sub screen is allowed again (Status_flg bit 6) the room's music and the sound areas.
static void r512_missionStart()
{
    SeAtSetOnOff(0, 0);
    SeAtSetOnOff(1, 0);
    SceSleep(1);
    RsfSet(G_ROOM_ID, 0);
    SceEventStart(0);
    sw_AdaMissionStartInit(r512_work->start, 23);
    while (sw_AdaMissionStartMove(r512_work->start)) {
        SceSleep(1);
    }
    FadeSetW(1, 0, 0, 0);
    SceSleep(2);
    sw_AdaMissionStartQuit(r512_work->start);
    sw_AdaMissionStartDump(r512_work->start);
    sw_AdaMissionStartDelete(r512_work->start);
    FadeKill(1);
    SceEventEnd(0);
    SceEventStart(0);
    EvtMgr.EvtReadExec((char*) "event/evd/r30as00.evd", 0, 0);
    if (!RsfCheck(G_ROOM_ID, 1)) {
        EvtMgr.EvtReadExec((char*) "event/evd/r511s00.evd", 0, 0);
    }
    SceEventEnd(0);
    SceAtExecute(0x9E);
    FadeSetW(1, 0, 0, 0);
    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    SubScreenOpen(SS_OPEN_MAP, SS_ATTR_EVENT);
    FadeSetW(1, 0, 0, 0);
    SceSleep(1);
    while (!StaFlagChk(pG, STA_SSCRN_ENABLE)) {
        SceSleep(1);
    }
    SndBgmTblSet(0x512, 1);
    SndRoomStrStart(1, 0, 1);
    SeAtSetOnOff(0, 1);
    SeAtSetOnOff(1, 1);
    SceExit();
}
