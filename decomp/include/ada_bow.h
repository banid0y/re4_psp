#ifndef ADA_BOW_H
#define ADA_BOW_H

#include "wep_mod.h"

// Ada's bowgun (wep50 module, PS2 only): the bolt in her hand and the bowgun, whose routines
// (wep50/pl_adabow.cpp) show / hide the bolt models.
class cObjAdaAllow : public cObjWep {
private:
    virtual void moveFire();
public:
    virtual void init(cModel* pMod);
    virtual void setMotion(cPlayer* pEm);
};

class cObjAdaBow : public cObjWep {
public:
    cObjWep* pAllow;      // the bolt shown in the hand (cObjAdaAllow, ObjMgr id 0x10)

private:
    virtual void moveFire();
    virtual void moveReload();
    virtual void moveDown();
public:
    virtual void init(cModel* pMod);
    virtual void setMotion(cPlayer* pEm);
    virtual void interrupt();

    void setDispAllow(int on);   // scale the nocked bolt (parts 3) to 1 / 0
    void setAllow();             // shoot: SetMine bolt (type 3, explosive) from the muzzle
    void resetBolt();            // idle pose and nocked bolt by the bolts left
};

#define WEP_RELOAD_FLAG(pl) ((pl)->Wep->m_Flag |= 1)

#endif
