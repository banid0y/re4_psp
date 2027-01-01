#ifndef OBJBATTERY_H
#define OBJBATTERY_H

#include "types.h"
#include "vec.h"
#include "obj.h"

// Separate Ways (PSP port): the battleship's guns of rooms r513 / r532 (PS2 cObjBattery, cObjGon; game/st5_ps2.cpp).

class cSat;
class cEmHit;

// PS2 obj + 1008
struct FREE_BATTERY {
    u32 sndId;        // sound stopped when the battery breaks
    cSat* pSat;       // always 0 (nothing sets it on the PS2 either)
    cEmHit* pHit[3];
    u32 type;         // 0 gatling, 1 cannon (SetObjBattery `no`)
    f32 yaw;          // parts 0
    f32 pitch;        // parts 1
    int fireOn;       // gatling: the trigger is held
    int shot;         // one shot this frame
    int fireCnt;      // gatling: one shot every third frame
    int wait;
    int hold;         // gatling: frames left of the trigger hold
};

// PS2 obj + 1008
struct FREE_GON {
    u8 state;
    cSat* pSat[2];
    cSat* pEat[2];
    cObj* pAtObj;     // dummy object the climb / grapple area hangs on
    u32 no;           // 0..3
    u32 moveOn;       // +28 (sw_ObjGonSetWork28)
};

class cObjBattery : public cObj {
public:
    u8 free[OBJ_WORK_SIZE - 0x328];   // 0x328  FREE_BATTERY

    virtual void move();
    virtual ~cObjBattery() {}
};

class cObjGon : public cObj {
public:
    u8 free[OBJ_WORK_SIZE - 0x328];   // 0x328  FREE_GON

    virtual void move();
    virtual ~cObjGon() {}
};

#define BATTERY_WK(o) ((FREE_BATTERY*) ((cObjBattery*) (o))->free)
#define GON_WK(o) ((FREE_GON*) ((cObjGon*) (o))->free)

#endif
