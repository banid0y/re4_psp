#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "light.h"
#include "event.h"
#include "flag_rsf.h"
#include "global.h"
#include "db_log.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "emdoor.h"
#include "emhit.h"
#include "etc_model.h"
#include "read.h"
#include "datactrl.h"
#include "esp.h"
#include "fade.h"
#include "player.h"
#include "sscrn.h"
#include "snd.h"
#include "rnd.h"
#include "game.h"

// Room 5-07, Separate Ways: the village hall (r106's map). Written from the PS2's st5_0.rel (R507Init 16900):
// the Ganados that keep coming through the two entries until the r507s00 event (Room_flg bit 0), the enemies set
// after it, the two shelves, the rack, the beetle and the battle music.

// PS2-only, not written yet (the stage's common code, st5_0.rel 1F30 / 1FF0):
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);   // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

struct R507Work {
    u32 strOn;        // 0x00  battle stream running
    cEmWrap em[10];   // 0x04  0..3: list entries 141..144, 4/5: the two that come in, 6..9: the ones they replaced
    cEmWrap sub[9];   // 0x7C  the enemies after the event (EmSetSub)
    u16 setFlag;      // 0xE8  bits 0..3: em[0..3] bound, bits 4/5: em[4] / em[5] created
    u16 doneFlag;     // 0xEA  bit i: em[i] was already replaced
    u16 keepFlag;     // 0xEC  bit j: em[6 + j] in use
    s16 timer;        // 0xEE  R507Main: the kept ones are checked every 60 frames
    s16 count;        // 0xF0  respawns of em[4] / em[5]
    u16 pad_F2;
};

static R507Work* r507_work;

static void r507_initAt();
static void r507_checkEmSet();
static void r507_checkEmReset();
static void r507_setEmSub(int no, int list, u32 mode);
static void r507_checkEmKeep();
static void r507_checkEmArea();
static void r507_openShelf_main(int type, int opened);
static void r507_openedShelf(int type);
static void r507_openShelf(int type);
static void r507_checkEventAt();
static void r507_Event();
static void r507_ctrlEm();
static void r507_EventExec();
static void r507_ctrlBgm(int on);
static void r507_setEmAfter();
static void r507_setFindPL();
static void r507_setEm();

// Room init (16900).
void R507Init()
{
    Vec pos;
    Vec rot;
    cEmDoor* door;
    cEmRack* rack;
    cEmHit* hit;

    r507_work = (R507Work*) MEM_CALLOC(sizeof(R507Work), 1, 0xd);
    r507_initAt();
    EmReadSearch(0x12, 0, 0);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceExec(0x12, (TaskFunc) r507_checkEventAt, 0, 0, SCE_PRIO_DEF_2, 0);
        SceAtDataSet_exec(0x14, SCE_LEVEL10, 0, (TaskFunc) r507_Event, 0, 1);
        SceAtDataSet_exec(0x18, SCE_LEVEL10, 0, (TaskFunc) r507_Event, 0, 1);
        SceAtDataSet_exec(0x19, SCE_LEVEL10, 0, (TaskFunc) r507_EventExec, 0, 1);
        SceExec(0x12, (TaskFunc) r507_ctrlEm, 0, 0, SCE_PRIO_DEF_2, 0);
        if (getRoomEtcDoor(8, &door, 1)) {
            door->setCloseLock();
        }
    } else {
        SceAtSetEnable(0x1A, 0);
        SceAtSetEnable(0x11, 0);
        SceDestroyEm(0x10, 0x20);
        if (RsfCheck(G_ROOM_ID, 4) == 0) {
            EmSetSub(0, 0x96, 0, r507_work->sub);
            EmSetSub(1, 0x97, 0, r507_work->sub);
            SceAtDataSet_exec(0x1B, SCE_LEVEL10, 0, (TaskFunc) r507_setEmAfter, 0, 1);
        } else {
            EmSetSub(2, 0x84, 0, r507_work->sub);
            EmSetSub(3, 0x86, 0, r507_work->sub);
            EmSetSub(4, 0x87, 0, r507_work->sub);
            EmSetSub(5, 0x88, 0, r507_work->sub);
            EmSetSub(6, 0x98, 0, r507_work->sub);
            EmSetSub(7, 0x89, 0, r507_work->sub);
            EmSetSub(8, 0x8B, 0, r507_work->sub);
        }
        if (RsfCheck(G_ROOM_ID, 5) == 0) {
            SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r507_setFindPL, 0, 1);
        } else {
            r507_work->sub[2].setFindPL();
            r507_work->sub[3].setFindPL();
            r507_work->sub[6].setFindPL();
            r507_work->sub[7].setFindPL();
            r507_work->sub[8].setFindPL();
        }
    }
    SceAtSetEnable(0x14, 0);
    SceAtSetEnable(0x18, 0);
    SceAtSetEnable(0x19, 0);
    SceSetItemEvent(6, 0x85, 1, 6, (TaskFunc) r507_openShelf, (TaskFunc) r507_openedShelf, 0, 0);
    SceSetItemEvent(7, 0x86, 2, 7, (TaskFunc) r507_openShelf, (TaskFunc) r507_openedShelf, (void*) 1, 0);
    r507_setEm();
    if (getRoomEtcRack(0, &rack, 1)) {
        rack->pos.x += 1800.0f;
        rack->setRange(0.0f, 0.0f, 0.0f, 0.0f);
    }
    pos.x = 33528.0f;
    pos.y = -7745.0f;
    pos.z = -10770.0f;
    rot.x = 0.0f;
    rot.y = 2.75f;
    rot.z = 0.0f;
    hit = SetEmHit(ROOM_ARC_PTR(pG->pRoom, 0x24), ROOM_ARC_PTR(pG->pRoom, 0x25), &pos, &rot, 2);
    if (hit != 0) {
        hit->setBeetle(ROOM_ARC_PTR(pG->pRoom, 0x26), ROOM_ARC_PTR(pG->pRoom, 0x28), ROOM_ARC_PTR(pG->pRoom, 0x27));
    }
    SceAtDataSet_exec(4, SCE_LEVEL10, 0, (TaskFunc) r507_ctrlBgm, (void*) 1, 1);
    SceAtDataSet_exec(5, SCE_LEVEL10, 0, (TaskFunc) r507_ctrlBgm, 0, 1);
}

// Per-frame room main (16DD8): until the event, the replaced enemies are checked once every 60 frames.
void R507Main()
{
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        r507_work->timer++;
        if (r507_work->timer >= 61) {
            r507_work->timer = 1;
            r507_checkEmKeep();
        }
    }
}

// Areas that are off in this room (16E40); 27 and 28 belong to the time after the event.
static void r507_initAt()
{
    SceAtSetEnable(0xB, 0);
    SceAtSetEnable(0xD, 0);
    SceAtSetEnable(3, 0);
    SceAtSetEnable(2, 0);
    SceAtSetEnable(0xE, 0);
    SceAtSetEnable(0x15, 0);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        SceAtSetEnable(0x1B, 0);
        SceAtSetEnable(0x1C, 0);
    }
}

// (16ED8) Binds em[0..3] to the list entries 141..144; then, once per entry that is no longer active, sends one
// of the two reinforcements (list 145 / 146 into em[4] / em[5]).
static void r507_checkEmSet()
{
    int i;
    int n;

    if ((r507_work->setFlag & 0xF) != 0xF) {
        for (i = 0; i < 4; i++) {
            if (((r507_work->setFlag >> i) & 1) == 0) {
                cEm* em = GetEmPtrFromList(i + 0x8D);

                if (em != 0) {
                    r507_work->em[i].setPtr(em, 1);
                    r507_work->setFlag |= 1 << i;
                }
            }
        }
        if ((r507_work->setFlag & 0xF) != 0xF) {
            return;
        }
    }
    if ((r507_work->setFlag & 0x30) == 0x30) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (((r507_work->doneFlag >> i) & 1) != 0) {
            continue;
        }
        if (r507_work->em[i].isActive() == 1) {
            continue;
        }
        if ((r507_work->setFlag & 0x30) == 0) {
            n = Rnd() & 1;
        } else {
            n = (r507_work->setFlag & 0x10) ? 1 : 0;
        }
        r507_setEmSub(n + 4, n + 0x91, 0xF);
        r507_work->setFlag |= 1 << (n + 4);
        r507_work->doneFlag |= 1 << i;
        return;
    }
}

// (17098) A reinforcement that is no longer active comes again (one per call), counted.
static void r507_checkEmReset()
{
    int i;

    if ((r507_work->setFlag & 0x30) == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (((r507_work->setFlag >> (i + 4)) & 1) == 0) {
            continue;
        }
        if (r507_work->em[i + 4].isActive() == 1) {
            continue;
        }
        r507_setEmSub(i + 4, i + 0x91, 0xF);
        r507_work->count++;
        return;
    }
}

// (17160) Creates list entry `list` into em[no]; for the reinforcements (no >= 4) the handle of the one before is
// first kept in a free em[6..9] (nothing is created when none is free). mode: setGoto mode to the player, 0 =
// setFindPL.
static void r507_setEmSub(int no, int list, u32 mode)
{
    cEm* em;

    if (no >= 4) {
        int j;

        for (j = 0; j < 4; j++) {
            if (((r507_work->keepFlag >> j) & 1) == 0) {
                r507_work->em[6 + j] = r507_work->em[no];
                r507_work->keepFlag |= 1 << j;
                break;
            }
        }
        if (j >= 4) {
            return;
        }
    }
    em = EmSetEvent(&pG->Em_list[list]);
    if (em == errEm) {
        return;
    }
    em->emset_no = list;
    r507_work->em[no].setPtr(em, 1);
    r507_work->em[no].setFlag(1);
    if (mode != 0) {
        r507_work->em[no].setGoto(&pPL->pos, mode);
    } else {
        r507_work->em[no].setFindPL();
    }
}

// (172D0) The kept ones: alive, not active and resettable -> destroyed, the slot is free again.
static void r507_checkEmKeep()
{
    int j;

    for (j = 0; j < 4; j++) {
        int alive;

        if (((r507_work->keepFlag >> j) & 1) == 0) {
            continue;
        }
        alive = r507_work->em[6 + j].isAlive();
        if (alive != 1) {
            continue;
        }
        if (r507_work->em[6 + j].isActive() != 0) {
            continue;
        }
        if (r507_work->em[6 + j].ckResetEnable() == 0) {
            continue;
        }
        r507_work->em[6 + j].destroy();
        r507_work->keepFlag &= ~(alive << j);
    }
}

// (173B0) Room_flg[0] 0x10000000 while no active Ganado (ids 0x10..0x20) stands in the box before the event's
// place.
static void r507_checkEmArea()
{
    int n = 0;
    u32 i;

    for (i = 0; i < EmMgr.getArrayNum(); i++) {
        cEm* em = EmMgr.fastAt(i);

        if (IsGanado(em->id) && em->isAlive() && em->checkStatus(EM_STATUS_ACTIVE) != 0
            && 117527.0f < em->pos.x && em->pos.x < 123447.0f && -27359.0f < em->pos.z && em->pos.z < -17213.0f) {
            n++;
        }
    }
    if (n == 0) {
        pG->Room_flg[0] |= 0x10000000;
    } else {
        pG->Room_flg[0] &= ~0x10000000;
    }
}

// (17530) The two-door shelf `type`: posed open (opened 1) or swinging open in 30 frames.
static void r507_openShelf_main(int type, int opened)
{
    cObj* b = 0;
    cObj* a = 0;

    switch (type) {
    case 0:
        a = SmdGetObjPtr(0x29);
        b = SmdGetObjPtr(0x2A);
        break;
    case 1:
        a = SmdGetObjPtr(0x2B);
        b = SmdGetObjPtr(0x2C);
        break;
    }
    if (a != 0 && b != 0) {
        a->be_flag |= 0x20;
        b->be_flag |= 0x20;
        if (opened == 1) {
            a->pList->ang.y = -1.919862f;
            b->pList->ang.y = 1.919862f;
        } else {
            int i;

            SndCall(6, 0x1A, 0, 0, 0, 0);
            for (i = 0; i < 30; i++) {
                if (a != 0) {
                    a->pList->ang.y += -0.06399541f;
                }
                if (b != 0) {
                    b->pList->ang.y += 0.06399541f;
                }
                SceSleep(1);
            }
        }
    }
}

// Item event "already opened" (176A0).
static void r507_openedShelf(int type)
{
    r507_openShelf_main(type, 1);
    SceExit();
}

// Item event opener (176C8).
static void r507_openShelf(int type)
{
    r507_openShelf_main(type, 0);
}

// (176E8) Until the event: on the frame the player enters the checked area (Room_flg[2] 0x40000000; Room_flg[0]
// 0x20000000 = it was so on the frame before) area 20 is switched by "no Ganado near" (Room_flg[0] 0x10000000),
// on the following frames areas 24 and 25.
static void r507_checkEventAt()
{
    for (;;) {
        if (RsfCheck(G_ROOM_ID, 0)) {
            SceAtSetEnable(0x14, 0);
            SceAtSetEnable(0x18, 0);
            SceAtSetEnable(0x19, 0);
            break;
        }
        if (pG->Room_flg[2] & 0x40000000) {
            if (!(pG->Room_flg[0] & 0x20000000)) {
                if (pG->Room_flg[0] & 0x10000000) {
                    SceAtSetEnable(0x14, 1);
                } else {
                    SceAtSetEnable(0x14, 0);
                }
            } else if (pG->Room_flg[0] & 0x20000000) {
                if (pG->Room_flg[0] & 0x10000000) {
                    SceAtSetEnable(0x18, 1);
                    SceAtSetEnable(0x19, 1);
                } else {
                    SceAtSetEnable(0x18, 0);
                    SceAtSetEnable(0x19, 0);
                }
            }
        }
        if (pG->Room_flg[2] & 0x40000000) {
            pG->Room_flg[0] |= 0x20000000;
        } else {
            pG->Room_flg[0] &= ~0x20000000;
        }
        SceSleep(1);
    }
    SceExit();
}

// (17868) Event r507s00 (once, Room_flg bit 0): then the fade, the sub screen, the Ganados go, the enemies of
// the time after are set, the player is placed and the game is saved.
static void r507_Event()
{
    cEmDoor* door;
    Vec v;

    if (RsfCheck(G_ROOM_ID, 0)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 0);
    SndRoomStrStop(3);
    SceEventStart(0);
    EvtMgr.EvtReadExec("event/evd/r507s00.evd", 0, 0);
    SceEventEnd(0);
    FadeSetW(1, 0, 0, 0);
    ScfFlagOn(pG, SCF_c1);   // bit 193: the "second visit" of r504 / r505 / r506
    SubScreenOpen(2, 1);
    if (getRoomEtcDoor(8, &door, 1)) {
        door->setNormal();
    }
    SceAtSetEnable(0x1A, 0);
    SceDestroyEm(0x10, 0x20);
    SceSleep(1);
    setEm(0x94, -1, 1, 1, 1);
    SceSleep(1);
    setEm(0x95, -1, 1, 1, 1);
    SceSleep(1);
    EmSetSub(0, 0x96, 0, r507_work->sub);
    SceSleep(1);
    EmSetSub(1, 0x97, 0, r507_work->sub);
    SceAtSetEnable(0x11, 0);
    v.x = 119682.0f;
    v.y = -7720.0f;
    v.z = -26880.0f;
    pPL->setPos(&v);
    v.x = 0.0f;
    v.y = 2.0f;
    v.z = 0.0f;
    pPL->setAng(&v);
    RsfSet(G_ROOM_ID, 3);
    GameSave.save(pSaveData, -1);
    SceAtDataSet_exec(0x1B, SCE_LEVEL10, 0, (TaskFunc) r507_setEmAfter, 0, 1);
    SceAtSetEnable(0x1B, 1);
    SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r507_setFindPL, 0, 1);
    SceAtSetEnable(0x1C, 1);
    SceExit();
}

// (17B58) Until the event: the reinforcements (not while Room_flg[2] 0x80000000 is set, 6 respawns at most) and
// the "Ganado near" check.
static void r507_ctrlEm()
{
    SceSleep(1);
    for (;;) {
        if (RsfCheck(G_ROOM_ID, 0)) {
            break;
        }
        if (!(pG->Room_flg[2] & 0x80000000) && r507_work->count < 6) {
            r507_checkEmSet();
            r507_checkEmReset();
        }
        r507_checkEmArea();
        SceSleep(1);
    }
    SceExit();
}

// Area 25 (17C18): the event as a task of its own.
static void r507_EventExec()
{
    SceExec(0x12, (TaskFunc) r507_Event, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetEnable(0x19, 0);
    SceExit();
}

// Areas 4 / 5 (17C60): battle stream on / off.
static void r507_ctrlBgm(int on)
{
    if (on == 1) {
        if (r507_work->strOn == 0) {
            r507_work->strOn = on;
            SndRoomStrStart(1, 3, 1);
        }
    } else {
        if (r507_work->strOn == 1) {
            r507_work->strOn = 0;
            SndRoomStrStop(3);
        }
    }
    SceExit();
}

// Area 27 (17CD8), Room_flg bit 4: the far ones are deleted and the room is filled up to the seven enemies of
// the time after the event, by the number of Ganados alive.
static void r507_setEmAfter()
{
    RsfSet(G_ROOM_ID, 4);
    EmFarDelete(2, 9, 1, r507_work->sub);
    switch (SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
        EmSetSub(2, 0x84, 0, r507_work->sub);
        SceSleep(1);
    case 3:
        EmSetSub(3, 0x86, 0, r507_work->sub);
        SceSleep(1);
    case 4:
        EmSetSub(4, 0x87, 0, r507_work->sub);
        SceSleep(1);
    case 5:
        EmSetSub(5, 0x88, 0, r507_work->sub);
        SceSleep(1);
    case 6:
        EmSetSub(6, 0x98, 0, r507_work->sub);
        SceSleep(1);
    case 7:
        EmSetSub(7, 0x89, 0, r507_work->sub);
        SceSleep(1);
    case 8:
        EmSetSub(8, 0x8B, 0, r507_work->sub);
        break;
    }
    SceExit();
}

// Area 28 (17E60), Room_flg bit 5: five of them find the player.
static void r507_setFindPL()
{
    RsfSet(G_ROOM_ID, 5);
    r507_work->sub[2].setFindPL();
    r507_work->sub[3].setFindPL();
    r507_work->sub[6].setFindPL();
    r507_work->sub[7].setFindPL();
    r507_work->sub[8].setFindPL();
    SceExit();
}

// (17EF0) The three hens and the three cows (r106's).
static void r507_setEm()
{
    EM_LIST d;

    d.rot[0] = 0;
    d.rot[2] = 0;
    d.id = 0x29;
    d.pos[0] = 0x1E5C;
    d.pos[1] = -0x23E;
    d.pos[2] = -0xA30;
    d.rot[1] = -0x1EEE;
    d.type = 0;
    d.set = 1;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0xA;
    d.Guard_r = 0xB;
    EmSetEvent(&d);

    d.id = 0x29;
    d.pos[0] = 0x1E2B;
    d.pos[1] = -0x23E;
    d.pos[2] = -0xA30;
    d.rot[1] = -0x1EEE;
    d.type = 0;
    d.set = 1;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0xA;
    d.Guard_r = 0xA;
    EmSetEvent(&d);

    d.id = 0x29;
    d.pos[0] = 0x1EDE;
    d.pos[1] = -0x23E;
    d.pos[2] = -0xA33;
    d.rot[1] = -0x1EEE;
    d.type = 0;
    d.set = 1;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0xA;
    d.Guard_r = 0xB;
    EmSetEvent(&d);

    d.id = 0x2E;
    d.pos[0] = 0x2C94;
    d.pos[1] = -0x339;
    d.pos[2] = -0xD20;
    d.rot[1] = -0xDDD;
    d.type = 1;
    d.set = 0;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0x3E8;
    d.Guard_r = 0;
    EmSetEvent(&d);

    d.id = 0x2E;
    d.pos[0] = 0x2B67;
    d.pos[1] = -0x292;
    d.pos[2] = -0xDC6;
    d.rot[1] = 0x3BBB;
    d.type = 0;
    d.set = 1;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0x3E8;
    d.Guard_r = 0;
    EmSetEvent(&d);

    d.id = 0x2E;
    d.pos[0] = 0x2AA7;
    d.pos[1] = -0x290;
    d.pos[2] = -0xCD6;
    d.rot[1] = -0x25B0;
    d.type = 1;
    d.set = 1;
    d.flag = 0;
    d.Character = 0;
    d.hp = 0x3E8;
    d.Guard_r = 0;
    EmSetEvent(&d);
}
