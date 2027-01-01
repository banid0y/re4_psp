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
#include "est.h"
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "pl_sub.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "emdoor.h"
#include "emwindow.h"
#include "act_btn.h"
#include "TexRender.h"
#include "rnd.h"
#include "mes.h"

// Room 5-19, Separate Ways (r321's map, after the helicopter crash). Written from the PS2's st5_0.rel
// (R519Init 31910): the wreck model with its smoke, and three enemies on area 5.

struct R519Work {
    u8 dummy;
};

static R519Work* r519_work;

static void r519_break_heri_set();
static void r519_setEm();

void R519Init()
{
    DbgFlagOn(pG, DBG_WARN_LEVEL_LOW);
    r519_work = (R519Work*) MEM_CALLOC(sizeof(R519Work), 1, 0xd);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceAtDataSet_exec(5, SCE_LEVEL10, 0, (TaskFunc) r519_setEm, 0, 1);
    }
    EmReadSearch(0x1F, 0, 0);
    SceAtSetEnable(2, 0);
    SmdSetTrans(0xF, 0);
    r519_break_heri_set();
}

void R519Main()
{
}

// The crashed helicopter model and its smoke (319E8).
static void r519_break_heri_set()
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    Vec rot = {0.0f, 0.0f, 0.0f};
    cObj* obj;

    obj = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), &pos, &rot, 0x10, 1);
    obj->LightInfo.EnableMask |= 2;
    obj->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x21), 0xA, 0, 1, 0);
    obj->Motion.Seq_speed = 0.0f;
    obj->be_flag |= 0x1000;
    obj->setNoSuspend(1);
    EstSet(0, -1, 0, 0, EFF_ROOM, 1, 1, ESP_CORE_KIND_NONE, 0, 0);
    EspGenSetMoveLoop(0xC8);
}

// Area 5 once (31AE0, Room_flg bit 0): enemies 121, 122, 123.
static void r519_setEm()
{
    RsfSet(G_ROOM_ID, 0);
    setEm(0x79, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x7A, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x7B, -1, 1, 1, 1);
    SceExit();
}
