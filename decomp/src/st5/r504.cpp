#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "light.h"
#include "event.h"
#include "map_obj.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "obj13.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "emwindow.h"
#include "etc_model.h"
#include "read.h"
#include "datactrl.h"
#include "player.h"
#include "mes.h"
#include "cam_ctrl.h"
#include "sscrn.h"
#include "snd.h"

// Room 5-04, Separate Ways: the village. Written from the PS2's st5_0.rel (R504Init 11678). Two states by
// Scenario_flg bit 193 (SCF_c1): before it enemy list 21 with the first group; after it enemy list 68, the big enemy
// (list entry 25, cEmWrap `boss`) with its "examine the body" area, the ambush event of area 33 and the
// reinforcements of area 29. Ada's ladder motions on the three ladders, whose fallen state is kept in the room flags.

// PS2-only, declared in st5_ps2.h (not included: cc1.sh compiles against build/tree/include, which has no copy
// of it yet, and the header does not compile as it stands: MtxP is undefined):
int SceCountEmAliveGanado();                    // SceCountEmAliveGanado__Fv

// PS2-only, not written yet (the stage's common code, st5_0.rel 1F30 / 1FF0):
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);   // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);    // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

struct R504Work {
    cEmWrap boss;            // 0x00  list entry 25
    cEmWrap em[13];          // 0x0C  the EmSetSub enemies
    cObjLadder* ladder[3];   // 0xA8  ladders 5, 6, 7
};

static R504Work* r504_work;
#define W r504_work

// Set the death bit of list entry `no` in the loaded enemy list's death words (PS2 pG + 0x7F60 + list * 32).
static inline void r504_emDeadSet(int no)
{
    int list = pG->em_list_no;

    if (list >= 0) {
        pG->Em_flg[list][no >> 5] |= 0x80000000 >> (no & 31);
    }
}

// The PS2's cEmWrap::setRno has four arguments (setRno__7cEmWrapUcUcUcUc: r_no_0 .. r_no_3), the port's two.
static inline void r504_setRno(cEmWrap* w, u8 r0, u8 r1, u8 r2, u8 r3)
{
    w->setRno(r0, r1);
    if (w->isAlive() == 1) {
        w->pEm->r_no_2 = r2;
        w->pEm->r_no_3 = r3;
    }
}

static cObjLadder* r504_setLadderMotion(int no);
static void r504_AtInit();
static void r504_setEmFirst();
static void r504_setEmSecond();
static void r504_setEm24();
static void r504_checkFind();
static void r504_Mes0();
static void r504_UpCut();
static void r504_checkBattleBgm();
static void r504_EventAmbush();
static void r504_AmbushDone();
static void r504_BossDead(cEm* em);
static void r504_MesBoss();
static void r504_setEmAdd();

// Room init (11678).
void R504Init()
{
    Vec pos;

    W = (R504Work*) MEM_CALLOC(sizeof(R504Work), 1, 0xd);
    r504_AtInit();
    if (!ScfFlagChk(pG, SCF_c1)) {
        EmReadSearch(0x15, 0, 0);
        if (!RsfCheck(G_ROOM_ID, 0)) {
            SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r504_setEm24, 0, 1);
        }
        if (!RsfCheck(G_ROOM_ID, 1)) {
            SceExec(0x12, (TaskFunc) r504_checkFind, 0, 0, SCE_PRIO_DEF_2, 0);
        }
        r504_setEmFirst();
    } else {
        EmReadSearch(SW_EM(0x44), 0, 0);
        if (!RsfCheck(G_ROOM_ID, 3)) {
            SceAtDataSet_exec(0x21, SCE_LEVEL10, 0, (TaskFunc) r504_EventAmbush, 0, 1);
        } else {
            SceExec(0x12, (TaskFunc) r504_AmbushDone, 0, 0, SCE_PRIO_DEF_2, 0);
        }
        if (!RsfCheck(G_ROOM_ID, 9)) {
            SceAtDataSet_exec(0x1D, SCE_LEVEL10, 0, (TaskFunc) r504_setEmAdd, 0, 1);
        }
        r504_setEmSecond();
    }
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r504_Mes0, 0, 1);
    SceAtDataSet_exec(0x19, SCE_LEVEL10, 0, (TaskFunc) r504_UpCut, 0, 1);
    pos.x = -2880.0f;
    pos.y = 1550.0f;
    pos.z = 2810.0f;
    SndCall(6, 0x58, &pos, 0, 0, 0);
    SceExec(0x12, (TaskFunc) r504_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    W->ladder[0] = r504_setLadderMotion(5);
    W->ladder[1] = r504_setLadderMotion(6);
    W->ladder[2] = r504_setLadderMotion(7);
    EvtMgr.SetEmWindowFcv(ROOM_ARC_PTR(pG->pRoom, 0x30), ROOM_ARC_PTR(pG->pRoom, 0x31), ROOM_ARC_PTR(pG->pRoom, 0x32));
    if (W->ladder[0] != 0 && RsfCheck(G_ROOM_ID, 6)) {
        W->ladder[0]->setDowned();
    }
    if (W->ladder[1] != 0 && RsfCheck(G_ROOM_ID, 7)) {
        W->ladder[1]->setDowned();
    }
    if (W->ladder[2] != 0 && RsfCheck(G_ROOM_ID, 8)) {
        W->ladder[2]->setDowned();
    }
}

// Per frame (11A40): the state of the three ladders into Room_flg bits 6, 7, 8.
void R504Main()
{
    if (W->ladder[0] != 0) {
        if (W->ladder[0]->getStatus()) {
            RsfSet(G_ROOM_ID, 6);
        } else {
            RsfClear(G_ROOM_ID, 6);
        }
    }
    if (W->ladder[1] != 0) {
        if (W->ladder[1]->getStatus()) {
            RsfSet(G_ROOM_ID, 7);
        } else {
            RsfClear(G_ROOM_ID, 7);
        }
    }
    if (W->ladder[2] != 0) {
        if (W->ladder[2]->getStatus()) {
            RsfSet(G_ROOM_ID, 8);
        } else {
            RsfClear(G_ROOM_ID, 8);
        }
    }
}

// Ladder `no` (11BA8): Ada's climb motions (room archive and the ladder's etc archive). Returns the ladder.
static cObjLadder* r504_setLadderMotion(int no)
{
    cObjLadder* ladder = 0;   // the PS2 returns its stack slot as getRoomEtcLadder left it
    void* das;

    if (getRoomEtcLadder(no, &ladder, 1)) {
        if (pG->pl_type != 2) {
            return ladder;
        }
        if (EtcGetDasAddr(ETC_HASIGO00, &das)) {
            void* mot[20];

            mot[0] = ROOM_ARC_PTR(pG->pRoom, 0x29);
            mot[1] = ROOM_ARC_PTR(pG->pRoom, 0x2A);
            mot[2] = ROOM_ARC_PTR(pG->pRoom, 0x2B);
            mot[3] = ROOM_ARC_PTR(pG->pRoom, 0x2C);
            mot[4] = ROOM_ARC_PTR(pG->pRoom, 0x2D);
            mot[5] = ROOM_ARC_PTR(pG->pRoom, 0x2E);
            mot[6] = GetEtcAddr(das, "et06000.fcv");
            mot[7] = GetEtcAddr(das, "et06001.fcv");
            mot[8] = GetEtcAddr(das, "et06002.fcv");
            mot[9] = ROOM_ARC_PTR(pG->pRoom, 0x2F);
            mot[10] = GetEtcAddr(das, "et06003.fcv");
            mot[11] = GetEtcAddr(das, "et060000.seq");
            mot[12] = GetEtcAddr(das, "et060010.seq");
            mot[13] = GetEtcAddr(das, "et060020.seq");
            mot[14] = GetEtcAddr(das, "et060030.seq");
            mot[15] = GetEtcAddr(das, "et060031.seq");
            mot[16] = GetEtcAddr(das, "pl01106.fcv");
            mot[17] = GetEtcAddr(das, "pl01107.fcv");
            mot[18] = GetEtcAddr(das, "pl01108.fcv");
            mot[19] = GetEtcAddr(das, "pl01118.fcv");
            ladder->setMotion(mot);
        }
    }
    return ladder;
}

// Areas off, windows 0 and 10 pre-broken (11D88).
static void r504_AtInit()
{
    cEmWindow* win;

    SceAtSetEnable(4, 0);
    SceAtSetEnable(0x15, 0);
    SceAtSetEnable(0x18, 0);
    SceAtSetEnable(0x17, 0);
    SceAtSetEnable(0x1A, 0);
    SceAtSetEnable(7, 0);
    SceAtSetEnable(8, 0);
    SceAtSetEnable(0xF, 0);
    SceAtSetEnable(0x13, 0);
    if (getRoomEtcWindow(0, &win, 1)) {
        win->SetBreakModel();
    }
    if (getRoomEtcWindow(0xA, &win, 1)) {
        win->SetBreakModel();
    }
    if (!ScfFlagChk(pG, SCF_c1)) {
        SceAtSetEnable(0x21, 0);
        SceAtSetEnable(0x1D, 0);
    } else {
        SceAtSetEnable(0x1C, 0);
    }
}

// The first visit's enemies (11E98).
static void r504_setEmFirst()
{
    RsfSet(G_ROOM_ID, 4);
    setEm(0x14, -1, 1, 1, 1);
    setEm(0x15, -1, 1, 1, 1);
    setEm(0x16, -1, 1, 1, 1);
    setEm(0x17, -1, 1, 1, 1);
    setEm(0x1C, -1, 1, 1, 1);
    setEm(0x1F, -1, 1, 1, 1);
    setEm(0x34, -1, 1, 1, 1);
    setEm(0x43, -1, 1, 1, 1);
    setEm(0x4A, -1, 1, 1, 1);
    setEm(0x4F, -1, 1, 1, 1);
}

// The second visit's enemies (11FC8). The first time the first visit's entries are marked dead.
static void r504_setEmSecond()
{
    cEm* em;
    int n;

    if (RsfCheck(G_ROOM_ID, 4) && !RsfCheck(G_ROOM_ID, 5)) {
        r504_emDeadSet(0x14);
        r504_emDeadSet(0x15);
        r504_emDeadSet(0x16);
        r504_emDeadSet(0x17);
        r504_emDeadSet(0x18);
        r504_emDeadSet(0x1C);
        r504_emDeadSet(0x1F);
        r504_emDeadSet(0x34);
        r504_emDeadSet(0x43);
        r504_emDeadSet(0x4A);
        r504_emDeadSet(0x4F);
    }
    RsfSet(G_ROOM_ID, 5);
    setEm(0x36, -1, 1, 1, 1);
    setEm(0x81, -1, 1, 1, 1);
    if (!RsfCheck(G_ROOM_ID, 2)) {
        W->boss.setEm(0x19, -1, 1, 1, 1);
        em = W->boss.getPtr();
        if (em != 0 && em != errEm) {
            em->setNoItem();
            SceExecLinkEmDead(em, 0x12, (TaskFunc) r504_BossDead, em, 0);
        }
    }
    if (!RsfCheck(G_ROOM_ID, 3)) {
        EmSetSub(0, 0x28, 0, W->em);
        EmSetSub(1, 0x29, 0, W->em);
    } else if (RsfCheck(G_ROOM_ID, 9) && pG->room_id_prev == 0x506) {
        EmSetSub(10, 0x2A, 0, W->em);
        EmSetSub(11, 0x2B, 0, W->em);
        EmSetSub(12, 0x4D, 0, W->em);
        switch (SceCountEmAlive(0x44, -1)) {
        case 0:
        case 1:
            EmSetSub(2, 0x1A, 0, W->em);
        case 2:
            EmSetSub(3, 0x1B, 0, W->em);
        case 3:
            EmSetSub(4, 0x1E, 0, W->em);
        case 4:
            EmSetSub(5, 0x22, 0, W->em);
        case 5:
            EmSetSub(6, 0x23, 0, W->em);
        case 6:
            EmSetSub(7, 0x24, 0, W->em);
        case 7:
            EmSetSub(8, 0x44, 0, W->em);
        case 8:
            EmSetSub(9, 0x4C, 0, W->em);
            break;
        }
    } else {
        EmSetSub(2, 0x1A, 0, W->em);
        EmSetSub(3, 0x1B, 0, W->em);
        EmSetSub(4, 0x1E, 0, W->em);
        EmSetSub(5, 0x22, 0, W->em);
        EmSetSub(6, 0x23, 0, W->em);
        EmSetSub(7, 0x24, 0, W->em);
        EmSetSub(8, 0x44, 0, W->em);
        EmSetSub(9, 0x4C, 0, W->em);
        if (RsfCheck(G_ROOM_ID, 9)) {
            n = SceCountEmAlive(0x44, -1);
            if (n == 7) {
                EmSetSub(11, 0x2B, 0, W->em);
                EmSetSub(12, 0x4D, 0, W->em);
            } else if (n < 8) {
                if (n >= 0) {
                    EmSetSub(10, 0x2A, 0, W->em);
                    EmSetSub(11, 0x2B, 0, W->em);
                    EmSetSub(12, 0x4D, 0, W->em);
                }
            } else if (n == 8) {
                EmSetSub(12, 0x4D, 0, W->em);
            }
        }
    }
}

// Area 0x1C (12628): enemy 24, already looking for the player when the others have found her (Room_flg bit 1).
static void r504_setEm24()
{
    cEm* em;

    RsfSet(G_ROOM_ID, 0);
    em = setEm(0x18, -1, 0, 1, 1);
    if (RsfCheck(G_ROOM_ID, 1) && em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    SceExit();
}

// Task of the first visit (126E0): once list entry 67 has seen the player, entries 21..24 look for her too.
static void r504_checkFind()
{
    cEm* em;

    SceSleep(1);
    for (;;) {
        em = GetEmPtrFromList(0x43);
        if (em != 0 && ((cEmGanado*) em)->ckFindPL() != 0) {
            break;
        }
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 1);
    em = GetEmPtrFromList(0x15);
    if (em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    em = GetEmPtrFromList(0x16);
    if (em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    em = GetEmPtrFromList(0x17);
    if (em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    em = GetEmPtrFromList(0x18);
    if (em != 0) {
        ((cEmGanado*) em)->setFindPL();
    }
    SceExit();
}

// Area 0 (12808): room sound 0x26 and message 0.
static void r504_Mes0()
{
    SndCall(6, 0x26, 0, 0, 0, 0);
    SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 0x19 (12878): the up-cut message 1 (camera 0xE, SE 0x28).
static void r504_UpCut()
{
    SceUpCut(1, 0xE, 0x28, UP_CUT_ATTR_CUT_FIX);
    CamCtrl.Comeback(0);
    SceExit();
}

// Battle music (128B8), once: from the moment an enemy sees the player until no Ganado is alive.
static void r504_checkBattleBgm()
{
    while (SceCkFindPL(0) != 1) {
        SceSleep(1);
    }
    SndRoomStrStart(1, 3, 1);
    while (SceCountEmAliveGanado() != 0) {
        SceSleep(1);
    }
    SndRoomStrStop(3);
    SceExit();
}

// Area 0x21 (12938): the ambush. Enemies 0/1 go, 2..9 come; camera cut 0x1D while enemy 6 runs up to the player.
static void r504_EventAmbush()
{
    Vec v;
    Vec v2;
    cPlayer* pl;

    RsfSet(G_ROOM_ID, 3);
    W->em[0].destroy();
    W->em[1].destroy();
    EmSetSub(2, 0x1A, 0, W->em);
    EmSetSub(3, 0x1B, 0, W->em);
    EmSetSub(4, 0x1E, 0, W->em);
    EmSetSub(5, 0x22, 0, W->em);
    EmSetSub(6, 0x23, 0, W->em);
    EmSetSub(7, 0x24, 0, W->em);
    EmSetSub(8, 0x44, 0, W->em);
    EmSetSub(9, 0x4C, 0, W->em);
    W->boss.setNoSuspend(1);
    W->em[2].setNoSuspend(1);
    W->em[3].setNoSuspend(1);
    W->em[4].setNoSuspend(1);
    W->em[5].setNoSuspend(1);
    W->em[6].setNoSuspend(1);
    W->em[7].setNoSuspend(1);
    W->em[8].setNoSuspend(1);
    W->em[9].setNoSuspend(1);
    SceEventStart(0);
    SndStrReq(1, 0x116, 0x80000003, 0, 0, 0.0f);
    CamCtrl.CutCall(0x1D);
    v.x = -8150.0f;
    v.y = 0.0f;
    v.z = 5330.0f;
    W->em[6].setGoto(&v, 0xF);
    while (W->em[6].ckGoto() != 0) {
        SceSleep(1);
    }
    W->em[6].setGoto(&pPL->pos, 8);
    while (W->em[6].ckGoto() == 8) {
        SceSleep(1);
    }
    v2.x = -14177.0f;
    v2.y = 2709.0f;
    v2.z = 33600.0f;
    W->boss.setGoto(&v2, 0xF);
    W->em[2].setFindPL();
    W->em[3].setFindPL();
    W->em[4].setFindPL();
    W->em[5].setFindPL();
    W->em[7].setFindPL();
    W->em[8].setFindPL();
    W->em[9].setFindPL();
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    pl = pPL;
    v.x = 12180.0f;
    v.y = 0.0f;
    v.z = -3295.0f;
    pl->setPos(&v);
    v.x = 0.0f;
    v.y = -1.25f;
    v.z = 0.0f;
    pl->setAng(&v);
    W->boss.setNoSuspend(0);
    W->em[2].setNoSuspend(0);
    W->em[3].setNoSuspend(0);
    W->em[4].setNoSuspend(0);
    W->em[5].setNoSuspend(0);
    W->em[6].setNoSuspend(0);
    W->em[7].setNoSuspend(0);
    W->em[8].setNoSuspend(0);
    W->em[9].setNoSuspend(0);
    v.x = -14177.0f;
    v.y = 2709.0f;
    v.z = 33600.0f;
    W->boss.setPos(&v);
    v.x = 0.0f;
    v.y = 2.91f;
    v.z = 0.0f;
    W->boss.setAng(&v);
    r504_setRno(&W->boss, 1, 0, 0, 0);
    SceExit();
}

// Task of a later visit (12E28), the ambush already seen: everybody looks for the player; the big enemy, while it
// lives, at one of its two places (by the room the player comes from).
static void r504_AmbushDone()
{
    Vec v;

    SceSleep(1);
    W->em[2].setFindPL();
    W->em[3].setFindPL();
    W->em[4].setFindPL();
    W->em[5].setFindPL();
    W->em[6].setFindPL();
    W->em[7].setFindPL();
    W->em[8].setFindPL();
    W->em[9].setFindPL();
    if (RsfCheck(G_ROOM_ID, 9)) {
        W->em[10].setFindPL();
        W->em[11].setFindPL();
        W->em[12].setFindPL();
    }
    if (!RsfCheck(G_ROOM_ID, 2)) {
        if (pG->room_id_prev == 0x506) {
            v.x = -12484.0f;
            v.y = 676.0f;
            v.z = 14025.0f;
            W->boss.setPos(&v);
            v.x = 0.0f;
            v.y = -0.16f;
            v.z = 0.0f;
            W->boss.setAng(&v);
        } else {
            v.x = -14177.0f;
            v.y = 2709.0f;
            v.z = 33600.0f;
            W->boss.setPos(&v);
            v.x = 0.0f;
            v.y = 2.91f;
            v.z = 0.0f;
            W->boss.setAng(&v);
        }
        r504_setRno(&W->boss, 1, 0, 0, 0);
    }
    SceExit();
}

// The big enemy died (13030, SceExecLinkEmDead): once it lies still (Room_flg bit 2) an examine area around the body.
static void r504_BossDead(cEm* em)
{
    Vec at[4];

    if (em != 0 && em != errEm) {
        em->setNoSuspend(0);
    }
    while (em->checkStatus(EM_STATUS_ACTIVE) != 0) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 2);
    at[0].x = 750.0f;
    at[0].y = 0.0f;
    at[0].z = -750.0f;
    at[1].x = 750.0f;
    at[1].y = 0.0f;
    at[1].z = 750.0f;
    at[2].x = -750.0f;
    at[2].y = 0.0f;
    at[2].z = 750.0f;
    at[3].x = -750.0f;
    at[3].y = 0.0f;
    at[3].z = -750.0f;
    SceAtCreateExecAt(em, at, 1000.0f, 1, 8, 1, 1, 0.0f, 0.0f, 1, SCE_LEVEL10, (TaskFunc) r504_MesBoss, (void*) 0, 2);
    SceExit();
}

// The body examined (13170): the look-down camera and message 0x17.
static void r504_MesBoss()
{
    cEm* em = W->boss.getPtr();

    if (em == 0) {
        SceExit();
    }
    CamCtrl.StartLookDownEm(em);
    SceEventStart(1);
    em->setNoSuspend(1);
    SceMesSet(0x17, 0x20, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceEventEnd(0);
    CamCtrl.EndLookDownEm();
    SceExit();
}

// Area 0x1D (13230): the farthest enemies go while more than 6 live, then up to three reinforcements.
static void r504_setEmAdd()
{
    int n;

    RsfSet(G_ROOM_ID, 9);
    EmFarDelete(6, 13, 1, W->em);
    n = SceCountEmAlive(0x44, -1);
    if (n == 7) {
        EmSetSub(11, 0x2B, 0, W->em);
        SceSleep(1);
        EmSetSub(12, 0x4D, 0, W->em);
    } else if (n < 8) {
        if (n >= 0) {
            EmSetSub(10, 0x2A, 0, W->em);
            SceSleep(1);
            EmSetSub(11, 0x2B, 0, W->em);
            SceSleep(1);
            EmSetSub(12, 0x4D, 0, W->em);
        }
    } else if (n == 8) {
        EmSetSub(12, 0x4D, 0, W->em);
    }
    SceExit();
}
