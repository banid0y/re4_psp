// em4e module (cEm4e, enemy id 0x4e; from the PS2's em4e.rel, the module exists only there): the gun emplacements of the
// battleship room r513 of Separate Ways. Type 0 is the gatling turret, type 1 the cannon. The room script
// drives them through cEm::flag (bit0 active, bit4 cannot be broken, bit5 sniper mode) and the six methods the
// Em4eFuncs table exports (SetSnipePos, setDelay, SniperModeStart / End, setMotionNo, setGatlingSound).

#include "atari.h"
#include "light.h"
#include "dmg.h"
#include "ctrl.h"
#include "em4e.h"
#include "em10.h"
#include "emhit.h"
#include "em_set.h"
#include "em_sub.h"
#include "at_mod.h"
#include "atari_init.h"
#include "esp.h"
#include "est.h"
#include "motion.h"
#include "quake.h"
#include "pad.h"
#include "pl_wep.h"
#include "snd.h"
#include "player.h"
#include "rnd.h"
#include "global.h"
#include "math_sub.h"
#include "db_log.h"
#include "em.h"
#include "obj.h"
#include <dolphin/os.h>
#include "em_mod.h"
#include "arc/core.h"

// The module's archive (cEm::subArc), by entry number: there is no arc/em4e.h, the names are from the uses.
#define EM4E_BIN_GATLING        4    // model / texture of type 0
#define EM4E_TPL_GATLING        5
#define EM4E_BIN_CANNON         6    // model / texture of type 1
#define EM4E_TPL_CANNON         7
#define EM4E_EFF_FILE_GATLING   10   // effect file loaded as PS2 EFF_EM4E
#define EM4E_EFF_FILE_CANNON    11   // effect file loaded as PS2 EFF_EM4B
#define EM4E_MOT_GATLING_WAIT   12   // gatling: idle (R1_Wait once active)
#define EM4E_MOT_GATLING_STAY   13   // gatling: pose at creation of set 0 (set 1 starts in WAIT)
#define EM4E_MOT_GATLING_END    14   // gatling: R1_Wait step 2
#define EM4E_MOT_GATLING_SPIN   15   // gatling: barrels spinning (attack, sniper mode)
#define EM4E_MOT_GATLING_STOP   16   // gatling: spin down
#define EM4E_MOT_CANNON_WAIT    17   // cannon: idle (R1_Wait once active, sniper mode, before the shot)
#define EM4E_MOT_CANNON_STAY    18   // cannon: pose at creation of set 0
#define EM4E_MOT_CANNON_END     19   // cannon: R1_Wait step 2
#define EM4E_MOT_CANNON_FIRE    20   // cannon: the shot

typedef void (*Em4eFunc)(cEm4e*);

static void em4e_R0_Init(cEm4e* em);
static void em4e_R0_Move(cEm4e* em);
static void em4e_R0_Damage(cEm4e* em);
static void em4e_R0_Die(cEm4e* em);
static void em4e_R1_Wait(cEm4e* em);
static void em4e_R1_Atk(cEm4e* em);
static void em4e_R1_Motion(cEm4e* em);
static void em4e_R2_Dummy(cEm4e* em);
static void em4e_R3_Bomb(cEm4e* em);
static void em4eAim(cEm4e* em);
static int em4eGatlingFire(cEm4e* em);
static void em4eSetGatling(Vec pos, Vec dir);
static int em4eCannonFire(cEm4e* em);
static int em4eSniperMove(cEm4e* em);

// The room module's entries (Em4eFuncs, em4e.h): cast and call.
static void em4eFnSetSnipePos(cEm* em, Vec* pos, u32 time) { ((cEm4e*) em)->SetSnipePos(pos, time); }
static void em4eFnSetDelay(cEm* em, u32 atk, u32 wait) { ((cEm4e*) em)->setDelay(atk, wait); }
static void em4eFnSniperModeStart(cEm* em, Vec* pos) { ((cEm4e*) em)->SniperModeStart(pos); }
static void em4eFnSniperModeEnd(cEm* em) { ((cEm4e*) em)->SniperModeEnd(); }
static void em4eFnSetMotionNo(cEm* em, u32 no) { ((cEm4e*) em)->setMotionNo(no); }
static void em4eFnSetGatlingSound(cEm* em, int on) { ((cEm4e*) em)->setGatlingSound(on); }

static void em4eFnSetBreak(cEm* em)
{
    ((cEm4e*) em)->setBreak();
}

// 0x100  REL entry: registers the enemy constructor (and, in the port, the room module's entries).
extern "C" void _prolog()
{
    EmInitFunc = Em4eInit;
    sw_em4e_funcs.SetSnipePos = em4eFnSetSnipePos;
    sw_em4e_funcs.SetDelay = em4eFnSetDelay;
    sw_em4e_funcs.SniperModeStart = em4eFnSniperModeStart;
    sw_em4e_funcs.SniperModeEnd = em4eFnSniperModeEnd;
    sw_em4e_funcs.SetMotionNo = em4eFnSetMotionNo;
    sw_em4e_funcs.SetGatlingSound = em4eFnSetGatlingSound;
    sw_em4e_funcs.setBreak = em4eFnSetBreak;
}

// 0x130  REL exit: nothing to free on the PS2 (the port takes its entries back).
extern "C" void _epilog()
{
    sw_em4e_funcs.SetSnipePos = 0;
    sw_em4e_funcs.SetDelay = 0;
    sw_em4e_funcs.SniperModeStart = 0;
    sw_em4e_funcs.SniperModeEnd = 0;
    sw_em4e_funcs.SetMotionNo = 0;
    sw_em4e_funcs.SetGatlingSound = 0;
    sw_em4e_funcs.setBreak = 0;
}

// 0x150  Target of every unresolved cross-module branch. (0x13c before it is an empty stub.)
extern "C" void _unresolved()
{
}

// 0x170  EmInitFunc: placement-constructs the emplacement in the cEm work (PS2 EmMgr.cknew<cEm4e>).
void Em4eInit(cEm* em)
{
    cEm4e* p = new (em) cEm4e();

    // ? PS2 +0x3B4 (cModel +948, u8) = 1: a PS2-only cModel byte our model.h does not have. cModel::cModel
    // clears it and cModel::partsWorldCalc (PS2 0x22d018) tests it: non-zero = every parts matrix is the plain
    // parent * local product, without the division by the parent's scale. Nothing to store in the port.
    (void) p;
}

// 0x1c0  Damage of the frame (called while flag bit0 is on): hp -= the weapon's damage value (wep 15: a tenth
// and room SE 29, wep 13: tenfold), a hit effect; at hp <= 0 the break (0x3 / 0) or, with flag bit4, only
// inactive again; under half of the starting hp the damage effect (est 6), once.
static void em4eDmCk(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    int dm = 0;
    YARARE_INFO* hit;
    u8 near;

    if (em->r_no_0 == 3) {
        return;
    }
    if (em->dmg.m_Flag == 0) {
        return;
    }
    em->dmg.m_Flag = 0;
    hit = em->dmg.m_pDamageYarare;
    near = 0;
    if (hit->len < 36000000.0f) {
        near = 1;
    }
    em->dmg.m_Timer = 1;
    if (em->dmg.m_Wep == 0x10) {
        em->dmg.m_Timer = 0x11;
    }
    if (em->dmg.m_Wep < 0x31) {
        dm = GetWepDmVal(em, em->dmg.m_Wep, near);
    }
    if (em->dmg.m_Wep == 0xF) {
        dm = dm / 10;
    }
    if (em->dmg.m_Wep == 0xD) {
        dm = dm * 10;
    }
    LifeDownSet(em, dm, 0);
    {
        int eff[2] = { EM4E_EFF_GATLING, EM4E_EFF_CANNON };

        EmDmBloodSet2(em, eff[em->type], 5, 0, 0, 0);
    }
    if (em->dmg.m_Wep == 0xF) {
        RoomSeCall(0x1D, &em->pos, 0, 0, 0);
    }
    if (em->hp <= 0) {
        if (!(em->flag & EM4E_FLAG_NO_DIE)) {
            EffectEspgenDelete(0, 0, em);
            em->setRno(3, 0, 0, 0);
            EmSetDie(em);
        } else {
            em->flag &= ~EM4E_FLAG_ACTIVE;
            em->setRno(1, 0, 0, 0);
        }
    } else {
        int eff[2] = { EM4E_EFF_GATLING, EM4E_EFF_CANNON };

        if (em->hp < w->hpInit / 2) {
            EstSet(em, -1, 0, 0, eff[em->type], 6, 0, ESP_CORE_KIND_NONE, em, 0);
            w->hpInit = 0;
        }
    }
}

// 0x8400
static Em4eFunc Em4e_R0_move_tbl[4] = {
    em4e_R0_Init,
    em4e_R0_Move,
    em4e_R0_Damage,
    em4e_R0_Die,
};

// 0x8410
static Em4eFunc Em4e_R1_move_tbl[4] = {
    em4e_R1_Wait,
    em4e_R1_Atk,
    em4e_R1_Motion,
    NULL,
};

// 0x8420
static Em4eFunc Em4e_R2_move_tbl[2] = {
    em4e_R2_Dummy,
    NULL,
};

// 0x8428
static Em4eFunc Em4e_R3_move_tbl[2] = {
    em4e_R3_Bomb,
    NULL,
};

// 0x8430  A gatling hit on the player (EmAtkSetDamagePL).
static ATK_INFO em4e_atk_info = { 100.0f, PL_DM_AUTO, 1000, 0, 0xA, 0 };

// 0x8440  The cannon shell (SetObj08).
static ATK_INFO em4e_bomb_atk_info = { 250.0f, PL_DM_AUTO, 100, 0, 0xA, 0 };

// 0x538  Per-frame update. r_no_0 0: creation (flag cleared). Afterwards: the cannon's shell, the damage while
// flag bit0 is on, then the break routine once hp is 0 (unless flag bit4), the sniper mode of the gatling
// (flag bit5), or the r_no_1 routine and the collision info. Only r_no_0 == 0 goes through the R0 table.
void cEm4e::move()
{
    if (r_no_0 == 0) {
        flag = 0;
        Em4e_R0_move_tbl[r_no_0](this);
        return;
    }
    if (type == 1) {
        CannonBomb();
    }
    if (flag & EM4E_FLAG_ACTIVE) {
        em4eDmCk(this);
    }
    if (hp <= 0 && !(flag & EM4E_FLAG_NO_DIE)) {
        Em4e_R3_move_tbl[r_no_1](this);
        return;
    }
    if ((flag & EM4E_FLAG_SNIPER) && type == 0) {
        em4eSniperMove(this);
        return;
    }
    Em4e_R1_move_tbl[r_no_1](this);
    atari.move();
}

// 0x698  r_no_0 == 0: the model by type, with set 1 the parts 1 and 2 (and 8 of the gatling) scaled to nothing,
// light, collision, hit boxes, the two effect files, the idle motion, and the first R1 routine run at once.
static void em4e_R0_Init(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    void* bin[2] = { ARC(EM4E_BIN_GATLING), ARC(EM4E_BIN_CANNON) };
    void* tpl[2] = { ARC(EM4E_TPL_GATLING), ARC(EM4E_TPL_CANNON) };

    if (em->modelInit(bin[em->type], tpl[em->type]) == 0) {
        pLog->err(0, 0, "em4e() ModelInit failed.");
        em->r_no_0 = 0xFF;
        return;
    }
    if (em->set == 1) {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        cParts* p1 = em->getPartsPtr(1);
        cParts* p2 = em->getPartsPtr(2);

        p2->scale = zero;
        p1->scale = p2->scale;
        if (em->type == 0) {
            em->getPartsPtr(8)->scale = zero;
        }
    }
    {
        static const Vec ofs = { 0.0f, 0.0f, 0.0f };             // 0x9740
        static const Vec size = { 3000.0f, 3000.0f, 3000.0f };   // 0x9750

        em->LightInfo.init2(0, 1, &ofs, &size, 4);
    }
    em->atari.init(0.0f, 1000.0f, 0.0f, 600.0f, 600.0f, 600.0f, 1000.0f, 0, 0x2000, 10);
    em->atari.setPriority(PRI_LV3);
    em->atari.offSca();
    if (em->type == 0) {
        YarareInitCube(em, 0.0f, 0.0f, 0.0f, 1200.0f, 1700.0f, 1300.0f, 5, YAT_FLAG_ON);
        YarareAddCube(em, &w->hit[0], 0.0f, 0.0f, 0.0f, 1200.0f, 2400.0f, 900.0f, 5, YAT_FLAG_ON);
        YarareAddCube(em, &w->hit[1], 0.0f, -400.0f, 600.0f, 600.0f, 2600.0f, 600.0f, 6, YAT_FLAG_ON);
    } else {
        YarareInitCube(em, 0.0f, 0.0f, 0.0f, 1100.0f, 1000.0f, 1600.0f, 5, YAT_FLAG_ON);
        YarareAddCube(em, &w->hit[0], 0.0f, 0.0f, -200.0f, 800.0f, 2600.0f, 1300.0f, 5, YAT_FLAG_ON);
    }
    EspDataLoad((u32) ARC(EM4E_EFF_FILE_GATLING), EM4E_EFF_GATLING, 0);
    EspDataLoad((u32) ARC(EM4E_EFF_FILE_CANNON), EM4E_EFF_CANNON, 0);
    w->sndId = 0;
    w->basePos = em->pos;
    em->setStatus(EM_STATUS_ACTIVE);
    em->setRno(1, 0, 0, 0);
    {
        // index: set * 2 + type
        void* mot[4] = {
            ARC(EM4E_MOT_GATLING_STAY), ARC(EM4E_MOT_CANNON_STAY),
            ARC(EM4E_MOT_GATLING_WAIT), ARC(EM4E_MOT_CANNON_WAIT),
        };

        MotionSetCore(em, &em->Motion, mot[em->set * 2 + em->type], 0, 0, 5, 0);
    }
    MotionMove(em, 0);
    em4e_R0_Move(em);
    w->hpInit = em->hp;
    w->motionNo = (u32) -1;
    w->delay = 150;
    w->delay2 = 150;
    w->gatlingSe = 9;
}

// 0xd40  r_no_0 == 1: the r_no_1 routine.
static void em4e_R0_Move(cEm4e* em)
{
    Em4e_R1_move_tbl[em->r_no_1](em);
}

// 0xd98  Routine 1/2 (setMotionNo): plays the motion the room gave, with a room SE once (8, or 6 for set 1;
// stopped again when it was started inactive and flag bit0 comes on); at its end SE 7 and back to Wait.
static void em4e_R1_Motion(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);

    if (em->r_no_0 == 3) {
        return;
    }
    if (w->motionNo == (u32) -1) {
        em->setRno(1, 0, 0, 0);   // (the PS2 code goes on into the switch)
    }
    switch (em->r_no_2) {
    case 0:
    default:
        MotionSetCore(em, &em->Motion, (void*) w->motionNo, 0, 0, 0x11, 0);
        em->r_no_2++;
        if (w->motSeOn == 0) {
            int se[2] = { 8, 6 };   // 0x9760

            if (!(em->flag & EM4E_FLAG_ACTIVE)) {
                w->motSeStop = 1;
            }
            w->motSndId = SndCall(6, (u16) se[em->set], &em->pos, 0, 0, 0);
            w->motSeOn = 1;
        }
    case 1:
        if (w->motSeStop == 1 && (em->flag & EM4E_FLAG_ACTIVE)) {
            SndStop(w->motSndId, 0);
            w->motSeStop = 0;
        }
        if (MotionMove(em, 0)) {
            em->setRno(1, 0, 0, 0);
            SndCall(6, 7, &em->pos, 0, 0, 0);
        }
        break;
    }
}

// 0xff8  Routine 1/0: idle until flag bit0 is on, then the idle motion and the wait (delay2 frames, none right
// after a setDelay) while aiming, then the attack (1/1). Steps 2 / 3 play the end motion and restart. The model
// is pulled back to its creation position by 1% per frame.
static void em4e_R1_Wait(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    void* wait[2] = { ARC(EM4E_MOT_GATLING_WAIT), ARC(EM4E_MOT_CANNON_WAIT) };
    void* end[2] = { ARC(EM4E_MOT_GATLING_END), ARC(EM4E_MOT_CANNON_END) };

    w->pTarget = em->getMyTarget();
    switch (em->r_no_2) {
    default:
        em->r_no_2 = 0;
    case 0:
        if (!(em->flag & EM4E_FLAG_ACTIVE)) {
            break;
        }
        w->motSeOn = 1;
        MotionSetCore(em, &em->Motion, wait[em->type], 0, 0, 5, 0);
        em->r_no_2++;
        if (w->delaySet) {
            em->r_no_3 = 0;
            w->delaySet = 0;
        } else {
            em->r_no_3 = (u8) w->delay2;
        }
    case 1:
        if (em->r_no_3 == 0) {
            em->setRno(1, 1, 0, 0);
        } else {
            em4eAim(em);
            em->r_no_3--;
        }
        break;
    case 2:
        MotionSetCore(em, &em->Motion, end[em->type], 0, 0, 1, 0);
        em->r_no_2++;
    case 3:
        if (MotionMove(em, 0)) {
            em->setRno(1, 0, 0, 0);
        }
        break;
    }
    if (em->r_no_2 != 3) {
        MotionMove(em, 0);
    }
    PosToPos(&em->pos, &w->basePos, &em->pos, 0.01f);
}

// 0x1380  Routine 1/1, the attack. Gatling: spin up for 32 frames (spin sound), fire a burst every third frame
// for delay - 32 - (spin down length) frames, spin down, back to Wait. Cannon: aim for delay - (fire motion
// length) + 8 + rnd(16) frames, fire one shell, the fire motion, back to Wait; it only idles while a shell is
// still in flight.
static void em4e_R1_Atk(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);

    w->pTarget = em->getMyTarget();
    switch (em->r_no_2) {
    case 0:
        if (em->type == 1 && w->pBomb != 0) {
            MotionSetCore(em, &em->Motion, ARC(EM4E_MOT_CANNON_WAIT), 0, 0, 5, 0);
            MotionMove(em, 0);
            return;
        }
        em->r_no_2++;
        em->r_no_3 = 0x20;
        if (em->type == 0) {
            MotionSetCore(em, &em->Motion, ARC(EM4E_MOT_GATLING_SPIN), 0, 0, 5, 0);
            if (w->sndOn == 0) {
                w->sndOn = 1;
                w->sndId = SndCall(6, 0x24, &em->pos, 0, 0, 0);
            }
        } else {
            int frames;

            MotionSetCore(em, &em->Motion, ARC(EM4E_MOT_CANNON_WAIT), 0, 0, 1, 0);
            frames = ((MotionData*) ARC(EM4E_MOT_CANNON_FIRE))->maxFrame & 0x3FFF;
            if ((int) w->delay < frames) {
                em->r_no_3 = 0;
            } else {
                em->r_no_3 = (u8) w->delay - (u8) frames;
            }
            em->r_no_3 = em->r_no_3 + 8 + (Rnd() & 0xF);
        }
    case 1:
        em4eAim(em);
        if (em->r_no_3 == 0) {
            if (em->type == 0) {
                em->r_no_2++;
                // the low byte of the spin down motion's frame count
                em->r_no_3 = (u8) w->delay - 0x20 - (u8) ((MotionData*) ARC(EM4E_MOT_GATLING_STOP))->maxFrame;
                w->fireCnt = 0;
            } else {
                em->r_no_2 += 2;
                MotionSetCore(em, &em->Motion, ARC(EM4E_MOT_CANNON_FIRE), 0, 0, 1, 0);
                em4eCannonFire(em);
                w->bombOn = 1;
            }
        } else {
            em->r_no_3--;
            MotionMove(em, 0);
        }
        break;
    case 2:
        em4eAim(em);
        if (w->fireCnt == 2) {
            em4eGatlingFire(em);
            w->fireCnt = 0;
        } else {
            w->fireCnt++;
        }
        if (em->r_no_3 == 0) {
            if (em->type == 0) {
                MotionSetCore(em, &em->Motion, ARC(EM4E_MOT_GATLING_STOP), 0, 0, 1, 0);
                em->r_no_2++;
            }
        } else {
            em->r_no_3--;
            MotionMove(em, 0);
        }
        break;
    case 3:
        if (MotionMove(em, 0)) {
            em->setRno(1, 0, 0, 0);
            if (em->type == 0) {
                SndStop(w->sndId, 0);
                w->sndOn = 0;
            }
        }
        break;
    }
}

// 0x1918  Aims at the target: parts 4 turns (yaw), parts 5 tilts (pitch, 10% of the way per frame, limited to
// -50 .. 16 degrees for the gatling and -80 .. 22 for the cannon). The player is aimed at 1400 above his feet.
// During a timed SetSnipePos turn the yaw moves by the fixed step instead; otherwise by Muku with a limit that
// shrinks with the distance (from 5000 up).
static void em4eAim(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    cParts* p;
    Vec tp;
    Vec d;
    f32 a;
    f32 r;
    f32 len;
    f32 lo[2] = { -50.0f, -80.0f };   // 0x9768
    f32 hi[2] = { 16.0f, 22.0f };     // 0x9770

    w->pTarget = em->getMyTarget();
    if (w->snipeTimer != 0) {
        p = em->getPartsPtr(4);
        p->ang.y = LIMIT_ANGLE(p->ang.y + w->snipeAddY);
        p = em->getPartsPtr(5);
        tp = w->pTarget->pos;
        if (w->snipeOn == 0) {
            tp.y += 1400.0f;
        }
        PSVECSubtract(&tp, &p->world, &d);
        len = SQRTF(d.x * d.x + d.z * d.z);
        a = -atan2f(d.y, len);
        p->ang.x = p->ang.x * 0.9f + a * 0.1f;
        if (hi[em->type] * 3.141593f / 180.0f < p->ang.x) {
            p->ang.x = hi[em->type] * 3.141593f / 180.0f;
        }
        if (p->ang.x < lo[em->type] * 3.141593f / 180.0f) {
            p->ang.x = lo[em->type] * 3.141593f / 180.0f;
        }
        w->snipeTimer--;
    } else {
        len = SQRTF((em->pos.x - w->pTarget->pos.x) * (em->pos.x - w->pTarget->pos.x) +
                    (em->pos.z - w->pTarget->pos.z) * (em->pos.z - w->pTarget->pos.z));
        if (len < 5000.0f) {
            len = 5000.0f;
        }
        r = len * 0.0002f;
        a = (1.0f / r) * 0.01963495f;
        p = em->getPartsPtr(4);
        a = Muku(&em->pos, &w->pTarget->pos, LIMIT_ANGLE(p->ang.y + em->ang.y), a);
        p->ang.y += a;
        p->ang.y = LIMIT_ANGLE(p->ang.y);
        tp = w->pTarget->pos;
        if (w->snipeOn == 0) {
            tp.y += 1400.0f;
        }
        p = em->getPartsPtr(5);
        PSVECSubtract(&tp, &p->world, &d);
        len = SQRTF(d.x * d.x + d.z * d.z);
        a = -atan2f(d.y, len);
        p->ang.x = p->ang.x * 0.9f + a * 0.1f;
        if (hi[em->type] * 3.141593f / 180.0f < p->ang.x) {
            p->ang.x = hi[em->type] * 3.141593f / 180.0f;
        }
        if (p->ang.x < lo[em->type] * 3.141593f / 180.0f) {
            p->ang.x = lo[em->type] * 3.141593f / 180.0f;
        }
    }
}

// 0x2078  r_no_0 == 2 (table only: cEm4e::move never dispatches it).
static void em4e_R0_Damage(cEm4e* em)
{
    Em4e_R2_move_tbl[em->r_no_1](em);
}

// 0x20e0  Routine 2/0: nothing.
static void em4e_R2_Dummy(cEm4e* em)
{
}

// 0x2118  r_no_0 == 3 (table only: cEm4e::move calls the R3 table itself once hp is 0).
static void em4e_R0_Die(cEm4e* em)
{
    em->Motion.Mot_flag &= ~0x02000000;
    Em4e_R3_move_tbl[em->r_no_1](em);
}

// 0x21a0  Breaks the emplacement at once (hp 0, remembered as dead, 3/0).
void cEm4e::setBreak()
{
    if (r_no_0 == 3) {
        return;
    }
    hp = 0;
    EmSetDie(this);
    setRno(3, 0, 0, 0);
}

// 0x2228  Routine 3/0, broken: the explosion effect (est 4) and SE 19, the spin sound stopped, the model hidden
// and its collision off; then nothing.
static void em4e_R3_Bomb(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    int eff[2] = { EM4E_EFF_GATLING, EM4E_EFF_CANNON };

    switch (em->r_no_2) {
    case 0:
        EstSet(0, -1, &em->pos, &em->ang, eff[em->type], 4, 0, ESP_CORE_KIND_NONE, 0, 0);
        SndStop(w->sndId, 0);
        SndCall(6, 0x13, &em->pos, 0, 0, 0);
        em->be_flag &= ~2;
        em->atari.off();
        em->r_no_2++;
    case 1:
        break;
    }
}

// 0x2398  The cannon's shell (every frame, type 1): follows it while it lives; once it is gone the explosion
// at its last position: effect, SE 5, a blast hit check (weapon 18, radius 5000, 800 above), the noise for the
// enemies.
void cEm4e::CannonBomb()
{
    Em4eWork* w = EM4E_WK(this);
    Vec p;

    if (w->bombOn == 0) {
        return;
    }
    if (!w->pBomb->isAlive()) {   // (PS2: no NULL check here either; em4eCannonFire can leave pBomb 0)
        EffectEspgenDelete(0, 0, w->pBomb);
        w->bombOn = 0;
        EstSet(0, -1, &w->bombPos, 0, EM4E_EFF_CANNON, 1, 0, ESP_CORE_KIND_NONE, 0, 0);
        SndStop(w->bombSndId, 0);
        SndCall(6, 5, &w->bombPos, 0, 0, 0);
        StaFlagOn(pG, STA_PL_FIRE);
        p = w->bombPos;
        p.y += 800.0f;
        PlWepHitCheck2(0, &p, &p, 0x12, 3, 5000.0f);
        StaFlagOn(pG, STA_SE_BURST);
        pG->SeInfo.pos = w->bombPos;
        pG->SeInfo.type = 1;
        w->pBomb = 0;
    } else if (w->pBomb != 0) {
        w->bombPos = w->pBomb->pos;
    }
}

// 0x25d0  One gatling burst: muzzle effect (type 0), the burst SE, a line from the barrel (parts 5; 375 up,
// 5000 ahead) to 50000 ahead with +-1000 scatter. Against the weapons' targets (PlWepHitCheck2) and the player:
// a miss leaves the hit effect, the tracer and SE 10 at the scenario hit point (0); a hit shakes, bleeds and
// damages the player (1).
static int em4eGatlingFire(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    cParts* p;
    Vec a;
    Vec b;
    ATK_INFO atk;
    YARARE_INFO* part = 0;
    Vec hit;
    Vec nrm;
    u32 attr;
    Vec s;
    Vec d;
    Vec rot;
    f32 len;

    if (em->type == 0) {
        EstSet(em, -1, 0, 0, EM4E_EFF_GATLING, 0, 1, ESP_CORE_KIND_NONE, 0, 0);
    }
    SndCall(6, (u16) w->gatlingSe, &em->pos, 0, 0, 0);
    a.x = 0.0f;
    a.y = 375.0f;
    a.z = 5000.0f;
    b.x = fRand1_1() * 1000.0f;
    b.y = fRand1_1() * 1000.0f;
    b.z = 50000.0f;
    p = em->getPartsPtr(5);
    PSMTXMultVec(p->mat, &a, &a);
    PSMTXMultVec(p->mat, &b, &b);
    PlWepHitCheck2(0, &a, &b, 0xC, 3, 6000.0f);
    part = EmAtkLineHitCk(&a, &b, &hit, &nrm, &attr);
    if (w->tracerCnt) {
        w->tracerCnt--;
    } else {
        w->tracerCnt = 6;
    }
    if (part == 0) {
        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        len = SQRTF(nrm.x * nrm.x + nrm.z * nrm.z);
        rot.x = -atan2f(nrm.y, len);
        rot.y = atan2f(nrm.x, nrm.z);
        PSVECScale(&nrm, &s, 30.0f);
        PSVECAdd(&hit, &s, &hit);
        EstSet(0, -1, &hit, &rot, EM4E_EFF_GATLING, 1, 0, ESP_CORE_KIND_NONE, 0, 0);
        PSVECSubtract(&hit, &a, &d);
        em4eSetGatling(a, d);
        SndCall(6, 0xA, &hit, 0, 0, 0);
    }
    if (part != 0) {
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
        SndCall(6, 0x15, &w->pTarget->pos, 0, 0, 0);
        QuakeExec(0, 0, 5, 22.0f, 2);
        EmPlBloodSet2(em, &em->pos, 1, EM4E_EFF_GATLING, 2);
        atk = em4e_atk_info;
        EmAtkSetDamagePL(part, &atk, &a, &b);
        return 1;
    }
    return 0;
}

// 0x2a48  The tracer (the module's own EspSetGatling, on its effect 3): from `pos` along `dir` at 3000 a frame.
static void em4eSetGatling(Vec pos, Vec dir)
{
    cEsp* esp;

    if (!EspEstSetSelect(EM4E_EFF_GATLING, 3, 0, &esp, 0)) {
        return;
    }
    esp->m_Pos = pos;
    esp->m_Speed = dir;
    if (esp->m_Speed.x == 0.0f && esp->m_Speed.y == 0.0f && esp->m_Speed.z == 0.0f) {
        esp->m_Speed.z = 0.0f;
        esp->m_Speed.y = 0.0f;
        esp->m_Speed.x = 0.0f;
    } else {
        PSVECNormalize(&esp->m_Speed, &esp->m_Speed);
    }
    PSVECScale(&esp->m_Speed, &esp->m_Speed, 3000.0f);
    if (StaFlagChk(pG, STA_ESP_COMPULSION_NOSUSPEND)) {
        esp->info.Core_flg |= 1;
    }
    esp->m_Flg |= 0x40;   // PS2 cEsp +42 (the PS2 EspSetGatling sets it too; the GC one does not)
}

// 0x2c68  Room: play a motion (its data address; -1 = none) through routine 1/2.
void cEm4e::setMotionNo(u32 no)
{
    Em4eWork* w = EM4E_WK(this);

    if (r_no_0 == 3) {
        return;
    }
    w->motionNo = no;
    if (w->motionNo != (u32) -1) {
        setRno(1, 2, 0, 0);
    }
}

// 0x2cf8  Room: attack length and wait before it, in frames; the wait running now ends at once.
void cEm4e::setDelay(u32 atk, u32 wait)
{
    Em4eWork* w = EM4E_WK(this);

    w->delay = atk;
    w->delay2 = wait;
    w->delaySet = 1;
    r_no_3 = 0;
}

// 0x2d68  Fires the cannon: muzzle effect, SE 4, a shell (obj08 on the core's dummy model) from the barrel
// towards a point 50000 ahead that is 2000..3000 to one side and 2000..5000 below, speed 1000, life 300, with
// its flight sound (room SE 26) and trail effect. Always 0.
static int em4eCannonFire(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);
    cParts* p;
    Vec a;
    Vec b;
    Vec spd;
    Vec rot;
    f32 x;
    f32 len;

    EstSet(em, -1, 0, 0, EM4E_EFF_CANNON, 0, 0, ESP_CORE_KIND_NONE, em, 0);
    SndCall(6, 4, &em->pos, 0, 0, 0);
    a.x = 0.0f;
    a.y = 375.0f;
    a.z = 5000.0f;
    x = fRand1_1() * 1000.0f + 2000.0f;
    if (Rnd() & 1) {
        x = -x;
    }
    b.x = x;
    b.y = -fRand1_1() * 3000.0f - 2000.0f;
    b.z = 50000.0f;
    p = em->getPartsPtr(5);
    PSMTXMultVec(p->mat, &a, &a);
    PSMTXMultVec(p->mat, &b, &b);
    rot = p->ang;
    w->pBomb = SetObj08(em, CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &a, &rot, 0xC0000000,
                        &em4e_bomb_atk_info);
    if (w->pBomb == 0) {
        return 0;
    }
    spd = b;
    spd.x -= a.x;
    spd.y -= a.y;
    spd.z -= a.z;
    len = sqrtf(spd.x * spd.x + spd.y * spd.y + spd.z * spd.z);
    spd.x = spd.x / len * 1000.0f;
    spd.y = spd.y / len * 1000.0f;
    spd.z = spd.z / len * 1000.0f;
    SetObj08Spd(w->pBomb, &spd, 0.0f, 100.0f, 300);
    w->bombSndId = RoomSeCall(0x1A, &w->pBomb->pos, 0, 0, w->pBomb);
    EstSet(w->pBomb, -1, 0, 0, EM4E_EFF_CANNON, 7, 0, ESP_CORE_KIND_NONE, w->pBomb, 0);
    return 0;
}

// 0x3190  Sniper mode of the gatling (flag bit5), instead of the routines: aim and fire every third frame.
static int em4eSniperMove(cEm4e* em)
{
    Em4eWork* w = EM4E_WK(em);

    w->pTarget = em->getMyTarget();
    em4eAim(em);
    if (em->type == 0) {
        if (w->fireCnt == 2) {
            em4eGatlingFire(em);
            w->fireCnt = 0;
        } else {
            w->fireCnt++;
        }
    }
    MotionMove(em, 0);
    return 1;
}

// 0x3270  Room: sniper mode on (flag bit5): the spin / idle motion and the spin sound. `pos` is not used.
void cEm4e::SniperModeStart(Vec* pos)
{
    Em4eWork* w = EM4E_WK(this);

    if (hp == 0) {
        return;
    }
    if (!(flag & EM4E_FLAG_SNIPER)) {
        flag |= EM4E_FLAG_SNIPER;
        if (type == 0) {
            MotionSetCore(this, &Motion, EM_ARC(this, EM4E_MOT_GATLING_SPIN), 0, 0, 5, 0);
        }
        if (type == 1) {
            MotionSetCore(this, &Motion, EM_ARC(this, EM4E_MOT_CANNON_WAIT), 0, 0, 1, 0);
        }
        if (w->sndOn == 0) {
            w->sndOn = 1;
            w->sndId = SndCall(6, 0x24, &this->pos, 0, 0, 0);
        }
        w->fireCnt = 0;
    }
}

// 0x33f0  Room: sniper mode off, the spin sound stopped, back to Wait.
void cEm4e::SniperModeEnd()
{
    Em4eWork* w = EM4E_WK(this);

    if (hp == 0) {
        return;
    }
    flag &= ~EM4E_FLAG_SNIPER;
    SndStop(w->sndId, 0);
    setRno(1, 0, 0, 0);
}

// 0x3490  Points the gun at `p` at once: yaw of parts 4, pitch of parts 5 within the type's limits.
void cEm4e::setTurnRound(Vec* p)
{
    cParts* parts;
    f32 a;
    f32 len;
    Vec d;

    parts = getPartsPtr(4);
    a = Muku(&pos, p, LIMIT_ANGLE(parts->ang.y + ang.y), 3.141593f);
    parts->ang.y += a;
    parts->ang.y = LIMIT_ANGLE(parts->ang.y);
    parts = getPartsPtr(5);
    PSVECSubtract(p, &parts->world, &d);
    len = SQRTF(d.x * d.x + d.z * d.z);
    a = -atan2f(d.y, len);
    parts->ang.x = a;
    if (type == 0) {
        if (0.2792527f < parts->ang.x) {
            parts->ang.x = 0.2792527f;
        }
        if (parts->ang.x < -0.8726646f) {
            parts->ang.x = -0.8726646f;
        }
    } else {
        if (0.3839725f < parts->ang.x) {
            parts->ang.x = 0.3839725f;
        }
        if (parts->ang.x < -1.396263f) {
            parts->ang.x = -1.396263f;
        }
    }
}

// 0x3700  Room: what to aim at, `p` (or NULL: where the player is now, then the player himself), turning at
// once (time 0) or over `time` frames.
void cEm4e::SetSnipePos(Vec* p, u32 time)
{
    Em4eWork* w = EM4E_WK(this);
    cParts* parts;
    f32 ax;
    f32 len;
    f32 ay;
    f32 dx;
    Vec d;

    if (hp == 0) {
        return;
    }
    if (p) {
        w->snipeOn = 1;
        w->snipePos = *p;
    } else {
        w->snipeOn = 0;
        w->snipePos = pPL->pos;
    }
    if (time == 0) {
        setTurnRound(&w->snipePos);
        return;
    }
    d.x = 0.0f;
    d.y = 0.0f;
    d.z = 0.0f;
    w->snipeTimer = time;
    parts = getPartsPtr(4);
    ay = Muku(&pos, &w->snipePos, LIMIT_ANGLE(parts->ang.y + ang.y), 3.141593f);
    parts = getPartsPtr(5);
    PSVECSubtract(&pos, &parts->world, &d);   // (sic: the model's own position, and d.x below)
    len = SQRTF(d.x * d.x + d.z * d.z);
    ax = -atan2f(d.y, len);
    dx = LIMIT_ANGLE(ax - d.x);
    w->snipeAddX = dx / (f32) time;
    w->snipeAddY = ay / (f32) time;
}

// 0x39e0  The target: the player, or after SetSnipePos(pos) a fake model whose pos is the work's snipePos (the
// PS2 returns work + 0x1A0, the address a model would have for its pos to fall on snipePos). Only ->pos is read.
cEm* cEm4e::getMyTarget()
{
    Em4eWork* w = EM4E_WK(this);

    if (w->snipeOn == 0) {
        return pPL;
    }
    return (cEm*) ((u8*) &w->snipePos - __builtin_offsetof(cEm, pos));
}

// 0x3a58  Room: the gatling's burst sound, room SE 13 (on) or 9.
void cEm4e::setGatlingSound(int on)
{
    Em4eWork* w = EM4E_WK(this);

    if (type == 0) {
        if (on) {
            w->gatlingSe = 0xD;
        } else {
            w->gatlingSe = 9;
        }
    }
}

// 0x3ad0  Removes the shell that is still flying.
cEm4e::~cEm4e()
{
    Em4eWork* w = EM4E_WK(this);

    if (w->pBomb && w->pBomb->id == cObjMgr::ID_MISSILE) {
        ObjMgr.destroy(w->pBomb);
    }
}
