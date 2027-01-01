// game/obj41: what the boss em3f (Separate Ways, module src/em3f) needs from the PS2 main program (SLUS_211.34)
// and the GameCube code does not have: its two tentacle objects (cObj41, 13c358..13df70), the player's timed
// sounds (em3fPlSE*) and its cloths (Em3fCloth*, 1bca38..1bcc78). The comments give the PS2 address; the offsets
// in them are the PS2's. The boss's work (FREE_EM3F) is read through em3f.h.
#include "types.h"
#ifdef RE4_PSP
#include "atari.h"
#include "light.h"
#include "dmg.h"
#include "ctrl.h"
#include "global.h"
#include "obj.h"
#include "obj41.h"
#include "em.h"
#include "em3f.h"
#include "emhit.h"
#include "em_sub.h"
#include "em_cloth.h"
#include "pendulum.h"
#include "esp.h"
#include "est.h"
#include "motion.h"
#include "math_sub.h"
#include "snd.h"
#include "pad.h"
#include "quake.h"
#include "rnd.h"
#include "player.h"
#include "pl_sub.h"

static void obj41_R1_Move(cObj41* obj);
static void obj41_R1_Atk(cObj41* obj);
static void obj41MatCalc(cObj41* obj);
static void obj41DmCk(cObj41* obj);
static int obj41AtkCk(cObj41* obj, int parts);
static void obj41HitOnOff(cObj41* obj);
static void obj41TransSet(cObj41* obj);
static void obj41FloorSet(cObj41* obj);
static void plObj41Damage(cPlayer* pl);
static void obj41SeReset(cObj41* obj);
static int obj41SeAdd(cObj41* obj, u8 no, u8 flag, f32 frame);
static void obj41SeMove(cObj41* obj);

// 2f2820
static void (*Obj41_R1_move_tbl[2])(cObj41*) = { obj41_R1_Move, obj41_R1_Atk };

// 2f2828: the tentacle's attacks (FREE_OBJ41::Atk_no)
static ATK_INFO obj41_atk_tbl[5] = {
    { 400.0f, PL_DM_AUTO, 600, 0, 0, 0, 0 },
    { 400.0f, PL_DM_AUTO, 700, 0, 0, 0, 0 },
    { 300.0f, PL_DM_AUTO, 500, 0, 0, 0, 0 },
    { 300.0f, PL_DM_AUTO, 500, 0, 0, 0, 0 },
    { 400.0f, PL_DM_AUTO, 650, 0, 0, 0, 0 },
};

typedef char obj41_ck_work[sizeof(FREE_OBJ41) <= OBJ_WORK_SIZE - 0x328 ? 1 : -1];

// 3d6f94: next row of the table em3fPlSECtrl plays
static s32 em3f_pl_se_cnt;

// 13c358: creates tentacle `no` (0: on parts 36 of the boss, with five hit targets; 1: the model that follows
// the boss itself). Models and motions come from the boss's archive.
cObj41* SetObj41(cEm* em, u32 no)
{
    cObj41* obj;
    FREE_OBJ41* w;
    int ok;
    int i;
    static Vec p0 = { 0.0f, 0.0f, 0.0f };            // 3ac140
    static Vec p1 = { 2000.0f, 2000.0f, 2000.0f };   // 3ac150
    static const s16 hit_parts[5] = { 2, 4, 6, 8, 11 };
    static const f32 hit_size[5][2] = { { 100.0f, 400.0f }, { 75.0f, 300.0f }, { 75.0f, 300.0f }, { 50.0f, 150.0f }, { 50.0f, 150.0f } };

    if (em == 0) {
        return 0;
    }
    if (em->pList == 0 || em->subArc == 0) {   // the second test is the port's guard
        return 0;
    }
    obj = (cObj41*) ObjMgr.createBack(cObjMgr::ID_EM3F_TENTACLE);
    if (obj == 0) {
        return 0;
    }
    w = OBJ41_WK(obj);
    if (no == 0) {
        ok = obj->modelInit(PL_ARC_PTR(em->subArc, 12), PL_ARC_PTR(em->subArc, 6));
    } else {
        ok = obj->modelInit(PL_ARC_PTR(em->subArc, 13), PL_ARC_PTR(em->subArc, 7));
    }
    if (ok == 0) {
        ObjMgr.destroy(obj);
        return 0;
    }
    obj->LightInfo.init2(0, 1, &p0, &p1, 2);
    obj->atari.m_flag &= 0xFCFF;
    for (i = 0; i < 5; i++) {
        w->pHit[i] = 0;
    }
    if (no == 0) {
        Vec pos = { 0.0f, 0.0f, 0.0f };
        Vec rot = { 0.0f, 0.0f, 0.0f };

        for (i = 0; i < 5; i++) {
            w->pHit[i] = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &pos, &rot, 1);
            if (w->pHit[i]) {
                w->pHit[i]->setParent(obj, hit_parts[i], 1);
                YarareInit(w->pHit[i], 0.0f, 0.0f, 0.0f, hit_size[i][0], hit_size[i][1], 0, YAT_FLAG_X_AXIS);
            }
        }
    }
    obj->pos.x = obj->pos.y = obj->pos.z = 0.0f;
    obj->ang.x = obj->ang.y = obj->ang.z = 0.0f;
    obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
    obj->pos_old = obj->pos;
    obj->type = no;
    w->pEm = em;
    if (no == 0) {
        w->Parts = 36;
        MotSetObj41(1, obj, (u32) PL_ARC_PTR(em->subArc, 80), 0);
    } else {
        w->Parts = -1;
        MotSetObj41(1, obj, (u32) PL_ARC_PTR(em->subArc, 96), 0);
    }
    w->Mot_set = 0;
    obj41MatCalc(obj);
    if (em->be_flag & 0x800) {
        obj->setNoSuspend(1);
    } else {
        obj->setNoSuspend(0);
    }
    obj41SeReset(obj);
    return obj;
}

// 13c7d8
void cObj41::move()
{
    FREE_OBJ41* w = OBJ41_WK(this);

    if (type == 0) {
        cParts* p = getPartsPtr(14);

        if (p) {
            w->Tip_pos = p->world;
        }
    }
    if (r_no_0 != 0) {
        obj41DmCk(this);
    }
    if (r_no_1 < 2) {   // the port's guard
        Obj41_R1_move_tbl[r_no_1](this);
    }
    obj41HitOnOff(this);
    obj41TransSet(this);
    if (r_no_0 != 0) {
        obj41SeMove(this);
    }
    w->Timer += 1.0f;
}

// 13c8a8: R1 0, plays the motion
static void obj41_R1_Move(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);

    if (obj->Motion.pMot) {
        if (w->Mot_set) {
            w->Mot_set = 0;
        } else {
            if (MotionMove(obj, 0) != 0) {
                w->Est_on = 0;
            }
            if (w->Est_on && w->pEm) {
                EstSet(obj, -1, 0, 0, EM3F_WK(w->pEm)->EffId, 30, 0, ESP_CORE_KIND_NONE, obj, 0);
            }
        }
    }
    obj41MatCalc(obj);
}

// 13c958: R1 1, the same with the attack window; back to R1 0 when the motion ends
static void obj41_R1_Atk(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    int on;

    if (obj->Motion.pMot) {
        if (w->Mot_set) {
            w->Mot_set = 0;
        } else {
            if (MotionMove(obj, 0) != 0) {
                w->Est_on = 0;
                obj->r_no_0 = 1;
                obj->r_no_1 = 0;
                obj->r_no_2 = 0;
                obj->r_no_3 = 0;
                obj41MatCalc(obj);
                return;
            }
            if (w->Est_on && w->pEm) {
                EstSet(obj, -1, 0, 0, EM3F_WK(w->pEm)->EffId, 30, 0, ESP_CORE_KIND_NONE, obj, 0);
            }
        }
    }
    obj41MatCalc(obj);
    on = 0;
    if (w->Atk_start <= w->Timer) {
        if (w->Timer < w->Atk_end) {
            on = 1;
        }
    }
    if (on && w->pEm) {
        obj41AtkCk(obj, 1);
        obj41AtkCk(obj, 2);
        if (!(EM3F_WK(w->pEm)->Be_flg & 0x08000000)) {
            obj41AtkCk(obj, 3);
            obj41AtkCk(obj, 4);
            obj41AtkCk(obj, 5);
            obj41AtkCk(obj, 6);
            obj41AtkCk(obj, 7);
            obj41AtkCk(obj, 8);
            obj41AtkCk(obj, 10);
            obj41AtkCk(obj, 12);
            obj41AtkCk(obj, 14);
        }
    }
    obj41FloorSet(obj);
}

// 13caf8: sets motion `mot` for the boss's routine `rno` (em3f_rno_tbl), with the routine's attack window and
// effects. `flag`: effect 30 follows the object while the motion plays.
void MotSetObj41(u32 rno, cObj* pObj, u32 mot, u8 flag)
{
    cObj41* obj = (cObj41*) pObj;
    FREE_OBJ41* w;
    FREE_EM3F* ew;

    if (obj == 0) {
        return;
    }
    w = OBJ41_WK(obj);
    if (w->pEm == 0) {   // the port's guard
        return;
    }
    ew = EM3F_WK(w->pEm);
    obj->pos.x = obj->pos.y = obj->pos.z = 0.0f;
    obj->pos_old = obj->pos;
    if (obj->type == 1) {
        if (w->Rno - 25 < 2) {
            EffectEspDelete(0, ew->EffKind, obj, 0);
            EffectEspgenDelete(0, ew->EffKind, obj);
            EffectEfmDelete(0, ew->EffKind, obj);
        }
    }
    MotionSetCore(obj, &obj->Motion, (void*) mot, 0, 0, 0, 0);
    w->Rno = rno;
    w->Timer = 0.0f;
    w->Mot_set = 1;
    if (flag) {
        w->Est_on = 1;
    } else {
        w->Est_on = 0;
    }
    switch (rno) {
    case 11:
        w->Atk_start = 42.0f;
        w->Atk_end = 54.0f;
        w->Atk_no = 0;
        break;
    case 12:
        w->Atk_start = 68.0f;
        w->Atk_end = 74.0f;
        w->Atk_no = 1;
        break;
    case 13:
        if (ew->b_0B7 == 0) {
            obj->r_no_0 = 1;
            obj->r_no_1 = 0;
            obj->r_no_2 = 0;
            obj->r_no_3 = 0;
            return;
        }
        w->Atk_start = 0.0f;
        w->Atk_end = 30.0f;
        w->Atk_no = 1;
        obj->r_no_0 = 1;
        obj->r_no_1 = 1;
        obj->r_no_2 = 0;
        obj->r_no_3 = 0;
        obj41SeReset(obj);
        obj41SeAdd(obj, 33, 1, 0.0f);
        obj41SeAdd(obj, 38, 1, 22.0f);
        EstSet(obj, -1, 0, 0, ew->EffId, 45, 0, ESP_CORE_KIND_NONE, obj, 0);
        return;
    case 14:
        w->Atk_start = 12.0f;
        w->Atk_end = 30.0f;
        w->Atk_no = 1;
        break;
    case 15:
        w->Atk_start = 16.0f;
        w->Atk_end = 30.0f;
        w->Atk_no = 1;
        break;
    case 18:
        w->Atk_start = 22.0f;
        w->Atk_end = 32.0f;
        w->Atk_no = 2;
        break;
    case 19:
        w->Atk_start = 21.0f;
        w->Atk_end = 28.0f;
        w->Atk_no = 3;
        break;
    case 23:
        w->Atk_start = 25.0f;
        w->Atk_end = 37.0f;
        w->Atk_no = 4;
        break;
    case 24:
    case 25:
    case 26:
        obj->r_no_0 = 1;
        obj->r_no_1 = 0;
        obj->r_no_2 = 0;
        obj->r_no_3 = 0;
        if (obj->type == 1) {
            EstSet(obj, -1, 0, 0, ew->EffId, 47 + (rno - 24), 0, ew->EffKind, obj, 0);
        }
        return;
    default:
        obj->r_no_0 = 1;
        obj->r_no_1 = 0;
        obj->r_no_2 = 0;
        obj->r_no_3 = 0;
        obj41SeReset(obj);
        return;
    }
    obj->r_no_0 = 1;
    obj->r_no_1 = 1;
    obj->r_no_2 = 0;
    obj->r_no_3 = 0;
}

// 13cf48: type 0 hangs on the boss's parts (FREE_OBJ41::Parts), or lies free in the world while the boss's
// routine 13 has its flag 0xB7 set; type 1 takes the boss's angle, scale and position.
static void obj41MatCalc(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    cEm* em = w->pEm;

    if (obj->type == 0) {
        if (em && w->Rno == 13 && EM3F_WK(em)->b_0B7) {
            PSMTXIdentity(obj->mat);
            TransMatrix(obj->mat, &obj->pos);
            obj->Motion.Mot_flag |= 0x40000000;
        } else if (em && em->getPartsPtr(w->Parts)) {   // the parts test is the port's guard
            cParts* parts = em->getPartsPtr(w->Parts);

            RotMatrix(obj->mat, &obj->ang);
            TransMatrix(obj->mat, &obj->pos);
            ScaleMatrix(obj->mat, &obj->scale);
            PSMTXConcat(parts->mat, obj->mat, obj->mat);
            obj->Motion.Mot_flag |= 0x40000000;
        } else {
            RotMatrix(obj->l_mat, &obj->ang);
            TransMatrix(obj->l_mat, &obj->pos);
            ScaleMatrix(obj->l_mat, &obj->scale);
            PSMTXCopy(obj->l_mat, obj->mat);
        }
    } else {
        PSMTXIdentity(obj->mat);
        if (em) {
            RotMatrix(obj->mat, &em->ang);
            ScaleMatrix(obj->mat, &em->scale);
            TransMatrix(obj->mat, &em->pos);
        }
        obj->Motion.Mot_flag |= 0x40000000;
    }
    if (obj->Motion.pMot == 0) {
        obj->partsMatCalc();
    }
    obj->partsWorldCalc();
}

// 13d0f0: blood for the weapon that hit each of the hit targets (type 0); a hit while the boss's Be_flg has
// 0x10000000 sets its Catch_ng.
static void obj41DmCk(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    cEm* em = w->pEm;
    FREE_EM3F* ew;
    cEmHit* hit;
    f32 dist;
    int near_hit;
    int est0;
    int est1;
    int any;
    int i;

    if (obj->type != 0) {
        return;
    }
    if (em == 0) {
        return;
    }
    if (em->hp <= 0) {
        return;
    }
    ew = EM3F_WK(em);
    any = 0;
    for (i = 0; i < 5; i++) {
        hit = w->pHit[i];
        if (hit == 0) {
            continue;
        }
        dist = SQRTF(hit->dmg.m_Dist);
        near_hit = 0;
        if (dist < 4000.0f) {
            near_hit = 1;
        }
        est0 = -1;
        est1 = -1;
        switch (hit->ckDmgWeapon()) {
        case 0:
            break;
        case 16:
            est0 = 9;
            break;
        case 11:
        case 12:
        case 27:
        case 29:
        case 39:
            est0 = 6;
            est1 = 7;
            any = 1;
            break;
        case 7:
        case 8:
        case 33:
            if (near_hit) {
                est0 = 5;
            } else {
                est0 = 4;
            }
            any = 1;
            break;
        case 5:
        case 6:
        case 13:
        case 15:
        case 18:
        case 19:
        case 41:
        case 44:
        case 45:
            est0 = 5;
            any = 1;
            break;
        default:
            est0 = 4;
            any = 1;
            break;
        }
        if (est0 != -1) {
            EmDmBloodSet2(w->pHit[i], ew->EffId, est0, 0, 0, 0);
        }
        if (est1 != -1) {
            EmDmBloodSet2(w->pHit[i], ew->EffId, est1, 0, 0, 0);
        }
    }
    if (ew->Be_flg & 0x10000000) {
        if (any == 1) {
            ew->Catch_ng = 1;
        }
    }
}

// 13d2c0: the attack of the object's parts `parts` against the player; 1 = hit. Outside the boss's routines
// 13..15 and at close range (L_rank < 2) it is a quarter stronger and throws the player (plObj41Damage).
static int obj41AtkCk(cObj41* obj, int parts)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    cEm* em = w->pEm;
    FREE_EM3F* ew;
    ATK_INFO atk;
    cParts* p;
    Vec* pos;
    int strong;

    if (em == 0) {
        return 0;
    }
    ew = EM3F_WK(em);
    if (em->hp <= 0 || (s16) pG->pl_life <= 0) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    if (ew->Guard_ng) {
        return 0;
    }
    if (w->Atk_no >= 5) {   // the port's guard
        return 0;
    }
    atk = obj41_atk_tbl[w->Atk_no];
    p = obj->getPartsPtr(parts);
    if (p == 0) {           // the port's guard
        return 0;
    }
    strong = 0;
    if (!(w->Rno - 13 < 3)) {
        if (ew->L_rank < 2) {
            atk.power = (u16) (int) ((f32) atk.power * 1.25f);
            strong = 1;
        }
    }
    pos = &p->world;
    if (!(EmAtkHitCk(&atk, pos, pos, 0) & 1)) {
        return 0;
    }
    VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
    QuakeExec(0, 0, 5, 20.0f, 2);
    EmPlBloodSet2(obj, pos, 1, 0xFF, 0xFF);
    if (ew->Guard_ng == 0) {
        ew->Guard_ng = 1;
        EstSet(em, -1, 0, 0, ew->EffId, 44, 0, ESP_CORE_KIND_NONE, em, 0);
        SndCall(8, 34, pos, em->id, 0, em);
    }
    if (strong) {
        if ((s16) pG->pl_life > 0) {
            SetPlDamage(em, plObj41Damage);
        }
    }
    return 1;
}

// 13d500: 1 when the player's chest (pos + 1500 up) is within 350 of one of the tentacle's parts
int Obj41CatchCk(cObj41* obj)
{
    static const u8 parts[7] = { 3, 4, 5, 6, 7, 10, 13 };
    cEm* em;
    cParts* p;
    Vec pos;
    f32 dx;
    f32 dy;
    f32 dz;
    int ret;
    int i;

    if (obj == 0) {   // the port's guard
        return 0;
    }
    em = OBJ41_WK(obj)->pEm;
    if (em == 0) {
        return 0;
    }
    if (em->hp <= 0) {
        return 0;
    }
    if ((s16) pG->pl_life <= 0) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    pos = pPL->pos;
    pos.y += 1500.0f;
    ret = 0;
    for (i = 0; i < 7; i++) {
        p = obj->getPartsPtr(parts[i]);
        if (p == 0) {   // the port's guard
            continue;
        }
        dx = p->world.x - pos.x;
        dy = p->world.y - pos.y;
        dz = p->world.z - pos.z;
        if (dx * dx + dy * dy + dz * dz < 350.0f * 350.0f) {
            ret = 1;
        }
    }
    return ret;
}

// 13d848: the hit targets' boxes are on (YAT_FLAG_ON) while the boss's Be_flg has 0x10000000, or once it is
// dead; off otherwise
static void obj41HitOnOff(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    cEm* em = w->pEm;
    int on;
    int i;

    if (obj->type != 0) {
        return;
    }
    if (em == 0) {
        return;
    }
    on = 1;
    if (0 < em->hp) {
        on = 0;
    }
    if (EM3F_WK(em)->Be_flg & 0x10000000) {
        on = 1;
    }
    if (on) {
        for (i = 0; i < 5; i++) {
            if (w->pHit[i]) {
                w->pHit[i]->hitInfo.flag |= YAT_FLAG_ON;
            }
        }
    } else {
        for (i = 0; i < 5; i++) {
            if (w->pHit[i]) {
                w->pHit[i]->hitInfo.flag &= ~YAT_FLAG_ON;
            }
        }
    }
}

// 13d8f8: type 1 is drawn only in the boss's routines 24..26
static void obj41TransSet(cObj41* obj)
{
    if (obj->type == 0) {
        obj->be_flag |= 2;
    } else if (OBJ41_WK(obj)->Rno - 24 < 3) {
        obj->be_flag |= 2;
    } else {
        obj->be_flag &= ~2;
    }
}

// 13d940: the free tentacle of routine 13 starts on the floor under the player
static void obj41FloorSet(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);

    if (w->Rno != 13 || w->pEm == 0) {
        return;
    }
    if (EM3F_WK(w->pEm)->b_0B7 == 0) {
        return;
    }
    if (w->Timer < 2.0f) {
        obj->pos.x = pPL->pos.x;
        obj->pos.z = pPL->pos.z;
        obj->pos.y = SatMgr.getFloor(&pPL->pos, 0, 600.0f, 100000.0f, 0);
    }
}

// 13d9f8: the player thrown by the tentacle: turns to (or away from) the boss and falls; the motion is entry
// 112 of the boss's archive, mirrored by the boss's routine (18, 19: side 1, 23: side 2, else at random).
static void plObj41Damage(cPlayer* pl)
{
    cEm* em;
    FREE_EM3F* ew;
    f32 d;
    int side;
    int flip;

    if (pl->pEmCatch == 0 || pPL->pEmCatch == 0) {   // the port's guard
        EndPlDamage();
        return;
    }
    pl->subArc = pl->pEmCatch->subArc;
    em = pPL->pEmCatch;
    ew = EM3F_WK(em);
    switch (pl->r_no_2) {
    case 0:
        pl->dmg.m_Timer = 10;
        PlSetDamageSe(0);
        side = 0;
        if (ew->Rno >= 18) {
            if (ew->Rno < 20) {
                side = 1;
            } else if (ew->Rno == 23) {
                side = 2;
            }
        }
        d = Muku(&pPL->pos, &em->pos, pPL->ang.y, 3.141593f);
        if (d < 0.0f) {
            d = -d;
        }
        if (side == 0) {
            flip = Rnd() & 1;
        } else if (d < 1.570796f) {
            pPL->ang.y += Muku(&pPL->pos, &em->pos, pPL->ang.y, 3.141593f);
            flip = (side != 2);
        } else {
            pPL->ang.y += Muku(&em->pos, &pPL->pos, pPL->ang.y, 3.141593f);
            flip = (side == 2);
        }
        if (flip) {
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 112), 0, 5, 0x41, 0);
        } else {
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 112), 0, 5, 1, 0);
        }
        em3fPlSEReset();
        pl->r_no_2++;
    case 1:
        if (MotionMove(pPL, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    pl->subArc = pl->subArc2;
}

// 13dc10
void em3fPlSEReset()
{
    em3f_pl_se_cnt = 0;
}

// 13dc20: plays the next sound of `tbl` (count, then { frame, block, number } each) when the player's motion
// reaches its frame; 1 when one was played. em3fPlSEReset starts a table over.
int em3fPlSECtrl(u16* tbl)
{
    u16* p;

    if (em3f_pl_se_cnt < tbl[0]) {
        p = tbl + em3f_pl_se_cnt * 3 + 1;
        if (pPL->Motion.Mot_frame < (f32) p[0]) {
            return 0;
        }
        SndCall(p[1], p[2], &pPL->pos, 0, 0, 0);
        em3f_pl_se_cnt++;
        return 1;
    }
    return 0;
}

// 13dcd0: clears the timed sounds. The PS2 loop runs over 8 entries of arrays that hold 4, which clears the
// work from Se_mot up to Se_cnt and nothing else: written as that.
static void obj41SeReset(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    int i;

    for (i = 0; i < 4; i++) {
        w->Se_mot[i] = 0;
        w->Se_frame[i] = 0.0f;
        w->Se_no[i] = 0;
        w->Se_done[i] = 0;
        w->Se_flag[i] = 0;
    }
    w->Se_cnt = 0;
}

// 13dd30: sound `no` (block 8) at `frame` of the current motion; flag bit0: at the object. The PS2 tests
// Se_cnt < 8 (see obj41SeReset); it only ever adds two.
static int obj41SeAdd(cObj41* obj, u8 no, u8 flag, f32 frame)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    int i;

    if (!(w->Se_cnt < 4)) {
        return 0;
    }
    i = w->Se_cnt;
    w->Se_mot[i] = obj->Motion.pMot;
    w->Se_no[i] = no;
    w->Se_frame[i] = frame;
    w->Se_done[i] = 0;
    w->Se_flag[i] = flag;
    w->Se_cnt++;
    return 1;
}

// 13dd98
static void obj41SeMove(cObj41* obj)
{
    FREE_OBJ41* w = OBJ41_WK(obj);
    cEm* em = w->pEm;
    Vec pos;
    int i;

    if (em == 0) {   // the port's guard
        return;
    }
    for (i = 0; i < w->Se_cnt && i < 4; i++) {
        if (w->Se_mot[i] == 0) {
            continue;
        }
        if (w->Se_mot[i] != (void*) obj->Motion.pMot) {
            continue;
        }
        if (w->Se_done[i]) {
            if (!(obj->Motion.Mot_frame < w->Se_frame[i])) {
                continue;
            }
            w->Se_done[i] = 0;
        }
        if (!(w->Se_frame[i] <= obj->Motion.Mot_frame)) {
            continue;
        }
        pos = em->pos;
        if (w->Se_flag[i] & 1) {
            pos = obj->pos;
        }
        SndCall(8, w->Se_no[i], &pos, em->id, 0, em);
        w->Se_done[i] = 1;
    }
}

// 320cf8 .. 320de8: the boss's cloths (parts 48..53 and 38..47); same layout as em30's tables
static u8 em3fClothP[6] = { 48, 49, 50, 51, 52, 53 };
static u8 em3fClothUp[6] = { 0xFF, 48, 49, 0xFF, 51, 52 };
static u8 em3fClothDp[6] = { 49, 50, 0xFF, 52, 53, 0xFF };
static u8 em3fClothLp[6] = { 0xFF, 0xFF, 0xFF, 48, 49, 50 };
static u8 em3fClothRp[6] = { 51, 52, 53, 0xFF, 0xFF, 0xFF };
static f32 em3fClothMax[6] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
static f32 em3fClothWindS[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static f32 em3fClothWindR[6] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };

static u8 em3fClothP2[10] = { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47 };
static u8 em3fClothUp2[10] = { 0xFF, 38, 0xFF, 40, 0xFF, 42, 43, 0xFF, 45, 46 };
static u8 em3fClothDp2[10] = { 39, 0xFF, 41, 0xFF, 43, 44, 0xFF, 46, 47, 0xFF };
static u8 em3fClothLp2[10] = { 0xFF, 0xFF, 0xFF, 0xFF, 45, 46, 47, 0xFF, 0xFF, 0xFF };
static u8 em3fClothRp2[10] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 42, 43, 44 };
static f32 em3fClothMax2[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

// 1bca38: cloth 1, 6 nodes, gravity 30, damping 0.9. At_num is 4 with no collision table, as on the PS2.
void Em3fClothSet1(cEm* em, CLOTH_INFO* c)
{
    c->Flag = 0x100;
    c->pEm_at = em;
    c->Num = 6;
    c->pCloth = em3fClothP;
    c->pLeft = em3fClothLp;
    c->pRight = em3fClothRp;
    c->pParent = em3fClothUp;
    c->pChild = em3fClothDp;
    c->pMax = em3fClothMax;
    c->pWindSin = em3fClothWindS;
    c->pWindRate = em3fClothWindR;
    c->At_num = 4;
    c->Gravity = 30.0f;
    c->Rate = 0.9f;
    c->Bundle_num = 20;
    c->Stretchy = 1.0f;
    c->pUpLeft = 0;
    c->pUpRight = 0;
    c->pAtset = 0;
    c->pGravity = 0;
    c->pRate = 0;
    c->WindSin = 0.0f;
    c->Move_rate = 0.0f;
    c->pPtbl = 0;
    PenClothSet(em, c, 100.0f);
}

// 1bcb40
void Em3fClothMove1(cEm* em, CLOTH_INFO* c)
{
    PenClothMove3(em, c);
}

// 1bcb60: cloth 2, 10 nodes, gravity 10, damping 0.5, Stretchy 0.05
void Em3fClothSet2(cEm* em, CLOTH_INFO* c)
{
    c->Num = 10;
    c->pCloth = em3fClothP2;
    c->pLeft = em3fClothLp2;
    c->pRight = em3fClothRp2;
    c->pParent = em3fClothUp2;
    c->pChild = em3fClothDp2;
    c->pMax = em3fClothMax2;
    c->Gravity = 10.0f;
    c->Rate = 0.5f;
    c->Stretchy = 0.05f;
    c->pUpLeft = 0;
    c->pUpRight = 0;
    c->pWindSin = 0;
    c->pWindRate = 0;
    c->pAtset = 0;
    c->pGravity = 0;
    c->pRate = 0;
    c->At_num = 0;
    c->pEm_at = em;
    c->Bundle_num = 0;
    c->WindSin = 0.0f;
    c->Move_rate = 0.0f;
    c->Flag = 0;
    c->pPtbl = 0;
    PenClothSet(em, c, 100.0f);
}

// 1bcc38
void Em3fClothMove2(cEm* em, CLOTH_INFO* c)
{
    PenClothMove3(em, c);
}

// 1bcc58
void Em3fClothReset(cEm* em)
{
    em->be_flag &= ~0x00E00000;
}
#endif
