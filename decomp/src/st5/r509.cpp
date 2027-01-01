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
#include "snd.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "../../include/st5_ps2.h"      // build/tree/include has no copy of it yet; the same file once it is synced

// Room 5-09, Separate Ways: the end of the first mission. Written from the PS2's st5_0.rel (R509Init 1AA40):
// object 52 moved 3600 up, areas 5, 10 and 11 off, and area 13 = the r509s00 event and the mission end.

struct R509Work {
    u8 pad[1];
};

static R509Work* r509_work;

static void r509_event();

void R509Init()
{
    cObj* obj;

    r509_work = (R509Work*) MEM_CALLOC(1, 1, 0xd);
    obj = SmdGetObjPtr(0x34);
    obj->pos.y += 3600.0f;
    obj->be_flag |= 0x20;
    SceAtSetEnable(5, 0);
    SceAtSetEnable(0xA, 0);
    SceAtSetEnable(0xB, 0);
    SceAtDataSet_exec(0xD, SCE_LEVEL10, 0, (TaskFunc) r509_event, 0, 1);
}

void R509Main()
{
}

// Area 13 (1AAF8): the door sound and sound blocks 0 / 1 stopped, event r509s00 (fade out), mission 21 ends (next 14).
static void r509_event()
{
    SceSleep(1);
    SndSeStopDoor();
    SndBlkStop(0);
    SndBlkStop(1);
    EvtMgr.EvtReadExec("event/evd/r509s00.evd", 0, EvtReadFlagFadeOut);
    SceSetMissionEnd(21, 14);
    SceExit();
}
