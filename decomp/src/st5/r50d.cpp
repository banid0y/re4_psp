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

// Room 5-0D, Separate Ways: the village path between r50e and r50f (r20a's map). Written from the PS2's
// st5_0.rel (R50dInit 1CE78): the hook shot point, the locked door 17 and its message, five item boxes, the
// Ganados set by the side the player comes from, and Scenario_flg bits 199 / 200 once item 27 is owned.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1FF0):
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap
// PS2-only: the real function takes 8 motions (st5_ps2.h declares 7, one short of the mangled name):
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi

struct R50dWork {
    cEmDoor* door;      // 0x00  door 17 (0 when the room has none)
    u32 x4;
    cEmWrap em[11];     // 0x08  [0..4] list entries 15, 20, 21, 22, 23
};

struct R50dEmSet {
    u32 no;     // enemy list entry
    u32 wrap;   // its handle in R50dWork::em
};

static R50dWork* r50d_work;

// D_3c028
static R50dEmSet r50d_emTbl[5] = {
    {15, 0},
    {20, 1},
    {21, 2},
    {22, 3},
    {23, 4},
};

static void r50d_checkItem();
static void r50d_openBox(int id);
static void r50d_openedBox(int id);
static void r50d_doorLocked();
static void r50d_setEmFromR50e();
static void r50d_resetEm();
static void r50d_setEmFromR50f();
static void r50d_setEm();

void R50dInit()
{
    r50d_work = (R50dWork*) MEM_CALLOC(sizeof(R50dWork), 1, 0xd);
    WireSetMot(4, 0, 0, 0, 0, 0, 0, (u32) ROOM_ARC_PTR(pG->pRoom, 0x23), (u32) PL_ARC_PTR(pG->pPlayer, 0x92));
    if (getRoomEtcDoor(17, &r50d_work->door, 1) == 0) {
        r50d_work->door = 0;
    } else {
        r50d_work->door->setCloseLock();
        SceAtDataSet_exec(2, SCE_LEVEL10, 0, (TaskFunc) r50d_doorLocked, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        SceAtSetEnable(5, 0);
    }
    SceSetItemEvent(7, 136, 2, 9, (TaskFunc) r50d_openBox, (TaskFunc) r50d_openedBox, (void*) 33, 0);
    SceSetItemEvent(8, 144, 3, 10, (TaskFunc) r50d_openBox, (TaskFunc) r50d_openedBox, (void*) 35, 0);
    SceSetItemEvent(12, 138, 4, 11, (TaskFunc) r50d_openBox, (TaskFunc) r50d_openedBox, (void*) 38, 0);
    SceSetItemEvent(11, 128, 5, 12, (TaskFunc) r50d_openBox, (TaskFunc) r50d_openedBox, (void*) 39, 0);
    SceSetItemEvent(14, 145, 6, 13, (TaskFunc) r50d_openBox, (TaskFunc) r50d_openedBox, (void*) 42, 0);
    SceAtSetActColor(13, 1);
    if (pG->room_id_prev == 0x50e) {
        r50d_setEmFromR50e();
    } else if (pG->room_id_prev == 0x50f) {
        r50d_setEmFromR50f();
    }
    SceAtDataSet_exec(21, SCE_LEVEL10, 0, (TaskFunc) r50d_resetEm, 0, 1);
    SceAtDataSet_exec(20, SCE_LEVEL10, 0, (TaskFunc) r50d_setEm, 0, 1);
    SceExec(0x12, (TaskFunc) r50d_checkItem, 0, 0, SCE_PRIO_DEF_2, 0);
}

void R50dMain()
{
}

// Waits for item 27 (1D100), then sets Scenario_flg bits 199 and 200 (word 6: 0x01000000, 0x00800000).
static void r50d_checkItem()
{
    while (ItemMgr.num(27) == 0) {
        SceSleep(1);
    }
    ScfFlagOn(pG, 199);
    ScfFlagOn(pG, 200);
    SceExit();
}

// Item event (1D180): opens the box of object `id` (jump table D_3dba0, ids 33..42).
static void r50d_openBox(int id)
{
    switch (id) {
    case 33:
        OpenBoxMain(OpenBoxPartsUpXM, 0, 91, id, -1, -1);
        break;
    case 35:
    case 38:
    case 39:
        OpenBoxMain(OpenBoxPartsUpZP, 0, 91, id, -1, -1);
        break;
    case 42:
        OpenBoxMain(OpenBoxPosXP500, 0, 27, id, -1, -1);
        break;
    }
}

// Item event "already opened" (1D200): the same boxes posed open (jump table D_3dbd0).
static void r50d_openedBox(int id)
{
    switch (id) {
    case 33:
        OpenBoxMain(OpenBoxPartsUpXM, 1, 91, id, -1, -1);
        break;
    case 35:
    case 38:
    case 39:
        OpenBoxMain(OpenBoxPartsUpZP, 1, 91, id, -1, -1);
        break;
    case 42:
        OpenBoxMain(OpenBoxPosXP500, 1, 27, id, -1, -1);
        break;
    }
    SceExit();
}

// Area 2, the locked door 17 (1D288): the first time (Room_flg bit 7) camera cut 7, message 0 and area 5 on;
// afterwards the lock sound and message 1 or 0 by pG->Room_flg[2] bit 0.
static void r50d_doorLocked()
{
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        SceEventStart(0);
        CamCtrl.CutCall(7);
        SndCall(6, 3, 0, 0, 0, 0);
        while (!CamCtrl.IsMotionEnd()) {
            SceSleep(1);
        }
        SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        RsfSet(G_ROOM_ID, 7);
        SceAtSetEnable(5, 1);
        SceEventEnd(0);
    } else {
        SndCall(6, 3, 0, 0, 0, 0);
        if (pG->Room_flg[2] & 0x80000000) {
            SceMesSet(1, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        } else {
            SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        }
    }
    SceExit();
}

// Coming from r50e (1D448): enemies 15, 20, 21, 22, 23 and area 20 off.
static void r50d_setEmFromR50e()
{
    r50d_work->em[0].setEm(15, -1, 0, 1, 1);
    r50d_work->em[1].setEm(20, -1, 0, 1, 1);
    r50d_work->em[2].setEm(21, -1, 0, 1, 1);
    r50d_work->em[3].setEm(22, -1, 0, 1, 1);
    r50d_work->em[4].setEm(23, -1, 0, 1, 1);
    SceAtSetEnable(20, 0);
}

// Area 21 (1D518): the far enemies deleted, their list entries marked "not set" again, area 20 on.
static void r50d_resetEm()
{
    EmFarDelete(0, 11, 1, r50d_work->em);
    pG->Em_list[15].be_flag &= ~2;
    pG->Em_list[20].be_flag &= ~2;
    pG->Em_list[21].be_flag &= ~2;
    pG->Em_list[22].be_flag &= ~2;
    pG->Em_list[23].be_flag &= ~2;
    SceAtSetEnable(20, 1);
    SceExit();
}

// Coming from r50f (1D5C8): nothing.
static void r50d_setEmFromR50f()
{
}

// Area 20 (1D5D0): the far enemies deleted, then the five enemies of the table one per frame while fewer than
// 8 Ganados (ids 0x10..0x20) are alive; area 21 on.
static void r50d_setEm()
{
    int i;

    EmFarDelete(0, 11, 1, r50d_work->em);
    for (i = 0; i < 5 && SceCountEmAlive(0x10, 0x20) < 8; i++) {
        r50d_work->em[r50d_emTbl[i].wrap].setEm(r50d_emTbl[i].no, -1, 0, 1, 1);
        SceSleep(1);
    }
    SceAtSetEnable(21, 1);
    SceExit();
}
