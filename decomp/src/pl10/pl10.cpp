// pl10 module (PS2 pl10.rel): enemy id 2 for a player other than Ada: cSubLeon, a cSubChar whose modelSet,
// setHand and equipWeapon are empty on the PS2 (an unfinished Leon partner; no room creates him).

#include "atari.h"
#include "light.h"
#include "pl_mod.h"
#include "pl_cloth.h"

class cSubLeon : public cSubChar {
public:
    virtual void move();
    virtual void modelSet() {}
    virtual void setHand(int no) {}
    virtual void initCloth() { PlClothSetLeon(this, &leonHair, &leonJacket, &leonHolster); }
    virtual void moveCloth() { PlClothMoveLeon(this, &leonHair, &leonJacket, &leonHolster); }
};

// PSP: without a model (always, see modelSet) the cSubChar routines read null parts.
void cSubLeon::move()
{
    if (pList) {
        cSubChar::move();
    }
}

// EmInitFunc (1A0).
static void Pl10Init(cEm* em)
{
    cSubLeon* sub = new (em) cSubLeon();

    sub->modelSet();
    if (sub->pList) {   // PSP
        sub->init();
    }
    StaFlagOff(pG, STA_CRITICAL);
}

// 250
extern "C" void _prolog()
{
    EmInitFunc = Pl10Init;
}

extern "C" void _epilog()
{
}

extern "C" void _unresolved()
{
}
