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
#include "esp.h"
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em_wrap.h"
#include "em_set.h"
#include "etc_model.h"
#include "emdoor.h"
#include "mes.h"
#include "motion.h"
#include "wep_mod.h"
#include "math_sub_decl.h"
#include "../../include/st5_ps2.h"      // = "st5_ps2.h"; by path because build/tree/include only gets its copy at the next build

// Room 5-32, Separate Ways: the gondolas. Written from the PS2's st5_0.rel (R532Init 38948): four gondolas
// (cObjGon) run on the room's motion; at the three stations (areas 0, 1 and 17, on while a gondola is close)
// Ada gets on / off through a motion played with a dummy gondola; enemy sets on areas 9..15, the farthest
// enemies removed when more than the limit are alive.

struct R532Work {
    cEmWrap em[42];     // 0x000
    cObj* gon[4];       // 0x1F8  the gondolas
    int alive;          // 0x208  SceCountEmAlive of the last limit check
};

static R532Work* r532_work;

static f32 r532_stationR = 9000000.0f;      // 3C6C0  (squared distance)
static int r532_emMax = 10;                 // 3C6C4

// ? PS2 pG +32368: R532Init (and R513Init) store the room archive's file 0x30 there; our GLOBAL_WK has no such
// field (nothing in the PS2 code read so far uses it by that offset). Kept here.
static void* r532_ps2G7E70;

static void R532Last();
static void r532_setGon();
static void r532_stationCtrl();
static void r532_rideGon(int no);
static void r532_emFarDelete(int max, int num);
static void r532_emSet(int no, int list, int mode);
static void r532_setEm0();
static void r532_setEm9();
static void r532_setEm10();
static void r532_setEm11();
static void r532_setEm15();
static void r532_setEm12();
static void r532_setEm13();
static void r532_setEm14();

// 38948
void R532Init()
{
    r532_work = (R532Work*) MEM_CALLOC(sizeof(R532Work), 1, 0xd);
    r532_ps2G7E70 = ROOM_ARC_PTR(pG->pRoom, 0x30);
    SceExec(0x11, (TaskFunc) R532Last, 0, 0, SCE_PRIO_DEF_2, 0);
    WireSetMot(9, (u32) ROOM_ARC_PTR(pG->pRoom, 0x2F), (u32) ROOM_ARC_PTR(pG->pRoom, 0x2E), 0, 0, 0, 0, 0, 0);
    r532_setGon();
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r532_rideGon, (void*) 0, 1);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r532_rideGon, (void*) 1, 1);
    SceAtDataSet_exec(17, SCE_LEVEL10, 0, (TaskFunc) r532_rideGon, (void*) 2, 1);
    SceExec(0x12, (TaskFunc) r532_setEm0, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtDataSet_exec(9, SCE_LEVEL10, 0, (TaskFunc) r532_setEm9, 0, 1);
    SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r532_setEm10, 0, 1);
    SceAtDataSet_exec(11, SCE_LEVEL10, 0, (TaskFunc) r532_setEm11, 0, 1);
    SceAtDataSet_exec(15, SCE_LEVEL10, 0, (TaskFunc) r532_setEm15, 0, 1);
    SceAtDataSet_exec(12, SCE_LEVEL10, 0, (TaskFunc) r532_setEm12, 0, 1);
    SceAtDataSet_exec(13, SCE_LEVEL10, 0, (TaskFunc) r532_setEm13, 0, 1);
    SceAtDataSet_exec(14, SCE_LEVEL10, 0, (TaskFunc) r532_setEm14, 0, 1);
}

// 38B58
void R532Main()
{
    r532_stationCtrl();
}

// Task, one level under the room's tasks (38B78): the "on a gondola" status flag cleared every frame.
static void R532Last()
{
    for (;;) {
        StaFlagOff(pG, STA_RIDE_GONDOLA);
        SceSleep(1);
    }
}

// The four gondolas (38BB8), 250 frames apart on the room's motion (file 0x24).
static void r532_setGon()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    int i;

    for (i = 0; i < 4; i++) {
        cObj* gon;

        r532_work->gon[i] = SetObjGon((u32) ROOM_ARC_PTR(pG->pRoom, 0x1F), (u32) ROOM_ARC_PTR(pG->pRoom, 0x20), &pos, &ang, i);
        gon = r532_work->gon[i];
        if (gon != 0) {
            gon->be_flag |= 0x1000;
            gon->setNoSuspend(0);
            MotionSetCore(gon, &gon->Motion, ROOM_ARC_PTR(pG->pRoom, 0x24), 0, 0, 4, (u16) (i * 250));
        }
    }
}

// Every frame (38CC8): the station areas off, then on (action type 36 on a gondola, 35 on the platform) for every
// station a gondola's parts 1 is close to.
static void r532_stationCtrl()
{
    Vec pos[3] = {      // 3EAC0
        {12200.0f, -11000.0f, -6600.0f},
        {12200.0f, -13000.0f, -21000.0f},
        {12200.0f, -5600.0f, -6500.0f},
    };
    int at[3] = {0, 1, 17};     // 3EAF0
    int i;
    int g;

    for (i = 0; i < 3; i++) {
        SceAtSetEnable(at[i], 0);
    }
    for (g = 0; g < 4; g++) {
        cParts* parts;

        if (r532_work->gon[g] == 0) {
            continue;
        }
        parts = r532_work->gon[g]->getPartsPtr(1);
        for (i = 0; i < 3; i++) {
            if (GetDistance(&pos[i], &parts->world) <= r532_stationR) {
                SceAtSetEnable(at[i], 1);
                if (StaFlagChk(pG, STA_RIDE_GONDOLA)) {
                    SceAtSetActType(at[i], 36);
                } else {
                    SceAtSetActType(at[i], 35);
                }
            }
        }
    }
}

// Areas 0, 1 and 17 (38E60; no = station 0, 1, 2): Ada gets on the nearest gondola, or off it when she is riding.
// The player's and a dummy gondola's motions are played from the origin; then the player is put on the gondola's
// parts 1 (getting on) or at the station's point (getting off).
static void r532_rideGon(int no)
{
    void* plMot[6];
    void* gonMot[6];
    Vec outPos[6] = {       // 3EB00  ([3..5]: the points after getting off)
        {12200.0f, -13000.0f, -21600.0f},
        {12200.0f, -5600.0f, -5050.0f},
        {12200.0f, -11000.0f, -5400.0f},
        {12200.0f, -11000.0f, -5400.0f},
        {12200.0f, -13000.0f, -21600.0f},
        {12200.0f, -5600.0f, -5050.0f},
    };
    Vec outAng[6] = {       // 3EB60
        {0.0f, -3.14f, 0.0f},
        {0.0f, 0.0f, 0.0f},
        {0.0f, -3.14f, 0.0f},
        {0.0f, 0.0f, 0.0f},
        {0.0f, -3.14f, 0.0f},
        {0.0f, 0.0f, 0.0f},
    };
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec ang = {0.0f, 0.0f, 0.0f};
    int ride;
    f32 dist;
    int near;
    int i;
    cObj* smd;

    plMot[0] = ROOM_ARC_PTR(pG->pRoom, 0x28);
    plMot[1] = ROOM_ARC_PTR(pG->pRoom, 0x29);
    plMot[2] = ROOM_ARC_PTR(pG->pRoom, 0x2A);
    plMot[3] = ROOM_ARC_PTR(pG->pRoom, 0x2B);
    plMot[4] = ROOM_ARC_PTR(pG->pRoom, 0x2C);
    plMot[5] = ROOM_ARC_PTR(pG->pRoom, 0x2D);
    gonMot[0] = ROOM_ARC_PTR(pG->pRoom, 0x21);
    gonMot[1] = ROOM_ARC_PTR(pG->pRoom, 0x22);
    gonMot[2] = ROOM_ARC_PTR(pG->pRoom, 0x23);
    gonMot[3] = ROOM_ARC_PTR(pG->pRoom, 0x25);
    gonMot[4] = ROOM_ARC_PTR(pG->pRoom, 0x26);
    gonMot[5] = ROOM_ARC_PTR(pG->pRoom, 0x27);
    SceEventStart(0);
    ride = StaFlagChk(pG, STA_RIDE_GONDOLA) != 0;
    dist = 1e+12f;
    near = 4;
    if (!ride) {
        for (i = 0; i < 4; i++) {
            if (r532_work->gon[i] != 0) {
                f32 d = GetDistance(&pPL->pos, &r532_work->gon[i]->getPartsPtr(1)->world);

                if (d <= dist) {
                    near = i;
                    dist = d;
                }
            }
        }
    }
    smd = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), &pos, &ang, 0x10, 1);
    if (smd != 0) {
        smd->be_flag |= 0x1000;
        smd->setNoSuspend(1);
        MotionSetCore(smd, &smd->Motion, gonMot[no + ride * 3], 0, 0, 1, 0);
    }
    pPL->beginEvent(0);
    AtariFlagsAndV(&pPL->atari, 0xFEFF);
    pPL->setNoSuspend(1);
    pPL->setPos(&pos);
    pPL->setAng(&ang);
    MotionSetCore(pPL, &pPL->Motion, plMot[no + ride * 3], 0, 0, 0x201, 0);
    while (MotionGetState(pPL) == 0) {
        SceSleep(1);
    }
    if (smd != 0) {
        ObjMgr.destroy(smd);
    }
    if (!ride) {
        if (near != 4 && r532_work->gon[near] != 0) {
            pPL->setPos(&r532_work->gon[near]->getPartsPtr(1)->world);
        }
    } else {
        pPL->setPos(&outPos[ride * 3 + no]);
    }
    pPL->setAng(&outAng[ride * 3 + no]);
    MotionClear(pPL, 0);
    pPL->move();
    AtariFlagsOr(&pPL->atari, 0x100);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// PS2 cEmWrap::getType (st5_0.rel B20; our cEmWrap has no such member): the enemy's type, 0 and an error when it
// is not alive.
static u8 r532_emGetType(cEmWrap* w)
{
    if (w->isAlive() == 1) {
        return w->pEm->type;
    }
    w->err("EM_SET_NO(%d) cEmWrap::getType error", w->no);
    return 0;
}

// The enemy limit (39328): while more than `max` enemies are alive, the active one of the first `num` slots
// farthest from the player (and farther than 3000 squared) is removed; never types 22, 2, 5, 6, 10, 13, 11, 12.
static void r532_emFarDelete(int max, int num)
{
    int over;
    int j;

    r532_work->alive = SceCountEmAlive(0x10, 0x20);
    if (max < r532_work->alive) {
        over = r532_work->alive - max;
        for (j = 0; j < over; j++) {
            int far = -1;
            f32 dist = 0.0f;
            int i;

            for (i = 0; i < num; i++) {
                f32 d;

                if (r532_work->em[i].isActive() != 1) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 22) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 2) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 5) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 6) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 10) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 13) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 11) {
                    continue;
                }
                if (r532_emGetType(&r532_work->em[i]) == 12) {
                    continue;
                }
                d = (r532_work->em[i].getPtr()->pos.x - pPL->pos.x) * (r532_work->em[i].getPtr()->pos.x - pPL->pos.x)
                    + (r532_work->em[i].getPtr()->pos.y - pPL->pos.y) * (r532_work->em[i].getPtr()->pos.y - pPL->pos.y)
                    + (r532_work->em[i].getPtr()->pos.z - pPL->pos.z) * (r532_work->em[i].getPtr()->pos.z - pPL->pos.z);
                if (3000.0f < d && dist < d) {
                    far = i;
                    dist = d;
                }
            }
            if (far != -1) {
                r532_work->em[far].destroy();
            }
        }
    }
}

// Enemy list entry `list` into slot `no` (39608); mode 0: it looks for the player, else it walks to her (setGoto mode).
static void r532_emSet(int no, int list, int mode)
{
    cEm* em = EmSetEvent(&pG->Em_list[list]);

    if (em == errEm) {
        return;
    }
    em->emset_no = list;
    r532_work->em[no].setPtr(em, 1);
    r532_work->em[no].setFlag(1);
    if (mode != 0) {
        r532_work->em[no].setGoto(&pPL->pos, mode);
    } else {
        r532_work->em[no].setFindPL();
    }
}

// Task at the room's start (396E8).
static void r532_setEm0()
{
    SceSleep(1);
    r532_emSet(0, 93, 0);
    r532_emSet(1, 94, 8);
    r532_emSet(3, 96, 0);
    SceExit();
}

// Area 9 (39740).
static void r532_setEm9()
{
    r532_emFarDelete(r532_emMax - 10, 42);
    r532_emSet(2, 95, 8);
    r532_emSet(4, 97, 0);
    r532_emSet(5, 98, 0);
    r532_emSet(6, 99, 0);
    r532_emSet(7, 100, 0);
    r532_emSet(8, 101, 0);
    r532_emSet(9, 102, 0);
    r532_emSet(10, 103, 0);
    r532_emSet(21, 114, 0);
    SceExit();
}

// Area 10 (39800).
static void r532_setEm10()
{
    r532_emFarDelete(r532_emMax - 7, 42);
    r532_emSet(11, 104, 15);
    r532_emSet(12, 105, 15);
    r532_emSet(13, 106, 15);
    r532_emSet(16, 109, 0);
    r532_emSet(27, 120, 0);
    r532_emSet(28, 121, 0);
    r532_emSet(29, 122, 0);
    SceExit();
}

// Area 11 (398A0).
static void r532_setEm11()
{
    r532_emFarDelete(r532_emMax - 6, 42);
    r532_emSet(15, 108, 0);
    r532_emSet(17, 110, 0);
    r532_emSet(18, 111, 0);
    r532_emSet(19, 112, 0);
    r532_emSet(36, 129, 15);
    r532_emSet(37, 130, 15);
    SceExit();
}

// Area 15 (39930).
static void r532_setEm15()
{
    r532_emFarDelete(r532_emMax - 3, 42);
    r532_emSet(38, 131, 15);
    r532_emSet(39, 132, 15);
    r532_emSet(40, 133, 15);
    SceExit();
}

// Area 12 (39990).
static void r532_setEm12()
{
    r532_emFarDelete(r532_emMax - 7, 42);
    r532_emSet(20, 113, 15);
    r532_emSet(22, 115, 15);
    r532_emSet(23, 116, 8);
    r532_emSet(24, 117, 15);
    r532_emSet(25, 118, 15);
    r532_emSet(26, 119, 15);
    r532_emSet(41, 134, 15);
    SceExit();
}

// Area 13 (39A30).
static void r532_setEm13()
{
    r532_emFarDelete(r532_emMax - 4, 42);
    r532_emSet(32, 125, 0);
    r532_emSet(33, 126, 0);
    r532_emSet(34, 127, 0);
    r532_emSet(35, 128, 0);
    SceExit();
}

// Area 14 (39AA0).
static void r532_setEm14()
{
    r532_emFarDelete(r532_emMax - 2, 42);
    r532_emSet(30, 123, 0);
    r532_emSet(31, 124, 0);
    SceExit();
}
