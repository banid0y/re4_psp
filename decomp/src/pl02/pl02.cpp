// pl02 module (pl02.rel = pl0b.rel = pl0c.rel): cPlAda, the player of the Ada scenarios with Leon's
// motion table. Pl02Init is the module's PlInitFunc, called by em.cpp cEmMgr::construct.

#include "atari.h"
#include "light.h"
#include "pl_mod.h"
#include "pendulum.h"
#include "db_log.h"
#include "esp.h"
#include <dolphin/os.h>


// Store through a reference: a scalar (non-struct) MEM, so pG is reloaded after every store.

// adaHair (costume 2); the parts table and the holster's collision volume are globals (REL fields A = 0)
u8 adaHair2P[14] = {64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77};
static u8 adaHair2Up[14] = {0xFF, 64, 0xFF, 66, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 72, 0xFF, 74, 0xFF, 76};
static u8 adaHair2Dp[14] = {65, 0xFF, 67, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 73, 0xFF, 75, 0xFF, 77, 0xFF};

// adaHolster (costume 2)
static u8 adaHolsterP[5] = {26, 31, 78, 79, 80};
static u8 adaHolsterUp[5] = {0xFF, 0xFF, 0xFF, 78, 79};
static u8 adaHolsterDp[5] = {0xFF, 0xFF, 79, 80, 0xFF};
static f32 adaHolsterMax[5] = {0.2f, 0.2f, 1.0f, 1.0f, 1.0f};
CLOTH_AT_SET adaHolsterAt[1] = {
    {0x0000, 0x11, 0x11, 1.0f, 170.0f, {50.0f, -120.0f, 30.0f}, {0.0f, 0.0f, 0.0f}},
};

// Sets up Ada's costume-2 hair as a pendulum cloth chain: 14 parts (adaHair2P) in 4 bundles
// linked parent/child by adaHair2Up/Dp, gravity 15, damping 0.75, the DOL's adaHair wind / max
// / collision tables, flags 0x302; PenClothSet initialises the chain 100 units long.
static void testHairSetAda2(cModel* pl, CLOTH_INFO* c)
{
    c->Num = 14;
    c->pCloth = adaHair2P;
    c->pLeft = 0;
    c->pRight = 0;
    c->pUpLeft = 0;
    c->pUpRight = 0;
    c->pParent = adaHair2Up;
    c->pChild = adaHair2Dp;
    c->pGravity = 0;
    c->pRate = 0;
    c->pWindSin = adaHairWindS;
    c->pWindRate = adaHairWindR;
    c->pMax = adaHairMax;
    c->pAtset = adaHairAt;
    c->At_num = 6;
    c->Gravity = 15.0f;
    c->Rate = 0.75f;
    c->Bundle_num = 4;
    c->WindSin = 0.0f;
    c->Stretchy = 1.0f;
    c->Move_rate = 0.5f;
    c->pEm_at = 0;
    c->Flag = 0x302;
    c->pPtbl = 0;
    PenClothSet(pl, c, 100.0f);
}

// Per-frame update of the hair chain (pendulum simulation).
void testHairMoveAda2(cModel* pl, CLOTH_INFO* c)
{
    PenClothMove(pl, c);
}

// Sets up the costume-2 holster strap as a pendulum chain: 5 parts (adaHolsterP: two anchors 26 /
// 31 and the strap 78..80, max sway 0.2 / 1.0), gravity 15, damping 0.7, no wind, one collision
// sphere (adaHolsterAt) on parts 0x11.
void testHolsterSetAda2(cModel* pl, CLOTH_INFO* c)
{
    c->Num = 5;
    c->pCloth = adaHolsterP;
    c->pLeft = 0;
    c->pRight = 0;
    c->pUpLeft = 0;
    c->pUpRight = 0;
    c->pParent = adaHolsterUp;
    c->pChild = adaHolsterDp;
    c->pWindSin = 0;
    c->pWindRate = 0;
    c->pGravity = 0;
    c->pRate = 0;
    c->pMax = adaHolsterMax;
    c->pAtset = adaHolsterAt;
    c->At_num = 1;
    c->Gravity = 15.0f;
    c->Rate = 0.7f;
    c->WindSin = 0.0f;
    c->Stretchy = 1.0f;
    c->Move_rate = 0.3f;
    c->pEm_at = 0;
    c->Bundle_num = 0;
    c->Flag = 0x302;
    c->pPtbl = 0;
    PenClothSet(pl, c, 100.0f);
}

// Per-frame update of the holster chain.
void testHolsterMoveAda2(cModel* pl, CLOTH_INFO* c)
{
    PenClothMove(pl, c);
}

// Costume 2 cloth set-up (cPlAda::initCloth): the hair goes into the `hair` work, the holster
// strap into the `dress` work; the ribbon work and `evt` are unused.
void PlClothSetAda2(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair, int evt)
{
    testHairSetAda2(pl, hair);
    testHolsterSetAda2(pl, dress);
}

// Costume 2 cloth update (cPlAda::moveCloth): both chains, then the model's be_flag bits 21..23
// (the cloth "just set" flags) are cleared.
void PlClothMoveAda2(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair)
{
    testHairMoveAda2(pl, hair);
    testHolsterMoveAda2(pl, dress);
    pl->be_flag &= ~0x00E00000;
}

// Costume 1 (the red dress) has no simulated cloth.
void PlClothSetAda3(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair, int evt)
{
}

// Costume 1: nothing to update.
void PlClothMoveAda3(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair)
{
}

#ifdef RE4_PSP
// Separate Ways (costume 3): the ribbon of her choker, 12 links in one chain. The PS2 has it in the main program
// (PlClothSetAda4 2498D0 -> 24A850, PlClothMoveAda4 2498F0 -> 24A940); the tables are the ones at 326A30..326C0F
// there. It uses the `dress` work, as the PS2 does.
static u8 adaRibbon4P[12] = {78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89};
static u8 adaRibbon4Up[12] = {0xFF, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88};
static u8 adaRibbon4Dp[12] = {79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 0xFF};
static f32 adaRibbon4Max[12] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
static f32 adaRibbon4WindS[12] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
static f32 adaRibbon4WindR[12] = {0.0f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
static CLOTH_AT_SET adaRibbon4At[6] = {
    {0x0000, 3, 4, 0.8f, 100.0f, {0.0f, 0.0f, 50.0f}, {0.0f, 0.0f, 20.0f}},
    {0x0000, 3, 2, 0.55f, 140.0f, {0.0f, 0.0f, 20.0f}, {0.0f, 0.0f, 0.0f}},
    {0x0000, 3, 2, 0.3f, 130.0f, {0.0f, 0.0f, 15.0f}, {0.0f, 0.0f, 15.0f}},
    {0x0000, 2, 1, 0.8f, 120.0f, {0.0f, 0.0f, 15.0f}, {0.0f, 0.0f, 15.0f}},
    {0x0000, 6, 5, 0.6f, 100.0f, {0.0f, -30.0f, 20.0f}, {0.0f, 0.0f, 0.0f}},
    {0x0000, 12, 11, 0.6f, 100.0f, {0.0f, -30.0f, 20.0f}, {0.0f, 0.0f, 0.0f}},
};

void PlClothSetAda4(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair, int evt)
{
    CLOTH_INFO* c = dress;

    c->Num = 12;
    c->pCloth = adaRibbon4P;
    c->pLeft = 0;
    c->pRight = 0;
    c->pUpLeft = 0;
    c->pUpRight = 0;
    c->pParent = adaRibbon4Up;
    c->pChild = adaRibbon4Dp;
    c->pGravity = 0;
    c->pRate = 0;
    c->pMax = adaRibbon4Max;
    c->pWindSin = adaRibbon4WindS;
    c->pWindRate = adaRibbon4WindR;
    c->pAtset = adaRibbon4At;
    c->At_num = 6;
    c->Gravity = 10.0f;
    c->Rate = 0.6f;
    c->Bundle_num = 0;
    c->WindSin = 0.0f;
    c->Stretchy = 1.0f;
    c->Move_rate = 0.5f;
    c->pPtbl = 0;
    c->pEm_at = 0;
    c->Flag = 0x200;
    PenClothSet(pl, c, 100.0f);
}

void PlClothMoveAda4(cModel* pl, CLOTH_INFO* ribbon, CLOTH_INFO* dress, CLOTH_INFO* hair)
{
    PenClothMove3(pl, dress);
    pl->be_flag &= ~0x00E00000;
}
#endif

#ifdef RE4_PSP
// Separate Ways (PS2 cPlAda ctor): the grapple gun's model and motions (game/st5_ps2.cpp, SceAdaHookShot).
void WireSetMod(u32 bin, u32 tpl);
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);
void WireSetMotInit();

static inline u32 adaWireArc(PlArc* arc, int no) { return arc->ofs[no] != 0 ? (u32) PL_ARC_PTR(arc, no) : 0; }

static void adaWireSet(PlArc* arc)
{
    // gun model, its texture, four gun motions, four player motions; pl0b / pl0c (and the rooms, which name entry
    // 146) have them from 141 on, pl02 from 142: the texture's magic tells which.
    int n = 141;
    u32 tpl = adaWireArc(arc, n + 1);

    if (tpl == 0 || *(u32*) tpl != 0x0020AF30) {
        n++;
        tpl = adaWireArc(arc, n + 1);
        if (tpl == 0 || *(u32*) tpl != 0x0020AF30) {
            return;   // an archive without the gun
        }
    }
    WireSetMod(adaWireArc(arc, n), tpl);
    WireSetMot(0, adaWireArc(arc, n + 6), adaWireArc(arc, n + 2), adaWireArc(arc, n + 7), adaWireArc(arc, n + 3),
               adaWireArc(arc, n + 8), adaWireArc(arc, n + 4), adaWireArc(arc, n + 9), adaWireArc(arc, n + 5));
    WireSetMotInit();
}
#endif

// Builds Ada: the cPlayer work init (init0), the model set, the equipped weapon module
// (weaponRelease / weaponLoad / weaponInit), the routine init (init1), the event motions, the
// player effects (archive 0x1A as group 3), startUp; costume 1 gets a permanent effect 0x59 on the
// model; the foot shadow table is the players' one.
cPlAda::cPlAda()
{
    PlArc* arc;

    init0();
    setModel();
    weaponRelease();
    weaponLoad(pG->weapon_no, pG->weapon_type);
    weaponInit();
    init1();
    setMotion();
    arc = pG->pPlayer;
#ifdef RE4_PSP
    adaWireSet(arc);
#endif
    EspDataLoad((u32) PL_ARC_PTR(arc, 0x1A), EFF_PL00, 0);
    startUp();
    if (pG->pl_costume == 1) {
        EstSet(this, -1, 0, 0, EFF_CORE, 0x59, 0x800, ESP_CORE_KIND_NONE, 0, 0);
    }
    pFsdTbl = pl_fs_tbl;
}

// Installs the character's event / action motions (m_MotTbl 0x5F..0x6C from the player archive
// 0x32..0x3F); the weapon module fills the footwork slots.
void cPlAda::setMotion()
{
    PLA_MOT(this, 0x5F, 0x32);
    PLA_MOT(this, 0x60, 0x33);
    PLA_MOT(this, 0x61, 0x34);
    PLA_MOT(this, 0x62, 0x35);
    PLA_MOT(this, 0x63, 0x36);
    PLA_MOT(this, 0x64, 0x37);
    PLA_MOT(this, 0x65, 0x38);
    PLA_MOT(this, 0x66, 0x39);
    PLA_MOT(this, 0x6B, 0x3A);
    PLA_MOT(this, 0x6C, 0x3B);
    PLA_MOT(this, 0x67, 0x3C);
    PLA_MOT(this, 0x68, 0x3D);
    PLA_MOT(this, 0x69, 0x3E);
    PLA_MOT(this, 0x6A, 0x3F);
}

// Per-frame update: the common cPlayer::move (routines, weapon, cloth, damage).
void cPlAda::move()
{
    cPlayer::move();
}

// Builds the model set: the body (4/5) as the base model, the hair (6/7, Body->m_pHead), the head
// with the face shape data (8/7, Body->pShape / pHeadData), an extra be_flag 0x40 part (9/0xA);
// TEV scale group 1, neutral face, bare hands. (The error strings still name Ashley / Leon.)
void cPlAda::setModel()
{
    cModelInfo* info;

    info = (cModelInfo*) modelInit(PL_ARC(4), PL_ARC(5));
    if (!VALID_PTR(info)) {
        pLog->err(0, 0, "cPlAda::setModel() failed.");
        return;
    }
    info = ModInfoMgr.create(PL_ARC(6), PL_ARC(7));
    if (!VALID_PTR(info)) {
        pLog->err(0, 0, "cPlAshley::setModel() failed.");
        return;
    }
    addModel(info);
    Body->m_pHead = info;
    info = ModInfoMgr.create(PL_ARC(8), PL_ARC(7));
    if (!VALID_PTR(info)) {
        pLog->err(0, 0, "cPlLeon::setModel() failed.");
        return;
    }
    addModel(info);
    Body->m_pFace = info;
    Body->pHeadData = PL_ARC(8);
    info = ModInfoMgr.create(PL_ARC(9), PL_ARC(0xA));
    if (!VALID_PTR(info)) {
        pLog->err(0, 0, "cPlAshley::setModel() failed.");
        return;
    }
    info->be_flag |= 0x40;
    addModel(info);
#ifdef RE4_PSP
    Body->m_pHair = info;   // pl02.rel 8E0: setHead takes it away with the head
    // the PS2 body has one more part, her knife (pl02.rel 0x8e4), kept in Body->m_pKnife (0x918) so that setKnife
    // shows it only while she uses it. Without the pointer it stayed in her hand beside the pistol (2026-12-31).
    info = ModInfoMgr.create(PL_ARC(0xE), PL_ARC(5));
    if (VALID_PTR(info)) {
        addModel(info);
        Body->m_pKnife = info;
        Body->setKnife(false);  // as cPlLeon::setModel; the PS2 hides it with the first routine
    }
#endif
    TevScaleGroup = 1;
    setFace(0);
    setRightHand(0);
    setLeftHand(0);
}

// Texture of the hands; the Separate Ways costume (3) has its own.
#ifdef RE4_PSP
#define ADA_HAND_TPL (pG->pl_costume == 3 ? 0x10 : 5)
#else
#define ADA_HAND_TPL 5
#endif

// Right hand model: 1 = the weapon module's hand (Body->pWepHand), 0 and 2..9 = the bare hand
// (0x11), any other value is a model data pointer; replaces Body->pRight.
void cPlAda::setRightHand(int no)
{
    cModelInfo* info;
    void* data;

    if (Body->m_pHandR) {
        deleteModelInfo(Body->m_pHandR);
        Body->m_pHandR = 0;
        Body->pRightData = 0;
    }
    switch ((u32) no) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        data = PL_ARC(0x11);
        break;
    case 1:
        data = Body->pWepHand;
        break;
#ifdef RE4_PSP   // pl02.rel A14: the hand that holds the knife when Saddler has caught her (em3f)
    case 11:
        data = PL_ARC(0x19);
        break;
#endif
    default:
        data = (void*) no;
        break;
    }
    if ((info = ModInfoMgr.create(data, PL_ARC(ADA_HAND_TPL))) != 0) {
        addModel(info);
        Body->m_pHandR = info;
        Body->pRightData = data;
    }
}

// Left hand model: 0 bare (0x12), 1 (0x13), 2 (0x14), 4 (0x15), 0x63 = the previous one
// (Body->oldLhandNo), any other value is a model data pointer; replaces Body->pLeft.
void cPlAda::setLeftHand(u32 no)
{
    cModelInfo* info;
    void* data;

    if (Body->m_pHandL) {
        deleteModelInfo(Body->m_pHandL);
        Body->m_pHandL = 0;
        Body->pLeftData = 0;
    }
    if (no == 0x63) {
        no = Body->oldLhandNo;
    }
    switch (no) {
    case 0:
        data = PL_ARC(0x12);
        break;
    case 1:
        data = PL_ARC(0x13);
        break;
    case 2:
        data = PL_ARC(0x14);
        break;
    case 4:
        data = PL_ARC(0x15);
        break;
#ifdef RE4_PSP   // as the PS2's pl02.rel
    case 5:
        data = PL_ARC(0x16);
        break;
    case 7:
        data = PL_ARC(0x97);
        break;
    case 8:
        data = PL_ARC(0x17);
        break;
    case 3:
    case 6:   // no hand of this number: the bare one
        data = PL_ARC(0x12);
        break;
#endif
    default:
        data = (void*) no;
        break;
    }
    Body->oldLhandNo = Body->nowLhandNo;
    Body->nowLhandNo = no;
    info = ModInfoMgr.create(data, PL_ARC_PTR(pG->pPlayer, ADA_HAND_TPL));
    if (info == 0) {
        pLog->err(0, 0, "cPlLeon::setLeftHand() ModInfoMgr.create() failed");
    } else {
        addModel(info);
        Body->m_pHandL = info;
        Body->pLeftData = data;
    }
}

// Face expression: 0 ends the shape blend (neutral), 1 / 2 blend the face shapes 0x62 / 0x63
// onto the head model.
void cPlAda::setFace(int no)
{
    void* data = 0;
    void* shape = Body->m_pFace;

    if (shape == 0) {
        return;
    }
    switch (no) {
    case 0:
    default:
        ShapeEnd(shape);
        break;
    case 1:
        data = PL_ARC(0x62);
        break;
    case 2:
        data = PL_ARC(0x63);
        break;
    }
    if (no != 0) {
        ShapeSet(Body->m_pFace, 0, data, 2);
    }
}

// Head swap by number (only 0 does anything): replaces the hair model with the archive's 0xB
// (the event head) and forgets Body->m_pHead.
void cPlAda::setHead(int no)
{
    cModelInfo* info;

    if (no != 0) {
        return;
    }
    if (Body->m_pHead == 0) {
        return;
    }
#ifdef RE4_PSP   // pl02.rel D44: the PS2 body's face and hair are models of their own; without this a chainsaw
                 // took only a piece of the head (2027-01-01)
    if (Body->m_pFace) {
        deleteModelInfo(Body->m_pFace);
        Body->m_pFace = 0;
    }
#endif
    deleteModelInfo(Body->m_pHead);
    Body->m_pHead = 0;
#ifdef RE4_PSP
    if (Body->m_pHair) {
        deleteModelInfo(Body->m_pHair);
        Body->m_pHair = 0;
    }
#endif
    info = ModInfoMgr.create(PL_ARC_PTR(pG->pPlayer, 0xB), PL_ARC_PTR(pG->pPlayer, 7));
    if (info) {
        addModel(info);
    }
}

// Head swap with explicit model / texture data (events): replaces the hair model.
void cPlAda::setHead(void* bin, void* tpl)
{
    cModelInfo* info;

    if (Body->m_pHead == 0) {
        return;
    }
    deleteModelInfo(Body->m_pHead);
    Body->m_pHead = 0;
    info = ModInfoMgr.create(bin, tpl);
    if (info) {
        addModel(info);
    }
}

// Cloth set-up by costume (cPlayer::startUp): costume 2 the hair + holster chains, costume 1 none.
void cPlAda::initCloth()
{
#ifdef RE4_PSP   // pl02.rel E48
    if (pG->pl_costume == 3) {
        PlClothSetAda4(this, &adaRibbon, &adaDress, &adaHair, 0);
        return;
    }
#endif
    if (pG->pl_costume != 1) {
        PlClothSetAda2(this, &adaRibbon, &adaDress, &adaHair, 0);
    } else {
        PlClothSetAda3(this, &adaRibbon, &adaDress, &adaHair, 0);
    }
}

// Per-frame cloth update by costume (cPlayer::move).
void cPlAda::moveCloth()
{
#ifdef RE4_PSP   // pl02.rel EE8
    if (pG->pl_costume == 3) {
        PlClothMoveAda4(this, &adaRibbon, &adaDress, &adaHair);
        return;
    }
#endif
    if (pG->pl_costume != 1) {
        PlClothMoveAda2(this, &adaRibbon, &adaDress, &adaHair);
    } else {
        PlClothMoveAda3(this, &adaRibbon, &adaDress, &adaHair);
    }
}

// PlInitFunc: placement-constructs Ada in the player's cEm work (em.cpp cEmMgr::construct id 0).
void Pl02Init(cEm* em)
{
    new (em) cPlAda();
}

// REL entry: registers the player constructor.
extern "C" void _prolog()
{
    PlInitFunc = Pl02Init;
    OSReport("Pl02 ADA prolog Ok\n");
}

// REL exit: nothing to free.
extern "C" void _epilog()
{
}

// Target of every unresolved cross-module branch (snmakerel patches them to `bl _unresolved`).
extern "C" void _unresolved()
{
}
