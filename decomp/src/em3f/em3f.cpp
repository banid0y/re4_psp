// em3f module (PS2 em3f.rel, Separate Ways only): the boss of the last chapter, fought in room r51d.
// A robed enemy with two tentacle objects (cObj41): it walks, jumps between the levels of the room, stabs and
// sweeps with the tentacles (answered with the action button), shoots, charges and catches the player.

#include "atari.h"
#include "light.h"
#include "dmg.h"
#include "ctrl.h"
#include "em_mod.h"
#include "objWep.h"
#include "em3f.h"
#include "obj41.h"
#include "em10.h"
#include "emhit.h"
#include "em_set.h"
#include "em_sub.h"
#include "em_cloth.h"
#include "at_mod.h"
#include "atari_init.h"
#include "esp.h"
#include "est.h"
#include "motion.h"
#include "route_ck.h"
#include "act_btn.h"
#include "sscrn.h"
#include "snd.h"
#include "pad.h"
#include "player.h"
#include "pl_sub.h"
#include "pl_wep.h"
#include "rnd.h"
#include "global.h"
#include "math_sub.h"
#include "quake.h"
#include "game.h"
#include "em.h"
#include "cam_ctrl.h"
#include "sofdec.h"
#include "fade.h"
#include <dolphin/os.h>
#include "wep_mod.h"

// The room r51d reads these three by their PS2 work offsets (R51D_EM_WK).
typedef char em3f_ck_die_end[offsetof(FREE_EM3F, Die_end) == 286 ? 1 : -1];
typedef char em3f_ck_phase_end[offsetof(FREE_EM3F, Phase_end) == 1376 ? 1 : -1];
typedef char em3f_ck_phase_go[offsetof(FREE_EM3F, Phase_go) == 1377 ? 1 : -1];

// World position of a parts, the model's own when the parts is missing (the PS2 code does not check).
static inline Vec* em3fPartsPos(cEm* em, int no)
{
    cParts* p = em->getPartsPtr(no);

    return p ? &p->world : &em->pos;
}
typedef char em3f_ck_size[sizeof(FREE_EM3F) <= 0xDE0 - 0x3E0 ? 1 : -1];

#define EM3F_OBJ(w, n) ((cObj*) (w)->pObj41[n])
#define EM3F_EST(em, w, id) EstSet(em, -1, 0, 0, (w)->EffId, id, 0, ESP_CORE_KIND_NONE, em, 0)

static void em3f_R0_Init(cEm3f* em);
static void em3f_R0_Move(cEm3f* em);
static void em3f_R0_Damage(cEm3f* em);
static void em3f_R0_Die(cEm3f* em);
static void em3f_R1_br_Dummy(cEm3f* em);
static void em3f_R1_Appear(cEm3f* em);
static void em3f_R1_Wait(cEm3f* em);
static void em3f_R1_Threat(cEm3f* em);
static void em3f_R1_Walk(cEm3f* em);
static void em3f_R1_WalkFast(cEm3f* em);
static void em3f_R1_BackStep(cEm3f* em);
static void em3f_R1_Run(cEm3f* em);
static void em3f_R1_WalkStart(cEm3f* em);
static void em3f_R1_Jump1(cEm3f* em);
static void em3f_R1_Jump2(cEm3f* em);
static void em3f_R1_Jump3(cEm3f* em);
static void em3f_R1_br_Swing(cEm3f* em);
static void em3f_R1_Swing(cEm3f* em);
static void em3f_R1_Swing2(cEm3f* em);
static void em3f_R1_Stab(cEm3f* em);
static void em3f_R1_StabUp(cEm3f* em);
static void em3f_R1_StabDown(cEm3f* em);
static void em3f_R1_Dash(cEm3f* em);
static void em3f_R1_Shot(cEm3f* em);
static void em3f_R1_Sweep(cEm3f* em);
static void em3f_R1_Sweep2(cEm3f* em);
static void em3f_R1_br_Grab(cEm3f* em);
static void em3f_R1_Grab(cEm3f* em);
static void em3f_R1_GrabHit(cEm3f* em);
static void em3f_R1_GrabKill(cEm3f* em);
static void em3f_R1_br_Catch(cEm3f* em);
static void em3f_R1_Catch(cEm3f* em);
static void em3f_R1_CatchHold(cEm3f* em);
static void em3f_R1_CatchEscape(cEm3f* em);
static void em3f_R1_CatchKill(cEm3f* em);
static void em3f_R1_CatchMiss(cEm3f* em);
static void em3f_R2_Dmg0(cEm3f* em);
static void em3f_R2_Dmg1(cEm3f* em);
static void em3f_R2_Dmg2(cEm3f* em);
static void em3f_R2_Dmg3(cEm3f* em);
static void em3f_R2_Dmg4(cEm3f* em);
static void em3f_R2_Dmg5(cEm3f* em);
static void em3f_R2_Down(cEm3f* em);
static void em3f_R2_Dmg7(cEm3f* em);
static void em3f_R2_Dmg8(cEm3f* em);
static void em3f_R3_Die(cEm3f* em);

static void em3fPlCk(cEm3f* em);
static void em3fModelSet(cEm3f* em);
static void em3fDamageCk(cEm3f* em);
static void em3fThink(cEm3f* em);
static int em3fDieCk(cEm3f* em);
static int em3fThreatThink(cEm3f* em);
static void em3fWaitClr(cEm3f* em);
static void em3fGaugeMove(cEm3f* em);
static int em3fWaitCk(cEm3f* em);
static int em3fSetRno(cEm3f* em, s16 no, u8 flag);
static int em3fNextCk(cEm3f* em);
static int em3fNearCk(cEm3f* em);
static int em3fStabUpCk(cEm3f* em);
static int em3fStabDownCk(cEm3f* em);
static int em3fJumpCk(cEm3f* em);
static void em3fTurnPosSet(cEm3f* em, Vec* pos);
static void em3fTurnRateSet(cEm3f* em, f32 rate);
static void em3fTurnTimeSet(cEm3f* em, f32 time);
static void em3fTurnMove(cEm3f* em);
static void em3fNeckMove(cEm3f* em);
static void em3fWaistMove(cEm3f* em);
static void em3fCatchInit(cEm3f* em);
static void em3fBlendCalc(cEm3f* em);
static void em3fBlendMotSet(cEm3f* em, void* m0, void* m1, void* m2, void* s0, void* s1, void* s2, int attr, int hokan);
static int em3fDashHitCk(cEm3f* em);
static int em3fShot(cEm3f* em);
static int em3fGrabHitCk(cEm3f* em);
static void em3fSubMotMove(cEm3f* em);
static void em3fDmgPtClr(cEm3f* em);
static void em3fDmgPt2Clr(cEm3f* em);
static void em3fDmgPt2Move(cEm3f* em);
static int em3fHeightCk(cEm3f* em, int mode);
static void em3fActAdjust(cEm3f* em);
static void em3fSpeedUp(cEm3f* em);
static void em3fSpeedDown(cEm3f* em);
static void em3fSpeedSub(cEm3f* em, f32 sub, f32 min);
static void em3fSpeedClr(cEm3f* em);
static void em3fSpeedMove(cEm3f* em);
static void em3fAtkSwOff(cEm3f* em);
static void em3fAtkSwOn(cEm3f* em);
static void em3fSeReset(cEm3f* em);
static void em3fSeAdd(cEm3f* em, u8 se, u8 flag, u8 keep, f32 frame);
static void em3fSeMove(cEm3f* em);
static void em3fCatchCnt(cEm3f* em);
static void em3fActSet(cEm3f* em, int mode, int type, f32 start, f32 end);
static f32 em3fActTime(cEm3f* em, f32 time);
static int em3fActCk(cEm3f* em);
static void em3fPosKeep(cEm3f* em);
static void em3fActGuard(cEm3f* em);
static void em3fActGuardCatch(cEm3f* em);
static void em3fActGuardB(cEm3f* em);
static void em3fActGuardC(cEm3f* em);
static void em3fActStick(cEm3f* em);
static void plem3f_GrabHit(cPlayer* pl);
static void plem3f_GrabKill(cPlayer* pl);
static void plem3f_CatchHold(cPlayer* pl);
static void plem3f_CatchEscape(cPlayer* pl);
static void plem3f_CatchKill(cPlayer* pl);

// D_10780
static Em3fFunc em3f_R0_tbl[] = { em3f_R0_Init, em3f_R0_Move, em3f_R0_Damage, em3f_R0_Die };
// D_10790
static Em3fFunc em3f_R3_tbl[] = { em3f_R3_Die };
// D_10798
static u16 em3f_flip_tbl[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x11,
    0x16, 0x17, 0x18, 0x19, 0x12, 0x13, 0x14, 0x15, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35
};
// D_10848: the weapon object put in the player's hand while caught
static cObj* em3f_pl_wep_obj;
// D_10850: { branch check, routine } per r_no_1
static Em3fFunc em3f_R1_tbl[][2] = {
    { em3f_R1_br_Dummy, em3f_R1_Appear },       // 0
    { em3f_R1_br_Dummy, em3f_R1_Wait },         // 1
    { em3f_R1_br_Dummy, em3f_R1_Threat },       // 2
    { em3f_R1_br_Dummy, em3f_R1_Walk },         // 3
    { em3f_R1_br_Dummy, em3f_R1_WalkFast },     // 4
    { em3f_R1_br_Dummy, em3f_R1_BackStep },     // 5
    { em3f_R1_br_Dummy, em3f_R1_Run },          // 6
    { em3f_R1_br_Dummy, em3f_R1_WalkStart },    // 7
    { em3f_R1_br_Dummy, em3f_R1_Jump1 },        // 8
    { em3f_R1_br_Dummy, em3f_R1_Jump2 },        // 9
    { em3f_R1_br_Dummy, em3f_R1_Jump3 },        // 10
    { em3f_R1_br_Swing, em3f_R1_Swing },        // 11
    { em3f_R1_br_Dummy, em3f_R1_Swing2 },       // 12
    { em3f_R1_br_Dummy, em3f_R1_Stab },         // 13
    { em3f_R1_br_Dummy, em3f_R1_StabUp },       // 14
    { em3f_R1_br_Dummy, em3f_R1_StabDown },     // 15
    { em3f_R1_br_Dummy, em3f_R1_Dash },         // 16
    { em3f_R1_br_Dummy, em3f_R1_Shot },         // 17
    { em3f_R1_br_Dummy, em3f_R1_Sweep },        // 18
    { em3f_R1_br_Dummy, em3f_R1_Sweep2 },       // 19
    { em3f_R1_br_Grab, em3f_R1_Grab },          // 20
    { em3f_R1_br_Dummy, em3f_R1_GrabHit },      // 21
    { em3f_R1_br_Dummy, em3f_R1_GrabKill },     // 22
    { em3f_R1_br_Catch, em3f_R1_Catch },        // 23
    { em3f_R1_br_Dummy, em3f_R1_CatchHold },    // 24
    { em3f_R1_br_Dummy, em3f_R1_CatchEscape },  // 25
    { em3f_R1_br_Dummy, em3f_R1_CatchKill },    // 26
    { em3f_R1_br_Dummy, em3f_R1_CatchMiss }     // 27
};
// D_10930
static Em3fFunc em3f_R2_tbl[] = {
    em3f_R2_Dmg0, em3f_R2_Dmg1, em3f_R2_Dmg2, em3f_R2_Dmg3, em3f_R2_Dmg4,
    em3f_R2_Dmg5, em3f_R2_Down, em3f_R2_Dmg7, em3f_R2_Dmg8
};

// 000100
extern "C" void _prolog()
{
    EmInitFunc = Em3fInit;
}

// 000118
extern "C" void _epilog()
{
}

// 000120
extern "C" void _unresolved()
{
}

// 000128
void Em3fInit(cEm* em)
{
    new (em) cEm3f();
}

cEm3f::~cEm3f()
{
}

// 000158
void cEm3f::move()
{
    cEm3f* em = this;
    FREE_EM3F* w = EM3F_WK(em);
    f32 l;

    if (em->r_no_0 != 0) {
        if (em3fDieCk(em) == 0) {
            em3fDmgPt2Move(em);
            em3fDamageCk(em);
        }
    }
    w->Be_flg &= 0xF76EE8EE;
    if (em->r_no_0 != 0) {
        em3fPlCk(em);
    }
    em3f_R0_tbl[em->r_no_0](em);
    RotMatrix(em->mat, &em->ang);
    TransMatrix(em->mat, &em->pos);
    em3fNeckMove(em);
    em3fWaistMove(em);
    em->partsWorldCalc();
    l = VEC_DISTXZ(&em->pos_old, &em->pos);
    EmAtCheck(em);
    em->atari.move();
    if (w->Be_flg & 0x10) {
        SatMgr.checkAir(em, 0x1C2810);
    } else {
        SatMgr.check(em, 0);
    }
    em->pXFlip = em3f_flip_tbl;
    Em3fClothMove1(em, &w->cloth1);
    Em3fClothMove2(em, &w->cloth2);
    Em3fClothReset(em);
    if (VEC_DISTXZ(&em->pos, &em->pos_old) < l * 0.5f) {
        w->HoseiCnt++;
    } else {
        w->HoseiCnt = 0;
    }
    if (em->r_no_0 != 0) {
        em3fSeMove(em);
    }
    if (w->Be_flg & 0x20000000) {
        w->Flash_cnt++;
        if ((s16) w->Flash_cnt >= 5) {
            w->Flash_cnt = 0;
        }
    }
    if (w->Timer < 99999.0f) {
        w->Timer += 1.0f;
    }
}

// 0003B8
static void em3f_R0_Init(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 z;

    // ? PS2 +0x4C7: *(u8*)(em + 1223) = 1 (cEm byte with no confirmed counterpart in our cEm; the store is left out)
    em3fModelSet(em);
    EspDataLoad((u32) ARC(4), EM3F_EFF, 0);
    w->EffKind = EspPullCoreKind();
    Em3fClothSet1(em, &w->cloth1);
    Em3fClothSet2(em, &w->cloth2);
    em->Motion.pAttachCam = (ATTACH_CAMERA*) MEM_ALLOC(0x98, 1, 0xD);
    em->LightInfo.init2(0, 1, &((Vec){ 0.0f, 0.0f, 0.0f }), &((Vec){ 1000.0f, 1000.0f, 0.0f }), 2);
    em->setTarget(5, 0.0f, 0.0f, 0.0f);
    em->atari.init(0.0f, 0.0f, 0.0f, 450.0f, 550.0f, 550.0f, 800.0f, 1, 0x2000, 10);
    YarareInit(em, 0.0f, -100.0f, -50.0f, 300.0f, 380.0f, 1, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[0], 0.0f, -40.0f, 10.0f, 150.0f, 115.0f, 5, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[1], -250.0f, 0.0f, 0.0f, 130.0f, 250.0f, 6, (YARARE_ATARI_FLAG) 3);
    YarareAdd(em, &w->hit[2], 0.0f, 0.0f, 0.0f, 130.0f, 250.0f, 12, (YARARE_ATARI_FLAG) 3);
    YarareAdd(em, &w->hit[3], -300.0f, 0.0f, 0.0f, 130.0f, 300.0f, 9, (YARARE_ATARI_FLAG) 3);
    YarareAdd(em, &w->hit[4], 0.0f, 0.0f, 0.0f, 130.0f, 300.0f, 15, (YARARE_ATARI_FLAG) 3);
    YarareAdd(em, &w->hit[5], 0.0f, -100.0f, 0.0f, 200.0f, 200.0f, 20, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[6], 0.0f, -100.0f, 0.0f, 200.0f, 200.0f, 24, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[7], 0.0f, 0.0f, 0.0f, 200.0f, 200.0f, 21, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[8], 0.0f, 0.0f, 0.0f, 200.0f, 200.0f, 25, YAT_FLAG_ON);
    YarareAdd(em, &w->hit[9], 0.0f, 0.0f, 50.0f, 110.0f, 0.0f, 35, (YARARE_ATARI_FLAG) 4);
    em->scale.x = 1.0f;
    em->scale.y = 1.0f;
    em->scale.z = 1.0f;
    em->hp = em->hp_max;
    em->l_pl = 1.0e8f;
    w->EffId = EM3F_EFF;
    w->Pl_dir = 0.0f;
    w->Pl_rot = 0.0f;
    w->L_rank = 4;
    w->Route_rank = 4;
    w->Rno = -1;
    w->Rno_old = -2;
    w->Rno_old2 = -3;
    z = w->Pl_dir;
    w->Neck_y = z;
    w->Neck_x = z;
    w->Dmg_cnt = 0;
    w->Shot_cnt = 0;
    w->b_11D = 0;
    w->Catch_ng = 0;
    w->Sub_mot = 0;
    w->f_088 = z;
    w->Hp_rate = 1.0f;
    w->Die_end = 0;
    w->Phase_go = 0;
    w->Phase_end = 0;
    w->Act_type = 0;
    w->Repeat = 0;
    w->Catch_cnt = 0;
    w->Movie_set = 0;
    em3fWaitClr(em);
    em3fSpeedClr(em);
    em3fDmgPt2Clr(em);
    em3fDmgPtClr(em);
    em3fSeReset(em);
    em3fAtkSwOn(em);
    w->Flash_cnt = 0;
    em3f_pl_wep_obj = 0;
    if (pG->room_id == 0x51D) {
        em3fSetRno(em, 0, 0);
    } else {
        em3fSetRno(em, 1, 0);
            return;
    }
    em3f_R0_Move(em);
}

// 000838
static void em3f_R0_Move(cEm3f* em)
{
    em3f_R1_tbl[em->r_no_1][0](em);
    em3f_R1_tbl[em->r_no_1][1](em);
}

// 0008A0
static void em3f_R1_br_Dummy(cEm3f* em)
{
}

// 0008A8: waits for the room to start it (cEm::flag bit0 / bit1)
static void em3f_R1_Appear(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(72), 0, 0, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(80), 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(96), 0);
        w->Timer = 0.0f;
        em->r_no_2++;
    case 1:
        if ((em->flag & 1) || (em->flag & 2)) {
            em->r_no_2++;
        }
        break;
    case 2:
        if (pG->room_id != 0x51D) {
            if (MotionMove(em, 0) != 0 || (em->flag & 2)) {
                em3fSetRno(em, 1, 0);
            }
        } else {
            MotionMove(em, 0);
            if (em->flag & 2) {
                MotionSetCore(em, &em->Motion, ARC(14), 0, 0, 1, 0);
                MotionMove(em, 0);
                em->be_flag |= 0x200000;
                em3fSetRno(em, 1, 0);
            }
        }
        break;
    }
}

// 000A58
static void em3f_R1_Wait(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    em3fGaugeMove(em);
    switch (em->r_no_2) {
    case 0:
        w->Timer = 0.0f;
        em->r_no_2++;
    case 1:
        MotionSetCore(em, &em->Motion, ARC(14), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(80), 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(96), 0);
        em->r_no_2++;
        break;
    case 2:
        MotionMove(em, 0);
        em3fThink(em);
        break;
    }
}

// 000B58
static void em3f_R1_Threat(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    em3fGaugeMove(em);
    if (em3fWaitCk(em) == 1) {
        em3fThreatThink(em);
    }
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(73), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(80), 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(96), 0);
        em3fSeReset(em);
        em3fSeAdd(em, 57, 0, 0, 10.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 000C78
static void em3f_R1_Walk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(19), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 0, 1, 0, 11.0f);
        em3fSeAdd(em, 1, 1, 0, 28.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (em->Motion.Hokan_cnt == 0) {
            em->ang.y += Muku(&em->pos, &w->Pl_pos, em->ang.y, 0.05235988f);
            em->ang.y = LIMIT_ANGLE(em->ang.y);
        }
        MotionMove(em, 0);
        em3fSubMotMove(em);
        em3fThink(em);
        break;
    }
}

// 000E08
static void em3f_R1_WalkFast(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(15), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 0, 1, 0, 10.0f);
        em3fSeAdd(em, 1, 1, 0, 26.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (em->Motion.Hokan_cnt == 0) {
            em->ang.y += Muku(&em->pos, &w->Pl_pos, em->ang.y, 0.06981317f);
            em->ang.y = LIMIT_ANGLE(em->ang.y);
        }
        MotionMove(em, 0);
        em3fSubMotMove(em);
        em3fThink(em);
        break;
    }
}

// 000F98
static void em3f_R1_BackStep(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(70), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 54, 0, 0, 12.0f);
        em3fSeAdd(em, 53, 0, 0, 13.0f);
        em3fSeAdd(em, 0, 0, 0, 22.0f);
        em3fSeAdd(em, 1, 0, 0, 25.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 0010B0: runs at the player, then stops, jumps down or goes into the grab
static void em3f_R1_Run(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(21), 0, 5, 5, 0);
        em3fSpeedClr(em);
        EM3F_EST(em, w, 11);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (em->Motion.Hokan_cnt == 0) {
            em->ang.y += Muku(&em->pos, &w->Pl_pos, em->ang.y, 0.3141593f);
            em->ang.y = LIMIT_ANGLE(em->ang.y);
        }
        if (MotionMove(em, 0) != 0) {
            MotionSetCore(em, &em->Motion, ARC(22), 0, 0, 5, 0);
            em3fSeReset(em);
            em3fSeAdd(em, 52, 0, 1, 0.0f);
            em3fSeAdd(em, 32, 0, 0, 0.0f);
            em->r_no_2++;
        }
        break;
    case 2:
        em->ang.y += Muku(&em->pos, &w->Pl_pos, em->ang.y, 0.3141593f);
        em->ang.y = LIMIT_ANGLE(em->ang.y);
        MotionMove(em, 0);
        RouteCkPosToPosDis(&em->pos, &pPL->pos);
        em3fSpeedUp(em);
        em3fSpeedMove(em);
        if ((VEC_DISTXZ(&em->pos, &pPL->pos) < 2500.0f && em3fHeightCk(em, 4) == 1)
            || em3fJumpCk(em) == 1 || 150.0f <= w->Timer) {
            MotionSetCore(em, &em->Motion, ARC(23), 0, 2, 5, 0);
            EM3F_EST(em, w, 13);
            em->r_no_2++;
        } else {
            EM3F_EST(em, w, 12);
        }
        break;
    case 3:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        em3fSpeedSub(em, 50.0f, 0.0f);
        em3fSpeedMove(em);
        if (em3fJumpCk(em) == 1) {
            em3fSetRno(em, 8, 0);
        } else if ((w->Be_flg & 1) && w->L_rank < 2) {
            em3fSetRno(em, 20, w->Repeat == 0 ? 2 : 6);
            return;
        }
        break;
    }
    if (w->Rno == 6 && em->r_no_2 == 2) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
}

// 0015A0
static void em3f_R1_WalkStart(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(18), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 0, 0, 0, 19.0f);
        em3fSeAdd(em, 1, 0, 0, 40.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 4, 0);
        }
        break;
    }
}

// 001680
static void em3f_R1_Jump1(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(16), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 54, 0, 0, 15.0f);
        em3fSeAdd(em, 53, 0, 0, 18.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        MotionMove(em, 0);
        if (35.0f <= w->Timer) {
            EM3F_EST(em, w, 15);
            SndCall(8, 4, &em->pos, em->id, 0, em);
            em->r_no_2++;
        }
        break;
    case 2:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Timer < 45.0f) {
        em->atari.m_flag &= 0xFEFF;
        w->Be_flg |= 0x10010;
    } else {
        em->atari.m_flag |= 0x300;
    }
}

// 001840
static void em3f_R1_Jump2(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(20), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 54, 0, 0, 13.0f);
        em3fSeAdd(em, 53, 0, 0, 14.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        MotionMove(em, 0);
        if (36.0f <= w->Timer) {
            EM3F_EST(em, w, 15);
            SndCall(8, 4, &em->pos, em->id, 0, em);
            em->r_no_2++;
        }
        break;
    case 2:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Timer < 40.0f) {
        em->atari.m_flag &= 0xFEFF;
        w->Be_flg |= 0x10010;
    } else {
        em->atari.m_flag |= 0x300;
    }
    em3fTurnMove(em);
}

// 001A08
static void em3f_R1_Jump3(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(17), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(75), 1);
        EM3F_EST(em, w, 14);
        em3fSeReset(em);
        em3fSeAdd(em, 22, 0, 0, 14.0f);
        em3fSeAdd(em, 23, 0, 0, 23.0f);
        em3fSeAdd(em, 54, 0, 0, 35.0f);
        em3fSeAdd(em, 53, 0, 0, 36.0f);
        em3fSeAdd(em, 4, 0, 0, 61.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Timer < 64.0f) {
        em->atari.m_flag &= 0xFEFF;
        w->Be_flg |= 0x10010;
    } else {
        em->atari.m_flag |= 0x300;
    }
    em3fTurnMove(em);
}

// The action button of the tentacle attacks: L+R guards, A+B picks the answer by the hits left.
#define EM3F_ACT_SET(em, w)                                                                                                   \
    do {                                                                                                                      \
        if ((w)->Act_type == 0) {                                                                                             \
            ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuard, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC, DISP_L_R,       \
                       ACT_FUNC_NORMAL, 0);                                                                                   \
        } else if ((w)->Atk_cnt >= 2) {                                                                                       \
            ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuardB, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC, DISP_A_B,      \
                       ACT_FUNC_NORMAL, 0);                                                                                   \
        } else {                                                                                                              \
            ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuardC, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC, DISP_A_B,      \
                       ACT_FUNC_NORMAL, 0);                                                                                   \
        }                                                                                                                     \
    } while (0)

// 001BE8
static void em3f_R1_br_Swing(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if ((s16) em->hp > 0 && em->r_no_2 != 0 && w->Catch_ng != 0) {
        em3fSetRno(em, 27, 0);
    }
}

// 001C28
static void em3f_R1_Swing(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        em3fBlendCalc(em);
        em3fBlendMotSet(em, ARC(27), ARC(68), ARC(69), 0, 0, 0, 1, 5);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(76), 1);
        em3fActSet(em, 4, 1, 19.0f, 44.0f);
        em3fSeReset(em);
        em3fSeAdd(em, 31, 0, 0, 18.0f);
        em3fSeAdd(em, 21, 0, 0, 36.0f);
        em3fSeAdd(em, 22, 0, 0, 37.0f);
        em3fSeAdd(em, 23, 0, 0, 60.0f);
        em3fSeAdd(em, 38, 0, 0, 70.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            if (w->Act_done == 1) {
                if (em3fNextCk(em) == 1) {
                    break;
                }
                em3fAtkSwOff(em);
            }
            if (em3fNearCk(em) == 1) {
                em3fSetRno(em, 2, 0);
            } else {
                em3fSetRno(em, 1, 0);
            }
        } else if (em3fActCk(em) == 1) {
            ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuardCatch, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                       w->Act_type == 0 ? DISP_L_R : DISP_A_B, ACT_FUNC_NORMAL, 0);
        }
        break;
    }
    if (w->Timer < 40.0f) {
        w->Be_flg |= 0x200;
    } else if (w->Timer < 63.0f) {
        w->Be_flg |= 0x400;
    }
    if (25.0f <= w->Timer && w->Timer < 43.0f) {
        w->Be_flg |= 0x10000000;
    } else {
        w->Be_flg &= ~0x10000000;
    }
    if (21.0f <= w->Timer && w->Timer < 44.0f) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
}

// 001F60
static void em3f_R1_Swing2(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;

    switch (em->r_no_2) {
    case 0:
        em3fBlendCalc(em);
        em3fBlendMotSet(em, ARC(24), ARC(25), ARC(26), 0, 0, 0, 1, 5);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(77), 1);
        em3fTurnRateSet(em, 0.05235988f);
        em3fTurnTimeSet(em, 55.0f);
        em3fSeReset(em);
        em3fSeAdd(em, 20, 0, 0, 15.0f);
        em3fSeAdd(em, 21, 0, 0, 68.0f);
        em3fSeAdd(em, 22, 0, 0, 69.0f);
        em3fSeAdd(em, 23, 0, 0, 99.0f);
        em3fSeAdd(em, 38, 0, 0, 121.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            if (em3fNearCk(em) == 1) {
                em3fSetRno(em, 2, 0);
            } else {
                em3fSetRno(em, 1, 0);
            }
        }
        break;
    }
    if (w->Timer < 68.0f) {
        w->Be_flg |= 0x200;
        pos = pPL->pos;
        em3fTurnPosSet(em, &pos);
        em3fTurnMove(em);
    } else if (w->Timer < 115.0f) {
        w->Be_flg |= 0x400;
    }
    if (15.0f <= w->Timer && w->Timer < 65.0f) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
}

// hits left of a stab series by the life left
#define EM3F_ATK_CNT(w, a, b, c, d) ((w)->Hp_rate < 0.25f ? (a) : (w)->Hp_rate < 0.5f ? (b) : (w)->Hp_rate < 0.75f ? (c) : (d))

// 002210: repeated stabs from the ground
static void em3f_R1_Stab(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(43), 0, 5, 5, 0);
        EM3F_EST(em, w, 22);
        w->b_0B7 = 0;
        em3fSeReset(em);
        em3fSeAdd(em, 19, 0, 0, 8.0f);
        em3fSeAdd(em, 22, 0, 0, 29.0f);
        em3fSeAdd(em, 21, 0, 0, 30.0f);
        em3fSeAdd(em, 47, 0, 0, 35.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        MotionMove(em, 0);
        if (35.0f <= w->Timer) {
            em->r_no_2++;
        }
        break;
    case 2:
        if (MotionMove(em, 0) != 0) {
            MotionSetCore(em, &em->Motion, ARC(44), 0, 0, 5, 0);
            em3fActSet(em, 1, 0, 0.0f, 999.0f);
            w->Atk_timer = em3fActTime(em, 25.0f);
            w->Atk_cnt = EM3F_ATK_CNT(w, 4, 3, 2, 1);
            em->r_no_2++;
        }
        break;
    case 3:
        EM3F_EST(em, w, 23);
        MotionMove(em, 0);
        if (w->Act_done == 1) {
            w->Atk_timer = 0.0f;
        } else {
            w->Atk_timer -= 1.0f;
        }
        if (w->Atk_timer <= 0.0f) {
            w->b_0B7 = 1;
            MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(90), 1);
            if (w->Atk_cnt < 2) {
                w->Atk_timer = 28.0f;
            } else {
                w->Atk_timer = 36.0f;
            }
            em->r_no_2++;
        }
        break;
    case 4:
        EM3F_EST(em, w, 23);
        MotionMove(em, 0);
        w->Atk_timer -= 1.0f;
        if (w->Atk_timer <= 0.0f) {
            w->Atk_cnt--;
            if (w->Atk_cnt > 0 && w->Guard_ng == 0 && (!(w->Be_flg & 1) || w->L_rank > 0)) {
                em3fActSet(em, 2, 0, 0.0f, 999.0f);
                w->Atk_timer = em3fActTime(em, 25.0f);
                em->r_no_2 = 3;
            } else {
                w->b_0B7 = 0;
                EM3F_EST(em, w, 24);
                MotionSetCore(em, &em->Motion, ARC(45), 0, 0, 5, 0);
                MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(91), 1);
                em3fSeReset(em);
                em3fSeAdd(em, 23, 0, 0, 10.0f);
                em3fSeAdd(em, 38, 0, 0, 22.0f);
                em->r_no_2++;
            }
        }
        break;
    case 5:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Rno == 13 && em->r_no_2 == 3 && em3fActCk(em) == 1) {
        EM3F_ACT_SET(em, w);
    }
    if ((u32) (em->r_no_2 - 2) < 3) {
        QuakeExec(0, 0, 20, 15.0f, 2);
    }
}

// 002790: stabs at the player on the upper level
static void em3f_R1_StabUp(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(14), 0, 5, 5, 0);
        if (w->Rno_old != 14) {
            em3fActSet(em, 1, 0, 0.0f, 10.0f);
            w->Atk_cnt = EM3F_ATK_CNT(w, 4, 3, 2, 1);
        } else {
            em3fActSet(em, 2, 0, 0.0f, 10.0f);
        }
        w->Atk_timer = em3fActTime(em, 15.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
    case 1:
        MotionMove(em, 0);
        if (w->Act_done == 1) {
            w->Atk_timer = 0.0f;
        } else {
            w->Atk_timer -= 1.0f;
        }
        if (w->Atk_timer <= 0.0f) {
            w->Atk_cnt--;
            MotionSetCore(em, &em->Motion, ARC(41), 0, 5, 5, 0);
            MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(85), 1);
            EM3F_EST(em, w, 20);
            em3fSeReset(em);
            em3fSeAdd(em, 21, 0, 0, 7.0f);
            em3fSeAdd(em, 22, 0, 0, 8.0f);
            em3fSeAdd(em, 38, 0, 0, 22.0f);
            em3fSeAdd(em, 23, 0, 0, 35.0f);
            em->r_no_2++;
        }
        w->Timer = 0.0f;
        break;
    case 2:
        MotionMove(em, 0);
        if (39.0f <= em->Motion.Mot_frame) {
            if (w->Atk_cnt <= 0 || w->Guard_ng != 0) {
                if (em->Motion.Mot_state != 0) {
                    em3fSetRno(em, 1, 0);
                }
            } else if (em3fStabUpCk(em) == 1) {
                em3fSetRno(em, 14, 1);
            } else {
                w->Atk_cnt = 0;
            }
        }
        break;
    }
    if (em3fActCk(em) == 1) {
        em3fActAdjust(em);
        EM3F_ACT_SET(em, w);
    }
}

// 002B58: stabs at the player on the lower level
static void em3f_R1_StabDown(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(14), 0, 5, 5, 0);
        if (w->Rno_old != 15) {
            em3fActSet(em, 1, 0, 0.0f, 15.0f);
            w->Atk_cnt = EM3F_ATK_CNT(w, 4, 3, 2, 1);
        } else {
            em3fActSet(em, 2, 0, 0.0f, 15.0f);
        }
        w->Atk_timer = em3fActTime(em, 15.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
    case 1:
        MotionMove(em, 0);
        if (w->Act_done == 1) {
            w->Atk_timer = 0.0f;
        } else {
            w->Atk_timer -= 1.0f;
        }
        if (w->Atk_timer <= 0.0f) {
            w->Atk_cnt--;
            MotionSetCore(em, &em->Motion, ARC(42), 0, 5, 5, 0);
            MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(86), 1);
            EM3F_EST(em, w, 21);
            em3fSeReset(em);
            em3fSeAdd(em, 21, 0, 0, 7.0f);
            em3fSeAdd(em, 22, 0, 0, 8.0f);
            em3fSeAdd(em, 38, 0, 0, 22.0f);
            em3fSeAdd(em, 23, 0, 0, 35.0f);
            em->r_no_2++;
        }
        w->Timer = 0.0f;
        break;
    case 2:
        MotionMove(em, 0);
        if (46.0f <= em->Motion.Mot_frame) {
            if (w->Atk_cnt <= 0 || w->Guard_ng != 0) {
                if (em->Motion.Mot_state != 0) {
                    em3fSetRno(em, 1, 0);
                }
            } else if (em3fStabDownCk(em) == 1) {
                em3fSetRno(em, 15, 1);
            } else {
                w->Atk_cnt = 0;
            }
        }
        break;
    }
    if (em3fActCk(em) == 1) {
        em3fActAdjust(em);
        EM3F_ACT_SET(em, w);
    }
}

// 002F20: bursts of shots at the player
static void em3f_R1_Shot(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;

    switch (em->r_no_2) {
    case 0:
        if (w->Movie_set == 0) {
            w->Movie_set = 1;
            Sofdec.Initialize("movie/r51d_ev.sfd", 0);
            SceSleep(1);
        }
        em3fBlendCalc(em);
        em3fBlendMotSet(em, ARC(31), ARC(34), ARC(37), 0, 0, 0, 1, 5);
        w->Shot_cnt = 20;
        w->Dmg_cnt = 0;
        w->b_11D = 0;
        em3fSeReset(em);
        em3fSeAdd(em, 24, 0, 0, 10.0f);
        em3fSeAdd(em, 20, 0, 0, 15.0f);
        EM3F_EST(em, w, 40);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fBlendCalc(em);
            em3fBlendMotSet(em, ARC(32), ARC(35), ARC(38), 0, 0, 0, 1, 0);
            em3fSeReset(em);
            em3fSeAdd(em, 55, 0, 0, 0.0f);
            em3fSeAdd(em, 42, 1, 0, 0.0f);
            w->Shot_wait = 2.0f;
            EM3F_EST(em, w, 42);
            em->r_no_2 = 10;
        }
        break;
    case 10:
        EM3F_EST(em, w, 41);
        if (MotionMove(em, 0) != 0) {
            w->Shot_cnt--;
            if (w->Shot_cnt <= 0) {
                em3fBlendMotSet(em, ARC(33), ARC(36), ARC(39), 0, 0, 0, 1, 0);
                EM3F_EST(em, w, 43);
                em->r_no_2 = 20;
            } else {
                em3fBlendCalc(em);
                em3fBlendMotSet(em, ARC(32), ARC(35), ARC(38), 0, 0, 0, 1, 0);
                w->Shot_wait = 2.0f;
                EM3F_EST(em, w, 42);
            }
        } else {
            w->Shot_wait -= 1.0f;
            if (w->Shot_wait == 0.0f) {
                em3fShot(em);
            }
        }
        break;
    case 20:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (30.0f <= w->Timer && w->Timer < 80.0f) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
    if (w->Rno == 17 && em->r_no_2 < 20) {
        pos = pPL->pos;
        em3fTurnPosSet(em, &pos);
        em3fTurnRateSet(em, 0.04487989f);
        em3fTurnTimeSet(em, 999.0f);
        em3fTurnMove(em);
    }
}

// 0033F0
static void em3f_R1_Sweep(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(40), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(89), 1);
        EM3F_EST(em, w, 19);
        em3fSeReset(em);
        em3fSeAdd(em, 21, 0, 0, 18.0f);
        em3fSeAdd(em, 22, 0, 0, 19.0f);
        em3fSeAdd(em, 38, 0, 0, 40.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            if (em3fNearCk(em) == 1) {
                em3fSetRno(em, 2, 0);
            } else {
                em3fSetRno(em, 1, 0);
            }
        }
        break;
    }
}

// 003570
static void em3f_R1_Sweep2(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;

    w->Be_flg |= 0x100;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(71), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(92), 1);
        em3fTurnRateSet(em, 0.05235988f);
        em3fTurnTimeSet(em, 20.0f);
        em3fSeReset(em);
        em3fSeAdd(em, 19, 0, 0, 0.0f);
        em3fSeAdd(em, 31, 0, 0, 1.0f);
        em3fSeAdd(em, 22, 0, 0, 17.0f);
        em3fSeAdd(em, 21, 0, 0, 18.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            if (em3fNearCk(em) == 1) {
                em3fSetRno(em, 2, 0);
            } else {
                em3fSetRno(em, 1, 0);
            }
        }
        break;
    }
    pos = pPL->pos;
    em3fTurnPosSet(em, &pos);
    em3fTurnMove(em);
}

// 003738: charges through the player
static void em3f_R1_Dash(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;
    f32 y;

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(28), 0, 3, 1, 0);
        pos = pPL->pos;
        em3fTurnPosSet(em, &pos);
        em3fTurnRateSet(em, 0.3141593f);
        em3fTurnTimeSet(em, 999.0f);
        em3fSpeedClr(em);
        em3fActSet(em, w->Repeat == 0 ? 4 : 2, 0, 8.0f, 999.0f);
        w->Atk_timer = em3fActTime(em, w->Repeat == 0 ? 35.0f : 27.0f);
        EM3F_EST(em, w, 16);
        em3fSeReset(em);
        em3fSeAdd(em, 52, 0, 1, 0.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        MotionMove(em, 0);
        w->Atk_timer -= 1.0f;
        if (w->Act_done == 1 || w->Atk_timer <= 0.0f) {
            MotionSetCore(em, &em->Motion, ARC(74), 0, 0, 5, 0);
            em->r_no_2++;
        }
        pos = pPL->pos;
        em3fTurnPosSet(em, &pos);
        em3fTurnMove(em);
        break;
    case 2:
        if (MotionMove(em, 0) != 0) {
            MotionSetCore(em, &em->Motion, ARC(29), 0, 0, 5, 0);
            em3fSeReset(em);
            em3fSeAdd(em, 32, 0, 0, 0.0f);
            em3fSeAdd(em, 21, 0, 0, 0.0f);
            w->Atk_timer = 10.0f;
            em->r_no_2++;
        }
        break;
    case 3:
        MotionMove(em, 0);
        w->Atk_timer -= 1.0f;
        if (w->Atk_timer <= 0.0f || em3fDashHitCk(em) == 1) {
            EM3F_EST(em, w, 18);
            MotionSetCore(em, &em->Motion, ARC(30), 0, 0, 5, 0);
            em->r_no_2++;
        } else {
            em3fSpeedDown(em);
            em3fSpeedMove(em);
            y = SatMgr.getFloor(&em->pos, &em->pFloor_norm, 900.0f, 100000.0f, 0);
            if (fabsf(y - em->pos.y) < 1000.0f) {
                em->pos.y = y;
            }
        }
        break;
    case 4:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        } else if (20.0f <= em->Motion.Seq_frame && em->Motion.Seq_frame <= 30.0f && w->L_rank < 2) {
            MotionSetCore(em, &em->Motion, ARC(70), 0, 5, 5, 9);
            em->r_no_2++;
        }
        break;
    case 5:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
            return;
        }
        break;
    }
    if (w->Rno == 16 && (u32) (em->r_no_2 - 2) < 2) {
        EM3F_EST(em, w, 17);
    }
    if (w->Rno == 16 && em->r_no_2 < 4) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
    if (w->Rno == 16 && em->r_no_2 < 4 && em3fActCk(em) == 1) {
        ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuard, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                   w->Act_type == 0 ? DISP_L_R : DISP_A_B, ACT_FUNC_NORMAL, 0);
    }
}

// 003CF8
static void em3f_R1_br_Grab(cEm3f* em)
{
    int hit;

    if ((s16) em->hp > 0 && em->r_no_2 != 0) {
        hit = em3fGrabHitCk(em);
        if (hit == 1) {
            em->r_no_2 = 20;
            SndCall(1, 75, &pPL->pos, 0, 0, 0);
        } else if (hit == 2) {
            if (LifeDownSet2(pPL, 9999, 0, 0) > 0) {
                em3fSetRno(em, 21, 0);
            } else {
                em3fSetRno(em, 22, 0);
                pG->pl_life = 1;
            }
        }
    }
}

// 003DD0: lunge with the claw; a hit goes to GrabHit / GrabKill
static void em3f_R1_Grab(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(50), 0, 5, 5, 0);
        pos = pPL->pos;
        em3fTurnPosSet(em, &pos);
        em3fTurnRateSet(em, 0.3141593f);
        em3fTurnTimeSet(em, 28.0f);
        em3fActSet(em, w->Repeat == 0 ? 5 : 2, 1, 4.0f, 28.0f);
        em->atari.set(810.0f, 550.0f, 10);
        EM3F_EST(em, w, 27);
        em3fSeReset(em);
        em3fSeAdd(em, 21, 0, 0, 23.0f);
        em3fSeAdd(em, 31, 0, 0, 24.0f);
        em3fSeAdd(em, 40, 0, 0, 31.0f);
        if (w->Rno_old != 6) {
            em3fSeAdd(em, 19, 0, 0, 2.0f);
        }
        w->Timer = 0.0f;
        em->r_no_2 = 10;
        break;
    case 10:
        MotionMove(em, 0);
        if (52.0f <= em->Motion.Seq_frame && em->Motion.Seq_frame <= 60.0f && w->L_rank < 2) {
            em->atari.set(450.0f, 550.0f, 0);
            MotionSetCore(em, &em->Motion, ARC(70), 0, 10, 5, 9);
            em->r_no_2 = 30;
        } else if (em->Motion.Mot_state != 0) {
            if (w->Act_done == 1 && em3fNextCk(em) == 1) {
                return;
            }
            em->atari.set(450.0f, 550.0f, 0);
            em3fSetRno(em, 1, 0);
            return;
        } else if (em3fActCk(em) == 1) {
            if (2000.0f <= em->pos.y || em3fHeightCk(em, 0) == 0) {
                ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuardB, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                           w->Act_type != 0 ? DISP_A_B : DISP_L_R, ACT_FUNC_NORMAL, 0);
            } else {
                ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuard, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                           w->Act_type != 0 ? DISP_A_B : DISP_L_R, ACT_FUNC_NORMAL, 0);
            }
        }
        break;
    case 20:
        MotionMove(em, 0);
        if (52.0f <= em->Motion.Seq_frame && em->Motion.Seq_frame <= 60.0f && w->L_rank < 2 && (s16) pG->pl_life >= 2) {
            em->atari.set(450.0f, 550.0f, 0);
            MotionSetCore(em, &em->Motion, ARC(70), 0, 10, 5, 9);
            em->r_no_2 = 30;
        } else if (em->Motion.Mot_state != 0) {
            em->atari.set(450.0f, 550.0f, 0);
            em3fSetRno(em, 1, 0);
        }
        break;
    case 30:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
            return;
        }
        break;
    }
    if ((w->Rno_old == 6 ? 0.0f : 6.0f) <= w->Timer && w->Timer < 28.0f) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
    if (w->Rno_old == 6) {
        em3fSpeedSub(em, 50.0f, 0.0f);
        em3fSpeedMove(em);
    }
    pos = pPL->pos;
    em3fTurnPosSet(em, &pos);
    em3fTurnMove(em);
}

// 004310: the grab hit, the player survives
static void em3f_R1_GrabHit(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x10000;
    switch (em->r_no_2) {
    case 0:
        em->dmg.set(0, 0);
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
        PlSetDamageSe(0);
        MotionSetCore(em, &em->Motion, ARC(51), 0, 0, 1, 0);
        em->atari.m_flag &= 0xFCFF;
        SetPlDamage(em, plem3f_GrabHit);
        em3fPosKeep(em);
        EM3F_EST(em, w, 28);
        em3fSeReset(em);
        em3fSeAdd(em, 21, 0, 0, 0.0f);
        em3fSeAdd(em, 31, 0, 0, 1.0f);
        em3fSeAdd(em, 50, 0, 0, 9.0f);
        w->Timer = 1.0f;
        em->r_no_2 = 10;
    case 10:
        MotionMove(em, 0);
        if (7.0f <= w->Timer) {
            em->r_no_2 = 20;
            QuakeExec(0, 0, 5, 20.0f, 2);
        }
        break;
    case 20:
        MotionMove(em, 0);
        if (30.0f <= em->Motion.Seq_frame) {
            em->atari.m_flag |= 0x300;
            em->atari.set(450.0f, 550.0f, 0);
            if (w->L_rank < 2) {
                MotionSetCore(em, &em->Motion, ARC(70), 0, 5, 5, 9);
                em->r_no_2 = 30;
                break;
            }
        }
        if (em->Motion.Mot_state != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    case 30:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
            return;
        }
        break;
    }
    em->Catch_at_adj = em->pos;
}

// 004600: the grab hit and kills the player
static void em3f_R1_GrabKill(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x10000;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(52), 0, 0, 1, 0);
        em->atari.m_flag &= 0xFCFF;
        SetPlDamage(em, plem3f_GrabKill);
        em3fPosKeep(em);
        EM3F_EST(em, w, 29);
        em3fSeReset(em);
        em3fSeAdd(em, 21, 0, 0, 0.0f);
        em3fSeAdd(em, 31, 0, 0, 1.0f);
        em3fSeAdd(em, 50, 0, 0, 9.0f);
        em3fSeAdd(em, 21, 0, 0, 62.0f);
        em3fSeAdd(em, 56, 0, 0, 63.0f);
        w->Timer = 1.0f;
        em->r_no_2 = 10;
    case 10:
        MotionMove(em, 0);
        if (7.0f <= w->Timer) {
            pG->pl_life = 0;
            em->r_no_2 = 20;
            QuakeExec(0, 0, 5, 20.0f, 2);
        }
        break;
    case 20:
        MotionMove(em, 0);
        if (7.0f <= w->Timer) {
            em->r_no_2 = 30;
        }
        break;
    case 30:
        MotionMove(em, 0);
        break;
    }
    em->Catch_at_adj = em->pos;
}

// 004860
static void em3f_R1_br_Catch(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Mtx m;
    Vec from;
    Vec to;
    Vec rot;
    Vec cross;
    Vec norm;

    if ((s16) em->hp <= 0 || em->r_no_2 == 0) {
        return;
    }
    if (w->Catch_ng != 0) {
        em3fSetRno(em, 27, 0);
        return;
    }
    if (28.0f <= w->Timer && w->Timer < 34.0f && (w->Be_flg & 1) && em3fHeightCk(em, 0) == 1) {
        rot.z = 0.0f;
        rot.x = 0.0f;
        rot.y = GetXZAngle(&em->pos, &pPL->pos);
        from = em->pos;
        from.y += 1000.0f;
        to.y = 0.0f;
        to.x = 0.0f;
        to.z = 3500.0f;
        PSMTXIdentity(m);
        RotMatrix(m, &rot);
        PSMTXMultVec(m, &to, &to);
        PSVECAdd(&from, &to, &to);
        if (EatMgr.hitCheck(&from, &to, &cross, &norm, 0, 0x4000) == 0) {
            w->Be_flg |= 0x8000000;
            if (Obj41CatchCk(w->pObj41[0]) == 1) {
                em3fSetRno(em, 24, 0);
                return;
            }
        }
    }
    if (w->Timer < 24.0f) {
        w->Be_flg |= 0x200;
    } else if (w->Timer < 40.0f) {
        w->Be_flg |= 0x400;
    }
    if (8.0f <= w->Timer && w->Timer < 22.0f) {
        w->Be_flg |= 0x10000000;
    } else {
        w->Be_flg &= ~0x10000000;
    }
    if (6.0f <= w->Timer && w->Timer < 25.0f) {
        w->Be_flg |= 0x20000000;
    } else {
        w->Be_flg &= ~0x20000000;
    }
}

// 004B90: throws a tentacle to catch the player
static void em3f_R1_Catch(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(46), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(81), 1);
        em3fActSet(em, 4, 1, 4.0f, 25.0f);
        em3fSeReset(em);
        em3fSeAdd(em, 25, 0, 0, 0.0f);
        em3fSeAdd(em, 19, 0, 0, 1.0f);
        em3fSeAdd(em, 21, 0, 0, 17.0f);
        em3fSeAdd(em, 22, 0, 0, 18.0f);
        em3fSeAdd(em, 23, 0, 0, 40.0f);
        em3fSeAdd(em, 38, 0, 0, 60.0f);
        w->Timer = 0.0f;
        em->r_no_2 = 10;
        break;
    case 10:
        if (MotionMove(em, 0) != 0) {
            if (w->Act_done == 1) {
                if (em3fNextCk(em) == 1) {
                    return;
                }
                em3fAtkSwOff(em);
            }
            em3fSetRno(em, 1, 0);
        } else if (em3fActCk(em) == 1) {
            ActBtn.set(ACT_GUARD, 0xB, (void*) em3fActGuardCatch, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                       w->Act_type == 0 ? DISP_L_R : DISP_A_B, ACT_FUNC_NORMAL, 0);
        }
        break;
    }
}

// 004D98: the player is held: mash to get free
static void em3f_R1_CatchHold(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec ang;
    u32 n;

    w->Be_flg |= 0x10000;
    switch (em->r_no_2) {
    case 0:
        em->dmg.set(0, 0);
        PlGachaInit();
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
        PlSetDamageSe(0);
        MotionSetCore(em, &em->Motion, ARC(47), 0, 0, 1, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(82), 1);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(93), 0);
        if (w->pObj41[0]) {
            MotionMove(EM3F_OBJ(w, 0), 0);
        }
        if (w->pObj41[1]) {
            MotionMove(EM3F_OBJ(w, 1), 0);
        }
        em->atari.m_flag &= 0xFCFF;
        SetPlDamage(em, plem3f_CatchHold);
        ang = em->ang;
        ang.y = GetXZAngle(&em->pos, &pPL->pos);
        em->setAng(&ang);
        em3fCatchInit(em);
        em3fPosKeep(em);
        EM3F_EST(em, w, 25);
        em3fSeReset(em);
        em3fSeAdd(em, 35, 0, 0, 5.0f);
        em3fSeAdd(em, 36, 0, 0, 24.0f);
        em3fSeAdd(em, 28, 0, 0, 60.0f);
        em3fSeAdd(em, 39, 0, 0, 71.0f);
        w->Timer = 1.0f;
        em->r_no_2 = 10;
    case 10:
        LifeDownSet2(pPL, 9, 0, 1);
        if ((s16) pG->pl_life >= 2) {
            PlGachaMove();
        }
        MotionMove(em, 0);
        if (120.0f <= em->Motion.Mot_frame) {
            n = pG->Game_level * 5 + 40;
            if (n > 90) {
                n = 90;
            }
            if ((u32) PlGachaGet() < n || (s16) pG->pl_life < 2) {
                em3fSetRno(em, 26, 0);
            } else {
                em3fSetRno(em, 25, 0);
            }
        }
        break;
    }
    em->Catch_at_adj = em->pos;
    if (101.0f <= w->Timer) {
        em3fCatchCnt(em);
    }
}

// 0050F8: the player got free
static void em3f_R1_CatchEscape(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x10000;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(48), 0, 0, 1, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(83), 1);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(94), 0);
        if (w->pObj41[0]) {
            MotionMove(EM3F_OBJ(w, 0), 0);
        }
        if (w->pObj41[1]) {
            MotionMove(EM3F_OBJ(w, 1), 0);
        }
        em->atari.m_flag |= 0x300;
        EM3F_EST(em, w, 26);
        SetPlDamage(em, plem3f_CatchEscape);
        em3fPosKeep(em);
        em3fSeReset(em);
        em3fSeAdd(em, 37, 0, 0, 35.0f);
        em3fSeAdd(em, 18, 0, 0, 36.0f);
        em3fSeAdd(em, 25, 0, 0, 41.0f);
        em3fSeAdd(em, 29, 0, 0, 50.0f);
        em3fSeAdd(em, 16, 0, 0, 69.0f);
        w->Timer = 1.0f;
        em->r_no_2 = 10;
    case 10:
        MotionMove(em, 0);
        if (35.0f <= w->Timer) {
            LifeDownSet2(em, 75, 0, 0);
            em->r_no_2 = 20;
        }
        break;
    case 20:
        MotionMove(em, 0);
        if (70.0f <= w->Timer) {
            em->r_no_2 = 30;
        }
        break;
    case 30:
        w->Be_flg &= ~0x10000;
        MotionMove(em, 0);
        if (em->Motion.Mot_state != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Rno == 25 && em->r_no_2 < 11) {
        em3fCatchCnt(em);
    }
    em->Catch_at_adj = em->pos;
}

// 0053E8: the held player is killed
static void em3f_R1_CatchKill(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x10000;
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(49), 0, 0, 1, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(84), 1);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(95), 0);
        if (w->pObj41[0]) {
            MotionMove(EM3F_OBJ(w, 0), 0);
        }
        if (w->pObj41[1]) {
            MotionMove(EM3F_OBJ(w, 1), 0);
        }
        SetPlDamage(em, plem3f_CatchKill);
        em3fPosKeep(em);
        em3fSeReset(em);
        em3fSeAdd(em, 21, 0, 0, 57.0f);
        em3fSeAdd(em, 30, 0, 0, 58.0f);
        w->Timer = 1.0f;
        em->r_no_2 = 10;
    case 10:
        MotionMove(em, 0);
        if (56.0f <= w->Timer) {
            pG->pl_life = 0;
            VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 11, 1);
            em->r_no_2 = 20;
        }
        break;
    case 20:
        MotionMove(em, 0);
        break;
    }
    em3fCatchCnt(em);
    em->Catch_at_adj = em->pos;
}

// 0055D0: the tentacle was shot off before it caught
static void em3f_R1_CatchMiss(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(59), 0, 5, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(88), 1);
        em3fSeReset(em);
        em3fSeAdd(em, 8, 0, 0, 0.0f);
        em3fSeAdd(em, 23, 0, 0, 1.0f);
        em3fSeAdd(em, 38, 0, 0, 40.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 0056E8
static void em3f_R0_Damage(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x1000;
    em3f_R2_tbl[em->r_no_1](em);
}

// The four plain damage reactions: one motion (with or without the flip attribute), then back to Wait.
#define EM3F_R2_DMG(em, mot, attr)                                     \
    do {                                                               \
        FREE_EM3F* w = EM3F_WK(em);                                    \
        switch ((em)->r_no_2) {                                        \
        case 0:                                                        \
            MotionSetCore(em, &(em)->Motion, ARC(mot), 0, 5, attr, 0); \
            em3fSeReset(em);                                           \
            em3fSeAdd(em, 8, 0, 0, 0.0f);                              \
            w->Timer = 0.0f;                                           \
            (em)->r_no_2++;                                            \
            break;                                                     \
        case 1:                                                        \
            if (MotionMove(em, 0) != 0) {                              \
                em3fSetRno(em, 1, 0);                                  \
            }                                                          \
            break;                                                     \
        }                                                              \
    } while (0)

// 005728
static void em3f_R2_Dmg0(cEm3f* em)
{
    EM3F_R2_DMG(em, 53, 0x41);
}

// 0057E8
static void em3f_R2_Dmg1(cEm3f* em)
{
    EM3F_R2_DMG(em, 53, 5);
}

// 0058A8
static void em3f_R2_Dmg2(cEm3f* em)
{
    EM3F_R2_DMG(em, 54, 5);
}

// 005968
static void em3f_R2_Dmg3(cEm3f* em)
{
    EM3F_R2_DMG(em, 54, 0x41);
}

// 005A28
static void em3f_R2_Dmg4(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    em3fGaugeMove(em);
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(60), 0, 0, 5, 0);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 005AD8
static void em3f_R2_Dmg5(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Be_flg |= 0x100;
    em3fGaugeMove(em);
    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(61), 0, 0, 5, 0);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 005B88: knocked down with the weak point (parts 35) out; the player can stab it with the action button
static void em3f_R2_Down(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(55), 0, 5, 5, 0);
        em3fSeReset(em);
        em3fSeAdd(em, 11, 0, 0, 0.0f);
        em3fSeAdd(em, 39, 0, 0, 1.0f);
        GameAddPoint(LVADD_CRITICALHIT);
        if (w->Rno_old == 11 || w->Rno_old == 23) {
            MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(87), 1);
            em3fSeAdd(em, 38, 0, 0, 10.0f);
        }
        w->Timer = 0.0f;
        em->r_no_2 = 10;
        break;
    case 10:
        if (MotionMove(em, 0) != 0) {
            MotionSetCore(em, &em->Motion, ARC(56), 0, 0, 5, 0);
            em->r_no_2 = 20;
            switch (pG->Game_level) {
            case 0:
            case 1:
                w->Atk_cnt = 5;
                break;
            case 2:
            case 3:
                w->Atk_cnt = 4;
                break;
            case 4:
            case 5:
            case 6:
                w->Atk_cnt = 3;
                break;
            case 7:
            case 8:
            case 9:
                w->Atk_cnt = 2;
                break;
            default:
                w->Atk_cnt = 1;
                break;
            }
            if (w->Atk_cnt <= 0) {
                w->Atk_cnt = 1;
            }
            em3fActSet(em, 3, 0, 0.0f, 9999.0f);
            em3fSeReset(em);
            em3fSeAdd(em, 12, 1, 0, 0.0f);
        }
        break;
    case 20:
        if (MotionMove(em, 0) != 0) {
            w->Atk_cnt--;
            if (w->Atk_cnt <= 0) {
                MotionSetCore(em, &em->Motion, ARC(57), 0, 0, 5, 0);
                em->r_no_2 = 30;
            }
        }
        em3fCatchCnt(em);
        break;
    case 30:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Rno == 34 && em->r_no_2 == 20) {
        w->Be_flg |= 0xC0000000;
        w->hit[9].flag |= 1;
        em->setTarget(35, 0.0f, 0.0f, 0.0f);
    } else {
        w->Be_flg &= 0x3FFFFFFF;
        w->hit[9].flag &= ~1;
        em->setTarget(5, 0.0f, 0.0f, 0.0f);
    }
    if (em3fActCk(em) == 1) {
        ActBtn.set(ACT_QUICK_STICK, 0xB, (void*) em3fActStick, em, ACTCTR_WEP_SET_IGNORE | ACTCTR_ENFORCE_EXEC,
                   DISP_A_ACCENT, ACT_FUNC_NORMAL, 0);
    }
}

// 005EF0
static void em3f_R2_Dmg7(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(58), 0, 0, 5, 0);
        GameAddPoint(LVADD_CRITICALHIT);
        em3fSeReset(em);
        em3fSeAdd(em, 16, 0, 0, 0.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
}

// 005FB8: stabbed in the weak point
static void em3f_R2_Dmg8(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    switch (em->r_no_2) {
    case 0:
        MotionSetCore(em, &em->Motion, ARC(67), 0, 0, 5, 0);
        EM3F_EST(em, w, 35);
        em3fSeReset(em);
        em3fSeAdd(em, 37, 0, 0, 19.0f);
        em3fSeAdd(em, 18, 0, 0, 20.0f);
        em3fSeAdd(em, 16, 0, 0, 40.0f);
        w->Timer = 0.0f;
        em->r_no_2++;
        break;
    case 1:
        MotionMove(em, 0);
        if (19.0f <= w->Timer) {
            em->r_no_2++;
        }
        break;
    case 2:
        MotionMove(em, 0);
        if (39.0f <= w->Timer) {
            LifeDownSet2(em, 500, 0, 0);
            em->r_no_2++;
        }
        break;
    case 3:
        if (MotionMove(em, 0) != 0) {
            em3fSetRno(em, 1, 0);
        }
        break;
    }
    if (w->Rno == 36 && em->r_no_2 < 2) {
        em3fCatchCnt(em);
    }
}

// 0061A0
static void em3f_R0_Die(cEm3f* em)
{
    // ? PS2 +0x4C7: *(u8*)(em + 1223) = 0 (see em3f_R0_Init)
    em3f_R3_tbl[em->r_no_1](em);
}

// 0061D8: tells the room the fight is over (Phase_end), waits for its answer (Phase_go), then falls
static void em3f_R3_Die(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    SubScreenWait(20);
    switch (em->r_no_2) {
    case 0:
        w->Phase_end = 1;
        if (w->Phase_go == 0) {
            break;
        }
        KeyStop(0xEFCF1000);
        w->StrId = SndStrReq(1, 275, 0x80000003, 0, 0, 0.0f);
        CamCtrl.clearAttachCamera();
        MotionSetCore(em, &em->Motion, ARC(64), 0, 0, 5, 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(80), 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(96), 0);
        EstSet(em, -1, 0, 0, w->EffId, 46, 1, w->EffKind, em, 0);
        w->Timer = 1.0f;
        em->r_no_2++;
    case 1:
        if (MotionMove(em, 0) != 0) {
            em->atari.m_flag &= 0xFCFF;
            em->r_no_2++;
        }
        break;
    case 2:
        SpfFlagOff(pG, SPF_KEY);
        SndStrReq(w->StrId, 8, 0, 0);
        w->Die_end = 1;
        break;
    }
}

// 0063B0: where the player is: route point, distances and their ranks, line of sight, life rate
static void em3fPlCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec head;
    Vec pl;
    Vec cross;
    Vec norm;
    cParts* p;
    f32 a;

    if ((s16) em->hp <= 0) {
        return;
    }
    if (RouteCkToPos(em, &pPL->pos, &w->Pl_pos, 0, 0) == 1) {
        w->Be_flg |= 1;
        em->RckMy = -1;   // ? PS2 +0x4C3
        em->RckTo = -1;   // ? PS2 +0x4C4
    }
    a = Muku(&em->pos, &w->Pl_pos, em->ang.y, 3.141593f);
    w->Pl_dir = a;
    w->Pl_rot = fabsf(a);
    w->Route_dis = RouteCkPosToPosDis(&em->pos, &pPL->pos);
    w->L_pl = SQRTF(em->l_pl);
    if (w->Route_dis < 3600.0f) {
        w->Route_rank = 0;
    } else if (w->Route_dis < 8750.0f) {
        w->Route_rank = 1;
    } else if (w->Route_dis < 14000.0f) {
        w->Route_rank = 2;
    } else if (w->Route_dis < 19500.0f) {
        w->Route_rank = 3;
    } else if (w->Route_dis < 33000.0f) {
        w->Route_rank = 4;
    } else {
        w->Route_rank = 5;
    }
    if (w->L_pl < 900.0f) {
        w->L_rank = 0;
    } else if (w->L_pl < 2500.0f) {
        w->L_rank = 1;
    } else if (w->L_pl < 4000.0f) {
        w->L_rank = 2;
    } else if (w->L_pl < 6500.0f) {
        w->L_rank = 3;
    } else if (w->L_pl < 11000.0f) {
        w->L_rank = 4;
    } else {
        w->L_rank = 5;
    }
    if (w->Head_rot <= 1.396263f) {
        w->Be_flg |= 0x100000;
    }
    p = em->getPartsPtr(7);
    head = p ? p->world : em->pos;
    pl = pPL->pos;
    pl.y += 1500.0f;
    a = Muku(&head, &pl, em->ang.y, 3.141593f);
    w->Head_dir = a;
    w->Head_rot = fabsf(a);
    w->H_pl = em->pos.y - pPL->pos.y;
    if (EatMgr.hitCheck(&head, &pl, &cross, &norm, 0, 0x4000) == 0) {
        w->Be_flg |= 0x800000;
    }
    w->Hp_rate = (f32) (s16) em->hp / (f32) (s16) em->hp_max;
}

// 006730
static void em3fModelSet(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    cModelInfo* info;

    em->modelInit(ARC(8), ARC(5));
    info = ModInfoMgr.create(ARC(9), ARC(5));
    w->pModInfo = info;
    if (info) {
        em->addModel(info);
    }
    info = ModInfoMgr.create(ARC(10), ARC(5));
    if (info) {
        em->addModel(info);
    }
    info = ModInfoMgr.create(ARC(11), ARC(5));
    if (info) {
        em->addModel(info);
    }
    w->pObj41[0] = SetObj41(em, 0);
    w->pObj41[1] = SetObj41(em, 1);
}

static void em3fGaugeAdd(cEm3f* em, f32 add);
static int em3fDmgPtCk(cEm3f* em, f32 dmg);
static int em3fNoDmgCk(cEm3f* em);
static void em3fDmgPt2Add(cEm3f* em, f32 dmg);
static int em3fDmgPt2Ck(cEm3f* em);

// 006828: damage: life, blood, and which reaction (if any) it starts
static void em3fDamageCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    YARARE_INFO* yr;
    int nearHit;
    int dmg;
    int weak;
    int side;
    int b0;
    int b1;
    f32 l;
    f32 rate;
    void* mot;

    if (em->dmg.m_Flag == 0) {
        return;
    }
    em->dmg.m_Flag = 0;
    em->dmg.m_Timer = 1;
    if (em->dmg.m_Wep == 16) {
        em->dmg.m_Timer = 17;
    }
    yr = em->dmg.m_pDamageYarare;
    nearHit = 0;
    dmg = 0;
    if (yr == 0) {
        return;
    }
    if (yr->len <= 4410000.0f) {
        nearHit = 1;
    }
    if (em->dmg.m_Wep < 49) {
        dmg = GetWepDmVal(em, em->dmg.m_Wep, 1);
    }
    l = SQRTF(yr->len) - 2100.0f;
    if (yr->parts_no != 5 && yr->parts_no != 35) {
        rate = 0.5f;
        if (0.0f < l) {
            rate = rate - l / 5000.0f;
            if (rate < 0.25f) {
                rate = 0.25f;
            }
        }
        dmg = (int) ((f32) dmg * rate);
    }
    LifeDownSet2(em, dmg, 0, 0);
    b1 = -1;
    b0 = -1;
    switch (em->dmg.m_Wep) {
    case 16:
        b0 = yr->parts_no == 35 ? 9 : 8;
        break;
    case 11:
    case 12:
    case 27:
    case 29:
    case 39:
        if (yr->parts_no == 35) {
            b0 = 6;
            b1 = 7;
        } else {
            b0 = 2;
            b1 = 3;
        }
        break;
    case 7:
    case 8:
    case 33:
        if (nearHit) {
            b0 = yr->parts_no == 35 ? 5 : 1;
        } else {
            b0 = yr->parts_no == 35 ? 4 : 0;
        }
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
        b0 = yr->parts_no == 35 ? 5 : 1;
        break;
    case 25:
    case 31:
    case 32:
        return;
    default:
        b0 = yr->parts_no == 35 ? 4 : 0;
        break;
    }
    if (b0 != -1) {
        EmDmBloodSet2(em, w->EffId, b0, 0, 0, 0);
    }
    if (b1 != -1) {
        EmDmBloodSet2(em, w->EffId, b1, 0, 0, 0);
    }
    SndCall(8, 5, &em->pos, em->id, 0, em);
    if (w->Rno != 17 && (s16) em->hp > 0) {
        switch (em->dmg.m_Wep) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 17:
            if (w->Dmg_cnt < 40) {
                w->Dmg_cnt += 2;
            } else {
                w->Dmg_cnt = 40;
            }
            break;
        case 11:
        case 12:
        case 27:
        case 29:
        case 39:
            if (w->Dmg_cnt < 40) {
                w->Dmg_cnt += 1;
            } else {
                w->Dmg_cnt = 40;
            }
            break;
        }
        if (w->Dmg_cnt >= 40) {
            em3fGaugeAdd(em, 100.0f);
            em3fWaitClr(em);
        }
    }
    weak = 0;
    if ((w->Be_flg & 0x80000000) && yr->parts_no == 35) {
        LifeDownSet2(em, 150, 0, 0);
        weak = 1;
    }
    if (w->Be_flg & 0x10000) {
        return;
    }
    if (em3fDieCk(em) == 1) {
        return;
    }
    if (weak) {
        em3fSetRno(em, 35, 0);
        return;
    }
    if (em->dmg.m_Wep == 16 || em->dmg.m_Wep == 26) {
        return;
    }
    if (em3fDmgPtCk(em, (f32) dmg) == 1) {
        em3fSetRno(em, 34, 0);
        em3fGaugeAdd(em, 100.0f);
        em3fWaitClr(em);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 0), (u32) ARC(80), 0);
        MotSetObj41(w->Rno, EM3F_OBJ(w, 1), (u32) ARC(96), 0);
        EmDmBloodSet2(em, w->EffId, 50, 0, 0, 0);
        em3fDmgPtClr(em);
        return;
    }
    if (w->Be_flg & 0x1000) {
        return;
    }
    if ((f32) dmg <= 0.0f) {
        return;
    }
    if (em3fNoDmgCk(em) == 1) {
        return;
    }
    em3fDmgPt2Add(em, (f32) dmg);
    if (em3fDmgPt2Ck(em) == 0) {
        if (em3fWaitCk(em) == 1) {
            switch (w->L_rank) {
            case 0:
                em3fGaugeAdd(em, 5.0f);
                break;
            case 1:
                em3fGaugeAdd(em, 4.0f);
                break;
            case 2:
                em3fGaugeAdd(em, 3.0f);
                break;
            case 3:
                em3fGaugeAdd(em, 2.0f);
                break;
            default:
                em3fGaugeAdd(em, 1.0f);
                break;
            }
        } else {
            em3fWaitClr(em);
        }
        side = 0;
        switch (yr->parts_no) {
        case 6:
        case 9:
        case 20:
        case 21:
            side = 1;
            break;
        case 12:
        case 15:
        case 24:
        case 25:
            side = 2;
            break;
        }
        switch (w->Rno) {
        case 1:
            em3fSetRno(em, side == 2 ? 33 : 32, 0);
            return;
        case 3:
            mot = side == 2 ? ARC(66) : ARC(65);
            break;
        case 4:
            mot = side == 2 ? ARC(63) : ARC(62);
            break;
        default:
            return;
        }
        // a flinch blended over the walk
        MotionSetCore(em, &w->Sub, mot, 0, 0, 0, (u16) (int) em->Motion.Seq_frame);
        em->pMotionB = &w->Sub;
        w->Sub.Brate = 0.0f;
        w->Sub_mot = 1;
    } else {
        em3fDmgPt2Clr(em);
        em3fGaugeAdd(em, 100.0f);
        em3fWaitClr(em);
        if (fabsf(Muku(&em->pos, &em->dmg.m_PosFrom, em->ang.y, 3.141593f)) < 1.570796f) {
            switch (yr->parts_no) {
            case 6:
            case 9:
                em3fSetRno(em, 28, 0);
                break;
            case 5:
            case 12:
            case 15:
                em3fSetRno(em, 29, 0);
                break;
            default:
                em3fSetRno(em, 31, 0);
                break;
            }
        } else {
            switch (yr->parts_no) {
            case 12:
            case 15:
                em3fSetRno(em, 31, 0);
                break;
            default:
                em3fSetRno(em, 30, 0);
                break;
            }
        }
    }
}

static int em3fFallCk(cEm3f* em);
static int em3fJumpUpCk(cEm3f* em);
static int em3fJumpBackCk(cEm3f* em);
static int em3fStabCk(cEm3f* em);
static int em3fAtkSelect(cEm3f* em);
static void em3fGaugeClr(cEm3f* em);
static void em3fWaitSet(cEm3f* em);
static void em3fAtkSwSet(cEm3f* em);
static int em3fScreenCk(cEm3f* em);
static int em3fAimedCk(cEm3f* em);
static int em3fWaitSub(cEm3f* em, f32 sub);

// 007088: what to do next from Wait / Walk: the room's jumps first, then an attack when the wait is over,
// else stand or walk by the distance
static void em3fThink(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    int r;
    f32 lim;

    if (em3fFallCk(em) == 1) {
        return;
    }
    if (em3fJumpCk(em) == 1) {
        em3fSetRno(em, 8, 0);
        return;
    }
    if (em3fJumpUpCk(em) == 1) {
        return;
    }
    r = em3fJumpBackCk(em);
    if (r == 1) {
        return;
    }
    if (em3fWaitCk(em) == 1) {
        r = em3fAtkSelect(em);
    }
    if (r == 1) {
        em3fGaugeClr(em);
        em3fWaitSet(em);
        em3fAtkSwSet(em);
        return;
    }
    if (0.0f < w->Wait) {
        em3fSetRno(em, 1, 0);
        return;
    }
    if (em3fHeightCk(em, 4) == 1 && w->Head_rot < 1.22173f && (w->Be_flg & 1)) {
        switch (w->Atk_sw) {
        case 0:
            lim = 2100.0f;
            break;
        case 1:
            lim = 4000.0f;
            break;
        case 2:
            lim = 7000.0f;
            break;
        default:
            return;
        }
        if (w->L_pl <= lim) {
            em3fSetRno(em, 1, 0);
        } else {
            em3fSetRno(em, 4, 0);
        }
    } else {
        em3fSetRno(em, 4, 0);
    }
}

// 0072B8: picks the attack by the distance rank; 1 = a routine was set
static int em3fAtkSelect(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    int set = 0;

    if (em3fStabUpCk(em) == 1) {
        set = em3fSetRno(em, 14, 0);
        if (set == 1) {
            return 1;
        }
    }
    if (em3fStabDownCk(em) == 1) {
        set = em3fSetRno(em, 15, 0);
        if (set == 1) {
            return 1;
        }
    }
    if (em3fThreatThink(em) == 0) {
        return 0;
    }
    if (w->Dmg_cnt >= 40) {
        set = em3fSetRno(em, 17, 0);
        if (set == 1) {
            return 1;
        }
    }
    if (em3fStabCk(em) == 1) {
        set = em3fSetRno(em, 13, 0);
        if (set == 1) {
            return 1;
        }
    }
    switch (w->L_rank) {
    case 0:
        if (set == 0 && (w->Be_flg & 1)) {
            set = em3fSetRno(em, 20, 0);
        }
        break;
    case 1:
        if (w->Hp_rate < fRand0_1()) {
            if (set == 0 && (w->Be_flg & 0x100001) == 0x100001 && em3fHeightCk(em, 4) == 1) {
                set = em3fSetRno(em, 20, 0);
            }
        }
        if (set == 0 && (w->Be_flg & 0x900000) == 0x900000 && em3fHeightCk(em, 1) == 1) {
            set = em3fSetRno(em, 19, 0);
        }
        if (set == 0 && (w->Be_flg & 0x900000) == 0x900000) {
            set = em3fSetRno(em, 11, 0);
        }
        if (set == 0 && w->Route_rank > 0 && w->Atk_sw == 0) {
            set = em3fSetRno(em, 6, 0);
        }
        break;
    case 2:
        if (set == 0 && (w->Be_flg & 0x100001) == 0x100001 && em3fHeightCk(em, 1) == 1) {
            set = em3fSetRno(em, 23, 0);
        }
        if (set == 0 && (w->Be_flg & 0x900000) == 0x900000) {
            set = em3fSetRno(em, 11, 0);
        }
        if (set == 0 && w->Route_rank >= 2 && w->Atk_sw < 2) {
            set = em3fSetRno(em, 6, 0);
        }
        break;
    case 3:
        if (w->Hp_rate < fRand0_1()) {
            if (set == 0 && (w->Be_flg & 0x100001) == 0x100001 && em3fHeightCk(em, 4) == 1 && em3fScreenCk(em) == 1) {
                set = em3fSetRno(em, 16, 0);
            }
        }
        if (set == 0 && (w->Be_flg & 0x900000) == 0x900000) {
            set = em3fSetRno(em, 11, 0);
        }
        if (set == 0 && w->Route_rank >= 3) {
            set = em3fSetRno(em, 6, 0);
        }
        break;
    case 4:
        if (w->Hp_rate < fRand0_1()) {
            if (set == 0 && (w->Be_flg & 0x100001) == 0x100001 && em3fScreenCk(em) == 1) {
                set = em3fSetRno(em, 6, 0);
            }
        }
        if (set == 0 && (w->Be_flg & 0x900000) == 0x900000 && em3fScreenCk(em) == 1) {
            set = em3fSetRno(em, 12, 0);
        }
        if (set == 0 && w->Route_rank >= 4) {
            set = em3fSetRno(em, 6, 0);
        }
        break;
    case 5:
        if (set == 0) {
            set = em3fSetRno(em, 6, 0);
        }
        break;
    }
    return set == 1;
}

// 007750: after an answered attack: maybe attack again at once (more likely with less life)
static int em3fNextCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 r;

    if (w->Repeat >= 2) {
        return 0;
    }
    r = fRand0_1();
    if (w->Repeat == 0) {
        r *= 1.2f;
    }
    if (r < w->Hp_rate) {
        return 0;
    }
    if (!(w->Be_flg & 1)) {
        return 0;
    }
    if (w->L_rank >= 4) {
        return em3fSetRno(em, 6, 4);
    }
    if (w->L_rank >= 2) {
        return em3fSetRno(em, 16, 4);
    }
    return em3fSetRno(em, 20, 4);
}

// 007828
static int em3fDieCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (w->Be_flg & 0x10000) {
        return 0;
    }
    if ((s16) em->hp > 0) {
        return 0;
    }
    em3fSetRno(em, 37, 0);
    return 1;
}

// 007870: fills the attack gauge (faster on higher difficulty, when near, hurt, or aimed at); 1 = full
static int em3fThreatThink(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 lv;
    f32 add;

    switch (pG->Game_level) {
    case 0:
    case 1:
        lv = 0.3f;
        break;
    case 2:
    case 3:
        lv = 0.6f;
        break;
    case 4:
    case 5:
    case 6:
        lv = 1.0f;
        break;
    case 7:
    case 8:
    case 9:
        lv = 1.3f;
        break;
    default:
        lv = 1.6f;
        break;
    }
    switch (w->L_rank) {
    case 0:
        add = 5.0f;
        break;
    case 1:
        add = 3.0f;
        break;
    case 2:
        add = 2.0f;
        break;
    case 3:
        add = 1.0f;
        break;
    default:
        add = 0.5f;
        break;
    }
    add += (1.0f - w->Hp_rate) * 3.0f;
    if (em3fAimedCk(em) == 1) {
        add += 2.0f;
    }
    add *= lv;
    if (w->Rno == 1) {
        switch (w->Atk_sw) {
        case 0:
            if (w->L_pl <= 2100.0f) {
                add += 2.5f;
            }
            break;
        case 1:
            if (w->L_pl <= 4000.0f) {
                add += 2.0f;
            }
            break;
        case 2:
            if (w->L_pl <= 7000.0f) {
                add += 1.5f;
            }
            break;
        }
    }
    em3fGaugeAdd(em, add);
    return 100.0f <= w->Gauge;
}

// 007B18
static void em3fGaugeAdd(cEm3f* em, f32 add)
{
    EM3F_WK(em)->Gauge += add;
}

// 007B30
static void em3fGaugeClr(cEm3f* em)
{
    EM3F_WK(em)->Gauge = 0.0f;
}

// 007B38
static void em3fWaitClr(cEm3f* em)
{
    EM3F_WK(em)->Wait = 0.0f;
}

// 007B40: the wait before the next attack, shorter on higher difficulty
static void em3fWaitSet(cEm3f* em)
{
    f32 lv = (f32) pG->Game_level;

    if (lv < 0.0f) {
        lv = 0.0f;
    }
    if (10.0f < lv) {
        lv = 10.0f;
    }
    EM3F_WK(em)->Wait = (10.0f - lv) * 3.0f + 30.0f;
}

// 007BC8: counts the wait down (faster when far, hurt, or aimed at)
static void em3fGaugeMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 sub = 1.0f;

    if (w->Route_rank >= 5) {
        sub = 3.0f;
    } else if (w->L_rank >= 4) {
        sub = 2.5f;
    } else if (w->L_rank >= 3) {
        sub = 2.0f;
    } else if (w->L_rank >= 2) {
        sub = 1.5f;
    }
    sub += 1.0f - w->Hp_rate;
    if (em3fAimedCk(em) == 1) {
        sub += 1.0f;
    }
    em3fWaitSub(em, sub);
}

// 007CA8
static int em3fWaitSub(cEm3f* em, f32 sub)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Wait -= sub;
    if (w->Wait <= 0.0f) {
        w->Wait = 0.0f;
        return 1;
    }
    return 0;
}

// 007CE0
static int em3fWaitCk(cEm3f* em)
{
    return EM3F_WK(em)->Wait <= 0.0f;
}

// 007D08: routines a hit does not interrupt
static int em3fNoDmgCk(cEm3f* em)
{
    switch (EM3F_WK(em)->Rno) {
    case 6:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 20:
    case 23:
        return 1;
    }
    return 0;
}

// 007D50: the player aims a loaded gun at this enemy
static int em3fAimedCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    cEm* sight;

    if (pPL->r_no_0 != 0) {
        return 0;
    }
    if (pPL->r_no_1 != 6) {
        return 0;
    }
    if (pG->weapon_no == 16) {
        return 0;
    }
    if (ItemMgr.bulletNumCurrent() == 0) {
        return 0;
    }
    if (1.570796f <= w->Head_rot) {
        return 0;
    }
    if (pPL->Wep == 0 || pPL->Wep->m_pWep == 0) {
        return 0;
    }
    sight = (cEm*) pPL->Wep->m_pWep->m_SightEm;
    if (sight == 0) {
        return 0;
    }
    if (sight == em) {
        return 1;
    }
    return 0;
}

// D_10958: routine id -> { r_no_0, r_no_1 }
static u8 em3f_rno_tbl[38][2] = {
    { 1, 0 },  { 1, 1 },  { 1, 2 },  { 1, 3 },  { 1, 4 },  { 1, 5 },  { 1, 6 },  { 1, 7 },  { 1, 8 },  { 1, 9 },
    { 1, 10 }, { 1, 11 }, { 1, 12 }, { 1, 13 }, { 1, 14 }, { 1, 15 }, { 1, 16 }, { 1, 17 }, { 1, 18 }, { 1, 19 },
    { 1, 20 }, { 1, 21 }, { 1, 22 }, { 1, 23 }, { 1, 24 }, { 1, 25 }, { 1, 26 }, { 1, 27 }, { 2, 0 },  { 2, 1 },
    { 2, 2 },  { 2, 3 },  { 2, 4 },  { 2, 5 },  { 2, 6 },  { 2, 7 },  { 2, 8 },  { 3, 0 }
};

// 007E20: sets routine `no`. flag bit0: also when it is the current one, bit1: keep the flash, bit2: count a repeat
static int em3fSetRno(cEm3f* em, s16 no, u8 flag)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (no >= 38) {
        return 0;
    }
    if (!(flag & 1) && w->Rno == no) {
        w->Repeat = 0;
        return 0;
    }
    if (flag & 4) {
        w->Repeat++;
    } else {
        w->Repeat = 0;
    }
    w->Rno_old2 = w->Rno_old;
    w->Rno_old = w->Rno;
    w->Rno = no;
    em->r_no_0 = em3f_rno_tbl[no][0];
    em->r_no_1 = em3f_rno_tbl[no][1];
    em->r_no_2 = 0;
    em->r_no_3 = 0;
    w->Be_flg &= ~(0x10000000 | 0x40000000 | 0x80000000);
    w->hit[9].flag &= ~1;
    em->setTarget(5, 0.0f, 0.0f, 0.0f);
    w->Catch_ng = 0;
    w->Sub_mot = 0;
    w->Guard_ng = 0;
    if (!(flag & 2)) {
        w->Be_flg &= ~0x20000000;
        em3fDmgPtClr(em);
    } else {
        w->Flash_cnt = 5;
    }
    if (w->Se_id != 0) {
        SndStop(w->Se_id, 0);
        w->Se_id = 0;
    }
    return 1;
}

// 007F78
static int em3fNearCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (w->Guard_ng == 0) {
        return 0;
    }
    if (w->Hp_rate < fRand0_1()) {
        return 0;
    }
    return 1;
}

// The two ground areas of r51d the stabs reach between the levels
#define EM3F_AREA_A(p) (1200.0f <= (p)->x && (p)->x <= 4300.0f && -12800.0f <= (p)->z && (p)->z <= -11100.0f)
#define EM3F_AREA_B(p) (0.0f <= (p)->x && (p)->x <= 1100.0f && -11100.0f <= (p)->z && (p)->z <= -4500.0f)

static int em3fLowHighCk(cEm3f* em);
static int em3fHighLowCk(cEm3f* em);
static void plem3f_DashHit(cPlayer* pl);

// 007FC8: the enemy below, the player above, both at the stab areas
static int em3fStabUpCk(cEm3f* em)
{
    if (pG->room_id != 0x51D) {
        return 0;
    }
    if (em3fLowHighCk(em) == 0) {
        return 0;
    }
    if (EM3F_AREA_A(&em->pos)) {
        if (EM3F_AREA_A(&pPL->pos)) {
            return 1;
        }
        if (EM3F_AREA_B(&pPL->pos)) {
            return 1;
        }
    }
    if (EM3F_AREA_B(&em->pos)) {
        if (EM3F_AREA_B(&pPL->pos)) {
            return 1;
        }
        if (EM3F_AREA_A(&pPL->pos)) {
            return 1;
        }
    }
    return 0;
}

// 0082B8: the enemy above, the player below, both at the stab areas
static int em3fStabDownCk(cEm3f* em)
{
    if (pG->room_id != 0x51D) {
        return 0;
    }
    if (em3fHighLowCk(em) == 0) {
        return 0;
    }
    if (EM3F_AREA_A(&em->pos)) {
        if (EM3F_AREA_A(&pPL->pos)) {
            return 1;
        }
        if (EM3F_AREA_B(&pPL->pos)) {
            return 1;
        }
    }
    if (EM3F_AREA_B(&em->pos)) {
        if (EM3F_AREA_B(&pPL->pos)) {
            return 1;
        }
        if (EM3F_AREA_A(&pPL->pos)) {
            return 1;
        }
    }
    return 0;
}

// 0085A8: on the lower level with no route to the player: stab from the ground when within the range of Atk_sw
static int em3fStabCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (pG->room_id != 0x51D) {
        return 0;
    }
    if (-300.0f <= em->pos.y) {
        return 0;
    }
    if (w->Be_flg & 1) {
        return 0;
    }
    switch (w->Atk_sw) {
    case 0:
        return w->Route_rank < 3;
    case 1:
        return w->Route_rank < 4;
    case 2:
        return w->Route_rank < 5;
    }
    return 0;
}

// 008670: below the ledge the player stands on: jump up (routine 10), one chance in two
static int em3fFallCk(cEm3f* em)
{
    Mtx m;
    Vec rot;
    Vec to;
    int area;
    int r;

    if (pG->room_id != 0x51D) {
        return 0;
    }
    area = 0;
    if (em3fLowHighCk(em) == 1) {
        if (1100.0f <= em->pos.x && em->pos.x <= 11400.0f && -10100.0f <= em->pos.z && em->pos.z <= -10050.0f) {
            area = 1;
        }
        if (2100.0f <= em->pos.x && em->pos.x <= 2150.0f && -11100.0f <= em->pos.z && em->pos.z <= -4300.0f) {
            area = 2;
        }
    }
    if (area == 0) {
        return 0;
    }
    if (!(Rnd() & 8)) {
        return 0;
    }
    r = em3fSetRno(em, 10, 0);
    if (r != 1) {
        return r;
    }
    rot.x = 0.0f;
    if (area == 1) {
        rot.y = 3.141593f;
    } else {
        rot.y = -1.570796f;
    }
    rot.z = 0.0f;
    to.x = 0.0f;
    to.y = 0.0f;
    to.z = 10000.0f;
    PSMTXIdentity(m);
    RotMatrix(m, &rot);
    PSMTXMultVec(m, &to, &to);
    PSVECAdd(&em->pos, &to, &to);
    em3fTurnPosSet(em, &to);
    em3fTurnRateSet(em, 0.2094395f);
    em3fTurnTimeSet(em, 20.0f);
    return r;
}

// 0088F8: the scenery line ahead carries the jump attribute
static int em3fJumpCk(cEm3f* em)
{
    Vec a;
    Vec b;
    Vec norm;

    if (pG->room_id != 0x51D) {
        return 0;
    }
    a.x = 0.0f;
    a.y = 500.0f;
    a.z = 0.0f;
    b.x = 0.0f;
    b.y = 500.0f;
    b.z = 850.0f;
    PSMTXMultVec(em->mat, &a, &a);
    PSMTXMultVec(em->mat, &b, &b);
    return (SatMgr.hitCheck(&a, &b, 0, &norm, 0, 0) & 0x100000) != 0;
}

// 0089C0: on the upper level above the player: after a random while jump down (routine 9)
static int em3fJumpUpCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Mtx m;
    Vec rot;
    Vec to;
    int area;
    int r;

    if (pG->room_id != 0x51D) {
        return 0;
    }
    area = 0;
    if (em3fHighLowCk(em) == 1) {
        if (EM3F_AREA_A(&em->pos)) {
            area = 1;
        }
        if (EM3F_AREA_B(&em->pos)) {
            area = 2;
        }
    }
    if (area == 0) {
        return 0;
    }
    w->f_088 += 1.0f;
    if (w->f_088 < fRand0_1() * 180.0f) {
        return 0;
    }
    r = em3fSetRno(em, 9, 0);
    if (r != 1) {
        return r;
    }
    w->f_088 = 0.0f;
    rot.x = 0.0f;
    if (area == 1) {
        rot.y = 0.0f;
    } else {
        rot.y = 1.570796f;
    }
    rot.z = 0.0f;
    to.x = 0.0f;
    to.y = 0.0f;
    to.z = 10000.0f;
    PSMTXIdentity(m);
    RotMatrix(m, &rot);
    PSMTXMultVec(m, &to, &to);
    PSVECAdd(&em->pos, &to, &to);
    em3fTurnPosSet(em, &to);
    em3fTurnRateSet(em, 0.3141593f);
    em3fTurnTimeSet(em, 10.0f);
    return r;
}

// 008C70: the player is behind: turn round (routine 7), or sweep (18) when near and the route is open
static int em3fJumpBackCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (w->Be_flg & 1) {
        if (2.094395f <= w->Head_rot && w->Rno_old != 7 && w->Rno_old != 18 && w->Rno_old2 != 1) {
            if (w->L_pl <= 3500.0f) {
                return em3fSetRno(em, 18, 0);
            }
            return em3fSetRno(em, 7, 0);
        }
    } else {
        if (2.094395f <= w->Pl_rot && w->Rno_old != 7 && w->Rno_old != 18 && w->Rno_old2 != 1) {
            return em3fSetRno(em, 7, 0);
        }
    }
    return 0;
}

// 008D60
static void em3fTurnPosSet(cEm3f* em, Vec* pos)
{
    EM3F_WK(em)->Turn_pos = *pos;
}

// 008D98
static void em3fTurnRateSet(cEm3f* em, f32 rate)
{
    EM3F_WK(em)->Turn_rate = rate;
}

// 008DA0
static void em3fTurnTimeSet(cEm3f* em, f32 time)
{
    EM3F_WK(em)->Turn_time = time;
}

// 008DA8: turns towards Turn_pos while Turn_time lasts
static void em3fTurnMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (0.0f < w->Turn_time) {
        w->Turn_time -= 1.0f;
        em->ang.y += Muku(&em->pos, &w->Turn_pos, em->ang.y, w->Turn_rate);
        em->ang.y = LIMIT_ANGLE(em->ang.y);
    }
}

// 008E98
static void em3fNeckMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    cParts* p;

    if (w->Be_flg & 0x100) {
        w->Neck_y = w->Neck_y * 0.9f + Muku(&em->pos, &pPL->pos, em->ang.y, 1.047198f) * 0.1f;
    } else {
        w->Neck_y = w->Neck_y * 0.9f;
    }
    p = em->getPartsPtr(3);
    if (p == 0) {
        return;
    }
    p->motParts.flags |= 0x40000000;
    p->inv_offset.x = w->Neck_x;
    p->inv_offset.y = w->Neck_y;
    p->inv_offset.z = 0.0f;
}

// 008F78
static void em3fWaistMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    cParts* p;

    if (w->Be_flg & 0x200) {
        w->Waist_y = w->Waist_y * 0.9f + Muku(&em->pos, &pPL->pos, em->ang.y, 1.396263f) * 0.1f;
    } else if (!(w->Be_flg & 0x400)) {
        w->Waist_y = w->Waist_y * 0.9f;
    }
    p = em->getPartsPtr(1);
    if (p == 0) {
        return;
    }
    p->motParts.flags |= 0x40000000;
    p->inv_offset.x = 0.0f;
    p->inv_offset.y = w->Waist_y;
    p->inv_offset.z = 0.0f;
}

// 009068
static void em3fCatchInit(cEm3f* em)
{
    cParts* p = em->getPartsPtr(1);

    EM3F_WK(em)->Waist_y = 0.0f;
    if (p == 0) {
        return;
    }
    p->inv_offset.x = 0.0f;
    p->inv_offset.y = 0.0f;
    p->inv_offset.z = 0.0f;
}

// 0090A0: Blend = how far the player is above (-) or below (+) the aim line, -255 .. 255
static void em3fBlendCalc(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec tgt;
    Vec from;
    Vec d;
    f32 lim;
    f32 v;

    switch (w->Rno) {
    case 17:
        from = *em3fPartsPos(em, 10);
        tgt = pPL->pos;
        tgt.y += 600.0f;
        lim = 1.047198f;
        break;
    case 11:
        tgt = pPL->pos;
        from = em->pos;
        lim = 0.8726646f;
        break;
    default:
        tgt = pPL->pos;
        from = em->pos;
        lim = 1.047198f;
        break;
    }
    PSVECSubtract(&tgt, &from, &d);
    v = (256.0f / lim) * -atan2f(d.y, SQRTF(d.x * d.x + d.z * d.z));
    if (255.0f < v) {
        v = 255.0f;
    }
    if (v < -255.0f) {
        v = -255.0f;
    }
    w->Blend = v;
}

// 0092A8: the level motion m0 with the up (m1, Blend < 0) or down (m2) one blended over it by |Blend| / 256
static void em3fBlendMotSet(cEm3f* em, void* m0, void* m1, void* m2, void* s0, void* s1, void* s2, int attr, int hokan)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 rate = fabsf(w->Blend);

    w->Hokan = hokan;
    w->Frame = 0;
    MotionSetCore(em, &em->Motion, m0, s0, (u8) w->Hokan, attr & 0xFFFF, (u16) w->Frame);
    if (w->Blend < 0.0f) {
        MotionSetCore(em, &w->Sub, m1, s1, (u8) w->Hokan, attr & 0xFFFF, (u16) w->Frame);
    } else {
        MotionSetCore(em, &w->Sub, m2, s2, (u8) w->Hokan, attr & 0xFFFF, (u16) w->Frame);
    }
    em->pMotionB = &w->Sub;
    w->Sub.Brate = rate * 0.00390625f;
    if (w->Hokan != 0) {
        w->Hokan--;
    }
    w->Frame++;
    if (w->Frame >= em->Motion.Seq_frame_num) {
        w->Frame = 0;
    }
}

// D_10808
static ATK_INFO em3f_atk_tbl[4] = {
    { 300.0f, PL_DM_AUTO, 800, 0, 0, 0 },    // the shot
    { 650.0f, PL_DM_AUTO, 800, 0, 0, 0 },    // the shot, when only the body sphere hit
    { 800.0f, PL_DM_AUTO, 1000, 0, 0, 0 },   // the dash
    { 600.0f, PL_DM_AUTO, 800, 0, 0, 0 }     // the grab
};

// 0093D8: the dash reached the player
static int em3fDashHitCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;
    ATK_INFO atk;
    cParts* p;

    if ((s16) pG->pl_life <= 0) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    pos.x = 0.0f;
    pos.y = 1000.0f;
    pos.z = 500.0f;
    PSMTXMultVec(em->mat, &pos, &pos);
    atk = em3f_atk_tbl[2];
    if (!(EmAtkHitCk(&atk, &pos, &pos, 0) & 1)) {
        return 0;
    }
    p = em->getPartsPtr(10);
    if (p) {
        pPL->ang.y = GetXZAngle(&p->world_old2, &pPL->pos);   // ? PS2 cParts +0xB0 (by layout: world 0x90, world_old 0xA0)
    }
    SetPlDamage(em, plem3f_DashHit);
    EM3F_EST(em, w, 44);
    SndCall(8, 50, &em->pos, em->id, 0, em);
    return 1;
}

// 009548: one shot from the arm (parts 10) downwards with some spread; 1 = it hit the player
static int em3fShot(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    cParts* p;
    Vec from;
    Vec to;
    Vec cross;
    Vec norm;
    Vec body;
    Vec rot;
    Vec dir;
    ATK_INFO atk;
    YARARE_INFO* hit;
    int hit2;
    u32 attr;

    p = em->getPartsPtr(10);
    if (p == 0) {
        return 0;
    }
    if ((s16) pG->pl_life <= 0) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    from.x = -68.0f;
    from.y = -6.0f;
    from.z = 10.0f;
    to.x = fRand1_1() * 1000.0f;
    to.y = -50000.0f;
    to.z = fRand1_1() * 1000.0f;
    PSMTXMultVec(p->mat, &from, &from);
    PSMTXMultVec(p->mat, &to, &to);
    hit = 0;
    hit2 = 0;
    if (w->b_11D == 0) {
        hit = EmAtkLineHitCk(&from, &to, &cross, &norm, &attr);
        if (hit == 0) {
            body.x = 0.0f;
            body.y = 1200.0f;
            body.z = 400.0f;
            PSMTXMultVec(em->mat, &body, &body);
            atk = em3f_atk_tbl[1];
            hit2 = EmAtkHitCk2(&atk, &body, &body);
        }
    }
    if (hit == 0 && hit2 == 0) {
        // missed: the tracer and its mark on the scenery
        attr = SatMgr.hitCheck(&from, &to, &cross, &norm, 0x400000, 0);
        if (!(attr & 0x1000000)) {
            return 0;
        }
        rot.x = -atan2f(norm.y, SQRTF(norm.x * norm.x + norm.z * norm.z));
        rot.y = atan2f(norm.x, norm.z);
        rot.z = 0.0f;
        PSVECSubtract(&cross, &from, &dir);
        EspSetGatling(from, dir);
        SndCall(8, 44, &cross, em->id, 0, em);
        return 0;
    }
    w->b_11D = 1;
    VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
    QuakeExec(0, 0, 5, 20.0f, 2);
    EmPlBloodSet2(em, &cross, 1, 0xFF, 0xFF);
    atk = em3f_atk_tbl[0];
    if (hit == 0) {
        atk = em3f_atk_tbl[1];
        hit = pPL->dmg.m_pDamageYarare;
    }
    EmAtkSetDamagePL(hit, &atk, &from, &to);
    EM3F_EST(em, w, 44);
    SndCall(8, 43, hit ? &hit->cross : &cross, em->id, 0, em);
    return 1;
}

// 009900: the grab: 1 = the claw hit the player, 2 = the player is in reach on the same level (caught)
static int em3fGrabHitCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Vec pos;
    Vec pl;
    ATK_INFO atk;
    cParts* p;

    if ((s16) pG->pl_life <= 0) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    pos.x = 0.0f;
    pos.y = 1000.0f;
    pos.z = 600.0f;
    PSMTXMultVec(em->mat, &pos, &pos);
    if (1.570796f <= w->Head_rot || em3fHeightCk(em, 0) == 0) {
        if (!(23.0f <= w->Timer) || !(w->Timer < 29.0f) || em->r_no_2 != 10) {
            return 0;
        }
        em3fTurnRateSet(em, 0.1047198f);
        atk = em3f_atk_tbl[3];
        if (!(EmAtkHitCk(&atk, &pos, &pos, 0) & 1)) {
            return 0;
        }
        p = em->getPartsPtr(8);
        VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
        QuakeExec(0, 0, 5, 20.0f, 2);
        EmPlBloodSet2(em, p ? &p->world : &pos, 1, 0xFF, 0xFF);
        return 1;
    }
    if (!(23.0f <= w->Timer) || !(w->Timer < 29.0f) || em->r_no_2 != 10) {
        return 0;
    }
    em3fTurnRateSet(em, 0.1047198f);
    pl = pPL->pos;
    pl.y += 1000.0f;
    if ((pos.x - pl.x) * (pos.x - pl.x) + (pos.y - pl.y) * (pos.y - pl.y) + (pos.z - pl.z) * (pos.z - pl.z) < 360000.0f) {
        return 2;
    }
    return 0;
}

// 009BC0: fades the flinch motion in (state 1) and out (state 2)
static void em3fSubMotMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (em->pMotionB != &w->Sub) {
        return;
    }
    switch (w->Sub_mot) {
    case 1:
        em->pMotionB->Brate += 0.5f;
        if (1.0f <= em->pMotionB->Brate) {
            w->Sub_mot = 2;
            em->pMotionB->Brate = 1.0f;
        }
        break;
    case 2:
        em->pMotionB->Brate += -0.1f;
        if (em->pMotionB->Brate <= 0.0f) {
            w->Sub_mot = 0;
            em->pMotionB->Brate = 0.0f;
        }
        break;
    default:
        w->Sub_mot = 0;
        em->pMotionB->Brate = 0.0f;
        em->pMotionB = 0;
        break;
    }
}

// 009C98
static void em3fDmgPtAdd(cEm3f* em, f32 dmg)
{
    EM3F_WK(em)->Dmg_pt += dmg;
}

// 009CB0
static void em3fDmgPtClr(cEm3f* em)
{
    EM3F_WK(em)->Dmg_pt = 0.0f;
}

// 009CB8: damage taken during an attack's open frames (Be_flg 0x20000000): enough of it knocks the enemy down
static int em3fDmgPtCk(cEm3f* em, f32 dmg)
{
    FREE_EM3F* w = EM3F_WK(em);
    YARARE_INFO* yr = em->dmg.m_pDamageYarare;
    f32 lim;
    int ok;

    if (!(w->Be_flg & 0x20000000)) {
        return 0;
    }
    if (yr == 0) {
        return 0;
    }
    lim = 75.0f;
    ok = 0;
    if (w->Rno == 6 || (w->Rno == 20 && w->Rno_old == 6)) {
        lim = 100.0f;
        ok = 1;
    } else if (yr->parts_no == 5) {
        ok = 1;
    }
    if (ok == 0) {
        return 0;
    }
    em3fDmgPtAdd(em, dmg);
    if (lim <= w->Dmg_pt) {
        return 1;
    }
    return 0;
}

// 009D70
static void em3fDmgPt2Add(cEm3f* em, f32 dmg)
{
    EM3F_WK(em)->Dmg_pt2 += dmg;
}

// 009D88
static void em3fDmgPt2Clr(cEm3f* em)
{
    EM3F_WK(em)->Dmg_pt2 = 0.0f;
}

// 009D90
static int em3fDmgPt2Ck(cEm3f* em)
{
    return 125.0f <= EM3F_WK(em)->Dmg_pt2;
}

// 009DB8
static void em3fDmgPt2Move(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if ((s16) em->hp > 0 && !(w->Be_flg & 0x1000)) {
        w->Dmg_pt2 -= 0.2f;
        if (w->Dmg_pt2 <= 0.0f) {
            w->Dmg_pt2 = 0.0f;
        }
    }
}

// 1 when the point is inside the 512 x 448 screen
static inline int em3fScreenPosCk(Vec* pos)
{
    Vec p = *pos;
    Vec scr;

    if (GetScreenPos(&p, &scr) != 0 && 0.0f < scr.x && scr.x < 512.0f && 0.0f < scr.y && scr.y < 448.0f) {
        return 1;
    }
    return 0;
}

// 009E10: some of the enemy is on screen
static int em3fScreenCk(cEm3f* em)
{
    if (em3fScreenPosCk(&em->pos)) {
        return 1;
    }
    if (em3fScreenPosCk(em3fPartsPos(em, 4))) {
        return 1;
    }
    if (em3fScreenPosCk(em3fPartsPos(em, 8))) {
        return 1;
    }
    if (em3fScreenPosCk(em3fPartsPos(em, 14))) {
        return 1;
    }
    return 0;
}

// 00A0B0: the enemy on the lower level, the player on the upper one
static int em3fLowHighCk(cEm3f* em)
{
    if (em->pos.y <= -300.0f && 2000.0f <= pPL->pos.y) {
        return 1;
    }
    return 0;
}

// 00A100: the enemy on the upper level, the player on the lower one
static int em3fHighLowCk(cEm3f* em)
{
    if (2000.0f <= em->pos.y && pPL->pos.y <= -300.0f) {
        return 1;
    }
    return 0;
}

// 00A150: both on the same level (within 100), or within the height of `mode` (0: never, 1..4: 300 .. 1500)
static int em3fHeightCk(cEm3f* em, int mode)
{
    f32 h = fabsf(EM3F_WK(em)->H_pl);
    f32 lim;

    if (em->pos.y <= -300.0f && pPL->pos.y <= -300.0f && h <= 100.0f) {
        return 1;
    }
    if (2000.0f <= em->pos.y && 2000.0f <= pPL->pos.y && h <= 100.0f) {
        return 1;
    }
    switch (mode & 0xFF) {
    case 0:
        return 0;
    case 1:
        lim = 300.0f;
        break;
    case 2:
        lim = 650.0f;
        break;
    case 3:
        lim = 1000.0f;
        break;
    case 4:
        lim = 1500.0f;
        break;
    default:
        lim = 0.0f;
        break;
    }
    if (h <= lim) {
        return 1;
    }
    return 0;
}

// 00A2B0: the stab between the levels comes out right under / over the player
static void em3fActAdjust(cEm3f* em)
{
    if (EM3F_AREA_A(&pPL->pos)) {
        em->pos.x = pPL->pos.x;
        em->pos.z = pPL->pos.z;
    }
    if (EM3F_AREA_B(&pPL->pos)) {
        em->pos.x = pPL->pos.x;
        em->pos.z = pPL->pos.z;
    }
}

static void em3fSpeedAdd(cEm3f* em, f32 add, f32 max);

// 00A3E8
static void em3fSpeedUp(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if ((w->Be_flg & 1) && w->Head_rot <= 1.047198f) {
        em3fSpeedAdd(em, 200.0f, 400.0f);
    } else {
        em3fSpeedSub(em, 50.0f, 0.0f);
    }
}

// 00A468
static void em3fSpeedDown(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (((w->Be_flg & 1) && w->Head_rot <= 0.7853982f) || w->Act_done == 1) {
        em3fSpeedAdd(em, 250.0f, 500.0f);
    } else {
        em3fSpeedSub(em, 100.0f, 0.0f);
    }
}

// 00A4F8
static void em3fSpeedAdd(cEm3f* em, f32 add, f32 max)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Speed += add;
    if (max < w->Speed) {
        w->Speed = max;
    }
}

// 00A520
static void em3fSpeedSub(cEm3f* em, f32 sub, f32 min)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Speed -= sub;
    if (w->Speed < min) {
        w->Speed = min;
    }
}

// 00A548
static void em3fSpeedClr(cEm3f* em)
{
    EM3F_WK(em)->Speed = 0.0f;
}

// 00A550: moves the model forwards by Speed
static void em3fSpeedMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    Mtx m;
    Vec v;

    if (w->Speed <= 0.0f) {
        return;
    }
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = w->Speed;
    PSMTXIdentity(m);
    RotMatrix(m, &em->ang);
    PSMTXMultVec(m, &v, &v);
    PSVECAdd(&em->pos, &v, &em->pos);
}

// 00A5E8
static void em3fAtkSwOff(cEm3f* em)
{
    EM3F_WK(em)->Atk_sw = 0;
}

// 00A5F0
static void em3fAtkSwOn(cEm3f* em)
{
    EM3F_WK(em)->Atk_sw = 1;
}

// 00A600: draws the distance the enemy keeps before its next attack (Atk_sw 0 near .. 2 far) by the life left
static void em3fAtkSwSet(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    u8 tbl[4][16] = {
        { 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0 },
        { 2, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 2 },   // D_12018
        { 2, 1, 0, 1, 2, 0, 1, 1, 1, 1, 0, 2, 1, 0, 1, 2 },
        { 2, 1, 1, 1, 2, 1, 2, 1, 1, 2, 1, 2, 1, 1, 1, 2 }
    };
    int no = Rnd() & 0xF;
    u8 v;

    if (w->Hp_rate < 0.25f) {
        v = tbl[0][no];
    } else if (w->Hp_rate < 0.5f) {
        v = tbl[1][no];
    } else if (w->Hp_rate < 0.75f) {
        v = tbl[2][no];
    } else {
        v = tbl[3][no];
    }
    switch (v) {
    case 0:
        w->Atk_sw = 0;
        break;
    case 1:
        w->Atk_sw = 1;
        break;
    case 2:
        w->Atk_sw = 2;
        break;
    }
}

// 00A780
static void em3fSeReset(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    int i;

    for (i = 0; i < 8; i++) {
        w->Se_mot[i] = 0;
        w->Se_frame[i] = 0.0f;
        w->Se_no[i] = 0;
        w->Se_done[i] = 0;
        w->Se_flag[i] = 0;
        w->Se_keep[i] = 0;
    }
    w->Se_cnt = 0;
}

// 00A7F0: sound `se` at `frame` of the current motion. flag bit0: again on every loop, keep 1: its handle is
// kept (Se_id) and stopped with the routine
static void em3fSeAdd(cEm3f* em, u8 se, u8 flag, u8 keep, f32 frame)
{
    FREE_EM3F* w = EM3F_WK(em);
    int i;

    if (w->Se_cnt >= 8) {
        return;
    }
    i = (u8) w->Se_cnt;
    w->Se_mot[i] = (u32) em->Motion.pMot;
    w->Se_no[i] = se;
    w->Se_frame[i] = frame;
    w->Se_done[i] = 0;
    w->Se_flag[i] = flag;
    w->Se_keep[i] = keep;
    w->Se_cnt++;
}

// 00A860
static void em3fSeMove(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);
    int i;
    u32 id;

    for (i = 0; i < w->Se_cnt; i++) {
        if (w->Se_mot[i] == 0) {
            continue;
        }
        if (w->Se_mot[i] != (u32) em->Motion.pMot) {
            continue;
        }
        if (w->Se_done[i] != 0) {
            if (!(w->Se_flag[i] & 1)) {
                continue;
            }
            if (!(em->Motion.Mot_frame <= w->Se_frame[i])) {
                continue;
            }
            w->Se_done[i] = 0;
        }
        if (w->Se_frame[i] <= em->Motion.Mot_frame) {
            id = SndCall(8, w->Se_no[i], &em->pos, em->id, 0, em);
            if (w->Se_keep[i] == 1) {
                w->Se_id = id;
            }
            w->Se_done[i] = 1;
        }
    }
}

// 00A998: effect 10 every second frame
static void em3fCatchCnt(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Catch_cnt++;
    if (w->Catch_cnt & 1) {
        EM3F_EST(em, w, 10);
    }
}

static f32 em3fActStart(cEm3f* em, f32 start, f32 end);

// 00A9F0: opens the action button window [start, end] (in Timer frames) and picks the button pair.
// mode 0 / 3: keep, 1: random, 2: the other one, 4 / 5: A+B more likely with less life; type bit0: the start
// is delayed by em3fActStart
static void em3fActSet(cEm3f* em, int mode, int type, f32 start, f32 end)
{
    FREE_EM3F* w = EM3F_WK(em);
    f32 r;

    switch (mode & 0xFF) {
    case 1:
        w->Act_type = Rnd() & 1;
        break;
    case 2:
        w->Act_type ^= 1;
        break;
    case 4:
        r = fRand0_1();
        if (w->Hp_rate < 0.3f) {
            w->Act_type = (0.5f <= r) ? 1 : 0;
        } else if (w->Hp_rate < 0.7f) {
            w->Act_type = (0.75f <= r) ? 1 : 0;
        } else {
            w->Act_type = 0;
        }
        break;
    case 5:
        if (w->Hp_rate < 0.3f) {
            w->Act_type = (0.75f <= fRand0_1()) ? 1 : 0;
        } else {
            w->Act_type = 0;
        }
        break;
    }
    if (type & 1) {
        start = em3fActStart(em, start, end);
    }
    w->Act_done = 0;
    w->Act_start = start;
    w->Act_end = end;
}

// 00AB90: the window opens later with less life and on higher difficulty, but stays 12 frames long at least
static f32 em3fActStart(cEm3f* em, f32 start, f32 end)
{
    f32 d = ((1.0f - EM3F_WK(em)->Hp_rate) * 10.0f + (f32) pG->Game_level) * 0.5f;

    if (end - (start + d) < 12.0f) {
        return end - 12.0f;
    }
    return start + d;
}

// 00AC10: the same for a length: shorter, 12 frames at least
static f32 em3fActTime(cEm3f* em, f32 time)
{
    f32 d = ((1.0f - EM3F_WK(em)->Hp_rate) * 10.0f + (f32) pG->Game_level) * 0.5f;

    if (time - d < 12.0f) {
        return 12.0f;
    }
    return time - d;
}

// 00AC88: the action button can be shown now
static int em3fActCk(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    if (w->Act_done != 0) {
        return 0;
    }
    if (w->Timer < w->Act_start) {
        return 0;
    }
    if (w->Act_end < w->Timer) {
        return 0;
    }
    if (pPL->dmg.isDamage()) {
        return 0;
    }
    if ((s16) pG->pl_life <= 0) {
        return 0;
    }
    if ((s16) em->hp <= 0) {
        return 0;
    }
    switch (w->Rno) {
    case 11:
        if (1.570796f <= w->Head_rot) {
            return 0;
        }
        if (6700.0f <= w->L_pl) {
            return 0;
        }
        if (w->Blend <= -200.0f) {
            return 0;
        }
        if (!(200.0f <= w->Blend)) {
            return 1;
        }
        return 0;
    case 13:
        return 1;
    case 14:
        return em3fStabUpCk(em) != 0;
    case 15:
        return em3fStabDownCk(em) != 0;
    case 16:
        if (!(w->Be_flg & 1)) {
            return 0;
        }
        return w->L_rank < 5;
    case 20:
        if (1.570796f <= w->Head_rot) {
            return 0;
        }
        if (em3fHeightCk(em, 4) == 0) {
            return 0;
        }
        return !(2700.0f <= w->L_pl);
    case 23:
        if (1.570796f <= w->Head_rot) {
            return 0;
        }
        if (em3fHeightCk(em, 2) == 0) {
            return 0;
        }
        return !(4000.0f <= w->L_pl);
    case 34:
        if (!(w->Be_flg & 0x40000000)) {
            return 0;
        }
        if (!(w->Be_flg & 1)) {
            return 0;
        }
        if (em3fHeightCk(em, 0) == 0) {
            return 0;
        }
        if (3500.0f <= w->L_pl) {
            return 0;
        }
        return !(1.134464f <= w->Head_rot);
    }
    return 0;
}

// 00AF48: the player answered the button
static void em3fActDone(cEm3f* em)
{
    FREE_EM3F* w = EM3F_WK(em);

    w->Act_done = 1;
    if (w->Rno == 16) {
        w->Atk_timer = 10.0f;
    }
}

// 00AF80: puts the player on the enemy
static void em3fPosKeep(cEm3f* em)
{
    pPL->setPos(&em->pos);
    pPL->setAng(&em->ang);
}

// 00AFC8: the same from the player's side
static void plem3fPosSet(cPlayer* pl)
{
    if (pl->pEmCatch == 0) {
        return;
    }
    pl->setPos(&pl->pEmCatch->pos);
    pl->setAng(&pl->pEmCatch->ang);
}

// D_109A8 .. D_10A88: em3fPlSECtrl tables: count, then { frame, block, number } per sound
static u16 plem3f_se_guard[] = { 2, 0, 1, 72, 14, 1, 73, 0 };
static u16 plem3f_se_guard_catch[] = { 2, 1, 1, 67, 2, 1, 68, 0 };
static u16 plem3f_se_guard_b[] = { 4, 8, 1, 67, 9, 1, 68, 24, 5, 13, 26, 5, 14, 0, 0, 0 };
static u16 plem3f_se_guard_c[] = { 3, 8, 1, 67, 9, 1, 68, 27, 5, 73, 0, 0 };
static u16 plem3f_se_stick[] = { 5, 0, 1, 77, 15, 1, 16, 58, 5, 13, 60, 5, 14, 71, 5, 2 };
static u16 plem3f_se_grab_hit[] = { 5, 9, 5, 5, 70, 1, 67, 71, 1, 68, 83, 5, 13, 85, 5, 14 };
static u16 plem3f_se_grab_kill[] = { 3, 8, 1, 9, 9, 5, 5, 56, 1, 8, 0, 0 };
static u16 plem3f_se_catch_hold[] = { 1, 62, 1, 12 };
static u16 plem3f_se_catch_escape[] = { 3, 30, 1, 16, 58, 5, 13, 60, 5, 14, 0, 0 };
static u16 plem3f_se_catch_kill[] = { 1, 61, 1, 13 };
static u16 plem3f_se_dash_hit[] = { 1, 1, 1, 9 };
static u16 plem3f_se_dash_wall[] = { 1, 20, 5, 5 };

static void plem3f_Guard(cPlayer* pl);
static void plem3f_GuardCatch(cPlayer* pl);
static void plem3f_GuardB(cPlayer* pl);
static void plem3f_GuardC(cPlayer* pl);
static void plem3f_Stick(cPlayer* pl);
static void plem3fWepSet(cPlayer* pl);
static void plem3fWepEnd(cPlayer* pl);
static void plem3fHandSet();

#define PLEM3F_EST(pl, id) EstSet(pl, -1, 0, 0, EM3F_WK(pPL->pEmCatch)->EffId, id, 0, ESP_CORE_KIND_NONE, pl, 0)

// 00B008
static void em3fActGuard(cEm3f* em)
{
    SetPlDamage(em, plem3f_Guard);
    em3fActDone(em);
}

// 00B040: the player's dodge (one motion, mirrored at random)
static void plem3f_Guard(cPlayer* pl)
{
    if (pl->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pl->pEmCatch->subArc;
    pl->dmg.set(0, 0x1E);
    switch (pl->r_no_2) {
    case 0:
        GameAddPoint(LVADD_ESCAPEATTACK);
        PLEM3F_EST(pl, 38);
        PLEM3F_EST(pl, 44);
        em3fPlSEReset();
        if (Rnd() & 1) {
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 99), 0, 5, 0x41, 0);
        } else {
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 99), 0, 5, 1, 0);
        }
        pl->r_no_2++;
    case 1:
        if (MotionMove(pPL, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_guard);
    pl->subArc = pl->subArc2;
}

// 00B1C8
static void em3fActGuardCatch(cEm3f* em)
{
    SetPlDamage(em, plem3f_GuardCatch);
    em3fActDone(em);
}

// 00B200
static void plem3f_GuardCatch(cPlayer* pl)
{
    cEm* emc;

    if (pl->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pl->pEmCatch->subArc;
    pl->dmg.set(0, 0x1E);
    switch (pl->r_no_2) {
    case 0:
        emc = pPL->pEmCatch;
        GameAddPoint(LVADD_ESCAPEATTACK);
        EstSet(pl, -1, 0, 0, EM3F_WK(emc)->EffId, 44, 0, ESP_CORE_KIND_NONE, pl, 0);
        em3fPlSEReset();
        pl->ang.y += Muku(&pl->pos, &emc->pos, pPL->ang.y, 3.141593f);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 100), 0, 5, 1, 0);
        pl->r_no_2++;
    case 1:
        if (MotionMove(pPL, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_guard_catch);
    pl->subArc = pl->subArc2;
}

// 00B358
static void em3fActGuardB(cEm3f* em)
{
    SetPlDamage(em, plem3f_GuardB);
    em3fActDone(em);
}

// 00B390
static void plem3f_GuardB(cPlayer* pl)
{
    cEm* emc;

    if (pl->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pl->pEmCatch->subArc;
    pl->dmg.set(0, 0x1E);
    switch (pl->r_no_2) {
    case 0:
        emc = pPL->pEmCatch;
        GameAddPoint(LVADD_ESCAPEATTACK);
        EstSet(pl, -1, 0, 0, EM3F_WK(emc)->EffId, 44, 0, ESP_CORE_KIND_NONE, pl, 0);
        em3fPlSEReset();
        if (EM3F_WK(emc)->Rno == 20) {
            pl->ang.y += Muku(&pl->pos, &emc->pos, pPL->ang.y, 3.141593f);
        }
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 101), 0, 5, 1, 0);
        pl->r_no_2++;
    case 1:
        if (MotionMove(pPL, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_guard_b);
    pl->subArc = pl->subArc2;
}

// 00B4F8
static void em3fActGuardC(cEm3f* em)
{
    SetPlDamage(em, plem3f_GuardC);
    em3fActDone(em);
}

// 00B530
static void plem3f_GuardC(cPlayer* pl)
{
    if (pl->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pl->pEmCatch->subArc;
    pl->dmg.set(0, 0x1E);
    switch (pl->r_no_2) {
    case 0:
        GameAddPoint(LVADD_ESCAPEATTACK);
        PLEM3F_EST(pl, 44);
        em3fPlSEReset();
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 102), 0, 5, 1, 0);
        pl->r_no_2++;
    case 1:
        if (MotionMove(pPL, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_guard_c);
    pl->subArc = pl->subArc2;
}

// 00B640: the stab at the downed enemy's weak point
static void em3fActStick(cEm3f* em)
{
    Vec ang;

    SetPlDamage(em, plem3f_Stick);
    em3fSetRno(em, 36, 0);
    ang = em->ang;
    ang.y = GetXZAngle(&em->pos, &pPL->pos);
    em->setAng(&ang);
    em3fActDone(em);
}

// 00B6C8
static void plem3f_Stick(cPlayer* pl)
{
    int end = 0;

    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.set(0, 0x1E);
    switch (pl->r_no_2) {
    case 0:
        GameAddPoint(LVADD_CRITICALHIT);
        em3fPlSEReset();
        pl->atari.m_flag &= 0xFCFF;
        plem3fWepSet(pl);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 106), 0, 0, 1, 0);
        plem3fPosSet(pl);
        PLEM3F_EST(pl, 34);
        pl->r_no_2++;
    case 1:
        MotionMove(pl, 0);
        if (35.0f <= pPL->Motion.Mot_frame) {
            pl->atari.m_flag |= 0x300;
            pl->r_no_2++;
        }
        break;
    case 2:
        if (MotionMove(pl, 0) != 0) {
            end = 1;
        }
        break;
    }
    if (end == 1) {
        pl->atari.m_flag |= 0x300;
        EndPlDamage();
        pl->dmg.set(0, 0x1E);
        plem3fWepEnd(pl);
    }
    em3fPlSECtrl(plem3f_se_stick);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00B8C0: hit by the grab
static void plem3f_GrabHit(cPlayer* pl)
{
    StaFlagOn(pG, STA_PL_CATCHED);
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 10;
    switch (pl->r_no_2) {
    case 0:
        pl->atari.m_flag &= 0xFCFF;
        PlSetFace(1);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 107), 0, 0, 1, 0);
        plem3fPosSet(pl);
        em3fPlSEReset();
        PLEM3F_EST(pl, 36);
        pl->r_no_2 = 10;
    case 10:
    case 20:
    case 30:
        if (pPL->pEmCatch->r_no_0 == 1 && pPL->pEmCatch->r_no_1 == 21) {
            pl->r_no_2 = pl->pEmCatch->r_no_2;
        }
        if (MotionMove(pl, 0) != 0) {
            pl->atari.m_flag |= 0x300;
            EndPlDamage();
            pl->dmg.set(0, 0x1E);
        } else if (35.0f <= pPL->Motion.Mot_frame) {
            pl->atari.m_flag |= 0x300;
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_grab_hit);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00BAA8: killed by the grab
static void plem3f_GrabKill(cPlayer* pl)
{
    StaFlagOn(pG, STA_PL_CATCHED);
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 10;
    switch (pl->r_no_2) {
    case 0:
        pl->atari.m_flag &= 0xFCFF;
        PlSetFace(1);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 108), 0, 0, 1, 0);
        plem3fPosSet(pl);
        em3fPlSEReset();
        PLEM3F_EST(pl, 37);
        pl->r_no_2 = 10;
    case 10:
    case 20:
    case 30:
        MotionMove(pl, 0);
        pl->r_no_2 = pl->pEmCatch->r_no_2;
        if (!(pPL->pEmCatch->r_no_0 == 1 && pPL->pEmCatch->r_no_1 == 22)) {
            pl->atari.m_flag |= 0x300;
            EndPlDamage();
            pl->dmg.set(0, 0x1E);
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_grab_kill);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00BC50: held by the tentacle
static void plem3f_CatchHold(cPlayer* pl)
{
    StaFlagOn(pG, STA_PL_CATCHED);
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 10;
    switch (pl->r_no_2) {
    case 0:
        pl->atari.m_flag &= 0xFCFF;
        PlSetFace(1);
        plem3fWepSet(pl);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 103), 0, 0, 1, 0);
        plem3fPosSet(pl);
        em3fPlSEReset();
        pl->r_no_2 = 10;
    case 10:
        MotionMove(pl, 0);
        pl->r_no_2 = pl->pEmCatch->r_no_2;
        if (!(pPL->pEmCatch->r_no_0 == 1 && pPL->pEmCatch->r_no_1 == 24)) {
            pl->atari.m_flag |= 0x300;
            EndPlDamage();
            pl->dmg.set(0, 0x1E);
            plem3fWepEnd(pl);
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_catch_hold);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00BDB0: cuts the tentacle and gets free
static void plem3f_CatchEscape(cPlayer* pl)
{
    u32 end;

    StaFlagOn(pG, STA_PL_CATCHED);
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 2;
    switch (pl->r_no_2) {
    case 0:
        pl->atari.m_flag &= 0xFCFF;
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 104), 0, 0, 1, 0);
        plem3fPosSet(pl);
        plem3fWepSet(pl);
        PLEM3F_EST(pl, 32);
        em3fPlSEReset();
        pl->r_no_2 = 10;
    case 10:
    case 20:
    case 30:
        pl->r_no_2 = pl->pEmCatch->r_no_2;
        end = MotionMove(pl, 0);
        if (!(pPL->pEmCatch->r_no_0 == 1 && pPL->pEmCatch->r_no_1 == 25) || end != 0) {
            pl->atari.m_flag |= 0x300;
            EndPlDamage();
            pl->dmg.set(0, 0x1E);
            plem3fWepEnd(pl);
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_catch_escape);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00BF78: killed in the tentacle
static void plem3f_CatchKill(cPlayer* pl)
{
    StaFlagOn(pG, STA_PL_CATCHED);
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 2;
    switch (pl->r_no_2) {
    case 0:
        pl->atari.m_flag &= 0xFCFF;
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 105), 0, 0, 1, 0);
        plem3fPosSet(pl);
        plem3fWepSet(pl);
        em3fPlSEReset();
        PLEM3F_EST(pl, 33);
        pl->r_no_2 = 10;
    case 10:
    case 20:
        MotionMove(pl, 0);
        pl->r_no_2 = pl->pEmCatch->r_no_2;
        if (!(pPL->pEmCatch->r_no_0 == 1 && pPL->pEmCatch->r_no_1 == 26)) {
            pl->atari.m_flag |= 0x300;
            EndPlDamage();
            pl->dmg.set(0, 0x1E);
            plem3fWepEnd(pl);
        }
        break;
    }
    em3fPlSECtrl(plem3f_se_catch_kill);
    pl->Catch_at_adj = pl->pos;
    pl->subArc = pl->subArc2;
}

// 00C120: thrown back by the dash; a second motion when the flight ends against a wall
static void plem3f_DashHit(cPlayer* pl)
{
    if (pPL->pEmCatch == 0) {   // guard: the catcher is gone
        EndPlDamage();
        return;
    }
    pl->subArc = pPL->pEmCatch->subArc;
    pl->dmg.m_Timer = 2;
    switch (pl->r_no_2) {
    case 0:
        PlSetFace(1);
        MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 109), 0, 0, 1, 0);
        em3fPlSEReset();
        pl->m_Work0 = 1;
        pl->r_no_2++;
        break;
    case 1:
        if (MotionMove(pl, 0) != 0) {
            pl->r_no_2++;
        } else if (pl->m_Work0 != 0) {
            pl->m_Work0--;
        } else if (!(pl->Wall_norm.x == 0.0f) || !(pl->Wall_norm.y == 0.0f) || !(pl->Wall_norm.z == 0.0f)) {   // ? PS2 cModel +0x140 (by layout, after pos_old)
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 110), 0, 0, 1, 0);
            em3fPlSEReset();
            VibSetData((VibDataTbl*) CORE_ARC(CORE_VIBRATION), 7, 1);
            QuakeExec(0, 0, 5, 20.0f, 2);
            SndCall(8, 50, &pl->pos, pPL->pEmCatch->id, 0, pPL->pEmCatch);
            pl->r_no_2++;
        }
        break;
    case 2:
        if (MotionMove(pl, 0) != 0 && (s16) pG->pl_life > 0) {
            MotionSetCore(pl, &pl->Motion, EM_ARC(pl, 111), 0, 0, 1, 0);
            MotionMove(pl, 0);
            pl->r_no_2++;
        }
        break;
    case 3:
        if (MotionMove(pl, 0) != 0) {
            EndPlDamage();
        }
        break;
    }
    if ((void*) pl->Motion.pMot == EM_ARC(pl, 109)) {
        em3fPlSECtrl(plem3f_se_dash_hit);
    } else if ((void*) pl->Motion.pMot == EM_ARC(pl, 110)) {
        em3fPlSECtrl(plem3f_se_dash_wall);
    }
    pl->subArc = pl->subArc2;
}

// 00C3C0: hides the player's weapon and puts the module's knife model in the hand
static void plem3fWepSet(cPlayer* pl)
{
    if (em3f_pl_wep_obj != 0) {
        return;
    }
    em3f_pl_wep_obj = ObjMgr.create(cObjMgr::ID_PL_WEAPON);
    if (em3f_pl_wep_obj) {
        em3f_pl_wep_obj->modelInit(EM_ARC(pl, 98), EM_ARC(pl, 97));
        em3f_pl_wep_obj->atari.m_flag &= 0xFCFF;
        if (em3f_pl_wep_obj->pList) {
            em3f_pl_wep_obj->pList->pParent = pPL->getPartsPtr(0xA);
        }
        em3f_pl_wep_obj->LightInfo.init2(1, 1, &((Vec){ 0.0f, 0.0f, 0.0f }), &((Vec){ 500.0f, 0.0f, 0.0f }), 1);
        ((cObjWep*) em3f_pl_wep_obj)->setParent(pPL);
        if (em3f_pl_wep_obj->getPartsPtr(1)) {
            em3f_pl_wep_obj->getPartsPtr(1)->ang.x = -3.106686f;
            em3f_pl_wep_obj->getPartsPtr(1)->ang.y = -0.4712389f;
            em3f_pl_wep_obj->getPartsPtr(1)->ang.z = -3.124139f;
        }
        plem3fHandSet();
    }
    if (pl->Wep) {
        if (pl->Wep->m_pWep) {
            pl->Wep->m_pWep->setDisp(1, 0);
            pl->Wep->m_pWep->setDisp(2, 0);
        }
        pl->Wep->setTrans(0, 0);
    }
}

// 00C510
static void plem3fWepEnd(cPlayer* pl)
{
    if (em3f_pl_wep_obj != 0) {
        if (pG->pl_type == 2) {
            pPL->setRightHand(1);
        }
        ObjMgr.destroy(em3f_pl_wep_obj);
        em3f_pl_wep_obj = 0;
    }
    if (pl->Wep) {
        if (pl->Wep->m_pWep) {
            pl->Wep->m_pWep->setDisp(1, 1);
            pl->Wep->m_pWep->setDisp(2, 1);
        }
        pl->Wep->setTrans(1, 0);
    }
}

// 00C5D0
static void plem3fHandSet()
{
    if (pG->pl_type == 2) {
        pPL->setRightHand(11);
    }
}
