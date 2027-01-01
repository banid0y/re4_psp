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
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "wep_mod.h"
#include "motion.h"
#include "mes.h"

// Room 5-1d, Separate Ways: the boss fight (enemy list entry 0, the PS2-only enemy 3F). Written from the PS2's st5_0.rel (R51dInit 33B28):
// the opening event r329s00 with its player / boss stand-by pose, the boss's two phases, the closing event
// r51ds00 and the jump to room 51e; R51dMain keeps the player from sinking below the floor of the pit.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1F30):
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);   // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap

// st5/st5_evt.cpp
extern void Evt_R329S00_Func(Event* e, u32);

struct R51dWork {
    cEmWrap em;      // 0x00  the boss (list entry 0)
    Vec plPos;       // 0x10  the player before the opening event
    Vec plAng;       // 0x20
    Vec emPos;       // 0x30  the boss before the opening event
    Vec emAng;       // 0x40
};

static R51dWork* r51d_work;

// ? PS2 cEm +1232: the boss's own work (the PS2's sizeof(cEm); ours ends at sizeof(cEm)). The three bytes below are
// PS2 offsets inside that work. The only PS2 enemy module that writes them is em3f.rel (cEm3f, 78C / 6230 / 6398),
// which our tree does not have yet: give them names in its header when it is written.
#define R51D_EM_WK(em) ((u8*) (em) + sizeof(cEm))
#define R51D_WK_PHASE_END 1376    // ? PS2 work +1376 (u8): 1 = the first phase is over
#define R51D_WK_PHASE_GO 1377     // ? PS2 work +1377 (u8): 1 = start the second phase
#define R51D_WK_DEAD 286          // ? PS2 work +286 (u8): nonzero = the boss is finished

static void r51d_start();
static void r51d_startCancel();
static void r51d_startEnd();
static void r51d_battle();

void R51dInit()
{
    r51d_work = (R51dWork*) MEM_CALLOC(sizeof(R51dWork), 1, 0xd);
    EvtMgr.SetFunc("evt_r329s00_func", (void*) Evt_R329S00_Func);
    CamCtrl.AreaOnOff(1, 0, 0);
    CamCtrl.AreaOnOff(1, 1, 0);
    CamCtrl.AreaOnOff(1, 2, 0);
    CamCtrl.AreaOnOff(1, 3, 0);
    EmReadSearch((u8) GetEmIdFromList(0), 0, 0);
    SceAtSetActColor(6, 1);
    SceAtSetActColor(7, 1);
    SceExec(0x12, (TaskFunc) r51d_start, 0, 0, SCE_PRIO_DEF_2, 0);
}

// (33C28) Inside the pit (x -3200..-450, z -9287..-4500) the player is held at y = -323.
void R51dMain()
{
    if (-3200.0f <= pPL->pos.x && pPL->pos.x <= -450.0f
        && -9287.0f <= pPL->pos.z && pPL->pos.z <= -4500.0f
        && pPL->pos.y <= -300.0f && pPL->pos.y <= -323.0f) {
        Vec pos;

        pos = pPL->pos;
        pos.y = -323.0f;
        pPL->setPos(&pos);
    }
}

// Room start (33D30): the boss is created (Room_flg bit 0), event r329s00 unless the start event is skipped,
// then stream 279 while the player (room motion 31) and the boss stand at the origin; cancellable.
static void r51d_start()
{
    Vec pos;
    Vec ang;
    cEm* em;

    SeAtSetOnOff(1, 0);
    SceSleep(1);
    EmSetSub(0, 0, 0, &r51d_work->em);
    RsfSet(G_ROOM_ID, 0);
    r51d_work->em.getPos(&r51d_work->emPos);
    r51d_work->em.getAng(&r51d_work->emAng);
    r51d_work->plPos = pPL->pos;
    r51d_work->plAng = pPL->ang;
    if (!SysFlagChk(pG, SYS_START_EVT_SKIP)) {
        EvtMgr.EvtReadExec("event/evd/r329s00.evd", 0, EvtReadFlagNone);
    }
    SeAtSetOnOff(1, 1);
    SceEventStart(0);
    SndStrReq(1, 279, 0x80000003, 0, 0, 0.0f);
    SceSetEventCancel(1, (TaskFunc) r51d_startCancel, 0, -1, 1);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    ang.x = 0.0f;
    ang.y = 0.0f;
    ang.z = 0.0f;
    pPL->beginEvent(0);
    pPL->setNoSuspend(1);
    pPL->setPos(&pos);
    pPL->setAng(&ang);
    AtariFlagsAndV(&pPL->atari, 0xFCFF);
    MotionSetCore(pPL, &pPL->Motion, ROOM_ARC_PTR(pG->pRoom, 31), 0, 0, 1, 0);
    r51d_work->em.setNoSuspend(1);
    r51d_work->em.setPos(&pos);
    r51d_work->em.setAng(&ang);
    em = r51d_work->em.getPtr();
    if (em != 0) {
        AtariFlagsAndV(&em->atari, 0xFCFF);
        em->flag |= 1;
    }
    while (MotionGetState(pPL) == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r51d_startEnd();
}

// The cancel of the stand-by (33FD8).
static void r51d_startCancel()
{
    r51d_startEnd();
}

// End of the stand-by (33FF8): the player and the boss go back to where they were, the battle task starts.
static void r51d_startEnd()
{
    cEm* em;

    pPL->setNoSuspend(0);
    pPL->setPos(&r51d_work->plPos);
    pPL->setAng(&r51d_work->plAng);
    AtariFlagsOr(&pPL->atari, 0x300);
    r51d_work->em.setNoSuspend(0);
    r51d_work->em.setPos(&r51d_work->emPos);
    r51d_work->em.setAng(&r51d_work->emAng);
    em = r51d_work->em.getPtr();
    if (em != 0) {
        em->flag |= 3;
        AtariFlagsOr(&em->atari, 0x300);
    }
    SceExec(0x12, (TaskFunc) r51d_battle, 0, 0, SCE_PRIO_DEF_2, 0);
    SceEventEnd(0);
    SceExit();
}

// The battle (34100): the room stream until the boss ends its first phase, the second phase started inside an
// event, then when the boss is finished event r51ds00, black, and the jump to room 51e.
static void r51d_battle()
{
    Vec pos;
    Vec ang;
    cEm* em;

    SceSleep(1);
    SndRoomStrStart(1, 0, 1);
    for (;;) {
        em = r51d_work->em.getPtr();
        if (em != 0 && R51D_EM_WK(em)[R51D_WK_PHASE_END] == 1) {
            break;
        }
        SceSleep(1);
    }
    SceEventStart(1);
    r51d_work->em.setNoSuspend(1);
    em = r51d_work->em.getPtr();
    if (em != 0) {
        R51D_EM_WK(em)[R51D_WK_PHASE_GO] = 1;
    }
    SndRoomStrStop(2);
    for (;;) {
        em = r51d_work->em.getPtr();
        if (em != 0 && R51D_EM_WK(em)[R51D_WK_DEAD] != 0) {
            break;
        }
        SceSleep(1);
    }
    r51d_work->em.setNoSuspend(0);
    SceEventEnd(0);
    SndBlkStop(6);
    EvtMgr.EvtReadExec("event/evd/r51ds00.evd", 0, EvtReadFlagNone);
    FadeSetW(2, 0, 0, 0);
    pos.x = -18576.0f;
    pos.y = 23311.0f;
    pos.z = 41248.0f;
    ang.x = 0.0f;
    ang.y = -0.93f;
    ang.z = 0.0f;
    SceAtExecRoomJump(0x51e, &pos, &ang, 0);   // PS2: a 5th argument 1, which our SceAtExecRoomJump does not take
    SceExit();
}
