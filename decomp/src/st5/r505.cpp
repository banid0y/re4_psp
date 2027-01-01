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
#include "emhit.h"
#include "emitem.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "esp.h"
#include "player.h"
#include "snd.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced

// Room 5-05, Separate Ways: the valley house (r103's map). Written from the PS2's st5_0.rel (R505Init 13330):
// the cesspit with its cover, lid and item (r103's, on the room save flags), the six Ganados that find the player
// together, the second visit's dead enemies (Scenario_flg 193), three shelves, the rack and Ada's ladder motions.

struct R505Work {
    u8 pad[1];
};

static R505Work* r505_work;

// Hit effects of attribute type 4 (3D6D8; the same table as r105's)
static const AtEffInfo r505_eff_info = {
    1, {1, 0x2C}, {1, 0x2F}, {1, 0x2E}, {1, 0x2D}, {1, 0x20}, {1, 0x20}, {1, 0x2B}, {1, 0x2F},
};

static void r505_setLadderMotion(int no);
static void r505_initAt();
static void r505_openedShelf(int id);
static void r505_openShelf(int id);
static void r505_setItemModel(SCE_AT_DATA* at);
static void r505_execOpenCover();
static void r505_checkCloseCover();
void r505_checkCesspit0();
void r505_checkCesspit1();
void r505_checkCesspit2();
static void r505_initCesspit();
static void r505_checkFind();
static void r505_setDead();
static void r505_strStart();

// Death bit of entry `no` of the room's enemy list (the PS2's inline: nothing when there is no list).
static inline void r505_emDieOn(u32 no)
{
    if (pG->em_list_no >= 0) {
        u32* tbl = EM_FLG_ROW(pG->em_list_no);

        tbl[no >> 5] |= 0x80000000 >> (no & 31);
    }
}

void R505Init()
{
    cEmRack* rack;

    r505_work = (R505Work*) MEM_CALLOC(1, 1, 0xd);
    r505_initAt();
    if (!ScfFlagChk(pG, SCF_c1)) {
        if (RsfCheck(G_ROOM_ID, 6) == 0) {
            SceExec(0x12, (TaskFunc) r505_checkFind, 0, 0, SCE_PRIO_DEF_2, 0);
        }
    } else {
        if (RsfCheck(G_ROOM_ID, 7) == 0) {
            r505_setDead();
        }
    }
    SceExec(0x12, (TaskFunc) r505_initCesspit, 0, 0, SCE_PRIO_DEF_2, 0);
    EatMgr.registEffInfo(EAT_ET_ROOM0, (AtEffInfo*) &r505_eff_info);
    if (getRoomEtcRack(6, &rack, 1)) {
        rack->setRange(0.0f, 3000.0f, 0.0f, 3000.0f);
    }
    SceSetItemEvent(7, 0x92, 3, 0xA, (TaskFunc) r505_openShelf, (TaskFunc) r505_openedShelf, (void*) 7, 0);
    SceSetItemEvent(8, 0x81, 4, 0xB, (TaskFunc) r505_openShelf, (TaskFunc) r505_openedShelf, (void*) 8, 0);
    SceSetItemEvent(9, 0x83, 5, 9, (TaskFunc) r505_openShelf, (TaskFunc) r505_openedShelf, (void*) 9, 0);
    SceExec(0x12, (TaskFunc) r505_strStart, 0, 0, SCE_PRIO_DEF_2, 0);
    r505_setLadderMotion(0);
    r505_setLadderMotion(1);
}

// Per frame (13530): once the item lies on the lid (Room_flg bit 2), area 3 gives way to area 15.
void R505Main()
{
    if (RsfCheck(G_ROOM_ID, 2) && SceAtCheckEnable(3) == 1) {
        SceAtSetEnable(0xF, 1);
        SceAtSetEnable(3, 0);
    }
}

// Ada's climb motions on ladder `no` (135A0; r400's setLadderMotion with this room's archive numbers).
static void r505_setLadderMotion(int no)
{
    cObjLadder* ladder;
    void* das;

    if (getRoomEtcLadder(no, &ladder, 1)) {
        if (pG->pl_type == 2) {
            if (EtcGetDasAddr(ETC_HASIGO00, &das)) {
                void* mot[20];

                mot[0] = ROOM_ARC_PTR(pG->pRoom, 0x29);
                mot[1] = ROOM_ARC_PTR(pG->pRoom, 0x2A);
                mot[2] = ROOM_ARC_PTR(pG->pRoom, 0x2B);
                mot[3] = ROOM_ARC_PTR(pG->pRoom, 0x2C);
                mot[4] = ROOM_ARC_PTR(pG->pRoom, 0x2D);
                mot[5] = ROOM_ARC_PTR(pG->pRoom, 0x2E);
                mot[6] = GetEtcAddr(das, "et06000.fcv");
                mot[7] = GetEtcAddr(das, "et06001.fcv");
                mot[8] = GetEtcAddr(das, "et06002.fcv");
                mot[9] = ROOM_ARC_PTR(pG->pRoom, 0x2F);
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

// The areas of the visit (13780): first visit areas 168..171 off, second visit (Scenario_flg 193) areas 13 and 128 off.
static void r505_initAt()
{
    SceAtSetActColor(2, 1);
    if (!ScfFlagChk(pG, SCF_c1)) {
        SceAtSetEnable(0xA8, 0);
        SceAtSetEnable(0xA9, 0);
        SceAtSetEnable(0xAA, 0);
        SceAtSetEnable(0xAB, 0);
    } else {
        SceAtSetEnable(0xD, 0);
        SceAtSetEnable(0x80, 0);
    }
}

// Item event "already opened" (13810): the shelf of area `id` posed open.
static void r505_openedShelf(int id)
{
    if (id == 7) {
        OpenBoxMain(0, 1, 0x1A, 0x57, 0x58, -1);
    } else if (id == 8) {
        OpenBoxMain(0, 1, 0x1A, 0x59, 0x5A, -1);
    } else if (id == 9) {
        OpenBoxMain(0, 1, 0x1A, 0x5B, 0x5C, -1);
    }
    SceExit();
}

// Item event opener (138A0): the shelf of area `id` opens.
static void r505_openShelf(int id)
{
    if (id == 7) {
        OpenBoxMain(0, 0, 0x1A, 0x57, 0x58, -1);
    } else if (id == 8) {
        OpenBoxMain(0, 0, 0x1A, 0x59, 0x5A, -1);
    } else if (id == 9) {
        OpenBoxMain(0, 0, 0x1A, 0x5B, 0x5C, -1);
    }
}

// The item fell into the cesspit (13928, Room_flg bit 2): it becomes item 0x89 on the model of area 0x9E, and
// its area 0x8A is set again with radius 1.
static void r505_setItemModel(SCE_AT_DATA* at)
{
    SCE_AT_DATA* at2;

    RsfSet(G_ROOM_ID, 2);
    ((SCE_AT_ITEM*) at)->item.item_id = 0x89;
    at2 = SceAtPtr(0x9E);
    if (((SCE_AT_ITEM*) at2)->item.pModel && ((SCE_AT_ITEM*) at)->item.pModel) {
        ((SCE_AT_ITEM*) at2)->item.pModel->pos = ((SCE_AT_ITEM*) at)->item.pModel->pos;
        ((SCE_AT_ITEM*) at2)->item.pModel->ang = ((SCE_AT_ITEM*) at)->item.pModel->ang;
        ((SCE_AT_ITEM*) at)->item.pModel->be_flag &= ~2;
        ((SCE_AT_ITEM*) at)->item.pModel = ((SCE_AT_ITEM*) at2)->item.pModel;
    }
    ((SCE_AT_ITEM*) at)->item.radius = 1.0f;
    SceAtSetEnable(0x8A, 0);
    SceAtSetEnable(0x8A, 1);
}

// Area 10 (13A30): opens the cesspit lid (Room_flg bit 0).
static void r505_execOpenCover()
{
    cObj* obj;
    f32 step;

    RsfSet(G_ROOM_ID, 0);
    obj = SmdGetObjPtr(0x53);
    SndCall(6, 9, &obj->pos, 0, 0, 0);
    step = 0.06981317f;
    for (;;) {
        obj->pList->ang.x -= step;
        if (obj->pList->ang.x < -1.83f) {
            obj->pList->ang.x = -1.83f;
            break;
        }
        SceSleep(1);
    }
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtSetEnable(3, 1);
    }
    SceExit();
}

// Shooting the cover's hit box knocks it off and drops the lid (13B38, Room_flg bit 1).
static void r505_checkCloseCover()
{
    cObj* cover;
    cObj* lid;
    cEmHit* hit;
    f32 spd;

    cover = SmdGetObjPtr(0x52);
    lid = SmdGetObjPtr(0x53);
    cover->be_flag |= 0x20;
    lid->be_flag |= 0x20;
    cover->ang.x = -0.5235988f;
    hit = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &cover->pos, &cover->ang, 0);
    YarareInitCube(hit, 0.0f, 0.0f, 50.0f, 100.0f, 1200.0f, 100.0f, 0, YAT_FLAG_ON);
    for (;;) {
        if (hit->ckStatus() == 1) {
            break;
        }
        SceSleep(1);
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x10, 0, ESP_CORE_KIND_NONE, 0, 0);
    SndCall(6, 7, &cover->pos, 0, 0, 0);
    cover->be_flag &= ~2;
    SceAtSetEnable(6, 1);
    RsfSet(G_ROOM_ID, 1);
    spd = 0.0f;
    for (;;) {
        lid->pList->ang.x += spd;
        if (lid->pList->ang.x > 1.12f) {
            break;
        }
        SceSleep(1);
        spd += 0.01745329f;
    }
    lid->pList->ang.x = 1.12f;
    SndCall(6, 8, &lid->pos, 0, 0, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x11, 0, ESP_CORE_KIND_NONE, 0, 0);
    RsfSet(G_ROOM_ID, 1);
    lid->pList->ang.x -= 0.06981317f;
    SceSleep(1);
    lid->pList->ang.x -= 0.02617994f;
    SceSleep(1);
    lid->pList->ang.x += 0.02617994f;
    SceSleep(1);
    lid->pList->ang.x += 0.06981317f;
    SceSleep(1);
    SceExit();
}

// Cesspit state 0 (13E50; cover still on, Room_flg bit 1 clear): the item found now falls in; when the cover
// comes off, the find SE changes, area 6 goes on, area 10 gets the lid opener and state 1 follows.
void r505_checkCesspit0()
{
    SCE_AT_DATA* at = SceAtPtr(0x8A);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 1)) {
            break;
        }
        if (RsfCheck(G_ROOM_ID, 2) == 0 && SceAtItemFindFlgCk(0x8A) == 1) {
            r505_setItemModel(at);
        }
        SceSleep(1);
    }
    ((SCE_AT_ITEM*) at)->item.se_no = 5;
    SceAtSetEnable(6, 1);
    if (RsfCheck(G_ROOM_ID, 2)) {
        SceAtSetEnable(0x8A, 0);
    }
    SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r505_execOpenCover, 0, 1);
    SceAtSetEnable(3, 0);
    r505_checkCesspit1();
}

// Cesspit state 1 (13F98; cover off, lid closed, Room_flg bit 0 clear): the lid opener (area 10) goes off while
// the item is in the air or found and comes back once it is taken (Room_flg[0] 0x80000000 / 0x40000000); when
// the lid opens the item sits on it; exits if the item is already taken, else state 2.
void r505_checkCesspit1()
{
    SCE_AT_DATA* at = SceAtPtr(0x8A);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 0)) {
            break;
        }
        if (RsfCheck(G_ROOM_ID, 2) == 0) {
            if (!(pG->Room_flg[0] & 0x80000000)) {
                SCE_AT_DATA* at2 = SceAtPtr(0x8A);

                if (((SCE_AT_ITEM*) at2)->item.pModel &&
                    ((cEmItem*) ((SCE_AT_ITEM*) at2)->item.pModel)->ckStatus() == 3) {
                    SceAtSetEnable(0xA, 0);
                }
                if (SceAtItemFindFlgCk(0x8A) == 1) {
                    SceAtSetEnable(0xA, 0);
                    pG->Room_flg[0] |= 0x80000000;
                }
            } else if (!(pG->Room_flg[0] & 0x40000000)) {
                if (SceAtItemFlgCk(0x8A) == 1) {
                    SceAtSetEnable(0xA, 1);
                    pG->Room_flg[0] |= 0x40000000;
                }
            }
        }
        SceSleep(1);
    }
    ((SCE_AT_ITEM*) at)->item.se_no = 4;
    SceAtSetEnable(6, 0);
    SceAtSetEnable(0xA, 0);
    if (SceAtItemFlgCk(0x8A) == 1) {
        SceExit();
    }
    if (RsfCheck(G_ROOM_ID, 2)) {
        ((SCE_AT_ITEM*) at)->item.ctrl_flag |= 0x10;
        ((SCE_AT_ITEM*) at)->item.pModel->pos.y += 10.0f;
        SceAtSetEnable(0x8A, 1);
    }
    r505_checkCesspit2();
}

// Cesspit state 2 (141A8; lid open): waits for the item to be found and drops it in once (Room_flg bit 2).
void r505_checkCesspit2()
{
    SCE_AT_DATA* at = SceAtPtr(0x8A);

    for (;;) {
        if (RsfCheck(G_ROOM_ID, 2) == 0 && SceAtItemFindFlgCk(0x8A) == 1) {
            r505_setItemModel(at);
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// Cesspit setup from the saved state (14260): bit 1 clear -> cover on (hit box + state 0); bit 1 set, bit 0 clear
// -> cover off, lid closed (area 10 opens it, state 1); bit 0 set -> lid open (state 2).
static void r505_initCesspit()
{
    SCE_AT_DATA* at = SceAtPtr(0x8A);

    SceAtSetEnable(0x9E, 1);
    SmdGetObjPtr(0x53)->be_flag |= 0x20;
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        SceExec(0x12, (TaskFunc) r505_checkCloseCover, 0, 0, SCE_PRIO_DEF_2, 0);
        SceExec(0x12, (TaskFunc) r505_checkCesspit0, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtSetEnable(6, 0);
        SceAtSetEnable(0x8A, 1);
    } else {
        SmdGetObjPtr(0x52)->be_flag &= ~2;
        if (RsfCheck(G_ROOM_ID, 0) == 0) {
            SmdGetObjPtr(0x53)->pList->ang.x = 1.12f;
            SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r505_execOpenCover, 0, 1);
            SceAtSetEnable(3, 0);
            if (RsfCheck(G_ROOM_ID, 2)) {
                SceAtSetEnable(0x8A, 1);
                SceAtSetEnable(0x8A, 0);
                SceAtSetEnable(6, 1);
            } else if (SceAtItemFindFlgCk(0x8A) == 1) {
                SceAtSetEnable(6, 1);
                SceAtSetEnable(0x8A, 1);
            } else {
                SceAtSetEnable(6, 1);
            }
            SceExec(0x12, (TaskFunc) r505_checkCesspit1, 0, 0, SCE_PRIO_DEF_2, 0);
        } else {
            SmdGetObjPtr(0x53)->pList->ang.x = -1.83f;
            SceAtSetEnable(6, 0);
            if (SceAtItemFlgCk(0x8A) == 0) {
                SceExec(0x12, (TaskFunc) r505_checkCesspit2, 0, 0, SCE_PRIO_DEF_2, 0);
            }
        }
    }
    SceSleep(1);
    if (RsfCheck(G_ROOM_ID, 2)) {
        r505_setItemModel(at);
    } else {
        SceAtSetEnable(0xF, 0);
    }
    SceExit();
}

// First visit (14518): as soon as one of the six Ganados (list entries 95, 96, 97, 99, 122, 123) finds the
// player, all of them do (Room_flg bit 6).
static void r505_checkFind()
{
    int list[6] = {0x5F, 0x60, 0x61, 0x63, 0x7A, 0x7B};   // 3D6C0
    int i;

    SceSleep(1);
    for (;;) {
        for (i = 0; i < 6; i++) {
            cEm* em = GetEmPtrFromList(list[i]);

            if (em && ((cEmGanado*) em)->ckFindPL()) {
                break;
            }
        }
        if (i < 6) {
            break;
        }
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 6);
    for (i = 0; i < 6; i++) {
        cEm* em = GetEmPtrFromList(list[i]);

        if (em) {
            ((cEmGanado*) em)->setFindPL();
        }
    }
    SceExit();
}

// Second visit, once (14650, Room_flg bit 7): the first visit's enemies are dead, enemy 86 is set.
static void r505_setDead()
{
    RsfSet(G_ROOM_ID, 7);
    r505_emDieOn(0x62);
    r505_emDieOn(0x5F);
    r505_emDieOn(0x60);
    r505_emDieOn(0x61);
    r505_emDieOn(0x63);
    r505_emDieOn(0x7A);
    r505_emDieOn(0x7B);
    r505_emDieOn(0x73);
    r505_emDieOn(0x74);
    r505_emDieOn(0x75);
    r505_emDieOn(0x76);
    r505_emDieOn(0x77);
    setEm(0x56, -1, 1, 1, 1);
}

// The room's stream after 149 frames (14870).
static void r505_strStart()
{
    u32 i;

    for (i = 1; i < 150; i++) {
        SceSleep(1);
    }
    SndRoomStrStart(1, 0xF, 1);
    SceExit();
}
