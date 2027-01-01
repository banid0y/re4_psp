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
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em.h"
#include "em39.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "rnd.h"
#include "mes.h"
#include <dolphin/mtx.h>
typedef f32 (*MtxP)[4];                 // st5_ps2.h says MtxP, which no header defines (same type as MtxPtr)
#include "st5_ps2.h"

// Room 5-1c, Separate Ways: the battle against enemy 0x39 (Krauser's module). Written from the PS2's st5_0.rel
// (R51cInit 32B08): event r51cs00, then three enemies one after the other (list entries 1, 2, 3; each new one is
// shown by a camera cut), the room sounds and effects of the second round, the death cut of the third one with
// event r51cs10, and area 33 (areas 32 and 1 run 83 frames apart; hook shot motions set 6).

// PS2-only: the real function takes 8 motions (st5_ps2.h declares 7, one short of the mangled name):
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi

struct R51cWork {
    cEmWrap em[10];   // 0x00  [0] [1] [2]: the three rounds (list entries 1, 2, 3); the others are not used
    int step;         // 0x78  round 0, 1, 2
};

static R51cWork* r51c_work;

// The enemy list entries whose positions the far explosions use (3C584: 7 records of 3 words, only the first read).
struct R51cSePoint {
    u32 no;
    u32 x4;
    u32 x8;
};

static R51cSePoint r51c_se_point[7] = {
    {9, 1, 4}, {10, 1, 5}, {11, 2, 6}, {12, 2, 7}, {13, 2, 8}, {14, 1, 9}, {15, 1, 0},
};

#define ROOM_MOT(no) ((u32) ROOM_ARC_PTR(pG->pRoom, no))

void r51cSeFunc00(Vec* pos);
void r51cSeFunc01(Vec* pos);
static void r51c_wire();
static void r51c_battle();
static void r51c_battleEnd();
static void r51c_eff();
static void r51c_seEmPoint();
static void r51c_seRandom();
static void r51c_seRandom2();

void R51cInit()
{
    r51c_work = (R51cWork*) MEM_CALLOC(sizeof(R51cWork), 1, 0xd);
    EmReadSearch(0x39, 0, 0);
    EmReadSearch(0x18, 0, 0);
    SceAtDataSet_exec(33, SCE_LEVEL10, 0, (TaskFunc) r51c_wire, 0, 1);
    SceAtDataSet_exec(31, SCE_LEVEL10, 0, (TaskFunc) r51c_battle, 0, 1);
    WireSetMot(6, ROOM_MOT(35), ROOM_MOT(31), ROOM_MOT(36), ROOM_MOT(32), ROOM_MOT(37), ROOM_MOT(33), ROOM_MOT(38),
               ROOM_MOT(34));
    SceAtSetActColor(33, 1);
    EffSetRoomSeFunc(r51cSeFunc00, 0);
    EffSetRoomSeFunc(r51cSeFunc01, 1);
}

void R51cMain()
{
}

// Area 33 (32C38): area 32, and 83 frames later area 1.
static void r51c_wire()
{
    SceAtExecute(32);
    SceSleep(83);
    SceAtExecute(1);
    SceExit();
}

// Area 31 (32C70): the battle. Event r51cs00, then per round: when the enemy is gone the next one is created
// with the keys and the areas stopped, shown by a cut (27, 28) until it leaves its entrance routine (r_no_1
// 0x2F), and area 28 / 29 runs. The third one's death (hp 0) is a cancellable cut that ends in r51c_battleEnd.
static void r51c_battle()
{
    int die;
    u32 cnt;
    cEm* em;

    die = 0;
    SceSleep(1);
    SndSeStopDoor();
    SndBlkStop(0);
    SndBlkStop(1);
    pPL->pos.x = -13175.0f;
    pPL->pos.y = 14685.0f;
    pPL->pos.z = 29350.0f;
    pPL->ang.y = -1.82f;
    EvtMgr.EvtReadExec("event/evd/r51cs00.evd", 0, EvtReadFlagNone);
    r51c_work->em[0].setEm(1, -1, 0, 1, 1);
    SndRoomStrStart(1, 0, 1);
    SpfFlagOn(pG, SPF_KEY);
    CamCtrl.CutCall(26);
    cnt = 0;
    for (;;) {
        switch (r51c_work->step) {
        case 0:
            if (r51c_work->em[0].isAlive() == 0) {
                break;
            }
            if (r51c_work->em[0].isActive() == 0) {
                r51c_work->step++;
                r51c_work->em[0].destroy();
                SpfFlagOn(pG, SPF_SCE_AT);
                SpfFlagOn(pG, SPF_KEY);
                SceSleep(60);
                r51c_work->em[1].setEm(2, -1, 0, 1, 1);
                CamCtrl.CutCall(27);
                SceSleep(15);
                RoomSeCall(0, &r51c_work->em[1].getPtr()->pos, 0, 0, 0);
                cnt = 0;
                while (r51c_work->em[1].getPtr()->r_no_1 == 0x2F && r51c_work->em[1].getPtr()->r_no_3 == 0) {
                    SceSleep(1);
                }
                SpfFlagOff(pG, SPF_SCE_AT);
                SceAtExecute(28);
                SpfFlagOff(pG, SPF_KEY);
                SceSleep(2);
                CamCtrl.Comeback(0);
            } else {
                if (cnt == 120) {
                    r51c_work->em[0].getPtr()->flag |= 1;
                    SpfFlagOff(pG, SPF_KEY);
                    cnt = 121;
                }
                if (cnt == 0 && CamCtrl.IsMotionEnd() == 1) {
                    cnt = 120;
                    CamCtrl.Comeback(0);
                }
            }
            break;
        case 1:
            if (r51c_work->em[1].isAlive() == 0) {
                break;
            }
            if (r51c_work->em[1].isActive() == 0) {
                r51c_work->step++;
                r51c_work->em[1].destroy();
                SpfFlagOn(pG, SPF_KEY);
                SpfFlagOn(pG, SPF_SCE_AT);
                SceSleep(60);
                r51c_work->em[2].setEm(3, -1, 0, 1, 1);
                CamCtrl.CutCall(28);
                SceSleep(15);
                RoomSeCall(0, &r51c_work->em[2].getPtr()->pos, 0, 0, 0);
                cnt = 0;
                while (r51c_work->em[2].getPtr()->r_no_1 == 0x2F && r51c_work->em[2].getPtr()->r_no_3 == 0) {
                    SceSleep(1);
                }
                pG->Room_flg[0] |= 0x80000000;
                SpfFlagOff(pG, SPF_SCE_AT);
                SceAtExecute(29);
                SpfFlagOff(pG, SPF_KEY);
                SceSleep(2);
                CamCtrl.Comeback(0);
            } else {
                if (cnt == 150) {
                    r51c_work->em[1].getPtr()->flag |= 1;
                    SceExec(0x12, (TaskFunc) r51c_seEmPoint, 0, 0, SCE_PRIO_DEF_2, 0);
                    SceExec(0x12, (TaskFunc) r51c_seRandom, 0, 0, SCE_PRIO_DEF_2, 0);
                    SceExec(0x12, (TaskFunc) r51c_seRandom2, 0, 0, SCE_PRIO_DEF_2, 0);
                    SceExec(0x12, (TaskFunc) r51c_eff, 0, 0, SCE_PRIO_DEF_2, 0);
                }
                if (cnt <= 150) {
                    cnt++;
                }
            }
            break;
        case 2:
            if (r51c_work->em[2].isAlive() == 0) {
                break;
            }
            if (r51c_work->em[2].getPtr()->hp == 0 && die == 0) {
                SndRoomStrStop(1);
                StaFlagOn(pG, STA_ESP_COMPULSION_NOSUSPEND);
                r51c_work->em[2].setNoSuspend(1);
                SceEventStart(0);
                em = r51c_work->em[2].getPtr();
                em->setNoSuspend(1);
                CamCtrl.clearAttachCamera();
                em = r51c_work->em[2].getPtr();
                ((cEm39*) em)->setDie();   // PS2 vtable slot +116, cEm39::setDie in r31c
                die = 1;
                SceSetEventCancel(1, (TaskFunc) r51c_battleEnd, 0, 1, 1);
            }
            if (r51c_work->em[2].isActive() == 0) {
                SceSetEventCancel(0, 0, 0, -1, 1);
                r51c_battleEnd();
                SceExit();
            } else {
                if (cnt == 150) {
                    r51c_work->em[2].getPtr()->flag |= 1;
                }
                if (cnt <= 150) {
                    cnt++;
                }
            }
            break;
        }
        SceSleep(1);
    }
}

// End of the death cut, also its cancel (332B0): the death motion is cut short when cancelled (Room_flg[0] bit
// 1), event r51cs10, area 30, list entry 7 created and the third enemy removed.
static void r51c_battleEnd()
{
    cEmWrap em;

    SceEventEnd(0);
    if (pG->Room_flg[0] & 0x40000000) {
        ((cEm39*) r51c_work->em[2].getPtr())->setDieCancel();   // PS2 vtable slot +124, cEm39::setDieCancel in r31c
    }
    StaFlagOff(pG, STA_ESP_COMPULSION_NOSUSPEND);
    CamCtrl.Comeback(0);
    EvtMgr.EvtReadExec("event/evd/r51cs10.evd", 0, EvtReadFlagNone);
    StaFlagOff(pG, STA_73);   // PS2 STA_SCREEN_STOP_RESERVE
    SceAtExecute(30);
    SceSleep(2);
    StaFlagOn(pG, STA_73);
    em.setEm(7, -1, 0, 1, 1);
    r51c_work->em[2].destroy();
    SceExit();
}

// Second round (333C8): room effects 8, 9, 10 after 400, 700 and 1000 frames, while that enemy is still there.
static void r51c_eff()
{
    SceSleep(400);
    if (r51c_work->em[1].isActive() == 0) {
        SceExit();
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 8, 1, ESP_CORE_KIND_NONE, 0, 0);
    SceSleep(300);
    if (r51c_work->em[1].isActive() == 0) {
        SceExit();
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 9, 1, ESP_CORE_KIND_NONE, 0, 0);
    SceSleep(300);
    if (r51c_work->em[1].isActive() == 0) {
        SceExit();
    }
    EstSet(0, -1, 0, 0, EFF_ROOM, 10, 1, ESP_CORE_KIND_NONE, 0, 0);
    SceExit();
}

// Second round (334F0): room sound 8 at the place of one of seven enemy list entries every 120..179 frames,
// until the third round (Room_flg[0] bit 0).
static void r51c_seEmPoint()
{
    Vec pos;
    EM_LIST* l;
    u8 n;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    for (;;) {
        if (pG->Room_flg[0] & 0x80000000) {
            SceExit();
        }
        n = (u32) Rnd() % 7;
        l = &pG->Em_list[r51c_se_point[n].no];
        pos.x = (f32) l->pos[0] * 10.0f;
        pos.y = (f32) l->pos[1] * 10.0f;
        pos.z = (f32) l->pos[2] * 10.0f;
        RoomSeCall(8, &pos, 0, 0, 0);
        SceSleep((u32) (fRand0_1() * 60.0f) + 120);
    }
}

// Second round (33620): room sound 40, 41 or 44 at a random place every 30..89 frames.
static void r51c_seRandom()
{
    Vec pos;
    u32 no;
    u32 wait;
    u32 i;

    pos.y = 10348.0f;
    SceSleep(1);
    if (pG->Room_flg[0] & 0x80000000) {
        SceExit();
    }
    for (;;) {
        switch ((u32) (fRand0_1() * 6.0f)) {
        default:
        case 0:
        case 1:
        case 2:
            no = 0;
            break;
        case 3:
        case 4:
            no = 1;
            break;
        case 5:
            no = 4;
            break;
        }
        pos.x = -12000.0f - fRand0_1() * 10000.0f;
        pos.z = fRand0_1() * 9000.0f + 24000.0f;
        RoomSeCall((u16) (no + 40), &pos, 0, 0, 0);
        wait = (u32) (fRand0_1() * 60.0f) + 30;
        for (i = 0; i < wait; i++) {
            if (pG->Room_flg[0] & 0x80000000) {
                SceExit();
            }
            SceSleep(1);
        }
    }
}

// Second round (337A8): room sound 45 the same way, every 90..267 frames.
static void r51c_seRandom2()
{
    Vec pos;
    u32 wait;
    u32 i;

    pos.y = 10348.0f;
    SceSleep(1);
    if (pG->Room_flg[0] & 0x80000000) {
        SceExit();
    }
    for (;;) {
        pos.x = -12000.0f - fRand0_1() * 10000.0f;
        pos.z = fRand0_1() * 9000.0f + 24000.0f;
        RoomSeCall(45, &pos, 0, 0, 0);
        wait = ((u32) (fRand0_1() * 60.0f) + 30) * 3;
        for (i = 0; i < wait; i++) {
            if (pG->Room_flg[0] & 0x80000000) {
                SceExit();
            }
            SceSleep(1);
        }
    }
}

// The room's effect sounds (338E8, 33918), given to EffSetRoomSeFunc.
void r51cSeFunc00(Vec* pos)
{
    SndCall(6, 5, pos, 0, 0, 0);
}

void r51cSeFunc01(Vec* pos)
{
    SndCall(6, 6, pos, 0, 0, 0);
}
