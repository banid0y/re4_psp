// wep49 module (PS2 only, Separate Ways): Ada's Chicago Typewriter. wep49/pl_machine.cpp has the routines of
// wep12 (without the reload: see there); the weapon object differs in the motions and the hands.

#include "wep_mod.h"
#include "light.h"
#include "item.h"
#include "motion.h"
#include "esp.h"
#include "snd.h"
#include "pad.h"
#include "rnd.h"

void PlMachineMove(cPlayer* pl);   // wep49/pl_machine.cpp
cObjWep* equipWeapon(cPlayer* pl);

class cObjTompsonAda : public cObjWep {
public:
    virtual void moveFire();
    virtual void moveReload();
    virtual void init(cModel* pMod);
    virtual void setMotion(cPlayer* pEm);

    void setCartridge();
};

// ObjInitFunc[0x25]: placement-constructs the class in the work cObjMgr::construct hands over.
void ObjTompson_init(cObj* obj)
{
    new (obj) cObjTompsonAda();
}

// cObjWep::init override (equipWeapon, parent = the player): model 0x6 / texture 0x5, atari
// bits 8/9 off, hung on the right hand, light area, weapon list id 0x34, idle motion 0x29,
// default lock spread.
void cObjTompsonAda::init(cModel* parent)
{
    if (modelInit(WEP_ARC_PTR(0x6), WEP_ARC_PTR(0x5)) == 0) {
        pLog->err(0, 0, "cObjTompsonAda::init() failed.");
        return;
    }
    AtariFlagsAnd(&atari, 0xFCFF);
    pList->pParent = parent->getPartsPtr(0xA);
    {
        static const Vec p0 = { 0.0f, 0.0f, 0.0f };
        static const Vec p1 = { 500.0f, 0.0f, 0.0f };

        LightInfo.init2(1, 1, &p0, &p1, 1);
    }
    setParent(parent);
    itemId = 0x34;
    motReset[0] = WEP_ARC_PTR(0x29);
    resetMotion();
    setAbility(5.73f, 2.86f, 0.2864f, 0.2864f);
}

// mode == 2 (fire, one round per wep11_r3_fire00): step 0 starts the gun's recoil motion
// (0x27, 0x2A on the last round), the muzzle flash 0x46, the shot SEs, Status_flg[0] bit23 (shot
// noise), a cartridge and the pad vibration; step 1 waits for the player routine.
void cObjTompsonAda::moveFire()
{
    if (r_no_1 == 0) {
        void* mot;

        if (ItemMgr.bulletNum()) {
            mot = WEP_ARC_PTR(0x27);
        } else {
            mot = WEP_ARC_PTR(0x2A);
        }
        MotionSetCore(this, &this->Motion, mot, 0, 0, 0, 0);
        EstSet(this, -1, 0, 0, EFF_WEP12, 0, 0, ESP_CORE_KIND_NONE, this, 0);
        SndCall(2, 0, &pList->world, 0, 0, 0);
        SndCall(2, 0x15, &pos, 0, 0, 0);
        StaFlagOn(pG, STA_PL_FIRE);
        setCartridge();
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 0xA, 1);
        r_no_1 = 1;
    }
}

// mode == 4 (reload): step 0 starts the gun's reload motion of the tune level (0x28/0x2B/
// 0x2C) with the level's SE (2/0x20/0x21); at the level's frame (40/34/28) ItemMgr.reload
// refills the drum.
void cObjTompsonAda::moveReload()
{
    static const f32 reloadEnd[3] = { 40.0f, 34.0f, 28.0f };

    if (r_no_1 == 0) {
        void* mot;
        u16 se;

        switch (pG->weapon_lv_reload) {
        default:
            mot = WEP_ARC_PTR(0x28);
            break;
        case 1:
            mot = WEP_ARC_PTR(0x2B);
            break;
        case 2:
            mot = WEP_ARC_PTR(0x2C);
            break;
        }
        motionSet(mot, 0, 0, 1, 0);
        switch (pG->weapon_lv_reload) {
        default:
            se = 2;
            break;
        case 1:
            se = 0x20;
            break;
        case 2:
            se = 0x21;
            break;
        }
        m_StopSeId = SndCall(2, se, &pList->world, 0, 0, 0);
        r_no_1 = 1;
    } else if (MotionCheckCrossFrame(&Motion, reloadEnd[pG->weapon_lv_reload])) {
        ItemMgr.reload();
    }
}

// Ejects a cartridge: an obj10 shell model (archive 0xA/0xB) from the right hand's ejection port
// offset (-216, -24, 105.9) with a random +-15 spread, gravity 10, 40 frames, landing effect 0x13.
void cObjTompsonAda::setCartridge()
{
    cParts* parts = pPL->getPartsPtr(0xA);
    Vec pos;
    Vec rot;
    Vec spd;
    cObj* obj;

    pos.x = -216.0f;
    pos.y = -24.0f;
    pos.z = 105.9f;
    PSMTXMultVec(parts->mat, &pos, &pos);
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    spd.x = 3.0f;
    spd.y = 60.0f;
    spd.z = 60.0f;
    spd.x += fRand1_1() * 15.0f;
    spd.y += fRand1_1() * 15.0f;
    spd.z += fRand1_1() * 15.0f;
    PSMTXMultVecSR(parts->mat, &spd, &spd);
    obj = SetObj10(WEP_ARC_PTR(0xA), WEP_ARC_PTR(0xB), &pos, &rot, &spd, 10.0f, 50.0f, 0x28, 3);
    if (obj) {
        Obj10SetEst(obj, 0, 0, 0, 0, 0, 0, 0x13, 0, 0);
        obj->type = 1;
    }
}

// The player's motion table with the machine gun (no neck motions 0x39..0x42) and the hands by costume.
void cObjTompsonAda::setMotion(cPlayer* pl)
{
    void* hand;

    switch (pG->pl_costume) {
    case 3:
        hand = WEP_ARC_PTR(0x3B);
        break;
    case 1:
        hand = WEP_ARC_PTR(0x3A);
        break;
    default:
        hand = WEP_ARC_PTR(0x0C);
        break;
    }

    WEP_MOT(pl, 0x00, 0x0D);
    WEP_MOT(pl, 0x02, 0x12);
    WEP_MOT(pl, 0x03, 0x13);
    WEP_MOT(pl, 0x06, 0x16);
    WEP_MOT(pl, 0x07, 0x17);
    WEP_MOT(pl, 0x08, 0x14);
    WEP_MOT(pl, 0x09, 0x15);
    WEP_MOT(pl, 0x0B, 0x18);
    WEP_MOT(pl, 0x0C, 0x19);
    WEP_MOT(pl, 0x0D, 0x0E);
    WEP_MOT(pl, 0x0E, 0x0F);
    WEP_MOT(pl, 0x0F, 0x10);
    WEP_MOT(pl, 0x10, 0x11);
    WEP_MOT(pl, 0x5B, 0x25);
    WEP_MOT(pl, 0x57, 0x26);
    WEP_MOT(pl, 0x52, 0x29);
    NO_MOT(pl, 0x01);
    NO_MOT(pl, 0x5D);
    NO_MOT(pl, 0x5E);
    NO_MOT(pl, 0x39);
    NO_MOT(pl, 0x3A);
    NO_MOT(pl, 0x3D);
    NO_MOT(pl, 0x41);
    NO_MOT(pl, 0x42);
    NO_MOT(pl, 0x3F);
    NO_MOT(pl, 0x40);
    pl->Body->initWepHand((u32) hand);
    pl->setRightHand(1);
    pl->setLeftHand(8);
}

// WeaponInitFunc: the weapon object as Wep->m_pWep with its motions; muzzle-flash effects in the group of wep12.
void Wep49_init(cModel* m)
{
    cPlayer* pl = (cPlayer*) m;
    cObjWep* obj = equipWeapon(pl);

    if (!VALID_PTR(obj)) {
        pLog->err(0, 0, "Wep49_init() wep model init failed.");
    } else {
        pl->Wep->m_pWep = obj;
        obj->setMotion(pl);
        EspDataLoad((u32) WEP_ARC_PTR(0x4), EFF_WEP12, 1);
    }
}

// Creates the cObjTompsonAda (ObjMgr id 0x25) and inits it on the player; NULL when the work is full.
cObjWep* equipWeapon(cPlayer* pl)
{
    cObjWep* obj = (cObjWep*) ObjMgr.createBack(cObjMgr::ID_WEP_TOMPSON);

    if (obj == 0) {
        pLog->err(0, 0, "Wep49_init() cObjWep CREATE FAILED");
        return 0;
    }
    obj->init(pl);
    return obj;
}

// REL entry: registers the weapon init / move routines and the object constructor slot.
extern "C" void _prolog()
{
    WeaponInitFunc = Wep49_init;
    WeaponMoveFunc = PlMachineMove;
    ObjInitFunc[0x25] = ObjTompson_init;
    OSReport("Wep49 tompson prolog Ok\n");
}

// REL exit: frees the object constructor slot.
extern "C" void _epilog()
{
    ObjInitFunc[0x25] = 0;
}

// Target of every unresolved cross-module branch (snmakerel patches them to `bl _unresolved`).
extern "C" void _unresolved()
{
}
