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

// Room 5-0A, Separate Ways (r207's map). Written from the PS2's st5_0.rel (R50aInit 1AB60): the hook shot
// point, four breakable parts of the map (pG->Room_flg[0] bits 0..3 -> Room_flg bits 0..3), the enemy 0x2B
// shown by camera cut 2 on area 2 and the battle music while one of them is alive.

// PS2-only: the real function takes 8 motions (st5_ps2.h declares 7, one short of the mangled name):
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi

struct R50aWork {
    cSat* sat[4];     // 0x00  collision of the four breakable parts
    cSat* eat[4];     // 0x10  the same for the enemies
    cEmWrap em;       // 0x20  list entry 19 (the enemy of the cut)
    u32 str;          // 0x2C  SndStrReq handle of the cut's stream
};

static R50aWork* r50a_work;

static void r50a_initSmd();
static void r50a_checkBreak();
static void r50a_break0();
static void r50a_break1();
static void r50a_broken0();
static void r50a_broken1();
static void r50a_break2();
static void r50a_break3();
static void r50a_broken2();
static void r50a_broken3();
static void r50a_showEm_end();
static void r50a_showEm();
static void r50a_checkBattleBgm();
static void r50a_upCut();
static void r50a_at10On();

void R50aInit()
{
    r50a_work = (R50aWork*) MEM_CALLOC(sizeof(R50aWork), 1, 0xd);
    r50a_initSmd();
    WireSetMot(3, 0, 0, 0, 0, 0, 0, (u32) ROOM_ARC_PTR(pG->pRoom, 0x25), (u32) PL_ARC_PTR(pG->pPlayer, 0x92));
    EmReadSearch(0x2b, 0, 0);
    SceExec(0x12, (TaskFunc) r50a_checkBreak, 0, 0, SCE_PRIO_DEF_2, 0);
    {
        Vec pos0 = {13389.0f, -56.0f, 38152.0f};
        Vec pos1 = {20505.0f, -56.0f, 36293.0f};
        Vec pos2 = {1579.0f, 0.0f, 35259.0f};
        Vec pos3 = {44737.0f, 0.0f, 37383.0f};
        Vec rot0 = {0.0f, -3.218387f, 0.0f};
        Vec rot1 = {0.0f, -2.902483f, 0.0f};
        Vec rot2 = {0.0f, 0.7773697f, 0.0f};
        Vec rot3 = {0.0f, 1.570796f, 0.0f};

        r50a_work->sat[0] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x22), 0, &pos0, &rot0, 0);
        r50a_work->sat[1] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x22), 0, &pos1, &rot1, 0);
        r50a_work->sat[2] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x24), 0, &pos2, &rot2, 0);
        r50a_work->sat[3] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x24), 0, &pos3, &rot3, 0);
        r50a_work->eat[0] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x23), 0, &pos0, &rot0, 0);
        r50a_work->eat[1] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x23), 0, &pos1, &rot1, 0);
        r50a_work->eat[2] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x24), 0, &pos2, &rot2, 0);
        r50a_work->eat[3] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 0x24), 0, &pos3, &rot3, 0);
    }
    if (RsfCheck(G_ROOM_ID, 0)) {
        r50a_broken0();
    } else {
        SceAtSetEnable(131, 0);
        SceAtSetEnable(135, 0);
    }
    if (RsfCheck(G_ROOM_ID, 1)) {
        r50a_broken1();
    } else {
        SceAtSetEnable(136, 0);
        SceAtSetEnable(138, 0);
        SceAtSetEnable(172, 0);
    }
    if (RsfCheck(G_ROOM_ID, 2)) {
        r50a_broken2();
    }
    if (RsfCheck(G_ROOM_ID, 3)) {
        r50a_broken3();
    }
    if (RsfCheck(G_ROOM_ID, 6) == 0) {
        r50a_work->str = SndStrReq(1, 76, 0x80000001, 0, 0, 0.0f);
        SceAtDataSet_exec(2, SCE_LEVEL10, 0, (TaskFunc) r50a_showEm, 0, 1);
    }
    SceExec(0x12, (TaskFunc) r50a_checkBattleBgm, 0, 2, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r50a_upCut, 0, 1);
    SceAtDataSet_exec(11, SCE_LEVEL10, 0, (TaskFunc) r50a_at10On, 0, 1);
    SceAtSetEnable(10, 0);
}

// After the cut (Room_flg bit 6): camera area 1 and areas 4 and 5 by whether an enemy 0x2B is alive.
void R50aMain()
{
    if (RsfCheck(G_ROOM_ID, 6)) {
        if (SceCountEmAlive(0x2b, -1) == 0) {
            CamCtrl.AreaOnOff(1, 0, 0);
            SceAtSetEnable(4, 1);
            SceAtSetEnable(5, 1);
        } else {
            CamCtrl.AreaOnOff(1, 0, 1);
            SceAtSetEnable(4, 0);
            SceAtSetEnable(5, 0);
        }
    } else {
        CamCtrl.AreaOnOff(1, 0, 0);
    }
}

// Area 3 off, map parts 35 and 36 hidden, area 6 in the action colour (1B200).
static void r50a_initSmd()
{
    SceAtSetEnable(3, 0);
    SmdSetTrans(35, 0);
    SmdSetTrans(36, 0);
    SceAtSetActColor(6, 1);
}

// Watches pG->Room_flg[0] bits 0..3 (1B248): each one, once (Room_flg bit of the same number), breaks its part.
static void r50a_checkBreak()
{
    for (;;) {
        if ((pG->Room_flg[0] & 0x80000000) && RsfCheck(G_ROOM_ID, 0) == 0) {
            RsfSet(G_ROOM_ID, 0);
            r50a_break0();
        }
        if ((pG->Room_flg[0] & 0x40000000) && RsfCheck(G_ROOM_ID, 1) == 0) {
            RsfSet(G_ROOM_ID, 1);
            r50a_break1();
        }
        if ((pG->Room_flg[0] & 0x20000000) && RsfCheck(G_ROOM_ID, 2) == 0) {
            RsfSet(G_ROOM_ID, 2);
            r50a_break2();
        }
        if ((pG->Room_flg[0] & 0x10000000) && RsfCheck(G_ROOM_ID, 3) == 0) {
            RsfSet(G_ROOM_ID, 3);
            r50a_break3();
        }
        SceSleep(1);
    }
}

// Part 0 breaks (1B3D0): sound and room effect 5 at its place.
static void r50a_break0()
{
    Vec pos = {13370.0f, -70.0f, 38135.0f};
    Vec rot = {0.0f, 3.054326f, 0.0f};

    SndCall(8, 27, &pos, 0x2b, 0, 0);
    EstSet(0, -1, &pos, &rot, EFF_ROOM, 5, 0, ESP_CORE_KIND_NONE, 0, 0);
    r50a_broken0();
}

// Part 1 breaks (1B490).
static void r50a_break1()
{
    Vec pos = {20500.0f, -60.0f, 36273.0f};
    Vec rot = {0.0f, 3.368485f, 0.0f};

    SndCall(8, 27, &pos, 0x2b, 0, 0);
    EstSet(0, -1, &pos, &rot, EFF_ROOM, 5, 0, ESP_CORE_KIND_NONE, 0, 0);
    r50a_broken1();
}

// Part 0 broken (1B550): its collisions deleted, map parts 4 and 5 hidden, floor areas 0 and 2 off, areas
// 128 and 132 off, 131 and 135 on.
static void r50a_broken0()
{
    SatMgr.destroy(r50a_work->sat[0]);
    EatMgr.destroy(r50a_work->eat[0]);
    SmdSetTrans(4, 0);
    SmdSetTrans(5, 0);
    FlrAtSetOnOff(0, 0);
    FlrAtSetOnOff(2, 0);
    SceAtSetEnable(128, 0);
    SceAtSetEnable(132, 0);
    SceAtSetEnable(131, 1);
    SceAtSetEnable(135, 1);
}

// Part 1 broken (1B5F8).
static void r50a_broken1()
{
    SatMgr.destroy(r50a_work->sat[1]);
    EatMgr.destroy(r50a_work->eat[1]);
    SmdSetTrans(6, 0);
    SmdSetTrans(7, 0);
    FlrAtSetOnOff(1, 0);
    FlrAtSetOnOff(3, 0);
    SceAtSetEnable(134, 0);
    SceAtSetEnable(137, 0);
    SceAtSetEnable(171, 0);
    SceAtSetEnable(136, 1);
    SceAtSetEnable(138, 1);
    SceAtSetEnable(172, 1);
}

// Part 2 breaks (1B6B8): sound and room effect 3.
static void r50a_break2()
{
    Vec pos = {1329.0f, 0.0f, 35360.0f};
    Vec rot = {0.0f, -2.356194f, 0.0f};

    SndCall(8, 27, &pos, 0x2b, 0, 0);
    EstSet(0, -1, &pos, &rot, EFF_ROOM, 3, 0, ESP_CORE_KIND_NONE, 0, 0);
    r50a_broken2();
}

// Part 3 breaks (1B768).
static void r50a_break3()
{
    Vec pos = {44629.0f, 0.0f, 37658.0f};
    Vec rot = {0.0f, -1.570796f, 0.0f};

    SndCall(8, 27, &pos, 0x2b, 0, 0);
    EstSet(0, -1, &pos, &rot, EFF_ROOM, 3, 0, ESP_CORE_KIND_NONE, 0, 0);
    r50a_broken3();
}

// Part 2 broken (1B818): its collisions deleted, map parts 14, 15, 16 hidden.
static void r50a_broken2()
{
    SatMgr.destroy(r50a_work->sat[2]);
    EatMgr.destroy(r50a_work->eat[2]);
    SmdSetTrans(14, 0);
    SmdSetTrans(15, 0);
    SmdSetTrans(16, 0);
}

// Part 3 broken (1B888).
static void r50a_broken3()
{
    SatMgr.destroy(r50a_work->sat[3]);
    EatMgr.destroy(r50a_work->eat[3]);
    SmdSetTrans(18, 0);
    SmdSetTrans(17, 0);
    SmdSetTrans(19, 0);
}

// End of the enemy's cut (1B8F8, also its cancel function): its effects deleted, the camera back, the player
// placed, the cut's enemy destroyed and list entry 18 set in its place.
static void r50a_showEm_end()
{
    EffectEspDelete(1, 0, r50a_work->em.getPtr(), 0);
    EffectEspgenDelete(1, 0, r50a_work->em.getPtr());
    EffectEfmDelete(1, 0, r50a_work->em.getPtr());
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    r50a_work->em.setNoSuspend(0);
    {
        Vec pos = {219.0f, 0.0f, 25932.0f};

        pPL->setPos(&pos);
    }
    {
        Vec ang = {0.0f, 3.1f, 0.0f};

        pPL->setAng(&ang);
    }
    GamePointBossReset();
    r50a_work->em.destroy();
    {
        cEmWrap em;
        Vec v;

        em.setEm(18, -1, 1, 1, 1);
        v.x = 529.26f;
        v.y = -25.64f;
        v.z = 5624.71f;
        em.setPos(&v);
        v.x = 0.0f;
        v.y = -0.3f;
        v.z = 0.0f;
        em.setAng(&v);
    }
    SceExit();
}

// Area 2 once (1BA98, Room_flg bit 6): list entry 19 is set and shown by camera cut 2 with the stream requested
// by the init; list entry 18 gets its position, angle, alive flag and set type for the end of the cut.
static void r50a_showEm()
{
    EM_LIST* l;

    RsfSet(G_ROOM_ID, 6);
    r50a_work->em.setEm(19, -1, 1, 1, 1);
    l = &pG->Em_list[18];
    l->pos[0] = -165;
    l->pos[1] = 8;
    l->pos[2] = 3078;
    l->rot[1] = 0x3fa4;
    l->be_flag |= 1;
    l->set = 1;
    SceEventStart(0);
    SndStrReq(r50a_work->str, 2, 0, 0);
    r50a_work->em.setNoSuspend(1);
    SceSetEventCancel(1, (TaskFunc) r50a_showEm_end, 0, -1, 1);
    CamCtrl.CutCall(2);
    while (!CamCtrl.IsMotionEnd()) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r50a_showEm_end();
}

// Battle music (1BBE0): the stream plays while an active, living enemy 0x2B exists.
static void r50a_checkBattleBgm()
{
    int on = 0;

    for (;;) {
        u32 i;
        int found = 0;

        for (i = 0; i < EmMgr.getArrayNum(); i++) {
            cEm* em = EmMgr.fastAt(i);

            if (em->id == 0x2b && em->checkStatus(EM_STATUS_ACTIVE) != 0 && em->hp > 0 && em->isAlive()) {
                found = 1;
            }
        }
        if (found == 1) {
            if (on == 0) {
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

// Area 1 (1BCD8): the up-cut of message 0 with sound 4.
static void r50a_upCut()
{
    SceUpCut(0, -1, 4, UP_CUT_ATTR_NONE);
    SceExit();
}

// Area 11 (1BD08): area 10 on after 86 frames.
static void r50a_at10On()
{
    int i;

    for (i = 0; i < 86; i++) {
        SceSleep(1);
    }
    SceAtSetEnable(10, 1);
    SceExit();
}
