#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "atariInfo.h"
#include "event.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "game.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "em.h"
#include "em10.h"
#include "em_wrap.h"
#include "emhit.h"
#include "read.h"
#include "esp.h"
#include "est.h"
#include "fade.h"
#include "snd.h"
#include "mes.h"
#include "cam_ctrl.h"
#include "camera.h"
#include "geometry.h"
#include "item.h"
#include "sscrn.h"
#include "math_sub.h"
#include "player.h"
#include "st_mgr_event.h"

// PS2-only (st5_ps2.h has it; that header does not compile alone here: it uses MtxP, which no header of ours defines)
int SceCountEmAliveGanado();   // SceCountEmAliveGanado__Fv

// Room 5-02, Separate Ways: the church (r108's map). Written from the PS2's st5_0.rel (R502Init 9FA8): the symbol
// puzzle on the balcony and the two items behind its covers (item areas 0x82 and 0x8C), the bell, the door that
// wants item 0x3C, the lift (scroll object 200) with its two events, the enemy sets and the room music.
// 0xD990 is a second room init that nothing in the module calls; it is kept with its tasks (r502_initB).

struct R502Work {
    u8 bgmLow;         // 0x000  1 while the player stands in area 5 (r502_checkBgm)
    u8 pad_1[7];
    u8 effKind;        // 0x008  core kind handed to the EstSet of item model 0x85 (never written: 0)
    u8 pad_9[11];
    f32 liftY;         // 0x014  pos.y of scroll object 200 lowered (R502Init)
    cEmWrap em[35];    // 0x018  the room's enemies
    u32 se;            // 0x1BC  RoomSeCall handle of the lift's sound
    cEmHit* hit;       // 0x1C0  hit target on the raised lift
};

// One puzzle symbol: Room_flg bit, effect number, wanted state, effect kind (EspPullCoreKind at init)
struct R502Symbol {
    u8 flagNo;
    u8 no;
    u8 on;
    u8 eff;
};

// ? PS2 pG+0x8230 |= 0x20000000: bit 2 of word 4 of the PS2's Key_flg (pG+0x8220). Our GLOBAL_WK::Key_flg has two
// words, so flag 130 lands on save_free_work[1].
#define R502_KYF_KEY 130

static R502Work* r502_work;           // D_3ed08
static u8 r502_symIdx;                // D_3ed0c
static u8 r502_mesNo;                 // D_3ed0d
static cObj* r502_dial;               // D_3ed10
static cObj* r502_coverL;             // D_3ed14
static cObj* r502_coverR;             // D_3ed18

static R502Symbol r502_symbol[7] = {  // D_3bfa0
    {0, 9, 1, 0}, {1, 0xA, 0, 0}, {2, 0xB, 1, 0}, {3, 0xC, 1, 0}, {4, 0xD, 0, 0}, {5, 0xE, 0, 0}, {6, 0xF, 0, 0},
};
static const f32 r502_viewR = 1000.0f;                       // D_3bfbc
static int r502_farIdx[4] = {10, 3, 33, 12};                 // D_3bfc0  r502_work->em[] index
static int r502_farNo[4] = {0x77, 0x2D, 0x60, 0x92};         // D_3bfd0  its enemy list entry
static const f32 r502_viewR2 = 1000.0f;                      // D_3bfe0

static void r502_initChurchBell();
static void r502_checkDoor();
static void r502_liftEventEnd(int mode);
static void r502_liftEvent(int mode);
static void r502_setEmA();
static void r502_execEmEvent();
static void r502_execEmEvent_end();
static void r502_getItem();
void r502_initPuzzle(u32 dial, u32 coverL, u32 coverR, u32 mesNo);
static void r502_switchSymbol(int n);
static void r502_moveCover(int mode);
static void r502_execPuzzle();
static void r502_checkKey();
static void r502_checkEm20();
static void r502_execShowItem();
static void r502_execShowItem_end();
static void r502_setEmB();
static void r502_checkLock();
static void r502_setEmC();
static void r502_checkBgm();
static void r502_checkBattleBgm();
static void r502_checkItemFlag();
static void r502_emDelete(u32 num);
static void r502_checkEm33();
static int r502_emFarDelete(int max, int num, int viewCheck);
static void r502_initB();
static void r502_getItemB();
static void r502_checkKeyB();
static void r502_setEmD();
static void r502_setEmE();
static void r502_setEmF();
static void r502_setEmG();
static void r502_checkFarEm();
static void r502_farEmDelete(u32 idx);
static void r502_startLiftEvent(int mode);

// cEmWrap::getType of the PS2 (st5_0.rel 0xB20), which our em_wrap.h does not have.
static inline int r502_emType(cEmWrap* w)
{
    if (w->isAlive() != 1) {
        w->err("EM_SET_NO(%d) cEmWrap::getType error", w->no);
        return 0;
    }
    return w->pEm->type;
}

// The enemy's bit in the death words of the loaded enemy list.
static inline void r502_emDieFlag(cEm* em)
{
    u8 no = em->emset_no;

    if (pG->em_list_no >= 0) {
        EM_FLG_ROW(pG->em_list_no)[no >> 5] |= 0x80000000 >> (no & 31);
    }
}

// The key item's model on the door (item area 0x96): turned, lit, never suspended.
static inline void r502_setKeyModel(cModel* m)
{
    m->ang.y -= 1.178097f;
    m->LightInfo.EnableMask = (m->LightInfo.EnableMask & ~0x20) | 0x10;
    m->setNoSuspend(1);
    m->matUpdate();
}

// The item model behind the covers: turned and scaled down, never suspended.
static inline void r502_setItemModel(cModel* m)
{
    m->ang.x -= 1.570796f;
    m->scale.z = 0.7f;
    m->scale.y = 0.7f;
    m->scale.x = 0.7f;
    m->setNoSuspend(1);
}

// Room init (9FA8).
void R502Init()
{
    cModel* m;

    r502_work = (R502Work*) MEM_CALLOC(sizeof(R502Work), 1, 0xd);
    SceExec(0x12, (TaskFunc) r502_checkBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r502_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
    EmReadSearch(SW_EM(0x42), 0, 0);
    SceAtSetEnable(0xA8, 0);
    SceAtSetEnable(0xA9, 0);
    SceAtSetEnable(0xAA, 0);
    SceAtSetEnable(0xAB, 0);
    SceAtSetEnable(0xAC, 0);
    SceAtSetEnable(0x1E, 0);
    r502_initPuzzle(0x31, 0x32, 0x33, 2);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtDataSet_exec(4, SCE_LEVEL10, 0, (TaskFunc) r502_checkDoor, 0, 1);
        SceAtSetEnable(0x18, 0);
        SceAtSetEnable(0x96, 0);
    } else {
        SceAtSetEnable(0x96, 1);
        if ((m = SceAtItemModelPtr(0x96)) != 0) {
            r502_setKeyModel(m);
        }
    }
    if (RsfCheck(G_ROOM_ID, 8)) {
        SceAtSetEnable(0xA, 0);
        SceAtSetEnable(0x8C, 1);
        if ((m = SceAtItemModelPtr(0x8C)) != 0) {
            m->setNoSuspend(1);
        }
    } else if (RsfCheck(G_ROOM_ID, 5)) {
        if (RsfCheck(G_ROOM_ID, 17)) {
            cObj* l;
            cObj* r;

            SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_getItem, 0, 1);
            SceAtPtr(0xA)->act_type = 0x28;
            l = SmdGetObjPtr(0x32);
            r = SmdGetObjPtr(0x33);
            l->pos.x += 220.0f;
            r->pos.x -= 220.0f;
        }
    } else {
        ItfFlagOn(pG, ITF_74);
    }
    if (RsfCheck(G_ROOM_ID, 11) == 0) {
        SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r502_setEmA, 0, 1);
    }
    SceAtDataSet_exec(2, SCE_LEVEL10, 0, (TaskFunc) r502_setEmB, 0, 1);
    if (RsfCheck(G_ROOM_ID, 10) == 0) {
        SceAtSetEnable(0x1D, 0);
    }
    SceAtDataSet_exec(0x1D, SCE_LEVEL10, 0, (TaskFunc) r502_execEmEvent, 0, 1);
    SceAtSetEnable(2, 0);
    SceAtSetEnable(0x14, 0);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r502_checkLock, 0, 1);
    if (RsfCheck(G_ROOM_ID, 12) == 0) {
        SceAtDataSet_exec(6, SCE_LEVEL10, 0, (TaskFunc) r502_setEmC, 0, 1);
    }
    SceAtSetEnable(0x1B, 0);
    SceExec(0x12, (TaskFunc) r502_checkEm33, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r502_initChurchBell, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r502_checkKey, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r502_checkItemFlag, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetActColor(4, 1);
    SmdGetObjPtr(200)->be_flag &= ~2;
    SmdGetObjPtr(200)->pos.y -= 3300.0f;
    SceAtSetEnable(0x15, 0);
    SceAtSetEnable(0x16, 0);
    r502_work->liftY = SmdGetObjPtr(200)->pos.y;
    r502_work->em[3].setEm(0x2D, -1, 0, 1, 1);
    r502_work->em[10].setEm(0x77, -1, 0, 1, 1);
    r502_work->em[11].setEm(0x91, -1, 0, 1, 1);
    r502_work->em[12].setEm(0x92, -1, 0, 1, 1);
    r502_work->em[31].setEm(0x57, -1, 0, 1, 1);
    r502_work->em[14].setEm(0x94, -1, 0, 1, 1);
    r502_work->em[15].setEm(0x95, -1, 0, 1, 1);
    r502_work->em[33].setEm(0x60, -1, 0, 1, 1);
    r502_work->em[32].setEm(0x5F, -1, 0, 1, 1);
    r502_work->em[22].setEm(0x9C, -1, 0, 1, 1);
    r502_work->em[23].setEm(0x9D, -1, 0, 1, 1);
    r502_work->em[24].setEm(0x9E, -1, 0, 1, 1);
}

void R502Main()
{
}

// The church bell (A698): a hit target at the bell's place; a shot rings it and shows it with camera cut 0x15.
static void r502_initChurchBell()
{
    Vec pos = {36794.0f, 24251.0f, -23146.0f};
    Vec ang = {0.0f, -1.192008f, 0.0f};
    cEmHit* hit;

    hit = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &pos, &ang, 1);
    YarareInitCube(hit, 0.0f, 0.0f, 500.0f, 1000.0f, 3000.0f, 1000.0f, 0, YAT_FLAG_ON);
    for (;;) {
        if (hit->ckStatus() == 1) {
            switch (hit->dmg.m_Wep) {
            case 0xD:
            case 0xF:
            case 0x12:
            case 0x13:
                SndCall(6, 0xD, &pos, 0, 0, 0);
                break;
            default:
                SndCall(6, 0xC, &pos, 0, 0, 0);
                break;
            }
            SceEventStart(1);
            SceUpCut(1, 0x15, 0, UP_CUT_ATTR_CUT_FIX);
            CamCtrl.Comeback(0);
            SceEventEnd(0);
        }
        SceSleep(1);
    }
}

// Area 4, the locked door (A858): the up-cut message; the item screen when the player holds item 0x3C.
static void r502_checkDoor()
{
    if (SceCheckEventStart() == 0) {
        SceExit();
    }
    SceUpCut(0, 0x16, 7, UP_CUT_ATTR_CUT_FIX);
    ScfFlagOn(pG, SCF_bb);
    if (ItemMgr.num(0x3C) == 1) {
        FadeSetW(1, 0, 0, 0);
        SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
    }
    CamCtrl.Comeback(0);
    SceExit();
}

// End of the lift event (A948), also its cancel function: mode 0 leaves the lift up with its hit target and areas,
// mode 1 leaves it down; the first time enemies 0x97 and 0x9B are put at their posts.
static void r502_liftEventEnd(int mode)
{
    EffectEspDelete(1, ESP_CORE_KIND_ROOM02, 0, 0);
    if (r502_work->se != 0) {
        SndStop(r502_work->se, 0);
        r502_work->se = 0;
    }
    if (mode == 0) {
        Vec ang;

        SmdGetObjPtr(200)->be_flag |= 2;
        SceAtSetEnable(0x14, 1);
        ang = SmdGetObjPtr(200)->ang;
        ang.y += 1.570796f;
        ang.y = LIMIT_ANGLE(ang.y);
        r502_work->hit = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &SmdGetObjPtr(200)->pos, &ang, 1);
        if (r502_work->hit != 0) {
            r502_work->hit->atari.init(0.0f, 0.0f, 0.0f, 300.0f, 1500.0f, 1500.0f, 1500.0f, 0, 2, 0);
            r502_work->hit->atari.setPriority(PRI_LV3);
            r502_work->hit->atari.m_flag &= ~0x100;
        }
        SceAtSetEnable(0x1B, 1);
        SceAtSetEnable(0x15, 1);
        SceAtSetEnable(0x16, 1);
        SmdGetObjPtr(200)->pos.y = r502_work->liftY + 3300.0f;
        SmdGetObjPtr(200)->matUpdate();
    } else {
        if (r502_work->hit != 0) {
            EmMgr.destroy(r502_work->hit);
            r502_work->hit = 0;
        }
        SceAtSetEnable(0x14, 0);
        SceAtSetEnable(0x1B, 0);
        SmdGetObjPtr(200)->pos.y = r502_work->liftY;
        SmdGetObjPtr(200)->matUpdate();
        SmdGetObjPtr(200)->be_flag &= ~2;
    }
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        Vec posA = {44010.0f, 10780.0f, -25640.0f};
        Vec posB = {42740.0f, 10800.0f, -25240.0f};
        cEm* em;

        r502_work->em[17].setPos(&posA);
        r502_work->em[21].setPos(&posB);
        r502_work->em[17].setNoSuspend(0);
        r502_work->em[21].setNoSuspend(0);
        if ((em = r502_work->em[17].getPtr()) != 0) {
            em->atari.m_flag |= 0x300;
        }
        if ((em = r502_work->em[21].getPtr()) != 0) {
            em->atari.m_flag |= 0x300;
        }
        // PS2 +1264: the Ganado's Keep_pos (work + 0x20 there; em10 0x76E8 stores pos into it after getFloor)
        em = r502_work->em[17].getPtr();
        EM10_WK(em)->Keep_pos = r502_work->em[17].getPtr()->pos;
        em = r502_work->em[21].getPtr();
        EM10_WK(em)->Keep_pos = r502_work->em[21].getPtr()->pos;
        RsfSet(G_ROOM_ID, 7);
    }
    SpfFlagOff(pG, SPF_PL);
    EmMgr.endEvent(0);
    ObjMgr.endEvent(0);
    SceEventEnd(0);
    CamCtrl.Comeback(0);
    SceAtSetEnable(0xA, 1);
    if (RsfCheck(G_ROOM_ID, 8)) {
        SceAtSetEnable(0xA, 0);
    }
    SceExit();
}

// The lift event (AEC0), started by r502_startLiftEvent: mode 0 raises scroll object 200 by 3300 in 25 frames,
// mode 1 lowers it; the first time with camera cut 0x13 and the two enemies, later with cut 0x14.
static void r502_liftEvent(int mode)
{
    int i;

    SpfFlagOn(pG, SPF_PL);
    SceEventStart(0);
    r502_work->se = 0;
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        Vec ang;

        for (i = 0; i < 35; i++) {
            if (r502_work->em[i].isActive() == 1 && r502_work->em[i].ckFindPL() != 0) {
                r502_work->em[i].clearFindPL();
            }
        }
        CamCtrl.CutCall(0x13);
        r502_work->em[17].setNoSuspend(1);
        r502_work->em[21].setNoSuspend(1);
        EmSeCall(0x3A, &r502_work->em[17].getPtr()->pos, 0x42, 0, 0, 0);
        pPL->setPos(&pPL->pos);
        ang.x = 0.0f;
        ang.y = 0.11f;
        ang.z = 0.0f;
        pPL->setAng(&ang);
        SceSetEventCancel(1, (TaskFunc) r502_liftEventEnd, (void*) mode, -1, 1);
        SceSleep(2);
        SceSleep(38);
    } else {
        CamCtrl.CutCall(0x14);
        SceSetEventCancel(1, (TaskFunc) r502_liftEventEnd, (void*) mode, -1, 1);
    }
    if (mode == 0) {
        SmdGetObjPtr(200)->be_flag |= 2;
        r502_work->se = RoomSeCall(0x24, 0, 0, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x11, 1, ESP_CORE_KIND_ROOM02, 0, 0);
        for (i = 0; i < 25; i++) {
            SmdGetObjPtr(200)->pos.y += 132.0f;
            SmdGetObjPtr(200)->matUpdate();
            SceSleep(1);
        }
        r502_work->se = 0;
        RoomSeCall(0x25, 0, 0, 0, 0);
    } else if (mode == 1) {
        r502_work->se = RoomSeCall(0x26, 0, 0, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x12, 1, ESP_CORE_KIND_ROOM02, 0, 0);
        for (i = 0; i < 25; i++) {
            SmdGetObjPtr(200)->pos.y -= 132.0f;
            SmdGetObjPtr(200)->matUpdate();
            SceSleep(1);
        }
        r502_work->se = 0;
        RoomSeCall(0x27, 0, 0, 0, 0);
    }
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r502_liftEventEnd(mode);
}

// Area 0x1C (B2B8): enemies 0x93, 0x98, 0x99 once (Room_flg bit 11).
static void r502_setEmA()
{
    RsfSet(G_ROOM_ID, 11);
    r502_work->em[13].setEm(0x93, -1, 1, 1, 1);
    SceSleep(1);
    r502_work->em[18].setEm(0x98, -1, 1, 1, 1);
    SceSleep(1);
    r502_work->em[19].setEm(0x99, -1, 1, 1, 1);
    SceExit();
}

// Area 0x1D (B378), once (Room_flg bit 13): every enemy of the room goes, six new ones come for the player under
// camera cut 0x19.
static void r502_execEmEvent()
{
    if (RsfCheck(G_ROOM_ID, 13)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 13);
    while (SceCheckEventStart() == 0) {
        SceSleep(1);
    }
    pG->Em_list[10].be_flag &= ~2;
    setEm(10, -1, 0, 1, 1);
    SceEventStart(0);
    r502_emDelete(35);
    r502_work->em[27].setEm(0x5C, -1, 0, 1, 1);
    r502_work->em[28].setEm(0x5D, -1, 0, 1, 1);
    r502_work->em[29].setEm(0x5E, -1, 0, 1, 1);
    r502_work->em[30].setEm(0x4D, -1, 0, 1, 1);
    r502_work->em[25].setEm(0x5A, -1, 0, 1, 1);
    r502_work->em[26].setEm(0x5B, -1, 0, 1, 1);
    r502_work->em[27].setFindPL();
    r502_work->em[28].setFindPL();
    r502_work->em[29].setFindPL();
    r502_work->em[30].setFindPL();
    r502_work->em[25].setFindPL();
    r502_work->em[26].setFindPL();
    r502_work->em[27].setGoto(&pPL->pos, 0xC);
    r502_work->em[28].setGoto(&pPL->pos, 0xC);
    r502_work->em[30].setGoto(&pPL->pos, 0xC);
    r502_work->em[27].setNoSuspend(1);
    r502_work->em[28].setNoSuspend(1);
    r502_work->em[29].setNoSuspend(1);
    r502_work->em[30].setNoSuspend(1);
    r502_work->em[25].setNoSuspend(1);
    r502_work->em[26].setNoSuspend(1);
    r502_work->em[29].setGoto(&pPL->pos, 8);
    CamCtrl.CutCall(0x19);
    SceSetEventCancel(1, (TaskFunc) r502_execEmEvent_end, 0, -1, 1);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    SceSetEventCancel(0, 0, 0, -1, 1);
    r502_execEmEvent_end();
}

// End of that event (B690), also its cancel function.
static void r502_execEmEvent_end()
{
    SceEventEnd(0);
    CamCtrl.Comeback(0);
    while (r502_work->em[29].ckGoto() == 8) {
        SceSleep(1);
    }
    r502_work->em[29].setGoto(&pPL->pos, 0xC);
    r502_work->em[27].setNoSuspend(0);
    r502_work->em[28].setNoSuspend(0);
    r502_work->em[29].setNoSuspend(0);
    r502_work->em[30].setNoSuspend(0);
    r502_work->em[25].setNoSuspend(0);
    r502_work->em[26].setNoSuspend(0);
    SceExit();
}

// Area 0xA with the covers open (B780): the item of area 0x82 is taken, the puzzle area comes back and the lift
// event (mode 0) starts.
static void r502_getItem()
{
    cModel* m = SceAtItemModelPtr(0x82);

    m->ang.x += 1.570796f;
    m->scale.z = 1.0f;
    m->scale.y = 1.0f;
    m->scale.x = 1.0f;
    m->pos.z = 0.0f;
    m->pos.y = 0.0f;
    m->pos.x = 0.0f;
    SceAtExecute(0x82);
    SceAtSetEnable(0xA, 0);
    SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_execPuzzle, 0, 1);
    SceAtPtr(0xA)->act_type = 1;
    r502_startLiftEvent(0);
    RsfSet(G_ROOM_ID, 4);
    SceExit();
}

// Puzzle setup (B860): the dial and the two cover halves, the item behind them (area 0x8C once the first one was
// taken, Room_flg bit 4), area 0xA = the puzzle.
void r502_initPuzzle(u32 dial, u32 coverL, u32 coverR, u32 mesNo)
{
    u32 i;
    int at;
    cModel* m;

    for (i = 0; i < 7; i++) {
        r502_symbol[i].eff = EspPullCoreKind();
    }
    r502_dial = SmdGetObjPtr(dial);
    r502_dial->be_flag |= 0x20;
    r502_coverL = SmdGetObjPtr(coverL);
    r502_coverR = SmdGetObjPtr(coverR);
    r502_coverL->be_flag |= 0x20;
    r502_coverR->be_flag |= 0x20;
    r502_mesNo = mesNo;
    at = RsfCheck(G_ROOM_ID, 4) ? 0x8C : 0x82;
    SceAtSetEnable(at, 1);
    if ((m = SceAtItemModelPtr(at)) != 0) {
        r502_setItemModel(m);
    }
    SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_execPuzzle, 0, 1);
}

// Turn the dial `n` symbols on (BA10; 2 pi / 7 each) and toggle the symbol's flag and effect.
static void r502_switchSymbol(int n)
{
    f32 ang = (f32) (int) r502_symIdx * 0.8975979f;
    int i;

    for (i = 0; i < n; i++) {
        f32 next;

        SndCall(6, 3, 0, 0, 0, 0);
        r502_symIdx++;
        next = (f32) (int) r502_symIdx * 0.8975979f;
        for (;;) {
            r502_dial->pList->ang.y = -LIMIT_ANGLE(ang);
            ang += 0.1047198f;
            if (next <= ang) {
                break;
            }
            SceSleep(1);
        }
        r502_dial->pList->ang.y = -LIMIT_ANGLE(next);
        SceSleep(2);
    }
    r502_symIdx %= 7;
    pG->Room_flg[r502_symbol[r502_symIdx].flagNo >> 5] ^= 0x80000000 >> (r502_symbol[r502_symIdx].flagNo & 31);
    if (pG->Room_flg[r502_symbol[r502_symIdx].flagNo >> 5] & (0x80000000 >> (r502_symbol[r502_symIdx].flagNo & 31))) {
        EstSet(0, -1, 0, 0, EFF_ROOM, r502_symbol[r502_symIdx].no, 1, r502_symbol[r502_symIdx].eff, 0, 0);
    } else {
        EffectEspDelete(0, r502_symbol[r502_symIdx].eff, 0, 0);
        EffectEspgenDelete(0, r502_symbol[r502_symIdx].eff, 0);
        EffectEfmDelete(0, r502_symbol[r502_symIdx].eff, 0);
    }
    SceSleep(15);
}

// Slide the two cover halves (BD68): mode 0 apart (Room_flg bit 17 set), mode 1 together (bit 17 cleared).
static void r502_moveCover(int mode)
{
    f32 t = 0.0f;
    f32 x0 = r502_coverL->pos.x;
    f32 x1 = r502_coverR->pos.x;

    if (mode == 0) {
        RsfSet(G_ROOM_ID, 17);
        SceSleep(15);
        SndCall(6, 4, 0, 0, 0, 0);
        for (;;) {
            t += 10.0f;
            r502_coverL->pos.x = x0 + t;
            r502_coverR->pos.x = x1 - t;
            if (220.0f <= t) {
                break;
            }
            SceSleep(1);
        }
        r502_coverL->pos.x = x0 + 220.0f;
        r502_coverR->pos.x = x1 - 220.0f;
        SceSleep(15);
    } else if (mode == 1) {
        RsfClear(G_ROOM_ID, 17);
        SceSleep(15);
        SndCall(6, 4, 0, 0, 0, 0);
        for (;;) {
            t += 10.0f;
            r502_coverL->pos.x = x0 - t;
            r502_coverR->pos.x = x1 + t;
            if (220.0f <= t) {
                break;
            }
            SceSleep(1);
        }
        r502_coverL->pos.x = x0 - 220.0f;
        r502_coverR->pos.x = x1 + 220.0f;
        SceSleep(15);
    }
}

// Area 0xA, the puzzle (BF60). After the first item was taken and before the second key item was used (Room_flg
// bit 4 without bit 3): message 7 and the item screen. Already solved (bit 5): the covers open again. Otherwise the
// message selections turn the dial until the symbols match the wanted pattern.
static void r502_execPuzzle()
{
    int quit;
    int sel;
    int ok;
    u32 i;

    if (SceCheckEventStart() == 0) {
        SceExit();
    }
    if (RsfCheck(G_ROOM_ID, 4) && RsfCheck(G_ROOM_ID, 3) == 0) {
        SceEventStart(1);
        CamCtrl.CutCall(5);
        SceSleep(1);
        SceMesSet(7, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        RmfFlagOff(pG, 8);
        SceEventEnd(0);
        if (ItemMgr.num(0x3C) == 1 || ItemMgr.num(0x76) == 1) {
            FadeSetW(1, 0, 0, 0);
            SubScreenOpen(SS_OPEN_ITEM, SS_ATTR_EVENT);
        }
        CamCtrl.Comeback(0);
        SceExit();
    }
    SceEventStart(0);
    if (RsfCheck(G_ROOM_ID, 5)) {
        LightMgr.endEvent();
        CamCtrl.CutCall(5);
        r502_moveCover(0);
        SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_getItem, 0, 1);
        SceAtPtr(0xA)->act_type = 0x28;
        CamCtrl.Comeback(0);
        SceEventEnd(0);
        SceExit();
    }
    LightMgr.endEvent();
    r502_symIdx = 0;
    for (i = 0; i < 7; i++) {
        pG->Room_flg[r502_symbol[i].flagNo >> 5] &= ~(0x80000000 >> (r502_symbol[i].flagNo & 31));
    }
    CamCtrl.CutCall(5);
    SceSleep(1);
    SceMesSet(r502_mesNo, 0x30, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceMesWait();
    quit = 0;
    sel = 1;
    do {
        // the PS2's 688 is our 0x230 (r108's same call); the cursor starts on the last selection
        SceMesSet(r502_mesNo + 1, 0x230, (s8) sel, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        SceMesWait();
        sel = SceMesGetSelection();
        switch (sel) {
        case 1:
            r502_switchSymbol(3);
            break;
        case 2:
            r502_switchSymbol(4);
            break;
        case -1:
        case 3:
            quit = 1;
            break;
        }
        ok = 1;
        for (i = 0; i < 7; i++) {
            if (((pG->Room_flg[r502_symbol[i].flagNo >> 5] & (0x80000000 >> (r502_symbol[i].flagNo & 31))) == 0)
                != (r502_symbol[i].on == 0)) {
                ok = 0;
                break;
            }
        }
        if (ok == 1) {
            RsfSet(G_ROOM_ID, 5);
            r502_moveCover(0);
            SceAtSetEnable(2, 1);
            SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_getItem, 0, 1);
            SceAtPtr(0xA)->act_type = 0x28;
            break;
        }
        SceSleep(1);
    } while (quit == 0);
    r502_dial->pList->ang.y = 0.0f;
    r502_symIdx = 0;
    for (i = 0; i < 7; i++) {
        EffectEspDelete(0, r502_symbol[i].eff, 0, 0);
        EffectEspgenDelete(0, r502_symbol[i].eff, 0);
        EffectEfmDelete(0, r502_symbol[i].eff, 0);
    }
    CamCtrl.Comeback(0);
    SceEventEnd(0);
    SceExit();
}

// The key items used from the item screen (C4B8). Item 0x3C after item 0x76 (Room_flg bit 3): the door opens (areas
// 4 -> 0x18, the key model of area 0x96, message 8) and the task ends. Item 0x3C before it: it goes back behind the
// covers (area 0x82, message 0xB). Item 0x76: it is put behind the covers (area 0x8C, message 0xA). Both close the
// covers and start the lift event (mode 1).
static void r502_checkKey()
{
    cModel* m;

    for (;;) {
        int key = ItemMgr.check(0x3C);
        int key2 = ItemMgr.check(0x76);

        if (key == 1) {
            if (RsfCheck(G_ROOM_ID, 3)) {
                SwKeyOn(R502_KYF_KEY);
                SceSleep(1);
                RsfSet(G_ROOM_ID, 2);
                SceAtSetEnable(4, 0);
                SceAtSetEnable(0x18, 1);
                SceEventStart(1);
                CamCtrl.CutCall(0x16);
                SceSleep(20);
                SceAtSetEnable(0x96, 1);
                if ((m = SceAtItemModelPtr(0x96)) != 0) {
                    r502_setKeyModel(m);
                }
                SndCall(6, 8, 0, 0, 0, 0);
                SceMesSet(8, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
                CamCtrl.Comeback(0);
                SceEventEnd(0);
                break;
            }
            if (key == 1) {
                SceEventStart(1);
                LightMgr.endEvent();
                RmfFlagOn(pG, 8);
                SpfFlagOn(pG, SPF_PL);
                SpfFlagOn(pG, SPF_EM);
                SceAtSetEnable(0xA, 0);
                CamCtrl.CutCall(5);
                SceSleep(20);
                RoomSeCall(8, 0, 0, 0, 0);
                RsfClear(G_ROOM_ID, 4);
                ItfFlagOff(pG, ITF_73);
                SceAtSetEnable(0x82, 1);
                SceAtSetEnable(0x15, 0);
                SceAtSetEnable(0x16, 0);
                if ((m = SceAtItemModelPtr(0x82)) != 0) {
                    r502_setItemModel(m);
                }
                SceSleep(1);
                SceMesSet(0xB, 0x20, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
                SceMesWait();
                r502_moveCover(1);
                CamCtrl.Comeback(0);
                SpfFlagOff(pG, SPF_PL);
                SpfFlagOff(pG, SPF_EM);
                SceEventEnd(0);
                r502_startLiftEvent(1);
            }
        } else if (key2 == 1) {
            SceEventStart(1);
            LightMgr.endEvent();
            RmfFlagOn(pG, 8);
            RsfSet(G_ROOM_ID, 3);
            SpfFlagOn(pG, SPF_PL);
            SpfFlagOn(pG, SPF_EM);
            SceAtSetEnable(0xA, 0);
            RsfSet(G_ROOM_ID, 8);
            CamCtrl.CutCall(5);
            SceSleep(20);
            RoomSeCall(9, 0, 0, 0, 0);
            ItfFlagOff(pG, ITF_74);
            SceAtSetEnable(0x8C, 1);
            SceAtSetEnable(0x15, 0);
            SceAtSetEnable(0x16, 0);
            if ((m = SceAtItemModelPtr(0x8C)) != 0) {
                m->setNoSuspend(1);
            }
            SceSleep(1);
            SceMesSet(0xA, 0x20, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
            SpfFlagOn(pG, SPF_EM);
            SceMesWait();
            r502_moveCover(1);
            CamCtrl.Comeback(0);
            SpfFlagOff(pG, SPF_PL);
            SpfFlagOff(pG, SPF_EM);
            SceEventEnd(0);
            r502_startLiftEvent(1);
            if (RsfCheck(G_ROOM_ID, 10) == 0) {
                RsfSet(G_ROOM_ID, 10);
                SceAtSetEnable(0x1D, 1);
                GameSave.save(pSaveData, -1);
            }
        }
        SceSleep(1);
    }
    SceExit();
}

// Watches enemy 0x9A (CB20), once (Room_flg bit 9): when it finds the player, or leaves its waiting routine, enemies
// 0x55 and 0x56 find the player too; with Room_flg[2] bit 0 set the item is shown first (r502_execShowItem).
static void r502_checkEm20()
{
    int found = 0;

    if (RsfCheck(G_ROOM_ID, 9)) {
        SceExit();
    }
    SceSleep(30);
    for (;;) {
        if (r502_work->em[20].isActive() == 0) {
            break;
        }
        if (r502_work->em[20].ckFindPL() != 0) {
            if (found != 0) {
                break;
            }
            found = 1;
            if (RmfFlagChk(pG, 64) == 0) {
                RsfSet(G_ROOM_ID, 9);
            } else {
                RsfSet(G_ROOM_ID, 9);
                if (r502_work->em[20].getPtr()->r_no_0 == 1 || r502_work->em[20].getPtr()->r_no_1 == 0xE) {
                    SceExec(0x12, (TaskFunc) r502_execShowItem, 0, 0, SCE_PRIO_DEF_2, 0);
                    while (RmfFlagChk(pG, 11) == 0) {
                        SceSleep(1);
                    }
                }
            }
            r502_work->em[6].setFindPL();
            r502_work->em[7].setFindPL();
        } else {
            if (r502_work->em[20].getPtr()->r_no_0 != 1 || r502_work->em[20].getPtr()->r_no_1 != 0) {
                RsfSet(G_ROOM_ID, 9);
                r502_work->em[6].setFindPL();
                r502_work->em[7].setFindPL();
                break;
            }
        }
        SceSleep(1);
    }
    SceExit();
}

// Camera cut 0x17 on the three enemies (CD58), with an effect on the item model of area 0x85.
static void r502_execShowItem()
{
    cModel* m;

    SceEventStart(1);
    LightMgr.endEvent();
    if ((m = SceAtItemModelPtr(0x85)) != 0) {
        m->setNoSuspend(1);
        EstSet(m, -1, 0, 0, EFF_CORE, 0x2D, 0xC01, r502_work->effKind, 0, 0);
    }
    r502_work->em[20].setNoSuspend(1);
    r502_work->em[6].setNoSuspend(1);
    r502_work->em[7].setNoSuspend(1);
    CamCtrl.CutCall(0x17);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0x14, 1, ESP_CORE_KIND_NONE, 0, 0);
    SceSetEventCancel(1, (TaskFunc) r502_execShowItem_end, 0, -1, 1);
    while (CamCtrl.IsMotionEnd() == 0) {
        SceSleep(1);
    }
    r502_execShowItem_end();
}

// End of that cut (CEA8), also its cancel function: Room_flg[0] bit 11 tells r502_checkEm20.
static void r502_execShowItem_end()
{
    cModel* m = SceAtItemModelPtr(0x85);

    CamCtrl.Comeback(0);
    r502_work->em[20].setNoSuspend(0);
    r502_work->em[6].setNoSuspend(0);
    r502_work->em[7].setNoSuspend(0);
    if (m != 0) {
        m->setNoSuspend(0);
    }
    SceEventEnd(0);
    RmfFlagOn(pG, 11);
    SceExit();
}

// Area 2 (CF60), until Room_flg bit 10: enemies 0x94 and 0x95 again, or 0x35 / 0x33 in their place.
static void r502_setEmB()
{
    if (RsfCheck(G_ROOM_ID, 10)) {
        SceExit();
    }
    r502_work->em[14].setEm(0x94, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[15].setEm(0x95, -1, 0, 1, 1);
    if (r502_work->em[14].isActive() == 0) {
        r502_work->em[5].setEm(0x35, -1, 0, 1, 1);
    }
    SceSleep(1);
    if (r502_work->em[15].isActive() == 0) {
        r502_work->em[4].setEm(0x33, -1, 0, 1, 1);
    }
    SceExit();
}

// Area 1 (D070): the locked sound and message 6.
static void r502_checkLock()
{
    if (SceCheckEventStart() == 0) {
        SceExit();
    }
    SndCall(6, 5, 0, 0, 0, 0);
    SceMesSet(6, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 6 (D0F8), once (Room_flg bit 12): the far Ganados over six go, enemies 0x9A, 0x55, 0x56 come.
static void r502_setEmC()
{
    RsfSet(G_ROOM_ID, 12);
    r502_emFarDelete(6, 35, 1);
    r502_work->em[20].setEm(0x9A, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[6].setEm(0x55, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[7].setEm(0x56, -1, 0, 1, 1);
    SceSleep(2);
    SceExec(0x12, (TaskFunc) r502_checkEm20, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExit();
}

// Room BGM (D1F8): tracks 0 / 1 swap while the player stands in area 5.
static void r502_checkBgm()
{
    SceSleep(1);
    r502_work->bgmLow = 1;
    SndRoomBgmStart(0, 1);
    SndRoomBgmStart(1, 0);
    SceSleep(1);
    for (;;) {
        int hit = SceAtHitCheck(5);

        if (hit == 1) {
            if (r502_work->bgmLow == 0) {
                r502_work->bgmLow = hit;
                SndRoomBgmVolReset(1, 2000);
                SndRoomBgmVolSet(0, 1, 2000);
            }
        } else {
            if (r502_work->bgmLow == 1) {
                r502_work->bgmLow = 0;
                SndRoomBgmVolReset(0, 2000);
                SndRoomBgmVolSet(1, 1, 2000);
            }
        }
        SceSleep(1);
    }
}

// Battle music (D2C8): from the moment an enemy sees the player until no enemy of ids 0x40..0x4F is alive.
static void r502_checkBattleBgm()
{
    for (;;) {
        while (!SceCkFindPL(0)) {
            SceSleep(1);
        }
        SndRoomStrStart(1, 3, 1);
        while (SceCountEmAlive(0x40, 0x4F) != 0) {
            SceSleep(1);
        }
        SndRoomStrStop(3);
        SceSleep(90);
    }
}

// Item flags to scenario flags (D340): Item_flg 114 sets Scenario_flg 188; then, after Room_flg bit 3, Item_flg 115
// sets Scenario_flg 189 and the task ends.
static void r502_checkItemFlag()
{
    int step = 0;

    for (;;) {
        if (step == 0) {
            if (ItfFlagChk(pG, ITF_72)) {
                ScfFlagOn(pG, SCF_bc);
                step = 1;
            }
        } else if (step == 1) {
            if (RsfCheck(G_ROOM_ID, 3) && ItfFlagChk(pG, ITF_73)) {
                ScfFlagOn(pG, SCF_bd);
                step = 2;
            }
        } else {
            SceExit();
        }
        SceSleep(1);
    }
}

// The first `num` enemies of the room go (D420), dead in the enemy list; never enemy id 0x3B.
static void r502_emDelete(u32 num)
{
    u32 i;

    for (i = 0; i < num; i++) {
        if (r502_work->em[i].isActive() != 0 && r502_work->em[i].getPtr()->id != 0x3B) {
            r502_emDieFlag(r502_work->em[i].getPtr());
            r502_work->em[i].destroy();
        }
    }
}

// Watches enemy 0x60 (D530): 75 frames after it found the player enemy 0x2D walks to the player.
static void r502_checkEm33()
{
    while (r502_work->em[33].isActive() != 0) {
        if (r502_work->em[33].ckFindPL() != 0) {
            SceSleep(75);
            r502_work->em[3].setGoto(&pPL->pos, 0xB);
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// While more than `max` Ganados are alive (D5B8) the farthest of the first `num` room enemies goes, dead in the
// enemy list: never types 22, 2, 5, 6, 10, 13, ids 0x4B, 0x4E, 0x3B, entries 6 and 7, flag 0x10000000; with
// `viewCheck` 1 never one the camera sees. Returns how many went.
static int r502_emFarDelete(int max, int num, int viewCheck)
{
    cEmWrap* em = r502_work->em;
    int alive = SceCountEmAliveGanado();
    int over;
    int cnt;

    if (!(max < alive)) {
        return 0;
    }
    over = alive - max;
    for (cnt = 0; cnt < over; cnt++) {
        int best = -1;
        f32 bestD = 0.0f;
        int i;

        for (i = 0; i < num; i++) {
            cEmWrap* w = &em[i];
            cEm* p;
            f32 d;

            if (w->isActive() != 1) {
                continue;
            }
            if (r502_emType(w) == 22 || r502_emType(w) == 2 || r502_emType(w) == 5 || r502_emType(w) == 6
                || r502_emType(w) == 10 || r502_emType(w) == 13) {
                continue;
            }
            if (w->getPtr()->id == SW_EM(0x4B) || w->getPtr()->id == SW_EM(0x4E) || w->getPtr()->id == 0x3B) {
                continue;
            }
            if (i == 6 || i == 7) {
                continue;
            }
            p = w->getPtr();
            if (p != 0 && (p->flag & 0x10000000)) {
                continue;
            }
            d = (w->getPtr()->pos.x - pPL->pos.x) * (w->getPtr()->pos.x - pPL->pos.x)
                + (w->getPtr()->pos.y - pPL->pos.y) * (w->getPtr()->pos.y - pPL->pos.y)
                + (w->getPtr()->pos.z - pPL->pos.z) * (w->getPtr()->pos.z - pPL->pos.z);
            if (!(3000.0f < d)) {
                continue;
            }
            if (!(bestD < d)) {
                continue;
            }
            if (viewCheck == 1) {
                GEOM_HEXAHEDRON* view = CameraViewFrustumPtr(&pG->Camera);
                GEOM_SPHERE sphere;

                sphere.pos = w->getPtr()->pos;
                sphere.pos.y += r502_viewR;
                sphere.radius = r502_viewR;
                if (collision_sphere_hexahedron(&sphere, view) == viewCheck) {
                    continue;
                }
            }
            bestD = d;
            best = i;
        }
        if (best == -1) {
            break;
        }
        r502_emDieFlag(em[best].getPtr());
        em[best].destroy();
    }
    return cnt;
}

// A second room init (D990) that nothing in st5_0.rel calls: the covers open with the item of area 0x82 in them,
// the door key check alone, other enemy sets.
static void r502_initB()
{
    cModel* m;

    EspDataLoad((u32) ROOM_ARC_PTR(pG->pRoom, 0x1F), EFF_OBM34, 0);
    SceAtSetEnable(0x1E, 0);
    SceAtSetEnable(0x85, 0);
    SceAtSetEnable(0x83, 0);
    SceAtSetEnable(0x15, 0);
    SceAtSetEnable(0x16, 0);
    if (RsfCheck(G_ROOM_ID, 12) == 0) {
        SceAtDataSet_exec(6, SCE_LEVEL10, 0, (TaskFunc) r502_setEmF, 0, 1);
    }
    if (RsfCheck(G_ROOM_ID, 11) == 0) {
        SceAtDataSet_exec(0x1C, SCE_LEVEL10, 0, (TaskFunc) r502_setEmE, 0, 1);
    }
    SceAtDataSet_exec(0x22, SCE_LEVEL10, 0, (TaskFunc) r502_setEmD, 0, 1);
    SceExec(0x12, (TaskFunc) r502_setEmG, 0, 0, SCE_PRIO_DEF_2, 0);
    SmdGetObjPtr(200)->be_flag &= ~2;
    SmdGetObjPtr(200)->pos.y -= 3300.0f;
    SceAtSetEnable(0x14, 0);
    SceAtSetEnable(0x1B, 0);
    SceExec(0x12, (TaskFunc) r502_initChurchBell, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r502_checkItemFlag, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetEnable(0x8C, 0);
    SceAtPtr(0xA)->act_type = 0x28;
    SceAtDataSet_exec(0xA, SCE_LEVEL10, 0, (TaskFunc) r502_getItemB, 0, 1);
    SmdGetObjPtr(0x32)->pos.x += 220.0f;
    SmdGetObjPtr(0x33)->pos.x -= 220.0f;
    SmdGetObjPtr(0x32)->be_flag |= 0x20;
    SmdGetObjPtr(0x33)->be_flag |= 0x20;
    SceExec(0x12, (TaskFunc) r502_checkKeyB, 0, 0, SCE_PRIO_DEF_2, 0);
    SceAtSetActColor(4, 1);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        SceAtDataSet_exec(4, SCE_LEVEL10, 0, (TaskFunc) r502_checkDoor, 0, 1);
        SceAtSetEnable(0x18, 0);
        SceAtSetEnable(0x96, 0);
        SceAtSetEnable(0x82, 1);
        if ((m = SceAtItemModelPtr(0x82)) != 0) {
            r502_setItemModel(m);
        } else {
            SceAtSetEnable(0xA, 0);
        }
    } else {
        SceAtSetEnable(0xA, 0);
        SceAtSetEnable(0x96, 1);
        if ((m = SceAtItemModelPtr(0x96)) != 0) {
            r502_setKeyModel(m);
        }
    }
    SceAtDataSet_exec(0x21, SCE_LEVEL10, 0, (TaskFunc) r502_execEmEvent, 0, 1);
    SceAtSetEnable(0x21, 0);
    SceAtDataSet_exec(1, SCE_LEVEL10, 0, (TaskFunc) r502_checkLock, 0, 1);
    r502_work->em[r502_farIdx[0]].setEm(r502_farNo[0], -1, 0, 1, 1);
    r502_work->em[r502_farIdx[1]].setEm(r502_farNo[1], -1, 0, 1, 1);
    r502_work->em[r502_farIdx[2]].setEm(r502_farNo[2], -1, 0, 1, 1);
    r502_work->em[r502_farIdx[3]].setEm(r502_farNo[3], -1, 0, 1, 1);
    r502_work->em[1].setEm(10, -1, 0, 1, 1);
}

// Area 0xA of r502_initB (DEF8): the item of area 0x82 is taken, area 0x21 opens, enemy 10 is set again.
static void r502_getItemB()
{
    cModel* m = SceAtItemModelPtr(0x82);

    m->ang.x += 1.570796f;
    m->scale.z = 1.0f;
    m->scale.y = 1.0f;
    m->scale.x = 1.0f;
    m->pos.z = 0.0f;
    m->pos.y = 0.0f;
    m->pos.x = 0.0f;
    SceAtExecute(0x82);
    SceAtSetEnable(0xA, 0);
    SceAtSetEnable(0x21, 1);
    RsfSet(G_ROOM_ID, 14);
    if (r502_work->em[1].isActive() == 0) {
        r502_work->em[1].destroy();
        pG->Em_list[10].be_flag = 0;
        r502_work->em[1].setEm(10, -1, 0, 0, 1);
    }
    SceExit();
}

// The door key of r502_initB (E010): item 0x3C used opens the door as in r502_checkKey.
static void r502_checkKeyB()
{
    cModel* m;

    for (;;) {
        if (ItemMgr.check(0x3C) == 1) {
            SwKeyOn(R502_KYF_KEY);
            SceSleep(1);
            RsfSet(G_ROOM_ID, 2);
            SceAtSetEnable(4, 0);
            SceAtSetEnable(0x18, 1);
            SceEventStart(1);
            CamCtrl.CutCall(0x16);
            SceSleep(20);
            SceAtSetEnable(0x96, 1);
            if ((m = SceAtItemModelPtr(0x96)) != 0) {
                r502_setKeyModel(m);
            }
            SndCall(6, 8, 0, 0, 0, 0);
            SceMesSet(8, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
            CamCtrl.Comeback(0);
            SceEventEnd(0);
            break;
        }
        SceSleep(1);
    }
    SceExit();
}

// Area 0x22 of r502_initB (E1D8), once (Room_flg bit 15): enemies 0x93, 0x99, 0x96 when the others are gone.
static void r502_setEmD()
{
    u32 n = 0;

    if (RsfCheck(G_ROOM_ID, 15)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 15);
    if (r502_work->em[29].isActive() != 0) {
        n++;
    }
    if (r502_work->em[6].isActive() != 0) {
        n++;
    }
    if (r502_work->em[7].isActive() != 0) {
        n++;
    }
    if (n < 2 && r502_work->em[8].isActive() == 0) {
        r502_work->em[13].setEm(0x93, -1, 0, 1, 1);
        SceSleep(1);
    }
    if (r502_work->em[18].isActive() == 0) {
        r502_work->em[19].setEm(0x99, -1, 0, 1, 1);
        SceSleep(1);
    }
    if (r502_work->em[20].isActive() == 0) {
        r502_work->em[16].setEm(0x96, -1, 0, 1, 1);
    }
    SceExit();
}

// Area 0x1C of r502_initB (E360): enemy 0x97, who knows where the player is.
static void r502_setEmE()
{
    RsfSet(G_ROOM_ID, 11);
    r502_work->em[17].setEm(0x97, -1, 0, 1, 1);
    r502_work->em[17].setFindPL();
    SceExit();
}

// Area 6 of r502_initB (E3E0): the far enemies' task, then enemies 0x55, 0x56, 0x75, 0x98, 0x9A.
static void r502_setEmF()
{
    SceExec(0x12, (TaskFunc) r502_checkFarEm, 0, 0, SCE_PRIO_DEF_2, 0);
    r502_work->em[6].setEm(0x55, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[7].setEm(0x56, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[8].setEm(0x75, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[18].setEm(0x98, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[20].setEm(0x9A, -1, 0, 1, 1);
    SceExit();
}

// Task of r502_initB (E4E8), once (Room_flg bit 16): enemies 11 and 0x9B when Room_flg[0] bit 12 is set.
static void r502_setEmG()
{
    if (RsfCheck(G_ROOM_ID, 16)) {
        SceExit();
    }
    while (RmfFlagChk(pG, 12) == 0) {
        SceSleep(1);
    }
    RsfSet(G_ROOM_ID, 16);
    r502_work->em[34].setEm(11, -1, 0, 1, 1);
    SceSleep(1);
    r502_work->em[21].setEm(0x9B, -1, 0, 1, 1);
    SceExit();
}

// Task of r502_setEmF (E5D8): the four enemies of r502_farIdx go one by one once they are far and out of view.
static void r502_checkFarEm()
{
    int any = 0;
    int again;

    do {
        int i;

        SceSleep(1);
        for (i = 0; i < 4; i++) {
            if (r502_work->em[r502_farIdx[i]].isActive() != 0) {
                r502_farEmDelete(r502_farIdx[i]);
                any = 1;
            }
        }
        again = any == 1;
        any = 0;
    } while (again);
    SceExit();
}

// Room enemy `idx` goes (E6A0), dead in the enemy list, when it is far from the player and the camera does not see it.
static void r502_farEmDelete(u32 idx)
{
    cEmWrap* w = &r502_work->em[idx];
    GEOM_HEXAHEDRON* view;
    GEOM_SPHERE sphere;
    f32 d;

    if (w->isActive() == 0) {
        return;
    }
    if (w->isAlive() == 0) {
        return;
    }
    d = (w->getPtr()->pos.x - pPL->pos.x) * (w->getPtr()->pos.x - pPL->pos.x)
        + (w->getPtr()->pos.y - pPL->pos.y) * (w->getPtr()->pos.y - pPL->pos.y)
        + (w->getPtr()->pos.z - pPL->pos.z) * (w->getPtr()->pos.z - pPL->pos.z);
    if (!(3000.0f < d)) {
        return;
    }
    view = CameraViewFrustumPtr(&pG->Camera);
    sphere.pos = w->getPtr()->pos;
    sphere.pos.y += r502_viewR2;
    sphere.radius = r502_viewR2;
    if (collision_sphere_hexahedron(&sphere, view) == 1) {
        return;
    }
    r502_emDieFlag(w->getPtr());
    w->destroy();
}

// Starts the lift event (E890): enemies and objects into the event, their drawing and the event effects off; the
// first time (Room_flg bit 7) camera cut 0x13 with enemies 0x97 and 0x9B walking to their posts, later cut 0x14.
static void r502_startLiftEvent(int mode)
{
    EmMgr.beginEvent(0);
    ObjMgr.beginEvent(0);
    DpfFlagOff(pG, DPF_EM);
    DpfFlagOff(pG, DPF_OBJ);
    EffectEventDelete();
    if (RsfCheck(G_ROOM_ID, 7) == 0) {
        Vec posA = {44010.0f, 10780.0f, -25640.0f};
        Vec posB = {42740.0f, 10800.0f, -25240.0f};
        cEm* em;

        CamCtrl.CutCall(0x13);
        r502_work->em[17].setEm(0x97, -1, 0, 1, 1);
        r502_work->em[21].setEm(0x9B, -1, 0, 1, 1);
        if ((em = r502_work->em[17].getPtr()) != 0) {
            em->atari.m_flag &= ~0x300;
        }
        if ((em = r502_work->em[21].getPtr()) != 0) {
            em->atari.m_flag &= ~0x300;
        }
        r502_work->em[17].setGoto(&posA, 0xC);
        r502_work->em[21].setGoto(&posB, 0xC);
    } else {
        CamCtrl.CutCall(0x14);
    }
    SceExec(0x12, (TaskFunc) r502_liftEvent, (void*) mode, 0, SCE_PRIO_DEF_2, 0);
}
