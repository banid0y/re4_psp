#ifndef EM4E_H
#define EM4E_H

#include "types.h"
#include "vec.h"
#include "em.h"
#include "obj.h"
#include "esp.h"

// em4e (PS2 em4e.rel, Separate Ways only): the gun emplacements of the battleship room r513.
// cModel::type 0 = the gatling turret, 1 = the cannon.

// Effect owners of the module's two effect files (archive entries 10 and 11). The PS2 ESP_OWNER enum has
// EFF_EM4E = 53 and EFF_EM4B = 54 between EM3F and WEP00; the GC enum of esp.h has neither (there 53 / 54
// are EFF_WEP01 / EFF_WEP02), so the port has to give them slots of their own.
// ? PS2 owners 53 / 54: until esp.h gets EFF_EM4E / EFF_EM4B these borrow two enemy slots r513 does not load.
#ifndef EM4E_EFF_GATLING
#define EM4E_EFF_GATLING EFF_EM4E   // PS2 EFF_EM4E (53): gatling muzzle / tracer / hit, damage and break effects of type 0
#endif
#ifndef EM4E_EFF_CANNON
#define EM4E_EFF_CANNON EFF_EM4B    // PS2 EFF_EM4B (54): cannon muzzle, shell trail and explosion, effects of type 1
#endif

// Work of the em4e enemy, overlaid on cEm from 0x3E0 (PS2: from cEm + 1232; the offsets in the comments are the
// PS2 ones, relative to the work. The port keeps the order, not the offsets).
struct Em4eWork {
    u8 sndOn;             // PS2 0x000  the barrel spin sound (room SE 36) is playing
    u32 sndId;            // PS2 0x004  its handle
    cEm* pTarget;         // PS2 0x008  getMyTarget() of the frame: the player or the fake model around snipePos
    u32 fireCnt;          // PS2 0x00C  gatling: a burst every third frame
    YARARE_INFO hit[2];   // PS2 0x010 / 0x050  extra hit boxes (YarareAddCube)
    Vec basePos;          // PS2 0x150  position at creation (R1_Wait pulls the model back to it)
    int hpInit;           // PS2 0x164  hp at creation; under half of it the damage effect starts once (then 0)
    u32 motionNo;         // PS2 0x168  setMotionNo: motion data address of the scripted motion, -1 = none
    u32 delay;            // PS2 0x16C  setDelay 1st: attack length in frames (150)
    u32 delay2;           // PS2 0x170  setDelay 2nd: wait before the attack (150)
    cObj* pBomb;          // PS2 0x174  cannon shell in flight (obj08)
    u32 bombSndId;        // PS2 0x178  its flight sound
    u32 bombOn;           // PS2 0x17C  a shell was fired: CannonBomb watches it
    Vec bombPos;          // PS2 0x180  last position of the shell (the explosion point)
    u32 snipeOn;          // PS2 0x190  SetSnipePos got a position: aim at snipePos, not at the player
    // PS2 0x1A0: the fake target model getMyTarget returns; only its pos (PS2 +192 = work 0x260) exists.
    Vec snipePos;         // PS2 0x260
    u32 tracerCnt;        // PS2 0x670  6 .. 0 countdown per burst (written only)
    u32 delaySet;         // PS2 0x674  setDelay was called: the next wait is skipped
    u32 motSeOn;          // PS2 0x678  the scripted motion's sound was started
    u32 snipeTimer;       // PS2 0x67C  SetSnipePos 3rd: frames left of the timed turn
    f32 snipeAddX;        // PS2 0x680  pitch step per frame (computed, not used)
    f32 snipeAddY;        // PS2 0x684  yaw step per frame of the timed turn
    u32 motSeStop;        // PS2 0x690  stop motSndId once flag bit0 comes on
    u32 motSndId;         // PS2 0x694
    u32 gatlingSe;        // PS2 0x698  room SE of a burst: 9, or 13 after setGatlingSound(1)
};

#define EM4E_WK(em) ((Em4eWork*) (((cEm4e*) (em))->free))

// cEm::flag bits the room script drives (PS2 cEm +1196)
#define EM4E_FLAG_ACTIVE 0x01    // attacks and takes damage
#define EM4E_FLAG_NO_DIE 0x10    // hp 0 does not break it: it only goes inactive
#define EM4E_FLAG_SNIPER 0x20    // sniper mode (SniperModeStart / SniperModeEnd)

class cEm4e : public cEm {
public:
    u8 free[0xDE0 - 0x3E0];   // 0x3E0  this class's own work (EM4E_WK); PS2 sizeof(cEm4e) = 3792
    cEm4e() {}
    virtual ~cEm4e();
    virtual void move();

    void setBreak();
    void CannonBomb();
    void setMotionNo(u32 no);
    void setDelay(u32 atk, u32 wait);
    void SniperModeStart(Vec* pos);
    void SniperModeEnd();
    void setTurnRound(Vec* pos);
    void SetSnipePos(Vec* pos, u32 time);
    cEm* getMyTarget();
    void setGatlingSound(int on);
};

void Em4eInit(cEm* em);

// The room module (st5_ps2.h sw_Em4e*) reaches the six methods above through this table: modules cannot call
// each other directly. em4e's _prolog fills it, _epilog clears it; the variable lives in game/st5_ps2.cpp.
struct Em4eFuncs {
    void (*SetSnipePos)(cEm*, Vec*, u32);
    void (*SetDelay)(cEm*, u32, u32);
    void (*SniperModeStart)(cEm*, Vec*);
    void (*SniperModeEnd)(cEm*);
    void (*SetMotionNo)(cEm*, u32);
    void (*SetGatlingSound)(cEm*, int);
    void (*setBreak)(cEm*);
};
extern Em4eFuncs sw_em4e_funcs;

#endif
