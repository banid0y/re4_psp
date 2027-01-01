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
#include "../../include/st5_ps2.h"      // = "st5_ps2.h"; by path because build/tree/include only gets its copy at the next build

// Separate Ways: the event functions the PS2's st5_0.rel kept under the names of the main game's rooms
// (r325, r329, r30a). Rooms 51a, 51d and 512 register / call them. Written from the PS2's st5_0.rel.

void R325EventS00();
void Evt_R325S00_Func(Event* e, u32);
void R325DoorCloseLock();
void Evt_R329S00_Func(Event* e, u32);
void Evt_R30AS00_Func(Event* e, u32);

// Area 3 once (31E70, Room_flg bit 0): area 3 off, sound blocks 1 and 2 stopped, event r325s00 at its
// Separate Ways position, area 4 on, door 0 close-locked.
void R325EventS00()
{
    if (RsfCheck(G_ROOM_ID, 0)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 0);
    SceAtSetEnable(3, 0);
    SndBlkStop(1);
    SndBlkStop(2);
    EvtMgr.EvtReadExec("event/evd/r325s00.evd", 0, EvtReadFlagNone);
    sw_EvtPosSet(5012.0f, 2627.0f, 3984.0f, -1.73f);
    SceAtSetEnable(4, 1);
    R325DoorCloseLock();
    SceExit();
}

// Event r325s00 callback (31F68): nothing.
void Evt_R325S00_Func(Event* e, u32)
{
}

// Door 0 of the room, if it exists: close-locked (31F70; R325EventS00 and room 51a's init call it).
void R325DoorCloseLock()
{
    cEmDoor* door = 0;

    getRoomEtcDoor(0, &door, 1);
    if (door != 0) {
        door->setCloseLock();
    }
}

// Event r329s00 callback (342F0): the end (type 3) sets Room_flg[0] bit 0.
void Evt_R329S00_Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 1:
    case 2:
        break;
    case 3:
        pG->Room_flg[0] |= 0x80000000;
        break;
    }
}

// Event r30as00 callback (22A98): cut 0 frame 0 fades in over 60 frames, cut 7 frame 50 fades out over 30;
// type 2 clears the fade at once; the end (type 3) sets the room's Room_flg bit 1.
void Evt_R30AS00_Func(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 1:
        switch (e->GetNowCut()) {
        case 0:
            if (e->GetNowFrame() == 0) {
                FadeSetW(0x80000002, 60, 0, 0);
            }
            break;
        case 7:
            if (e->GetNowFrame() == 50) {
                FadeSetW(2, 30, 0, 0);
            }
            break;
        }
        break;
    case 2:
        FadeSetW(0x80000002, 0, 0, 0);
        break;
    case 3:
        RsfSet(G_ROOM_ID, 1);
        break;
    }
}
