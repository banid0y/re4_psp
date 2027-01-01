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

// Room 5-0B, Separate Ways (r209's map). Written from the PS2's st5_0.rel (R50bInit 1BF30): the Ganado of list
// entry 160 who carries the key item (item area 128) on a glowing object, shown by camera cut 12 on area 25,
// the enemies of areas 26 and 0, the beetle of the room and the battle music.

struct R50bWork {
    cEmWrap em[3];        // 0x00  [0] list entry 160 (the carrier), [1] 162, [2] 164
    u32 x24;
    cModelInfo* info;     // 0x28  model added to the carrier
    u8 esp;               // 0x2C  effect kind of the item glow
    u8 pad_2D[3];
};

static R50bWork* r50b_work;

static void r50b_atOff();
static void r50b_setCarrier();
static void r50b_checkItemGet();
static void r50b_showCarrier_end();
static void r50b_showCarrier();
static void r50b_setEm();
static void r50b_doorMes();
static void r50b_checkBattleBgm();

void R50bInit()
{
    cEmHit* hit;
    cEmDoor* door1;
    cEmDoor* door2;

    r50b_work = (R50bWork*) MEM_CALLOC(sizeof(R50bWork), 1, 0xd);
    r50b_atOff();
    EmReadSearch(0x16, 0, 0);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtDataSet_exec(25, SCE_LEVEL10, 0, (TaskFunc) r50b_showCarrier, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 1)) {
        SndBgmTblSet(0x50b, 1);
    }
    SeAtSetOnOff(0, 0);
    SeAtSetOnOff(1, 0);
    {
        Vec pos = {38391.0f, -5950.0f, -38581.0f};
        Vec rot = {0.0f, -0.49f, 0.0f};

        hit = SetEmHit(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), &pos, &rot, 2);
        if (hit != 0) {
            hit->setBeetle(ROOM_ARC_PTR(pG->pRoom, 0x21), ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x22));
        }
    }
    SceExec(0x12, (TaskFunc) r50b_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    if (getRoomEtcDoor(1, &door1, 1) && getRoomEtcDoor(2, &door2, 1)) {
        door1->setDoor(door2);
    }
}

// Once the item was taken (Room_flg bit 1) and Item_flg bit 149 (word 4, 0x400) is set: Scenario_flg bit 194
// (word 6, 0x20000000).
void R50bMain()
{
    if (RsfCheck(G_ROOM_ID, 1)) {
        if (!ScfFlagChk(pG, 194) && ItfFlagChk(pG, 149)) {
            ScfFlagOn(pG, 194);
        }
    }
}

// Areas 1, 8, 6, 24, 3, 4 and 7 off (1C1A8).
static void r50b_atOff()
{
    SceAtSetEnable(1, 0);
    SceAtSetEnable(8, 0);
    SceAtSetEnable(6, 0);
    SceAtSetEnable(24, 0);
    SceAtSetEnable(3, 0);
    SceAtSetEnable(4, 0);
    SceAtSetEnable(7, 0);
}

// The carrier (1C210), unless the item was taken (Room_flg bit 1): list entry 160 with a dummy object on its
// parts 2, an extra model and the glow effect (room effect 45) on the object; Room_flg bit 0, and the task that
// waits for the item.
static void r50b_setCarrier()
{
    cObj* obj;

    if (RsfCheck(G_ROOM_ID, 1)) {
        return;
    }
    if (GetEmPtrFromList(160) == 0) {
        SceSleep(1);
    }
    r50b_work->em[0].setEm(160, -1, 0, 1, 1);
    if (r50b_work->em[0].isAlive() != 1) {
        return;
    }
    RsfSet(G_ROOM_ID, 0);
    {
        Vec pos = {0.0f, -40.0f, 230.0f};

        obj = SetObj00(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &pos, 0);
    }
    OyaSetObj00(obj, r50b_work->em[0].getPtr(), 2);
    obj->setNoSuspend(1);
    r50b_work->info = ModInfoMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x24), ROOM_ARC_PTR(pG->pRoom, 0x25));
    if (r50b_work->info != 0) {
        r50b_work->em[0].addModel(r50b_work->info);
    }
    r50b_work->esp = EspPullCoreKind();
    EstSet(obj, -1, 0, 0, EFF_CORE, 45, 0x801, r50b_work->esp, 0, 0);
    SceExec(0x12, (TaskFunc) r50b_checkItemGet, 0, 0, SCE_PRIO_DEF_2, 0);
}

// Waits until the item of area 128 is taken (1C408): Room_flg bit 1, the added model hidden (be_flag bit 3
// off) and the glow deleted.
static void r50b_checkItemGet()
{
    while (SceAtItemFlgCk(128) == 0) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 1);
    r50b_work->info->be_flag &= ~8;
    EffectEspDelete(0, r50b_work->esp, 0, 0);
    EffectEspgenDelete(0, r50b_work->esp, 0);
    EffectEfmDelete(0, r50b_work->esp, 0);
    SceExit();
}

// End of the carrier's cut (1C4D0, also its cancel function): the camera back, enemies 167 and 168 (168 has
// found the player), the tasks of areas 26 and 0, pG->Room_flg[0] bit 2 off.
static void r50b_showCarrier_end()
{
    cEm* em;

    CamCtrl.Comeback(0);
    SceEventEnd(0);
    r50b_work->em[0].setNoSuspend(0);
    setEm(167, -1, 1, 1, 1);
    SceSleep(1);
    em = setEm(168, -1, 0, 1, 1);
    if (em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    SceSleep(1);
    SceAtDataSet_exec(26, SCE_LEVEL10, 0, (TaskFunc) r50b_setEm, 0, 1);
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r50b_doorMes, 0, 1);
    pG->Room_flg[0] &= ~0x20000000;
    SceExit();
}

// Area 25 once (1C5D0, Room_flg bit 2): the carrier is set, finds the player and is shown by camera cut 12
// (room effect 9, the room BGM lowered); the cut can be cancelled.
static void r50b_showCarrier()
{
    cEm* em;

    RsfSet(G_ROOM_ID, 2);
    r50b_setCarrier();
    pG->Room_flg[0] |= 0x20000000;
    SceSleep(1);
    SndRoomBgmVolSet(0, 1, 200);
    SceEventStart(0);
    r50b_work->em[0].setFindPL();
    r50b_work->em[0].setNoSuspend(1);
    EstSet(0, -1, 0, 0, EFF_ROOM, 9, 1, ESP_CORE_KIND_ROOM01, 0, 0);
    em = r50b_work->em[0].getPtr();
    if (em != 0) {
        em->r_no_0 = 1;
        em->r_no_1 = 90;
        em->r_no_2 = 0;
        em->r_no_3 = 0;
    }
    SceSetEventCancel(1, (TaskFunc) r50b_showCarrier_end, 0, -1, 1);
    CamCtrl.CutCall(12);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50b_showCarrier_end();
}

// Area 26 (1C728): enemies 161, 163, 165, 166 while the carrier still has the item (Room_flg bit 1 off),
// otherwise 162 and 164.
static void r50b_setEm()
{
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        setEm(161, -1, 1, 1, 1);
        SceSleep(1);
        setEm(163, -1, 1, 1, 1);
        SceSleep(1);
        setEm(165, -1, 1, 1, 1);
        SceSleep(1);
        setEm(166, -1, 1, 1, 1);
    } else {
        r50b_work->em[1].setEm(162, -1, 1, 1, 1);
        SceSleep(1);
        r50b_work->em[2].setEm(164, -1, 1, 1, 1);
    }
    SceExit();
}

// Area 0 (1C840): message 0 until the item was taken, then the area's own action.
static void r50b_doorMes()
{
    if (RsfCheck(G_ROOM_ID, 1) == 0) {
        SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    } else {
        SceAtExecute(0);
    }
    SceExit();
}

// Battle music (1C8D0): starts with the carrier's cut (Room_flg bit 2); the stream plays while the cut runs
// (pG->Room_flg[0] bit 2) or an enemy has found the player. Once the item was taken the room's BGM table is
// set first (once: pG->Room_flg[0] bit 3).
static void r50b_checkBattleBgm()
{
    int on;

    while (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceSleep(1);
    }
    on = 0;
    for (;;) {
        int find;

        if (pG->Room_flg[0] & 0x20000000) {
            find = 1;
        } else {
            find = SceCkFindPL(0) == 1;
        }
        if (find == 1) {
            if (on == 0) {
                if (RsfCheck(G_ROOM_ID, 1)) {
                    if (!(pG->Room_flg[0] & 0x10000000)) {
                        pG->Room_flg[0] |= 0x10000000;
                        SndBgmTblSet(0x50b, 1);
                    }
                }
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
