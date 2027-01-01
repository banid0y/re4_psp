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

// Room 5-1a, Separate Ways (r325's map). Written from the PS2's st5_0.rel (R51aInit 31D60): the r325s00 event
// on area 3 (its functions kept the main game's names; they are in st5_evt.cpp) and the two render targets.

struct R51aWork {
    TexRenderMng* tex[2];   // 0x000  render targets
    u8 texTbl0[0x80];       // 0x008
    u8 texTbl1[0x80];       // 0x088
    void* tpl;              // 0x108
};

static R51aWork* r51a_work;

extern void R325EventS00();                     // 31E70
extern void Evt_R325S00_Func(Event* e, u32);    // 31F68
extern void R325DoorCloseLock();                // 31F70 (no PS2 name: st5_evt.cpp's name for it)

void R51aInit()
{
    r51a_work = (R51aWork*) MEM_CALLOC(sizeof(R51aWork), 1, 0xd);
    EvtMgr.SetFunc("evt_r325s00_func", (void*) Evt_R325S00_Func);
    EvtMgr.SetFunc("evt_r325s99_func", (void*) Evt_R325S00_Func);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceAtDataSet_exec(3, SCE_LEVEL10, 0, (TaskFunc) R325EventS00, 0, 1);
        SceAtSetEnable(4, 0);
    } else {
        SceAtSetEnable(4, 1);
        R325DoorCloseLock();
    }
    TexRenderInit(&r51a_work->tex[0], 0xE0, 2);
    TexRenderInit(&r51a_work->tex[1], 0xE0, 2);
}

void R51aMain()
{
}
