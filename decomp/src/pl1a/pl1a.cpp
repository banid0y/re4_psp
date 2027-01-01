// pl1a module (PS2 pl1a.rel, pl_subleon.cpp): Leon as an NPC (enemy id 2 while the player is Ada). Room 510
// creates him: he shoots at the Ganados for 600 frames, then runs up to the spot where the room keeps him.
// See pl1a.h; Luis (pl14.cpp) is the twin. Comments give the PS2 module addresses.

#include "math_sub.h"
#include "atari.h"
#include "atari_init.h"
#include "light.h"
#include "pl1a.h"
#include "pl_sub.h"
#include "pl_wep.h"
#include "pl_mod.h"
#include "global.h"
#include "motion.h"
#include "esp.h"
#include "est.h"
#include "em_sub.h"
#include "emhit.h"
#include "at_mod.h"
#include "dmg.h"
#include "route_ck.h"
#include "snd.h"
#include "rnd.h"
#include "db_log.h"
#include "wep_mod.h"

// Slots of the PS2 archive em/pl1a.dat.
#define OARC(no) PL_ARC_PTR(owner->subArc, no)

typedef char pl1a_size_check[sizeof(cSubSubLeon) <= EM_WORK_SIZE ? 1 : -1];

static const Vec lightZero = { 0.0f, 0.0f, 0.0f };       // 7C20
static const Vec lightBody = { 1000.0f, 1000.0f, 0.0f }; // 7C30
static const Vec lightWep = { 500.0f, 0.0f, 0.0f };      // 7E20
static const Vec upPos = { 53360.0f, 3500.0f, 10540.0f };     // 7C40, 7DE8
static const Vec stairPos = { 59750.0f, 1563.0f, 10540.0f };  // 7DD8

static int leonEyeTimer;   // 8580
static int leonBlink;      // 6960  frames to the next eye shift
static cDelayF leonEye;    // 8588  eye yaw: current, target, delay

static inline void RoutineSet(cSubSubLeon* o, int r0)
{
    o->r_no_0 = r0;
    o->r_no_1 = 0;
    o->r_no_2 = 0;
    o->r_no_3 = 0;
}

// May Leon shoot `em`? Alive, a real enemy, lockable, no effect collision between them (2690).
static int isTarget(cEm* leon, cEm* em)
{
    if (!VALID_PTR(em) || !em->isAlive() || em->hp <= 0 || em->id < 0x10 || em->checkStatus(EM_STATUS_LOCKOFF)) {
        return 0;
    }
    if (em->pList == 0 || leon->pList == 0) {   // PSP
        return 0;
    }
    return EatMgr.lineBlocked(&leon->pList->world, &em->pList->world, 0, 0x400000) ? 0 : 1;
}

// EmInitFunc (1A0).
static void SubLeonInit(cEm* em)
{
    cSubSubLeon* leon = new (em) cSubSubLeon();

    leon->modelSet();
    if (leon->pList == 0) {   // PSP: no archive, no model: he stays idle (move)
        return;
    }
    leon->init();
    leon->equipWeapon();
}

// 1E0
cSubSubLeon::cSubSubLeon()
{
    routine.init(this);
    action.status = 0;
    action.init(this);
    analysis.status = 0;
    analysis.init(this);
    stat() = 0;
    m_MotTbl2[0] = 0;
    pWep = 0;
    thankCtr = 0;
    thinkCnt = 0;
    neckY = 0.0f;
    pFsdTbl = pl_fs_tbl;
    leonEye.reset(0.0f);
    leonEye.setDelay(0.4f);
    pSUB = this;
}

// 2A0
cSubSubLeon::~cSubSubLeon()
{
    if (pWep) {
        ObjMgr.destroy(pWep);
        pWep = 0;
    }
    pSUB = 0;
}

// Light area, collision cylinder, lock-on point, hp 1200, the hit boxes and the idle motion (310).
void cSubSubLeon::init()
{
    setTevScaleGroup(1);
    LightInfo.init2(0, 1, &lightZero, &lightBody, 0x40);
    atari.init(0.0f, -200.0f, 0.0f, 300.0f, 200.0f, 400.0f, 900.0f, 1, 0x1000, 10);
    pEm->setTarget(4, 0.0f, 0.0f, 0.0f);
    setStatus(EM_STATUS_LOCKOFF);
    m_PlAtack = 5;
    be_flag |= 0x2000000;
    hp = hp_max = 1200;
    m_LeonHp = pG->pl_life;
    m_okTime = 0;
    thankCtr = 0;
    thinkCnt = 0;
    set = 0;
    YarareInit(this, 0.0f, -30.0f, 0.0f, 150.0f, 100.0f, 2, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[0], 0.0f, 0.0f, 0.0f, 170.0f, 120.0f, 3, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[1], -20.0f, -300.0f, 0.0f, 120.0f, 300.0f, 19, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[2], 20.0f, -300.0f, 0.0f, 120.0f, 300.0f, 23, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[3], 0.0f, 0.0f, 20.0f, 140.0f, 65.0f, 5, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[4], -20.0f, -400.0f, 0.0f, 150.0f, 400.0f, 20, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[5], 20.0f, -400.0f, 0.0f, 150.0f, 400.0f, 24, YAT_FLAG_ON);
    YarareAdd(this, &m_Yarare[6], -350.0f, 0.0f, 0.0f, 100.0f, 350.0f, 9, YAT_FLAG_ON | YAT_FLAG_X_AXIS);
    YarareAdd(this, &m_Yarare[7], 0.0f, 0.0f, 0.0f, 100.0f, 350.0f, 15, YAT_FLAG_ON | YAT_FLAG_X_AXIS);
    YarareAdd(this, &m_Yarare[8], -180.0f, 0.0f, 0.0f, 120.0f, 180.0f, 8, YAT_FLAG_ON | YAT_FLAG_X_AXIS);
    YarareAdd(this, &m_Yarare[9], 0.0f, 0.0f, 0.0f, 120.0f, 180.0f, 14, YAT_FLAG_ON | YAT_FLAG_X_AXIS);
    MotionSetCore(pEm, &pEm->Motion, SUB_ARC(this, 16), 0, 0, 5, 0);
    motionMove();
}

// The body (4, textures 5) and three more parts (690).
void cSubSubLeon::modelSet()
{
    cModelInfo* info;

    if (subArc == 0) {   // PSP
        pLog->err(0, 0, "cSubSubLeon::modelSet() no archive.");
        return;
    }
    if (modelInit(SUB_ARC(this, 4), SUB_ARC(this, 5)) == 0) {
        pLog->err(0, 0, "cSubSubLeon::modelSet() failed.");
        return;
    }
    info = ModInfoMgr.create(SUB_ARC(this, 7), SUB_ARC(this, 6));
    if (info) {
        addModel(info);
    }
    info = ModInfoMgr.create(SUB_ARC(this, 8), SUB_ARC(this, 10));
    if (info) {
        addModel(info);
    }
    info = ModInfoMgr.create(SUB_ARC(this, 9), SUB_ARC(this, 10));
    if (info) {
        addModel(info);
    }
}

// The PS2's setFace is empty (768). PSP: EndSubDamage reaches the partner's endDamage through
// cSubChar::endDamage, which is setFace(0); on the PS2 endDamage is a virtual of this class.
void cSubSubLeon::setFace(int type)
{
    if (type == 0 && r_no_0 == cRoutineLeon::R_FUNC) {
        endDamage();
    }
}

// 770
void cSubSubLeon::move()
{
    if (pList == 0) {   // PSP
        return;
    }
    StaFlagOff(pG, STA_TAKEAWAY);
    StaFlagOff(pG, STA_SUB_CATCHED);
    if (r_no_0 == cRoutineLeon::R_FUNC) {
        stat() |= F_KARAMI;   // PSP: SetSubDamage does it on the PS2
    }
    damageCheck();
    analysis.move();
    think();
    action.move(&analysis, &routine);
    routine.move();
    moveEye();
    neckMove();
    partsWorldCalc();
    EmAtCheck(this);
    SatMgr.check(this, 0);
    atari.move();
    PartsWorldPosCalc(this);
    seqSeCtrl();
}

// The action of the frame: the damage first; attack for 600 frames, then up to the spot (once), then attack (858).
void cSubSubLeon::think()
{
    thinkCnt++;
    if (action.type == cActionLeon::A_DAMAGE || action.type == cActionLeon::A_FUNC) {
        return;
    }
    if (stat() & F_DAMAGED) {
        if (r_no_0 == cRoutineLeon::R_FUNC) {
            action.set(cActionLeon::A_FUNC);
        } else {
            action.set(cActionLeon::A_DAMAGE);
        }
        stat() &= ~F_DAMAGED;
        return;
    }
    if (thinkCnt >= 600 && !(stat() & F_2F)) {
        action.set(cActionLeon::A_GO2F);
        if (GetDistance((Vec*) &upPos, &pos) < 1000000.0f) {
            stat() |= F_2F;
            action.set(cActionLeon::A_ATTACK);
        }
    } else if (analysis.pEmNear) {
        action.set(cActionLeon::A_ATTACK);
    }
}

void (cRoutineLeon::*cRoutineLeon::move_tbl[R_MAX])() = {   // 6900
    &cRoutineLeon::moveFootwork,
    &cRoutineLeon::moveDamage,
    &cRoutineLeon::moveDie,
    &cRoutineLeon::moveEvent,
    0,
    &cRoutineLeon::moveWalk,
    &cRoutineLeon::moveRun,
    &cRoutineLeon::moveTurn180,
    &cRoutineLeon::moveWepReady,
    &cRoutineLeon::moveWepSet,
    &cRoutineLeon::moveWepFire,
    &cRoutineLeon::moveWepDown,
};

// 978
void cRoutineLeon::init(cSubSubLeon* o)
{
    owner = o;
    RoutineSet(o, 0);
    intStack[2] = 0xFF;
    intStack[1] = 0xFF;
    intStack[0] = 0xFF;
    shotCnt = 0;
    // PSP: the PS2 relies on the cleared work for these
    rate = 0.0f;
    intLevel = 0;
    flag = 0;
    burst = 0;
    work[0] = work[1] = 0;
    dist = 0.0f;
    pos = lightZero;
    pTarget = 0;
    m_ShootDown = 0;
    set(R_FOOTWORK);
}

// 9C0
int cRoutineLeon::move()
{
    if (owner->r_no_0 == R_FUNC) {
        if (owner->m_MotTbl2[0]) {
            // the function takes the partner (PS2); SetSubDamage's type has no argument
            ((void (*)(cEm*)) owner->m_MotTbl2[0])(owner);
        }
        return 1;
    }
    if (owner->r_no_0 >= R_MAX) {
        return 0;
    }
    (this->*move_tbl[owner->r_no_0])();
    return 1;
}

// A48
void cRoutineLeon::moveFootwork()
{
    if (owner->r_no_1 == 0) {
        owner->motionSet(OARC(16), 5, 0, 5, 0);
        owner->r_no_1 = 1;
    }
    owner->motionMove();
}

// The damage motion of work[0] (AB0): 0..5 flinches, 6 / 7 knock-downs that stay down, 8 the grenade blast and
// the get-up.
void cRoutineLeon::moveDamage()
{
    void* mot = 0;

    switch (owner->r_no_1) {
    case 0:
        switch (work[0]) {
        case 0: mot = OARC(33); owner->r_no_1 = 1; break;
        case 1: mot = OARC(34); owner->r_no_1 = 1; break;
        case 2: mot = OARC(35); owner->r_no_1 = 1; break;
        case 3: mot = OARC(36); owner->r_no_1 = 1; break;
        case 4: mot = OARC(37); owner->r_no_1 = 1; break;
        case 5: mot = OARC(38); owner->r_no_1 = 1; break;
        case 6: mot = OARC(39); owner->r_no_1 = 10; break;
        case 7: mot = OARC(41); owner->r_no_1 = 10; break;
        case 8: mot = OARC(43); owner->r_no_1 = 20; break;
        }
        if (mot) {   // PSP: the PS2 sets a null motion for another work[0]
            MotionSetCore(owner, &owner->Motion, mot, 0, 3, 1, 0);
        }
        SndCall(8, 5, &owner->pList->world, owner->id, 0, 0);
    case 1:
        if (owner->motionMove()) {
            owner->dmg.clear();
            owner->r_no_1 = 50;
        }
        break;
    case 10:
        MotionMove(owner, 0);
        break;
    case 20:
        if (MotionMove(owner, 0)) {
            owner->r_no_1 = 21;
        }
        break;
    case 21:
        MotionSetCore(owner, &owner->Motion, OARC(42), 0, 3, 1, 0);
        owner->r_no_1 = 22;
    case 22:
        if (MotionMove(owner, 0)) {
            owner->dmg.clear();
            owner->r_no_1 = 50;
        }
        break;
    case 50:
        owner->r_no_1 = 51;
        break;
    case 51:
        end();
        break;
    }
}

// D08
void cRoutineLeon::moveDie()
{
    switch (owner->r_no_1) {
    case 0:
        MotionSetCore(owner, &owner->Motion, OARC(39), OARC(40), 5, 1, 0);
        SndCall(1, 5, &owner->getPartsPtr(4)->world, owner->id, 0, 0);
        owner->dmg.m_Timer |= 0x80;
        owner->atari.m_parts_no = 4;
        owner->r_no_1 = 1;
        break;
    case 1:
        if (owner->motionMove()) {
            owner->r_no_1 = 2;
        }
        break;
    case 2:
        owner->motionMove();
        break;
    }
}

// E10
void cRoutineLeon::moveEvent()
{
}

// Walk along the route to `pos`, ends within `dist` (E18).
void cRoutineLeon::moveWalk()
{
    Vec out;

    RouteCkToPos(owner, &pos, &out, 0, 0);
    if (owner->r_no_1 == 0) {
        owner->motionSet(OARC(21), 5, 0, 5, 0);
        owner->r_no_1 = 1;
    }
    owner->ang.y += Muku(&owner->pos, &out, owner->ang.y, 0.2094395f);
    owner->motionMove();
    if (GetDistance(&owner->pos, &pos) < dist * dist) {
        end();
    }
}

// Run (EF8): ends there on the last leg of the route only.
void cRoutineLeon::moveRun()
{
    Vec out;
    int last;

    last = RouteCkToPos(owner, &pos, &out, 0, 0);
    if (owner->r_no_1 == 0) {
        owner->motionSet(OARC(23), 5, 0, 5, 0);
        owner->r_no_1 = 1;
    }
    owner->ang.y += Muku(&owner->pos, &out, owner->ang.y, 0.2094395f);
    owner->motionMove();
    if (GetDistance(&owner->pos, &pos) < dist * dist && last == 1) {
        end();
    }
}

// Draw the gun while turning to the target, then aim (FF0).
void cRoutineLeon::moveWepReady()
{
    switch (owner->r_no_1) {
    case 0:
        owner->motionSet(OARC(27), 10, 0, 1, 0);
        owner->r_no_1 = 1;
    case 1:
        if (pTarget) {
            owner->ang.y += Muku(&owner->pos, &pTarget->pos, owner->ang.y, 0.448799f);
        }
        if (owner->motionMove()) {
            end();
            set(R_WEP_SET);
        }
        break;
    }
}

// Aim at the target (10C0). Without one the PS2 goes to routine 12, which does not exist: he holds the pose
// until the action machine sets another one.
void cRoutineLeon::moveWepSet()
{
    Vec d;

    switch (owner->r_no_1) {
    case 0:
        mot3.set(owner, OARC(28), OARC(31), OARC(32), 0, 3, 0, 4, 0);
        if (VALID_PTR(pTarget) && VALID_PTR(pTarget->pList)) {
            PSVECSubtract(&pTarget->pList->world, &owner->pList->world, &d);
            rate = VecElevation(&d);
        } else {
            owner->motionMove();
            RoutineSet(owner, R_MAX);
            break;
        }
        owner->r_no_1 = 1;
        end();
    case 1:
        mot3.move(rate);
        if (VALID_PTR(pTarget)) {
            owner->ang.y += Muku(&owner->pos, &pTarget->pos, owner->ang.y, 0.2094395f);
        }
        break;
    }
    owner->motionMove();
}

// Aim, then a burst of 3..5 shots, one each time the motion has reached frame 3, then lower the gun (1238).
void cRoutineLeon::moveWepFire()
{
    Vec d;
    f32 a;

    switch (owner->r_no_1) {
    case 0:
        if (pTarget == 0 || pTarget->pList == 0) {   // PSP: pList
            end();
            break;
        }
        PSVECSubtract(&pTarget->pList->world, &owner->pList->world, &d);
        rate = VecElevation(&d);
        mot3.set(owner, OARC(28), OARC(31), OARC(32), 0, 3, 0, 4, 0);
        owner->r_no_1 = 1;
    case 1:
        mot3.move(rate);
        if (pTarget == 0) {
            end();
            break;
        }
        a = Muku(&owner->pos, &pTarget->pos, owner->ang.y, 0.3926991f);
        owner->ang.y += a;
        owner->motionMove();
        if (fabsf(a) < 0.1963495f) {
            owner->r_no_1 = 2;
        }
        break;
    case 2:
        if (!isTarget(owner, pTarget)) {
            if (pTarget && pTarget->hp <= 0) {
                m_ShootDown++;
            }
            pTarget = 0;
            owner->motionMove();
            RoutineSet(owner, R_WEP_DOWN);
            break;
        }
        mot3.set(owner, OARC(50), OARC(51), OARC(52), 0, 3, 0, 4, 0);
        shot();
        burst = Rnd() % 3 + 3;
        owner->r_no_1 = 3;
    case 3:
        if (shotCnt) {
            mot3.move(rate);
        }
        owner->motionMove();
        if (owner->Motion.Seq_frame >= 3.0f) {
            mot3.set(owner, OARC(50), OARC(51), OARC(52), 0, 3, 0, 4, 0);
            shot();
            burst--;
        }
        if (burst <= 0) {
            owner->r_no_1 = 4;
        }
        break;
    case 4:
        if (shotCnt) {
            mot3.move(rate);
        }
        if (owner->motionMove()) {
            RoutineSet(owner, R_WEP_DOWN);
        }
        break;
    }
}

// 1548
void cRoutineLeon::moveWepDown()
{
    switch (owner->r_no_1) {
    case 0:
        owner->motionSet(OARC(53), 10, 0, 1, 0);
        owner->r_no_1 = 1;
    case 1:
        if (owner->motionMove()) {
            end();
        }
        break;
    }
}

// 15D8
void cRoutineLeon::moveTurn180()
{
    if (owner->r_no_1 == 0) {
        owner->motionSet(OARC(25), 5, 0, 5, 0);
        owner->r_no_1 = 1;
    }
    if (owner->motionMove()) {
        end();
    }
}

// Starts routine `no` unless one of a higher priority runs (1650).
int cRoutineLeon::set(int no)
{
    int level;

    switch (no) {
    case R_DAMAGE:
        level = 2;
        break;
    case R_WEP_FIRE:
        level = 1;
        break;
    case R_FOOTWORK:
    case R_WALK:
    case R_RUN:
    case R_TURN180:
    case R_WEP_READY:
    case R_WEP_SET:
    case R_WEP_DOWN:
        level = 0;
        break;
    default:
        return 0;
    }
    if (intLevel < level) {
        intStack[intLevel] = owner->r_no_0;
        intLevel = level;
    } else if (intLevel != level) {
        return 0;
    }
    RoutineSet(owner, no);
    flag &= ~1;
    return 1;
}

// 1700
void cRoutineLeon::end()
{
    intLevel = 0;
    flag |= 1;
}

// 1718
int cRoutineLeon::eor()
{
    return flag & 1;
}

// 1728
void cActionLeon::init(cSubSubLeon* o)
{
    rno3 = 0;
    rno2 = 0;
    rno1 = 0;
    timer = 0;
    owner = o;
    rno0 = A_ATTACK;
    type = A_ATTACK;
}

// 1748
void cActionLeon::move(cAnalysisLeon* an, cRoutineLeon* rt)
{
    switch (rno0) {
    case A_WAIT:
        if (rno1 == 0) {
            rt->set(cRoutineLeon::R_FOOTWORK);
            rno1 = 1;
        }
        break;
    case A_ATTACK:
        moveAttack(an, rt);
        break;
    case A_GO2F:
        moveGo2F(an, rt);
        break;
    case A_DAMAGE:
        if (rno1 == 0) {
            rt->set(cRoutineLeon::R_DAMAGE);
            rno1 = 1;
        } else if (rt->eor()) {
            type = A_ATTACK;
            set(A_WAIT);
        }
        break;
    case A_FUNC:
        break;
    }
}

// Draw, aim 0..19 frames, fire, aim again at the next target; lower the gun without one (1810).
void cActionLeon::moveAttack(cAnalysisLeon* an, cRoutineLeon* rt)
{
    switch (rno1) {
    case 0:
        if (an->pEmNear) {
            rt->set(cRoutineLeon::R_WEP_READY);
            rt->pTarget = an->pEmNear;
            rno1 = 1;
        } else if (owner->r_no_0 != 0) {
            rt->set(cRoutineLeon::R_FOOTWORK);
        }
        break;
    case 1:
        if (rt->eor()) {
            rno1 = 2;
        }
        break;
    case 2:
        rt->set(cRoutineLeon::R_WEP_SET);
        timer = (u8) (Rnd() % 20);
        rno1 = 3;
        break;
    case 3:
        if (timer) {
            timer--;
        } else if (an->pEmNear) {
            rt->set(cRoutineLeon::R_WEP_FIRE);
            rt->pTarget = an->pEmNear;
            rno1 = 4;
        } else {
            rt->pTarget = 0;
        }
        break;
    case 4:
        if (!rt->eor()) {
            break;
        }
        if (an->pEmNear) {
            if (an->pEmNear != rt->pTarget && an->pEmNearDist < 2000.0f) {
                rt->pTarget = an->pEmNear;
            }
            if (!(rt->pTarget && rt->pTarget->isAlive() && rt->pTarget->hp > 0)) {
                rt->pTarget = an->pEmNear;
            }
            rno1 = 3;
            timer = (u8) (Rnd() % 20);
        } else {
            rt->pTarget = 0;
            rt->set(cRoutineLeon::R_WEP_DOWN);
            rno1 = 5;
        }
        break;
    case 5:
        if (rt->eor()) {
            rno1 = 0;
        }
        break;
    }
}

// Run to the foot of the stairs, then the upper spot (1A28). The run routine goes on with the new target.
void cActionLeon::moveGo2F(cAnalysisLeon* an, cRoutineLeon* rt)
{
    switch (rno1) {
    case 0:
        if (rt->set(cRoutineLeon::R_RUN)) {
            rt->pos = stairPos;
            rt->dist = 1000.0f;
            rno1 = 1;
        }
        break;
    case 1:
        if (rt->eor()) {
            rt->pos = upPos;
            rno1 = 2;
        }
        break;
    case 2:
        rt->eor();
        break;
    }
}

// Mode 4 always; nothing else while in damage (3) (1B28).
void cActionLeon::set(int mode)
{
    if (mode != A_FUNC && (type == A_DAMAGE || mode == type)) {
        return;
    }
    type = mode;
    rno0 = mode;
    rno3 = 0;
    rno2 = 0;
    rno1 = 0;
}

// 1B78
void cAnalysisLeon::init(cSubSubLeon* o)
{
    owner = o;
    pEmNear = 0;
    pEmNearDist = 0.0f;
    iem = 0;
    time = 0;
    plDist = 1000000.0f;
}

// Keeps the nearest target (1BA0). The PS2 tests pEm10Rck, the enemy whose turn it is in RouteCk (one alive
// enemy per frame, in array order); our RouteCk has no such turn, so the scan is here.
void cAnalysisLeon::move()
{
    cEm* found = 0;
    u32 num = EmMgr.getArrayNum();
    u32 i;
    f32 d;

    time++;
    if (pEmNear && !isTarget(owner, pEmNear)) {
        pEmNear = 0;
    }
    for (i = 0; i < num; i++) {
        cEm* em;

        iem = (iem + 1) % num;
        em = EmMgr.fastAt(iem);
        if (em && em->isAlive() && em->id >= 0x10) {
            found = em;
            break;
        }
    }
    if (found == 0 || !isTarget(owner, found)) {
        return;
    }
    d = GetDistance(&owner->pos, &found->pos);
    if (pEmNear == 0 || d < GetDistance(&owner->pos, &pEmNear->pos)) {
        pEmNear = found;
        pEmNearDist = d;
    }
}

// One shot (1C60): weapon 3 from 1.6 m above, 0.5 m ahead of him to the lock-on parts of the target, his own hp 0
// for the call (not in the target list); the muzzle flash of the room's effects on the gun, the sound.
void cRoutineLeon::shot()
{
    Vec p;
    Vec t;
    cParts* parts;
    s16 hp;

    if (pTarget == 0) {
        return;
    }
    parts = pTarget->getPartsPtr(pTarget->lockParts);
    if (parts == 0) {   // PSP
        return;
    }
    p.x = 0.0f;
    p.y = 1600.0f;
    p.z = 500.0f;
    PSMTXMultVecSR(owner->mat, &p, &p);
    PSVECAdd(&p, &owner->pos, &p);
    t = parts->world;
    hp = owner->hp;
    owner->hp = 0;
    PlWepHitCheck2(0, &p, &t, 3, 0, 6000.0f);
    owner->hp = hp;
    if (owner->pWep) {   // PSP
        EstSet(owner->pWep, -1, 0, 0, EFF_ROOM, 1, 0, ESP_CORE_KIND_PL_WEP, 0, 0);
    }
    SndCall(8, 0, &owner->pList->world, owner->id, 0, 0);
}

// The motion's key sound (1DB0).
void cSubSubLeon::seqSeCtrl()
{
    u32 se;
    int parts = 0;
    u16 blk = 5;

    if (Motion.Seq_old.Se == 0) {
        return;
    }
    se = Motion.Seq_old.Se - 1;
    switch (se) {
    case 0:
    case 2:
        parts = 20;
        se += 7;
        break;
    case 1:
    case 3:
        parts = 24;
        se += 7;
        break;
    case 4:
    case 5:
        se += 7;
        break;
    default:
        blk = 8;
        break;
    }
    SndCall(blk, (u16) se, &getPartsPtr(parts)->world, id, 0, 0);
    Motion.Seq_old.Se = 0;
}

// The reaction to this frame's damage (1E68). His hp is never reduced.
int cSubSubLeon::damageCheck()
{
    if (r_no_0 == cRoutineLeon::R_FUNC && r_no_1 == 0) {
        action.set(cActionLeon::A_FUNC);
        return 1;
    }
    if (!dmg.isDamage() && (s16) pG->pl_life > 0 && DmgMgr.hitCheck(&getPartsPtr(0)->world, 0) == 1) {
        routine.work[0] = 3;
    } else {
        if (dmg.m_Flag == 0) {
            return 0;
        }
        analysis.status &= ~1;
        routine.work[1] = 0;
        switch (dmg.m_Wep) {
        case 0x17:
            dmg.m_Flag = 0;
            return 0;
        case 0x13:
            routine.work[0] = 8;
            break;
        case 0x18:
            routine.work[0] = 2;
            break;
        default:
            routine.pTarget = pPL;
            dmg.m_Timer = 1;
            routine.work[0] = Front_check(this, &dmg.m_PosFrom, 1.570796f) ? 2 : 3;
            SndCall(8, 0x13, &pEm->pList->world, pEm->id, 0, 0);
            break;
        }
    }
    dmg.m_Flag = 0;
    dmg.m_Timer = 0x80;
    stat() |= F_DAMAGED;
    return 1;
}

// His gun on the right hand (2000).
void cSubSubLeon::equipWeapon()
{
    pWep = ObjMgr.createBack(cObjMgr::ID_PL_WEAPON);
    if (pWep == 0) {   // PSP
        pLog->err(0, 0, "cSubSubLeon::equipWeapon() CREATE FAILED");
        return;
    }
    pWep->modelInit(SUB_ARC(this, 15), SUB_ARC(this, 14));
    pWep->atari.m_flag &= 0xFCFF;
    if (pWep->pList) {   // PSP
        pWep->pList->pParent = getPartsPtr(10);
    }
    pWep->LightInfo.init2(1, 1, &lightZero, &lightWep, 1);
    ((cObjWep*) pWep)->setParent(this);
}

// End of an enemy's damage routine on him (20C8).
void cSubSubLeon::endDamage()
{
    if ((stat() & F_KARAMI) && pEmCatch && pEmCatch->dmg.m_Timer) {
        thankCtr = 30;
    }
    stat() &= ~F_KARAMI;
    action.set(cActionLeon::A_WAIT);
    routine.end();
}

// The eyelid (parts 28) and the eyes (32, 33), the same as Luis's (2138).
void cSubSubLeon::moveEye()
{
    cParts* p = getPartsPtr(28);

    if (p == 0) {   // PSP
        return;
    }
    switch (leonEyeTimer++) {
    default: p->ang.x = 0.0f; break;
    case 0:
        leonEye = ((u8) (Rnd() % 200) * 0.01f - 1.0f) * 3.141593f * 0.1f;
        p->ang.x = 0.1745329f;
        break;
    case 1: p->ang.x = 0.3490658f; break;
    case 2: p->ang.x = 0.6981317f; break;
    case 3: p->ang.x = 0.6283185f; break;
    case 4: p->ang.x = 0.4886922f; break;
    case 5: p->ang.x = 0.3490658f; break;
    case 6: p->ang.x = 0.1745329f; break;
    case 30:
        leonEye = 0.0f;
        break;
    case 88:
        leonEyeTimer = (Rnd() & 3) ? 0 : 90;
        break;
    case 90: p->ang.x = 0.1745329f; break;
    case 91: p->ang.x = 0.3490658f; break;
    case 92: p->ang.x = 0.6981317f; break;
    case 93: p->ang.x = 0.5934119f; break;
    case 94: p->ang.x = 0.6632251f; break;
    case 95: p->ang.x = 0.6981317f; break;
    case 96: p->ang.x = 0.5235988f; break;
    case 97: p->ang.x = 0.3490658f; break;
    case 98:
        p->ang.x = 0.1745329f;
        leonEyeTimer = 10;
        break;
    }
    p->matUpdate();

    if (--leonBlink < 0) {
        leonEye += ((u8) (Rnd() % 200) * 0.01f - 1.0f) * 0.03141593f;
        leonBlink = (u8) (Rnd() % 3) + 2;
    }
    leonEye.limit(-0.3141593f, 0.3141593f);
    p = getPartsPtr(32);
    if (p) {   // PSP
        p->ang.y = leonEye;
        p->cCoord::matUpdate();
    }
    p = getPartsPtr(33);
    if (p) {   // PSP
        p->ang.y = leonEye;
        p->cCoord::matUpdate();
    }
    leonEye.move();
}

// 25B8 (no caller in the module)
void cSubSubLeon::neckSet(f32 ang, f32 limit)
{
    neckY += Muku2(neckY, ang, limit);
    stat() |= F_NECK_SET;
}

// 2608
void cSubSubLeon::neckMove()
{
    cParts* p;

    if (stat() & F_NECK_SET) {
        stat() &= ~F_NECK_SET;
    } else {
        neckY += Muku2(neckY, 0.0f, 0.6283185f);
    }
    p = pEm->getPartsPtr(3);
    p->motParts.flags |= 0x40000000;
    p->inv_offset.y = neckY;
}

// 2758
extern "C" void _prolog()
{
    EmInitFunc = SubLeonInit;
}

// 2770. The PS2 also destroys the objects of id 0x1E; this module creates none.
extern "C" void _epilog()
{
    ObjInitFunc[0x1E] = 0;
}

extern "C" void _unresolved()
{
}
