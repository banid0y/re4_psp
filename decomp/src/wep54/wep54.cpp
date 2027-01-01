// wep54 module (PS2 only, Separate Ways): Ada's Blacktail. The routines are wep/pl_handgun.cpp, the same as
// wep04's; the weapon object has one model, its own grip offset, motions and hands.

#include "wep_mod.h"
#include "light.h"
#include "item.h"
#include "motion.h"
#include "esp.h"
#include "snd.h"
#include "pad.h"
#include "rnd.h"

void PlHandgunMove(cPlayer* pl);   // wep/pl_handgun.cpp
cObjWep* equipWeapon(cPlayer* pl);

class cObjXd9 : public cObjWep {
public:
    virtual ~cObjXd9() {}
    virtual void moveFire();
    virtual void moveReload();
    virtual void init(cModel* parent);
    virtual void setMotion(cPlayer* pl);

    void setCartridge();
};

// shotFrame of the object (an extern-linkage const: emitted here, before Wep54_init's strings)
extern const u8 xd9_tbl[4];
const u8 xd9_tbl[4] = { 0xE, 0xC, 0x8, 0x8 };

// WeaponInitFunc: the weapon object as Wep->m_pWep with its motions; muzzle-flash effects in the group of wep04.
void Wep54_init(cModel* m)
{
    cPlayer* pl = (cPlayer*) m;
    cObjWep* obj = equipWeapon(pl);

    if (!VALID_PTR(obj)) {
        pLog->err(0, 0, "Wep54_init() wep model init failed.");
    } else {
        pl->Wep->m_pWep = obj;
        obj->setMotion(pl);
        EspDataLoad((u32) WEP_ARC_PTR(0x4), EFF_WEP04, 1);
    }
}

// Creates the cObjXd9 (ObjMgr id 0x33) and inits it on the player; NULL when the work is full.
cObjWep* equipWeapon(cPlayer* pl)
{
    cObjWep* obj = (cObjWep*) ObjMgr.createBack(cObjMgr::ID_WEP_XD9);

    if (obj == 0) {
        pLog->err(0, 0, "Wep54_init() cObjWep CREATE FAILED");
        return 0;
    }
    obj->init(pl);
    return obj;
}

// ObjInitFunc[0x33]: placement-constructs the class in the work cObjMgr::construct hands over.
void ObjXd9_init(cObj* obj)
{
    new (obj) cObjXd9();
}

// cObjWep::init override: model 0x6, hung on the right hand at (22.5, 0, -5), idle motions 0x34 / 0x39 (empty).
void cObjXd9::init(cModel* parent)
{
    itemId = 0x27;
    if (modelInit(WEP_ARC_PTR(0x6), WEP_ARC_PTR(0x5)) == 0) {
        pLog->err(0, 0, "cObjWep::init() failed.");
        return;
    }
    AtariFlagsAnd(&atari, 0xFCFF);
    pList->pParent = parent->getPartsPtr(0xA);
    pList->pos.x = 22.5f;
    pList->pos.y = 0.0f;
    pList->pos.z = -5.0f;
    {
        static const Vec p0 = { 0.0f, 0.0f, 0.0f };
        static const Vec p1 = { 500.0f, 0.0f, 0.0f };

        LightInfo.init2(1, 1, &p0, &p1, 1);
    }
    setParent(parent);
    motReset[0] = WEP_ARC_PTR(0x34);
    motReset[1] = WEP_ARC_PTR(0x39);
    resetMotion();
    shotFrame[0] = xd9_tbl[0];
    shotFrame[1] = xd9_tbl[1];
    shotFrame[2] = xd9_tbl[2];
    shotFrame[3] = xd9_tbl[3];
    setAbility(5.73f, 2.86f, 0.2864f, 0.2864f);
}

// mode == 2 (fire): step 0 starts the slide motion (0x32 / 0x35 by type, 0x37 / 0x38 on the
// last round), plays the shot SEs, sets Status_flg[0] bit23 (shot noise), muzzle flash 0x38 (type
// 1 for the upgraded model), a cartridge and the pad vibration; the motion's end returns to mode 0.
void cObjXd9::moveFire()
{
    if (r_no_1 == 0) {
        void* m;
        int type;
        int zero;

        if (ItemMgr.bulletNum()) {
            switch (pG->weapon_type) {
            case 0:
            default:
                m = WEP_ARC_PTR(0x32);
                break;
            case 1:
                m = WEP_ARC_PTR(0x35);
                break;
            }
        } else {
            switch (pG->weapon_type) {
            case 0:
            default:
                m = WEP_ARC_PTR(0x37);
                break;
            case 1:
                m = WEP_ARC_PTR(0x38);
                break;
            }
        }
        MotionSetCore(this, &Motion, m, 0, 0, 0, 0);
        SndCall(2, 2, &pos, 0, 0, 0);
        SndCall(2, 4, &pos, 0, 0, 0);
        zero = 0;
        SndCall(2, zero, &pos, 0, 0, 0);
        StaFlagOn(pG, STA_PL_FIRE);
        type = 0;
        if (pG->weapon_type == 1) {
            type = 1;
        }
        EstSet(this, -1, 0, 0, EFF_WEP04, type, 0, ESP_CORE_KIND_PL_WEP, 0, 0);
        setCartridge();
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 0, 1);
        r_no_1 = 1;
    } else if (MotionGetState(this)) {
        r_no_0 = 0;
        r_no_1 = 0;
    }
}

// mode == 4 (reload): step 0 starts the reload motion of the tune level (0x36/0x3C/0x3D, or
// 0x33/0x3A/0x3B from an empty magazine) with the level's SE (0x16/0x20/0x21); at the level's
// frame (32/27/17) ItemMgr.reload refills the magazine. The player routine ends the mode.
void cObjXd9::moveReload()
{
    static const f32 reloadEnd[3] = { 32.0f, 27.0f, 17.0f };

    if (r_no_1 == 0) {
        void* m;
        u16 se;

        if (ItemMgr.bulletNum()) {
            switch (pG->weapon_lv_reload) {
            default:
                m = WEP_ARC_PTR(0x36);
                break;
            case 1:
                m = WEP_ARC_PTR(0x3C);
                break;
            case 2:
                m = WEP_ARC_PTR(0x3D);
                break;
            }
        } else {
            switch (pG->weapon_lv_reload) {
            default:
                m = WEP_ARC_PTR(0x33);
                break;
            case 1:
                m = WEP_ARC_PTR(0x3A);
                break;
            case 2:
                m = WEP_ARC_PTR(0x3B);
                break;
            }
        }
        motionSet(m, 0, 0, 1, 0);
        switch (pG->weapon_lv_reload) {
        default:
            se = 0x16;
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

// Ejects a cartridge: an obj10 shell model (archive 0x8/0x9) from the right hand's ejection port
// offset (-109, -22, 90) with a random +-15 spread, gravity 10, 30 frames, landing effect 0x13.
void cObjXd9::setCartridge()
{
    cParts* parts = pPL->getPartsPtr(0xA);
    Vec pos;
    Vec rot;
    Vec spd;
    cObj* obj;

    pos.x = -109.0f;
    pos.y = -22.0f;
    pos.z = 90.0f;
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
    obj = SetObj10(WEP_ARC_PTR(0x8), WEP_ARC_PTR(0x9), &pos, &rot, &spd, 10.0f, 50.0f, 0x1E, 3);
    if (obj) {
        Obj10SetEst(obj, 0, 0, 0, 0, 0, 0, 0x13, 0, 0);
        obj->type = 1;
    }
}

// The player's motion table with the handgun (no neck motions 0x39..0x42) and the hands by costume.
void cObjXd9::setMotion(cPlayer* pl)
{
    void* hand;

    switch (pG->pl_costume) {
    case 3:
        hand = WEP_ARC_PTR(0x3F);
        break;
    case 1:
        hand = WEP_ARC_PTR(0x3E);
        break;
    default:
        hand = WEP_ARC_PTR(0x0A);
        break;
    }

    WEP_MOT(pl, 0x00, 0x0B);
    WEP_MOT(pl, 0x02, 0x0D);
    WEP_MOT(pl, 0x03, 0x0E);
    WEP_MOT(pl, 0x06, 0x11);
    WEP_MOT(pl, 0x07, 0x12);
    WEP_MOT(pl, 0x08, 0x0F);
    WEP_MOT(pl, 0x09, 0x10);
    WEP_MOT(pl, 0x0B, 0x13);
    WEP_MOT(pl, 0x0C, 0x14);
    WEP_MOT(pl, 0x0D, 0x15);
    WEP_MOT(pl, 0x0E, 0x16);
    WEP_MOT(pl, 0x0F, 0x17);
    WEP_MOT(pl, 0x10, 0x18);
    WEP_MOT(pl, 0x5B, 0x30);
    WEP_MOT(pl, 0x57, 0x31);
    NO_MOT(pl, 0x01);
    NO_MOT(pl, 0x39);
    NO_MOT(pl, 0x3A);
    NO_MOT(pl, 0x3D);
    NO_MOT(pl, 0x41);
    NO_MOT(pl, 0x42);
    NO_MOT(pl, 0x3F);
    NO_MOT(pl, 0x40);
    pl->Body->initWepHand((u32) hand);
    pl->setRightHand(1);
    pl->setLeftHand(4);
}

// REL entry: registers the weapon init / move routines and the object constructor slot.
extern "C" void _prolog()
{
    WeaponInitFunc = Wep54_init;
    WeaponMoveFunc = PlHandgunMove;
    ObjInitFunc[0x33] = ObjXd9_init;
    OSReport("Wep54 XD9 prolog Ok\n");
}

// REL exit: frees the object constructor slot.
extern "C" void _epilog()
{
    ObjInitFunc[0x33] = 0;
    OSReport("Wep54 XD9 epilog Ok\n");
}

// Target of every unresolved cross-module branch (snmakerel patches them to `bl _unresolved`).
extern "C" void _unresolved()
{
}
