// wep50 module (PS2 only, Separate Ways): Ada's bowgun (cObjAdaBow, item 0x10, weapon 0x30) and the bolt in her hand
// (cObjAdaAllow), driven by the routines in wep50/pl_adabow.cpp. setAllow launches the explosive bolt as a cEmMine
// of type 3.

#include "wep_mod.h"
#include "light.h"
#include "esp.h"
#include "item.h"
#include "motion.h"
#include "snd.h"
#include "pad.h"
#include "emmine.h"
#include "ada_bow.h"

void PlAdaBowMove(cPlayer* pl);   // wep50/pl_adabow.cpp

// The shot blends three motions of the bowgun by the aim pitch, like the player's mot3.
static cMot3 mot3Wep50;

static const Vec lightPos = { 0.0f, 0.0f, 0.0f };
static const Vec lightSize = { 500.0f, 0.0f, 0.0f };

// WeaponInitFunc: creates the bowgun (ObjMgr id 0x11) as Wep->m_pWep with its motions, then the hand bolt (id 0x10)
// as Wep->m_pWepHand (display type 1 off) linked as pAllow; effects in the group of wep28.
void Wep50_init(cModel* m)
{
    cPlayer* pl = (cPlayer*) m;
    cObjWep* obj = (cObjWep*) ObjMgr.createBack(cObjMgr::ID_WEP_BOW);

    if (obj == 0) {
        pLog->err(0, 0, "Wep50_init() cObjWep CREATE FAILED");
        return;
    }
    pl->Wep->m_pWep = obj;
    obj->init(pl);
    obj->setMotion(pl);
    obj = (cObjWep*) ObjMgr.createBack(cObjMgr::ID_WEP_ALLOW);
    if (obj == 0) {
        pLog->err(0, 0, "Wep50_init() cObjWep CREATE FAILED");
        return;
    }
    pl->Wep->m_pWepHand = obj;
    obj->init(pl);
    obj->setDisp(1, 0);
    ((cObjAdaBow*) pl->Wep->m_pWep)->pAllow = obj;
    EspDataLoad((u32) WEP_ARC_PTR(0x4), EFF_WEP28, 1);
}

// Fire: step 0 the recoil motions 0x26 / 0x29 / 0x2A blended by the pitch (0x27 after the last bolt), vibration and
// SE 0; step 1 launches the bolt on the next frame; step 2 back to the stay state at the motion's end.
void cObjAdaBow::moveFire()
{
    switch (r_no_1) {
    case 0:
        if (ItemMgr.bulletNum()) {
            mot3Wep50.set(this, WEP_ARC_PTR(0x26), WEP_ARC_PTR(0x29), WEP_ARC_PTR(0x2A), 0, 0, 0, 4, 0);
        } else {
            void* m = WEP_ARC_PTR(0x27);

            mot3Wep50.set(this, m, m, m, 0, 0, 0, 4, 0);
        }
        mot3Wep50.move(m3r);
        Motion.Mot_attr &= ~4;
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 0, 1);
        SndCall(2, 0, &pList->world, 0, 0, 0);
        r_no_1 = 1;
        r_no_2 = 0;
    case 1:
        r_no_2++;
        if (r_no_2 >= 2) {
            setDispAllow(0);
            setAllow();
            r_no_1++;
        }
        break;
    default:
        if (MotionGetState(this)) {
            r_no_0 = 0;
            r_no_1 = 0;
            MotionBlendOff(this);
        }
        break;
    }
}

// Reload: the motion 0x28; the bolts are loaded at frame 23.
void cObjAdaBow::moveReload()
{
    if (r_no_1 == 0) {
        motionSet(WEP_ARC_PTR(0x28), 0, 0, 1, 0);
        r_no_1 = 1;
    } else if (MotionCheckCrossFrame(&Motion, 23.0f)) {
        ItemMgr.reload();
    }
}

void cObjAdaBow::moveDown()
{
    if (r_no_1 == 0) {
        resetMotion();
        MotionBlendOff(this);
        r_no_1 = 1;
    }
    if (MotionGetState(this)) {
        r_no_0 = 0;
        r_no_1 = 0;
    }
}

// With bolts left: the nocked one shown, drawn string (0x2B); without: hidden, 0x2C.
void cObjAdaBow::resetBolt()
{
    if (ItemMgr.bulletNum()) {
        setDispAllow(1);
        etcflag.off(ETC_ADABOW_NOARROW);
        motionSet(WEP_ARC_PTR(0x2B), 0, 0, 1, 0);
    } else {
        setDispAllow(0);
        etcflag.on(ETC_ADABOW_NOARROW);
        motionSet(WEP_ARC_PTR(0x2C), 0, 0, 1, 0);
    }
}

// cObjWep::init override (parent = the player): model 0x5 / texture 0x6, hung on the right hand.
void cObjAdaBow::init(cModel* parent)
{
    pAllow = 0;
    if (modelInit(WEP_ARC_PTR(0x5), WEP_ARC_PTR(0x6)) == 0) {
        pLog->err(0, 0, "cObjAdaBow::init() failed.");
        return;
    }
    atari.init(0.0f, 100.0f, 0.0f, 0.0f, 100.0f, 100.0f, 100.0f, 1, 0, 0);
    AtariFlagsAnd(&atari, 0xFCFF);
    pList->pParent = parent->getPartsPtr(0xA);
    LightInfo.init2(1, 1, &lightPos, &lightSize, 1);
    setParent(parent);
    resetBolt();
    setAbility(5.73f, 2.86f, 0.2864f, 0.2864f);
}

// Shows (scale 1) or hides (scale 0) the bolt nocked on the bowgun (parts 3).
void cObjAdaBow::setDispAllow(int on)
{
    cParts* parts = getPartsPtr(3);
    f32 s = on == 1 ? 1.0f : 0.0f;

    parts->scale.x = s;
    parts->scale.y = s;
    parts->scale.z = s;
}

// The player's motion table with the bowgun (no neck motions 0x39..0x42) and the hands by costume.
void cObjAdaBow::setMotion(cPlayer* pl)
{
    void* hand;

    switch (pG->pl_costume) {
    case 3:
        hand = WEP_ARC_PTR(0x2E);
        break;
    case 1:
        hand = WEP_ARC_PTR(0x2D);
        break;
    default:
        hand = WEP_ARC_PTR(0x07);
        break;
    }

    WEP_MOT(pl, 0x00, 0x0A);
    WEP_MOT(pl, 0x02, 0x0B);
    WEP_MOT(pl, 0x03, 0x14);
    WEP_MOT(pl, 0x06, 0x0D);
    WEP_MOT(pl, 0x07, 0x16);
    WEP_MOT(pl, 0x08, 0x0C);
    WEP_MOT(pl, 0x09, 0x15);
    WEP_MOT(pl, 0x0B, 0x0E);
    WEP_MOT(pl, 0x0C, 0x17);
    WEP_MOT(pl, 0x0D, 0x0F);
    WEP_MOT(pl, 0x0E, 0x12);
    WEP_MOT(pl, 0x0F, 0x10);
    WEP_MOT(pl, 0x10, 0x13);
    WEP_MOT(pl, 0x5B, 0x18);
    WEP_MOT(pl, 0x57, 0x19);
    NO_MOT(pl, 0x39);
    NO_MOT(pl, 0x3A);
    NO_MOT(pl, 0x3D);
    NO_MOT(pl, 0x41);
    NO_MOT(pl, 0x42);
    NO_MOT(pl, 0x3F);
    NO_MOT(pl, 0x40);
    pl->Body->initWepHand((u32) hand);
    pl->setRightHand(1);
    pl->setLeftHand(2);
}

// Shoots the bolt: a cEmMine of type 3 (player archive 0x89/0x8A) from the muzzle at 1500 units/frame along the
// hand's -X; a muzzle inside an effect collision is first pushed 2 m out along the hit normal.
void cObjAdaBow::setAllow()
{
    static const Vec dir = { -1500.0f, 0.0f, 0.0f };
    static const Vec ofs = { 0.0f, 0.0f, 140.0f };
    cParts* parts = pPL->getPartsPtr(0xA);
    Vec spd;
    Vec muzzle;
    Vec hit;
    Vec nrm;

    PSMTXMultVecSR(parts->mat, &dir, &spd);
    PSMTXMultVec(parts->mat, &ofs, &muzzle);
    if (EatMgr.hitCheck(&pPL->getPartsPtr(0)->world, &muzzle, &hit, &nrm, 0, 0)) {
        PSVECScale(&nrm, &nrm, 2000.0f);
        PSVECAdd(&hit, &nrm, &muzzle);
        setPos(&muzzle);
    }
    SetMine(PL_ARC_PTR(pG->pPlayer, 0x89), PL_ARC_PTR(pG->pPlayer, 0x8A), &muzzle, &spd, 3);
}

// Weapon interrupt (damage / event cuts the routine): the base reset, the bolt by the bolts left, the hand's one
// hidden, stay state.
void cObjAdaBow::interrupt()
{
    cObjWep::interrupt();
    resetBolt();
    if (pAllow) {
        pAllow->setDisp(1, 0);
    }
    resetMotion();
    r_no_0 = 0;
    r_no_1 = 0;
}

// The hand bolt never fires by itself (the bowgun's setAllow does).
void cObjAdaAllow::moveFire()
{
}

// cObjWep::init override: the bolt model (player archive 0x89/0x8A) on the right hand, turned -90 degrees about Y.
void cObjAdaAllow::init(cModel* parent)
{
    itemId = 0x2B;
    if (modelInit(PL_ARC_PTR(pG->pPlayer, 0x89), PL_ARC_PTR(pG->pPlayer, 0x8A)) == 0) {
        pLog->err(0, 0, "cObjAdaAllow::init() failed.");
        return;
    }
    atari.init(0.0f, 100.0f, 0.0f, 0.0f, 100.0f, 100.0f, 100.0f, 1, 0, 0);
    AtariFlagsAnd(&atari, 0xFCFF);
    LightInfo.init2(1, 1, &lightPos, &lightSize, 1);
    pos.x = -385.78f;
    pos.y = -35.69f;
    pos.z = 8.67f;
    ang.x = 0.0f;
    ang.y = -(PI / 2.0f);
    ang.z = 0.0f;
    parentSet(parent, 0xA, &pos, &ang);
}

void cObjAdaAllow::setMotion(cPlayer* pl)
{
}

void ObjAdaBow_init(cObj* obj)
{
    new (obj) cObjAdaBow();
}

void ObjAdaAllow_init(cObj* obj)
{
    new (obj) cObjAdaAllow();
}

// REL entry: registers the weapon init / move routines and both object constructor slots.
extern "C" void _prolog()
{
    WeaponInitFunc = Wep50_init;
    WeaponMoveFunc = PlAdaBowMove;
    ObjInitFunc[0x11] = ObjAdaBow_init;
    ObjInitFunc[0x10] = ObjAdaAllow_init;
    OSReport("Wep50 ADA-BOW prolog Ok\n");
}

// REL exit: frees the object constructor slots.
extern "C" void _epilog()
{
    ObjInitFunc[0x11] = 0;
    ObjInitFunc[0x10] = 0;
}

extern "C" void _unresolved()
{
}
