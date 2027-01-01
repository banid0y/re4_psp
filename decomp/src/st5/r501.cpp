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
#include "etc_model.h"
#include "emdoor.h"
#include "mes.h"

// Room 5-01, Separate Ways: the farm (r102's map). Written from the PS2's st5_0.rel (R501Init 97D0): the well
// cover, two enemy sets on areas 7 and 8, the room music and the battle music.

struct R501Work {
    u32 x0;
    u32 x4;
};

static R501Work* r501_work;

static void r501_setEmA();
static void r501_setEmB();
static void r501_checkBgm();
static void r501_checkBattleBgm();
static void r501_openCover();

void R501Init()
{
    r501_work = (R501Work*) MEM_CALLOC(sizeof(R501Work), 1, 0xd);
    EmReadSearch(0x16, 0, 0);
    SceAtSetActColor(0, 1);
    Espgen42SetNoWater(1);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceAtDataSet_exec(3, SCE_LEVEL10, 0, (TaskFunc) r501_openCover, 0, 2);
    } else {
        SmdGetObjPtr(0x25)->pList->ang.z = -2.46091f;
        SmdGetObjPtr(0x25)->be_flag |= 0x20;
    }
    SceAtDataSet_exec(7, SCE_LEVEL10, 0, (TaskFunc) r501_setEmA, 0, 1);
    SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r501_setEmB, 0, 1);
    SceExec(0x12, (TaskFunc) r501_checkBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r501_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
}

void R501Main()
{
}

// Area 7 (9938): enemies 4 and 5 once (Room_flg bit 2); the door's sound if door 0 still stands.
static void r501_setEmA()
{
    cEmWrap em;
    cEmDoor* door;

    if (RsfCheck(G_ROOM_ID, 2)) {
        SceExit();
    }
    em.setEm(4, -1, 0, 1, 1);
    SceSleep(1);
    setEm(5, -1, 1, 1, 1);
    if (getRoomEtcDoor(0, &door, 1) && door->hp != 0) {
        PlSeCall(0x19, &door->pos, 0, 0, 0);
    }
    RsfSet(G_ROOM_ID, 2);
    SceExit();
}

// Area 8 (9A28): enemies 3, 6, 7, 8.
static void r501_setEmB()
{
    setEm(3, -1, 1, 1, 1);
    SceSleep(1);
    setEm(6, -1, 1, 1, 1);
    SceSleep(1);
    setEm(7, -1, 1, 1, 1);
    SceSleep(1);
    setEm(8, -1, 1, 1, 1);
    SceExit();
}

// Room BGM (9AC0): starts faded in unless the player comes from r500; lowered while the player stands in area 4.
static void r501_checkBgm()
{
    int on;

    SceSleep(1);
    if (pG->room_id_prev == 0x500) {
        on = 0;
        SndRoomBgmStart(0, 1);
    } else {
        on = 1;
        SndRoomBgmStart(0, 0);
    }
    SceSleep(1);
    for (;;) {
        if (SceAtHitCheck(4) == 1) {
            if (on == 1) {
                on = 0;
                SndRoomBgmVolSet(0, 1, 600);
            }
        } else {
            if (on == 0) {
                on = 1;
                SndRoomBgmVolReset(0, 600);
            }
        }
        SceSleep(1);
    }
}

// Battle music (9B78): from the moment an enemy sees the player until no Ganado (ids 0x10..0x20) is alive.
static void r501_checkBattleBgm()
{
    for (;;) {
        while (!SceCkFindPL(0)) {
            SceSleep(1);
        }
        SndRoomStrStart(1, 3, 1);
        while (SceCountEmAlive(0x10, 0x20) != 0) {
            SceSleep(1);
        }
        SndRoomStrStop(3);
        SceSleep(90);
    }
}

// Well cover (9BF0): camera cut 4 while the cover swings open.
static void r501_openCover()
{
    const f32 step = -0.09424778f;
    int i = 25;
    cObj* obj;

    RsfSet(G_ROOM_ID, 0);
    SceEventStart(0);
    CamCtrl.CutCall(4);
    SndCall(6, 3, 0, 0, 0, 0);
    obj = SmdGetObjPtr(0x25);
    obj->be_flag |= 0x20;
    obj->pList->ang.z += -0.05235988f;
    SceSleep(1);
    obj->pList->ang.z += -0.05235988f;
    SceSleep(1);
    SceSleep(1);
    do {
        obj->pList->ang.z += step;
        SceSleep(1);
    } while (--i != 0);
    obj->pList->ang.z -= -0.02094395f;
    SceSleep(1);
    obj->pList->ang.z += -0.02094395f;
    SceSleep(10);
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}
