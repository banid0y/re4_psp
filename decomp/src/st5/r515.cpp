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

// Room 5-15, Separate Ways (r315's map). Written from the PS2's st5_0.rel (R515Init 2C960): the duralumin
// case and the two sliding shelves.

struct R515Work {
    u8 dummy;
};

static R515Work* r515_work;

static void r515_DuraluminCaseOpen(int no);
static void r515_DuraluminCaseOpened(int no);
static void r515_TanaOpen(int no);
static void r515_TanaOpened(int no);

void R515Init()
{
    r515_work = (R515Work*) MEM_CALLOC(sizeof(R515Work), 1, 0xd);
    SceSetItemEvent(4, 0x83, 1, 4, (TaskFunc) r515_DuraluminCaseOpen, (TaskFunc) r515_DuraluminCaseOpened, (void*) 0x14, 0);
    SceSetItemEvent(3, 0x82, 3, 3, (TaskFunc) r515_TanaOpen, (TaskFunc) r515_TanaOpened, (void*) 0x1F, 0);
    SceSetItemEvent(2, 0x84, 2, 2, (TaskFunc) r515_TanaOpen, (TaskFunc) r515_TanaOpened, (void*) 0x22, 0);
}

void R515Main()
{
}

// Item-event opener (2CA30): the duralumin case (type 7) opens.
static void r515_DuraluminCaseOpen(int no)
{
    OpenBoxMain(7, 0, 0x18, no, 0xFFFFFFFF, -1);
}

// Item-event "already opened" (2CA60): the case posed open.
static void r515_DuraluminCaseOpened(int no)
{
    OpenBoxMain(7, 1, -1, no, 0xFFFFFFFF, -1);
    SceExit();
}

// The shelf `no` slides 800 units aside in 30 frames (2CA98; the 0x1F one the other way).
static void r515_TanaOpen(int no)
{
    f32 step;
    u32 i;

    SmdGetObjPtr(no)->be_flag |= 0x20;
    SndCall(6, 0x1B, 0, 0, 0, 0);
    step = 26.66667f;
    if (no == 0x1F) {
        step = -26.66667f;
    }
    for (i = 0; i < 30; i++) {
        SmdGetObjPtr(no)->pos.x -= step;
        SceSleep(1);
    }
}

// Item-event "already opened" (2CB40): the shelf `no` posed slid aside.
static void r515_TanaOpened(int no)
{
    f32 step;
    u32 i;

    SmdGetObjPtr(no)->be_flag |= 0x20;
    step = 26.66667f;
    if (no == 0x1F) {
        step = -26.66667f;
    }
    for (i = 0; i < 30; i++) {
        SmdGetObjPtr(no)->pos.x -= step;
    }
    SceExit();
}
