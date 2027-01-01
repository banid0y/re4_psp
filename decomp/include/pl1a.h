#ifndef PL1A_H
#define PL1A_H

// pl1a module (PS2 only, pl_subleon.cpp of pl1a.rel): Leon as an NPC, enemy id 2 while the player is Ada
// (room 510). The same machines as Luis (pl14.h): a routine machine (cRoutineLeon), an action machine
// (cActionLeon) and an analysis (cAnalysisLeon).

#include "types.h"
#include "model.h"
#include "em.h"
#include "player.h"
#include "pl_npc.h"
#include "obj.h"

class cSubSubLeon;

// Target analysis (PS2 cSubSubLeon + 1700).
class cAnalysisLeon {
public:
    cSubSubLeon* owner;   // PS2 +0
    int iem;              // +4   PSP: the EmMgr index the scan is at (the PS2 scans in RouteCk: pEm10Rck)
    f32 plDist;           // +8   never changed
    int time;             // +12  frames
    cEm* pEmNear;         // +20  nearest target
    f32 pEmNearDist;      // +24  its squared distance
    u8 status;            // +28  bit 0 cleared by damageCheck, never read

    void init(cSubSubLeon* o);
    void move();
};

// Routine machine (+1280): owner->r_no_0 is the routine number, r_no_1 its step.
class cRoutineLeon {
public:
    enum TYPE {
        R_FOOTWORK = 0,
        R_DAMAGE = 1,
        R_DIE = 2,
        R_EVENT = 3,
        R_FUNC = 4,        // the scenario's function (SetSubDamage)
        R_WALK = 5,
        R_RUN = 6,
        R_TURN180 = 7,
        R_WEP_READY = 8,
        R_WEP_SET = 9,
        R_WEP_FIRE = 10,
        R_WEP_DOWN = 11,
        R_MAX = 12,
    };

    cSubSubLeon* owner;   // +0
    cMot3 mot3;           // +16   aim up / level / down
    f32 rate;             // +288  mot3 rate (aim elevation)
    int intLevel;         // +296  priority of the running routine
    u8 intStack[3];       // +300  routine interrupted per priority
    u32 flag;             // +304  bit 0: the routine ended
    u8 shotCnt;           // +308  stays 0
    s8 burst;             // +309  shots left in the burst
    int work[2];          // +312  [0] the damage motion
    f32 dist;             // +328  walk / run: arrival distance
    Vec pos;              // +352  walk / run target
    cEm* pTarget;         // +368  enemy aimed at
    int m_ShootDown;      // +372  targets shot down

    void init(cSubSubLeon* o);
    int move();
    int set(int no);
    void end();
    int eor();
    void shot();

private:
    void moveFootwork();
    void moveDamage();
    void moveDie();
    void moveEvent();
    void moveWalk();
    void moveRun();
    void moveTurn180();
    void moveWepReady();
    void moveWepSet();
    void moveWepFire();
    void moveWepDown();
    static void (cRoutineLeon::*move_tbl[R_MAX])();
};

// Action machine (+1664).
class cActionLeon {
public:
    enum TYPE {
        A_WAIT = 0,
        A_ATTACK = 1,
        A_GO2F = 2,
        A_DAMAGE = 3,
        A_FUNC = 4,
    };

    cSubSubLeon* owner;   // +0
    int type;             // +4
    int rno0;             // +8   the mode move() runs
    u8 rno1;              // +12
    u8 rno2;              // +13
    u8 rno3;              // +14
    int timer;            // +16
    u8 status;            // +32  never read

    void init(cSubSubLeon* o);
    void move(cAnalysisLeon* an, cRoutineLeon* rt);
    void set(int mode);

private:
    void moveAttack(cAnalysisLeon* an, cRoutineLeon* rt);
    void moveGo2F(cAnalysisLeon* an, cRoutineLeon* rt);
};

// PSP: a cSubChar, where the PS2's class is a plain cEm: pSUB is used as a cSubChar by the common code (virtual
// calls and fields past the end of a cEm class). pEm, m_Yarare and m_MotTbl2[0] (the SetSubDamage function, PS2
// +1732) are the cSubChar members; the status byte (PS2 +1740) is the first byte of m_MotBase, where
// SetSubDamage and room 510 look for it (nothing runs that cMotBase here).
class cSubSubLeon : public cSubChar {
public:
    enum STAT {
        F_DAMAGED = 1,     // a hit this frame
        F_2F = 4,          // reached the upper spot (room 510 waits for it)
        F_NECK_SET = 8,
        F_KARAMI = 0x40,   // damage routine of an enemy (SetSubDamage)
    };

    cRoutineLeon routine;     // PS2 +1280
    cActionLeon action;       // +1664
    cAnalysisLeon analysis;   // +1700
    cObj* pWep;               // +1736
    int thankCtr;             // +1744
    u16 m_LeonHp;             // +2408
    u8 m_PlAtack;             // +2410
    u8 m_okTime;              // +2411
    int thinkCnt;             // +2424  frames
    f32 neckY;                // +2428

    cSubSubLeon();
    virtual ~cSubSubLeon();
    virtual void beginEvent(u32 flag) {}
    virtual void endEvent(u32 flag) {}
    virtual void move();
    virtual void modelSet();
    virtual void setFace(int type);
    virtual void setHand(int no) {}
    virtual void initCloth() {}
    virtual void moveCloth() {}

    u8& stat() { return *(u8*) &m_MotBase; }
    void init();
    void equipWeapon();
    void endDamage();

private:
    void think();
    int damageCheck();
    void seqSeCtrl();
    void moveEye();
    void neckSet(f32 ang, f32 limit);
    void neckMove();
};

#endif
