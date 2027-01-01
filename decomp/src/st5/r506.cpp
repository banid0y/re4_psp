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
#include "emhit.h"
#include "emitem.h"
#include "emwindow.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "read.h"
#include "fade.h"
#include "player.h"
#include "sscrn.h"
#include "esp.h"
#include "snd.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced

// Room 5-06, Separate Ways: the church (r105's map). Written from the PS2's st5_0.rel (R506Init 148B8): the
// mission start screen and the r506s00 event, the Ganados of the first visit with their battle stream, the
// second visit (Scenario_flg 193) with the r506s10 / r506s11 events, the five shelves and r105's cesspit on
// the room save flags.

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

struct R506Work {
    cEmWrap em[6];    // 0x00  EmSetSub / EmFarDelete handles
    void* start;      // 0x48  AdaMissionStart
};

static R506Work* r506_work;

// Hit effects of attribute type 4 (3D7D0; the same table as r105's)
static const AtEffInfo r506_eff_info = {
    1, {1, 0x2C}, {1, 0x2F}, {1, 0x2E}, {1, 0x2D}, {1, 0x20}, {1, 0x20}, {1, 0x2B}, {1, 0x2F},
};

static void r506_initAt();
static void r506_movedShelf(int id);
static void r506_moveShelf(int id);
static void r506_setItemModel(SCE_AT_DATA* at);
static void r506_execOpenCover();
static void r506_checkCloseCover();
void r506_checkCesspit0();
void r506_checkCesspit1();
void r506_checkCesspit2();
static void r506_initCesspit();
static void r506_EmSet();
static void r506_shelfEm();
static void r506_missionStart();
static void r506_eventS10();
static void r506_eventS11();
static void r506_StreamChk();
static void r506_setDead();

// Death bit of entry `no` of the room's enemy list (the PS2's inlines: nothing / 0 when there is no list).
static inline void r506_emDieOn(u32 no)
{
    if (pG->em_list_no >= 0) {
        u32* tbl = EM_FLG_ROW(pG->em_list_no);

        tbl[no >> 5] |= 0x80000000 >> (no & 31);
    }
}

static inline u32 r506_emDead(u32 no)
{
    u32 v;

    if (pG->em_list_no >= 0) {
        u32* tbl = EM_FLG_ROW(pG->em_list_no);

        v = tbl[no >> 5] & (0x80000000 >> (no & 31));
    } else {
        v = 0;
    }
    return v;
}

void R506Init()
{
    r506_work = (R506Work*) MEM_CALLOC(sizeof(R506Work), 1, 0xd);
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        r506_work->start = sw_AdaMissionStartNew();
        sw_AdaMissionStartRead(r506_work->start);
    }
    StaFlagOn(pG, STA_53);
    r506_initAt();
    if (RsfCheck(G_ROOM_ID, 10)) {
        SndBgmTblSet(0x506, 1);
        SndRoomBgmStart(0, 0);
    }
    if (!ScfFlagChk(pG, SCF_c1)) {
        EmReadSearch(0x28, 0, 0);
        if (RsfCheck(G_ROOM_ID, 10) == 0) {
            SceExec(0x12, (TaskFunc) r506_missionStart, 0, 0, SCE_PRIO_DEF_2, 0);
        }
        if (RsfCheck(G_ROOM_ID, 11) == 0) {
            SceAtDataSet_exec(0x1D, SCE_LEVEL10, 0, (TaskFunc) r506_EmSet, 0, 1);
        }
        if (r506_emDead(0x72) == 0) {
            setEm(0x72, -1, 1, 1, 1);
        }
        SceAtSetEnable(0x23, 0);
        SceExec(0x12, (TaskFunc) r506_StreamChk, 0, 0, SCE_PRIO_DEF_2, 0);
        EmSetSub(0, 0x65, 0, r506_work->em);
        EmSetSub(1, 0x66, 0, r506_work->em);
        EmSetSub(2, 0x68, 0, r506_work->em);
        EmSetSub(3, 0x69, 0, r506_work->em);
        if (RsfCheck(G_ROOM_ID, 11) == 0) {
            EmSetSub(4, 0x59, 0, r506_work->em);
            EmSetSub(5, 0x5E, 0, r506_work->em);
        }
    } else {
        if (RsfCheck(G_ROOM_ID, 16) == 0) {
            r506_setDead();
        }
        if (RsfCheck(G_ROOM_ID, 13) == 0) {
            SceAtDataSet_exec(0x21, SCE_LEVEL10, 0, (TaskFunc) r506_eventS10, 0, 1);
        }
        if (RsfCheck(G_ROOM_ID, 14) == 0) {
            SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r506_eventS11, 0, 1);
        }
    }
    SceSetItemEvent(0xA, 0x92, 3, 8, (TaskFunc) r506_moveShelf, (TaskFunc) r506_movedShelf, (void*) 0x92, 0);
    SceSetItemEvent(0xB, 0x93, 4, 6, (TaskFunc) r506_moveShelf, (TaskFunc) r506_movedShelf, (void*) 0x93, 0);
    SceSetItemEvent(0xD, 0x94, 5, 9, (TaskFunc) r506_moveShelf, (TaskFunc) r506_movedShelf, (void*) 0x94, 0);
    SceSetItemEvent(0xE, 0x88, 6, 0xB, (TaskFunc) r506_moveShelf, (TaskFunc) r506_movedShelf, (void*) 0x88, 0);
    SceSetItemEvent(0xF, 0x8B, 7, 0xA, (TaskFunc) r506_moveShelf, (TaskFunc) r506_movedShelf, (void*) 0x8B, 0);
    SceExec(0x12, (TaskFunc) r506_initCesspit, 0, 0, SCE_PRIO_DEF_2, 0);
    EatMgr.registEffInfo(EAT_ET_ROOM0, (AtEffInfo*) &r506_eff_info);
}

// Per frame (14D40): once the item lies on the lid (Room_flg bit 2), area 9 gives way to area 30.
void R506Main()
{
    if (RsfCheck(G_ROOM_ID, 2) && SceAtCheckEnable(9) == 1) {
        SceAtSetEnable(0x1E, 1);
        SceAtSetEnable(9, 0);
    }
}

// The main game's areas and door parts off (14DB0): the dial door hidden, window 5 without damage, fence and
// collision; then the areas of the visit. On the second visit (Scenario_flg 193) door 0 is close-locked and
// the nests 6 and 7 are gone.
static void r506_initAt()
{
    cEmWindow* win;
    cEmDoor* door;
    cEm* em;

    SceAtSetEnable(7, 0);
    SceAtSetEnable(6, 0);
    SceAtSetEnable(0, 0);
    SceAtSetEnable(8, 0);
    SceAtSetEnable(0x1A, 0);
    SceAtSetEnable(0x17, 0);
    SmdSetTrans(0x23, 0);
    SmdSetTrans(0x20, 0);
    SmdSetTrans(0x21, 0);
    SmdSetTrans(0x22, 0);
    SmdSetTrans(0x32, 0);
    if (getRoomEtcWindow(5, &win, 1)) {
        win->SetEnableDamage(0);
        win->SetEnableFence(0, 0);
        win->SetAtariOff();
    }
    if (!ScfFlagChk(pG, SCF_c1)) {
        SceAtSetEnable(0x21, 0);
        SceAtSetEnable(0x1C, 0);
    } else {
        SceAtSetEnable(0x1B, 0);
        SceAtSetEnable(0x1D, 0);
        SceAtSetEnable(0x20, 0);
        SceAtSetEnable(0x23, 0);
        if (getRoomEtcDoor(0, &door, 1)) {
            door->setCloseLock();
        }
        if (getRoomEtc(6, ETC_NEST, &em, 0)) {
            em->be_flag &= ~2;
            em->be_flag &= ~0x20;
            em->hp = 0;
        }
        if (getRoomEtc(7, ETC_NEST, &em, 0)) {
            em->be_flag &= ~2;
            em->be_flag &= ~0x20;
            em->hp = 0;
        }
        SceAtSetEnable(0x89, 0);
        SceAtSetEnable(0x8A, 0);
        SceAtSetEnable(0x9D, 0);
    }
}

// Item event "already opened" (14FD8): the shelf / box of item `id` posed open (r105's table).
static void r506_movedShelf(int id)
{
    if (id == 0x92) {
        OpenBoxMain(0, 1, 0x19, 0x2B, 0x2C, -1);
    }
    if (id == 0x94) {
        OpenBoxMain(0, 1, 0x1A, 0x35, 0x36, -1);
    }
    if (id == 0x8B) {
        OpenBoxMain(0, 1, 0x1A, 0x37, 0x38, -1);
    }
    if (id == 0x88) {
        OpenBoxMain(OpenBoxDwXP, 1, 0x18, 0x39, 0xFFFFFFFF, -1);
    }
    if (id == 0x93) {
        OpenBoxMain(OpenBoxPosXM500, 1, 0x1B, 0x3B, 0xFFFFFFFF, 0x93);
    }
    SceExit();
}

// Item event opener (150C0): the shelf / box of item `id` opens; item 0x88's drawer brings enemy 133 once
// (Room_flg bit 15).
static void r506_moveShelf(int id)
{
    if (id == 0x88) {
        if (RsfCheck(G_ROOM_ID, 15) == 0) {
            SceExec(0x12, (TaskFunc) r506_shelfEm, 0, 0, SCE_PRIO_DEF_2, 0);
        }
    }
    if (id == 0x92) {
        OpenBoxMain(0, 0, 0x19, 0x2B, 0x2C, -1);
    }
    if (id == 0x94) {
        OpenBoxMain(0, 0, 0x1A, 0x35, 0x36, -1);
    }
    if (id == 0x8B) {
        OpenBoxMain(0, 0, 0x1A, 0x37, 0x38, -1);
    }
    if (id == 0x88) {
        OpenBoxMain(OpenBoxDwXP, 0, 0x18, 0x39, 0xFFFFFFFF, -1);
    }
    if (id == 0x93) {
        OpenBoxMain(OpenBoxPosXM500, 0, 0x1B, 0x3B, 0xFFFFFFFF, 0x93);
    }
}

// The item fell into the cesspit (15200, Room_flg bit 2): it becomes item 0x8A on the model of area 0x9B, and
// its area 0x8D is set again with radius 1.
static void r506_setItemModel(SCE_AT_DATA* at)
{
    SCE_AT_DATA* at2;

    RsfSet(G_ROOM_ID, 2);
    ((SCE_AT_ITEM*) at)->item.item_id = 0x8A;
    at2 = SceAtPtr(0x9B);
    if (((SCE_AT_ITEM*) at2)->item.pModel && ((SCE_AT_ITEM*) at)->item.pModel) {
        ((SCE_AT_ITEM*) at2)->item.pModel->pos = ((SCE_AT_ITEM*) at)->item.pModel->pos;
        ((SCE_AT_ITEM*) at2)->item.pModel->ang = ((SCE_AT_ITEM*) at)->item.pModel->ang;
        ((SCE_AT_ITEM*) at)->item.pModel->be_flag &= ~2;
        ((SCE_AT_ITEM*) at)->item.pModel = ((SCE_AT_ITEM*) at2)->item.pModel;
    }
    ((SCE_AT_ITEM*) at)->item.radius = 1.0f;
    SceAtSetEnable(0x8D, 0);
    SceAtSetEnable(0x8D, 1);
}

// Area 12 (15308): opens the cesspit lid (Room_flg bit 0).
static void r506_execOpenCover()
{
    cObj* obj;
    f32 step;

    RsfSet(G_ROOM_ID, 0);
    obj = SmdGetObjPtr(0x30);
    SndCall(6, 0x5F, &obj->pos, 0, 0, 0);
    step = 0.06981317f;
    for (;;) {
        obj->pList->ang.z -= step;
        if (obj->pList->ang.z < -0.73f) {
            obj->pList->ang.z = -0.73f;
            break;
        }
        SceSleep(1);
    }
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtSetEnable(9, 1);
    }
    SceExit();
}

// Shooting the cover's hit box knocks it off and drops the lid (15410, Room_flg bit 1).
static void r506_checkCloseCover()
{
    cObj* cover;
    cObj* lid;
    cEmHit* hit;
    f32 spd;

    cover = SmdGetObjPtr(0x31);
    lid = SmdGetObjPtr(0x30);
    cover->be_flag |= 0x20;
    lid->be_flag |= 0x20;
    hit = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &cover->pos, &cover->ang, 0);
    YarareInitCube(hit, 0.0f, 0.0f, 50.0f, 100.0f, 2000.0f, 100.0f, 0, YAT_FLAG_ON);
    for (;;) {
        if (hit->ckStatus() == 1) {
            break;
        }
        SceSleep(1);
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x10, 0, ESP_CORE_KIND_NONE, 0, 0);
    SndCall(6, 0x5D, &cover->pos, 0, 0, 0);
    cover->be_flag &= ~2;
    SceAtSetEnable(0x11, 1);
    RsfSet(G_ROOM_ID, 1);
    spd = 0.0f;
    for (;;) {
        lid->pList->ang.z += spd;
        if (lid->pList->ang.z > 0.69f) {
            break;
        }
        SceSleep(1);
        spd += 0.01745329f;
    }
    lid->pList->ang.z = 0.69f;
    SndCall(6, 0x5E, &lid->pos, 0, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x11, 0, ESP_CORE_KIND_NONE, 0, 0);
    RsfSet(G_ROOM_ID, 1);
    lid->pList->ang.z -= 0.06981317f;
    SceSleep(1);
    lid->pList->ang.z -= 0.02617994f;
    SceSleep(1);
    lid->pList->ang.z += 0.02617994f;
    SceSleep(1);
    lid->pList->ang.z += 0.06981317f;
    SceSleep(1);
    SceExit();
}

// Cesspit state 0 (15710; cover still on, Room_flg bit 1 clear): the item found now falls in; when the cover
// comes off, the find SE changes, area 0x11 goes on, area 12 gets the lid opener and state 1 follows.
void r506_checkCesspit0()
{
    SCE_AT_DATA* at = SceAtPtr(0x8D);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 1)) {
            break;
        }
        if (RsfCheck(G_ROOM_ID, 2) == 0 && SceAtItemFindFlgCk(0x8D) == 1) {
            r506_setItemModel(at);
        }
        SceSleep(1);
    }
    ((SCE_AT_ITEM*) at)->item.se_no = 0x5B;
    SceAtSetEnable(0x11, 1);
    if (RsfCheck(G_ROOM_ID, 2)) {
        SceAtSetEnable(0x8D, 0);
    }
    SceAtDataSet_exec(0xC, SCE_LEVEL10, 0, (TaskFunc) r506_execOpenCover, 0, 1);
    SceAtSetEnable(9, 0);
    r506_checkCesspit1();
}

// Cesspit state 1 (15858; cover off, lid closed, Room_flg bit 0 clear): the lid opener (area 12) goes off while
// the item is in the air or found and comes back once it is taken (Room_flg[0] 0x04000000 / 0x02000000); when
// the lid opens the item sits on it; exits if the item is already taken, else state 2.
void r506_checkCesspit1()
{
    SCE_AT_DATA* at = SceAtPtr(0x8D);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 0)) {
            break;
        }
        if (RsfCheck(G_ROOM_ID, 2) == 0) {
            if (!(pG->Room_flg[0] & 0x04000000)) {
                SCE_AT_DATA* at2 = SceAtPtr(0x8D);

                if (((SCE_AT_ITEM*) at2)->item.pModel &&
                    ((cEmItem*) ((SCE_AT_ITEM*) at2)->item.pModel)->ckStatus() == 3) {
                    SceAtSetEnable(0xC, 0);
                }
                if (SceAtItemFindFlgCk(0x8D) == 1) {
                    SceAtSetEnable(0xC, 0);
                    pG->Room_flg[0] |= 0x04000000;
                }
            } else if (!(pG->Room_flg[0] & 0x02000000)) {
                if (SceAtItemFlgCk(0x8D) == 1) {
                    SceAtSetEnable(0xC, 1);
                    pG->Room_flg[0] |= 0x02000000;
                }
            }
        }
        SceSleep(1);
    }
    ((SCE_AT_ITEM*) at)->item.se_no = 0x5A;
    SceAtSetEnable(0x11, 0);
    SceAtSetEnable(0xC, 0);
    if (SceAtItemFlgCk(0x8D) == 1) {
        SceExit();
    }
    if (RsfCheck(G_ROOM_ID, 2)) {
        ((SCE_AT_ITEM*) at)->item.ctrl_flag |= 0x10;
        ((SCE_AT_ITEM*) at)->item.pModel->pos.y += 10.0f;
        SceAtSetEnable(0x8D, 1);
    }
    r506_checkCesspit2();
}

// Cesspit state 2 (15A70; lid open): waits for the item to be found and drops it in once (Room_flg bit 2).
void r506_checkCesspit2()
{
    SCE_AT_DATA* at = SceAtPtr(0x8D);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 2) == 0 && SceAtItemFindFlgCk(0x8D) == 1) {
            r506_setItemModel(at);
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// Cesspit setup from the saved state (15B28): bit 1 clear -> cover on (hit box + state 0); bit 1 set, bit 0 clear
// -> cover off, lid closed (area 12 opens it, state 1); bit 0 set -> lid open (state 2).
static void r506_initCesspit()
{
    SCE_AT_DATA* at = SceAtPtr(0x8D);

    SceAtSetEnable(0x9B, 1);
    SmdGetObjPtr(0x30)->be_flag |= 0x20;
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        SceExec(0x12, (TaskFunc) r506_checkCloseCover, 0, 0, SCE_PRIO_DEF_2, 0);
        SceExec(0x12, (TaskFunc) r506_checkCesspit0, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtSetEnable(0x11, 0);
        SceAtSetEnable(0x8D, 1);
    } else {
        SmdGetObjPtr(0x31)->be_flag &= ~2;
        if (RsfCheck(G_ROOM_ID, 0) == 0) {
            SmdGetObjPtr(0x30)->pList->ang.z = 0.69f;
            SceAtDataSet_exec(0xC, SCE_LEVEL10, 0, (TaskFunc) r506_execOpenCover, 0, 1);
            SceAtSetEnable(9, 0);
            if (RsfCheck(G_ROOM_ID, 2)) {
                SceAtSetEnable(0x8D, 1);
                SceAtSetEnable(0x8D, 0);
                SceAtSetEnable(0x11, 1);
            } else if (SceAtItemFindFlgCk(0x8D) == 1) {
                SceAtSetEnable(0x11, 1);
                SceAtSetEnable(0x8D, 1);
            } else {
                SceAtSetEnable(0x11, 1);
            }
            SceExec(0x12, (TaskFunc) r506_checkCesspit1, 0, 0, SCE_PRIO_DEF_2, 0);
        } else {
            SmdGetObjPtr(0x30)->pList->ang.z = -0.73f;
            SceAtSetEnable(0x11, 0);
            if (SceAtItemFlgCk(0x8D) == 0) {
                SceExec(0x12, (TaskFunc) r506_checkCesspit2, 0, 0, SCE_PRIO_DEF_2, 0);
            }
        }
    }
    SceSleep(1);
    if (RsfCheck(G_ROOM_ID, 2)) {
        r506_setItemModel(at);
    } else {
        SceAtSetEnable(0x1E, 0);
    }
    SceExit();
}

// Area 29, once (15DE0, Room_flg bit 11): the far handles make room (at most 5 Ganados stay), then up to four
// more (107..110) by the number alive: 0..5 alive all four, 6 three, 7 two, 8 one.
static void r506_EmSet()
{
    RsfSet(G_ROOM_ID, 11);
    EmFarDelete(5, 6, 1, r506_work->em);
    switch (SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        setEm(0x6B, -1, 1, 1, 1);
        SceSleep(1);
    case 6:
        setEm(0x6C, -1, 1, 1, 1);
        SceSleep(1);
    case 7:
        setEm(0x6D, -1, 1, 1, 1);
        SceSleep(1);
    case 8:
        setEm(0x6E, -1, 1, 1, 1);
        break;
    }
    SceExit();
}

// The drawer of item 0x88 (15EE8, Room_flg bit 15): enemy 133 comes, kept awake while the game is suspended
// (Status_flg STA_SUSPEND) inside an event bracket.
static void r506_shelfEm()
{
    cEm* em;

    RsfSet(G_ROOM_ID, 15);
    em = setEm(0x85, -1, 1, 1, 1);
    if (em == 0) {
        SceExit();
    }
    em->setNoSuspend(1);
    SceEventStart(0);
    while (StaFlagChk(pG, STA_SUSPEND)) {
        SceSleep(1);
    }
    SceEventEnd(0);
    em->setNoSuspend(0);
    SceExit();
}

// First entry (15FE0, Room_flg bit 10): the mission start screen of chapter 21, black, the r506s00 event,
// area 156, the room's music table and the map screen.
static void r506_missionStart()
{
    SceSleep(1);
    RsfSet(G_ROOM_ID, 10);
    SceEventStart(0);
    sw_AdaMissionStartInit(r506_work->start, 21);
    while (sw_AdaMissionStartMove(r506_work->start)) {
        SceSleep(1);
    }
    FadeSetW(1, 0, 0, 0);
    SceSleep(2);
    sw_AdaMissionStartQuit(r506_work->start);
    sw_AdaMissionStartDump(r506_work->start);
    sw_AdaMissionStartDelete(r506_work->start);
    FadeKill(1);
    SceEventEnd(0);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r506s00.evd", 0, EvtReadFlagNone);
    SceEventEnd(0);
    SceAtExecute(0x9C);
    FadeSetW(1, 0, 0, 0);
    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    SndBgmTblSet(0x506, 1);
    SubScreenOpen(SS_OPEN_MAP, SS_ATTR_EVENT);
    SceExit();
}

// Area 33, second visit (161F8, Room_flg bit 13): event r506s10.
static void r506_eventS10()
{
    RsfSet(G_ROOM_ID, 13);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r506s10.evd", 0, EvtReadFlagNone);
    SceEventEnd(0);
    SceExit();
}

// Area 28, second visit (16268, Room_flg bit 14): event r506s11, black, Scenario_flg 190 and area 34 (the way out).
static void r506_eventS11()
{
    RsfSet(G_ROOM_ID, 14);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r506s11.evd", 0, EvtReadFlagNone);
    SceEventEnd(0);
    FadeSetW(1, 0, 0, 0);
    ScfFlagOn(pG, SCF_be);
    SceAtExecute(0x22);
    SceExit();
}

// Battle stream (16358; r105's without the room music): Room_flg[0] 0x10000000 mirrors SceCkFindPL; on the
// rising edge stream 69 starts, on the falling edge it fades out over 600 frames (0x08000000 = playing).
static void r506_StreamChk()
{
    pG->Room_flg[0] &= ~0x08000000;
    for (;;) {
        if (SceCkFindPL(0) == 1) {
            pG->Room_flg[0] |= 0x10000000;
        } else {
            pG->Room_flg[0] &= ~0x10000000;
        }
        if (pG->Room_flg[0] & 0x10000000) {
            if (!(pG->Room_flg[0] & 0x08000000)) {
                pG->Room_flg[0] |= 0x08000000;
                SndStrReq(0, 0x45, 0x80000003, 0, 0, 0.0f);
                SceSleep(30);
            }
        } else if (pG->Room_flg[0] & 0x08000000) {
            pG->Room_flg[0] &= ~0x08000000;
            SndStrReq(0, 0x45, 4, 600, 0, 0.0f);
            SceSleep(30);
        }
        SceSleep(1);
    }
}

// Second visit, once (16478, Room_flg bit 16): the first visit's enemies are dead.
static void r506_setDead()
{
    RsfSet(G_ROOM_ID, 16);
    r506_emDieOn(0x59);
    r506_emDieOn(0x5E);
    r506_emDieOn(0x72);
    r506_emDieOn(0x6B);
    r506_emDieOn(0x6C);
    r506_emDieOn(0x6D);
    r506_emDieOn(0x6E);
    r506_emDieOn(0x85);
    r506_emDieOn(0x65);
    r506_emDieOn(0x66);
    r506_emDieOn(0x68);
    r506_emDieOn(0x69);
    r506_emDieOn(0x6F);
    r506_emDieOn(0x70);
    r506_emDieOn(0x71);
    r506_emDieOn(0x7C);
}
