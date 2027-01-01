// Ada's bowgun routines (wep50 module, PS2 only, Separate Ways). PlAdaBowMove is the module's WeaponMoveFunc:
// the twin of Krauser's bow (wep/pl_bow.cpp) with a bowgun that stays loaded, a pump after each shot and a reload.

#include "atari.h"
#include "light.h"
#include "player.h"
#include "pl_wep.h"
#include "wep_mod.h"
#include "global.h"
#include "main.h"
#include "cam_ctrl.h"
#include "motion.h"
#include "snd.h"
#include "math_sub.h"
#include "ada_bow.h"


#define BOW(pl) ((cObjAdaBow*) (pl)->Wep->m_pWep)
#define BOW_SE(pl, no) SndCall(2, no, &(pl)->getPartsPtr(4)->world, 0, 0, 0)


static void wep50_r2_ready(cPlayer* pl);
static void wep50_r3_ready00(cPlayer* pl);
static void wep50_r3_ready10(cPlayer* pl);
static void wep50_r3_ready20(cPlayer* pl);
static void wep50_r2_set(cPlayer* pl);
static void wep50_r3_set00(cPlayer* pl);
static void wep50_r3_set10(cPlayer* pl);
static void wep50_r3_set20(cPlayer* pl);
static void wep50_r3_set30(cPlayer* pl);
static void wep50_r3_set40(cPlayer* pl);
static void wep50_r2_fire(cPlayer* pl);
static void wep50_r3_fire00(cPlayer* pl);
static void wep50_r3_fire10(cPlayer* pl);
static void wepDown(cPlayer* pl);
static void wep50_r2_reload(cPlayer* pl);

// WeaponMoveFunc of the bowgun module: dispatches on r_no_2.
void PlAdaBowMove(cPlayer* pl)
{
    static void (*func_tbl[])(cPlayer*) = {
        wep50_r2_ready,
        wep50_r2_set,
        wep50_r2_fire,
        wepDown,
        wep50_r2_reload,
        0,
    };

    func_tbl[pl->r_no_2](pl);
}

// Reload asked for by hand: r_no_2 4 with m_Work0 = 1.
static void setReload(cPlayer* pl, int byHand)
{
    pl->setRno(0, 6, 4, 0);
    pl->m_Work0 = byHand;
}

// r_no_2 == 0: the ready (draw) state. Aim key released -> crouch 0x11 or the down state; reload key -> reload;
// else the shoulder camera aims at the forward scenery hit.
static void wep50_r2_ready(cPlayer* pl)
{
    static void (*func_tbl[])(cPlayer*) = {
        wep50_r3_ready00,
        wep50_r3_ready10,
        wep50_r3_ready20,
    };

    func_tbl[pl->r_no_3](pl);
    if (joyKamae() == 0) {
        if (pl->stat.check(cPlayer::F_CROUCH)) {
            pl->setRno(0, 0x11, 0, 0);
        } else {
            pl->setRno(0, 6, 3, 6);
        }
    } else if (pl->keyReload() && pl->Wep->m_pWep->reloadable()) {
        WEP_RELOAD_FLAG(pl);
        setReload(pl, 1);
    } else {
        Vec aim = {0.0f, 1000.0f, 10000.0f};
        Vec hit;

        PSMTXMultVec(pl->mat, &aim, &aim);
        SatMgr.hitCheck(&pl->getPartsPtr(0)->world, &aim, &hit, 0, 0, 0);
        CamCtrlShoulderSetAim(&hit);
    }
}

// ready step 0: enter the aim: pitch from the camera pitch (doubled looking up) into Wep->pitch
// and m3r, aim yaw m_Fwork0 = 0, neck reset, camera direction saved in m_CamAdjY, bow object mode
// 1, draw motion 0x1A (blend 4 frames from a crouch, 5 otherwise).
static void wep50_r3_ready00(cPlayer* pl)
{
    f32 pitch;
    void* mot;
    cObjWep* obj;
    int hokan;

    pl->m_Work1 = 0;
    pl->Wep->m_CenterY = 0.0f;
    pitch = CamCtrl.getCameraPitch();
    if (pitch > 0.0f) {
        pitch += pitch;
    }
    pl->Wep->pitch = pitch;
    pitch *= 2.0f / PI;
    m3r.reset(pitch);
    m3r.setDelay(0.0f);
    pl->m_Fwork0 = 0.0f;
    pl->Neck->init(0, 0, 0);
    pl->Wep->m_CamAdjY = CamCtrl.getCameraDirection();
    obj = pl->Wep->m_pWep;
    obj->r_no_0 = 1;
    obj->r_no_1 = 0;
    hokan = 4;
    if (!(pl->stat.check(cPlayer::F_CROUCH))) {
        hokan = 5;
    }
    mot = WEP_ARC_PTR(0x1A);
    mot3.set(pl, mot, mot, mot, 0, 3, 0, hokan, 0);
    mot3.move(m3r);
    pl->r_no_3 = 1;
}

// ready step 1: the draw plays: ang.y turns to the camera direction over 4 frames, SE 9 at frame 10. Motion end ->
// set state.
static void wep50_r3_ready10(cPlayer* pl)
{
    if (pl->Motion.Seq_frame < 4.0f) {
        f32 d = pl->Wep->m_CamAdjY / (4.0f - pl->Motion.Seq_frame);

        pl->ang.y += d;
        pl->Wep->m_CamAdjY -= d;
    }
    if (MotionCheckCrossFrame(&pl->Motion, 10.0f)) {
        BOW_SE(pl, 9);
    }
    if (pl->motionMove()) {
        pl->setRno(0, 6, 1, 0);
    }
    m3r.move();
    mot3.move(m3r);
    pl->Waist->set(0.0f, 0.4f);
}

// ready step 2: finish a motion set by the lock-on turn, then -> set state.
static void wep50_r3_ready20(cPlayer* pl)
{
    if (MotionMove(pl, 0)) {
        pl->setRno(0, 6, 1, 0);
    }
    m3r.move();
    mot3.move(m3r);
    pl->Waist->set(0.0f, 0.4f);
}

// r_no_2 == 1: the set (aiming) state with the laser sight and the lock-on control. Aim released -> wepDown (or
// crouch 0x11); fire trigger: a bolt to nock -> reload, loaded -> fire, empty -> the click; held with bolts ->
// fire; reload key -> reload.
static void wep50_r2_set(cPlayer* pl)
{
    static void (*func_tbl[])(cPlayer*) = {
        wep50_r3_set00,
        wep50_r3_set10,
        wep50_r3_set20,
        wep50_r3_set30,
        wep50_r3_set40,
    };
    cObjWep* wep;

    func_tbl[pl->r_no_3](pl);
    pl->setLaserSight(1, 0);
    PlWepLockCtrl(pl);
    wep = pl->Wep->m_pWep;
    if (joyKamae() == 0) {
        if (pl->stat.check(cPlayer::F_CROUCH)) {
            pl->setRno(0, 0x11, 0, 0);
        } else {
            wepDown(pl);
        }
        return;
    }
    if (joyFireTrg()) {
        if (wep->etcflag.check(cObjWep::ETC_ADABOW_NOARROW) && wep->bulletNum()) {
            WEP_RELOAD_FLAG(pl);
            setReload(pl, 0);
            return;
        }
        if (wep->bulletNum()) {
            pl->setRno(0, 6, 2, 0);
            return;
        }
        BOW_SE(pl, 2);
    } else if (joyFireOn() && wep->bulletNum()) {
        pl->setRno(0, 6, 2, 0);
        return;
    }
    if (pl->keyReload() && wep->reloadable()) {
        setReload(pl, 1);
    }
}

// set step 0: start the three-way aim idle (0x1C / 0x1E / 0x20 on m3r), step 1.
static void wep50_r3_set00(cPlayer* pl)
{
    PlArc* arc = pG->pWep;

    mot3.set(pl, PL_ARC_PTR(arc, 0x1C), PL_ARC_PTR(arc, 0x1E), PL_ARC_PTR(arc, 0x20), 0, 3, 0, 4, 0);
    mot3.move(m3r);
    pl->motionMove();
    pl->r_no_3 = 1;
}

// set step 1: hold the aim idle.
static void wep50_r3_set10(cPlayer* pl)
{
    MotionMove(pl, 0);
}

// set step 2: a turn motion held while Key.on bit2 stays down (foot SEs at frames 10 and 23);
// released -> step 0. Set by PlWepLockCtrl's turn request.
static void wep50_r3_set20(cPlayer* pl)
{
    if ((Key.on & 4) == 0) {
        pl->r_no_3 = 0;
    }
    MotionMove(pl, 0);
    if (pl->Motion.Seq_frame > 9.7f && pl->Motion.Seq_frame < 10.3f) {
        SndCall(5, 0, &pl->getPartsPtr(0x14)->world, 0, 0, 0);
    }
    if (pl->Motion.Seq_frame > 22.7f && pl->Motion.Seq_frame < 23.3f) {
        SndCall(5, 1, &pl->getPartsPtr(0x18)->world, 0, 0, 0);
    }
}

// set step 3: the same for the other turn direction (Key.on bit3).
static void wep50_r3_set30(cPlayer* pl)
{
    if ((Key.on & 8) == 0) {
        pl->r_no_3 = 0;
    }
    MotionMove(pl, 0);
    if (pl->Motion.Seq_frame > 9.7f && pl->Motion.Seq_frame < 10.3f) {
        SndCall(5, 0, &pl->getPartsPtr(0x14)->world, 0, 0, 0);
    }
    if (pl->Motion.Seq_frame > 22.7f && pl->Motion.Seq_frame < 23.3f) {
        SndCall(5, 1, &pl->getPartsPtr(0x18)->world, 0, 0, 0);
    }
}

// set step 4: finish the current motion; ends or any fire / aim / action key -> step 0.
static void wep50_r3_set40(cPlayer* pl)
{
    if (pl->motionMove() || (Key.on & 0x10F)) {
        pl->r_no_3 = 0;
    }
}

// r_no_2 == 2: the fire state (step 0 shoots, step 1 plays the shot and re-nocks an arrow).
static void wep50_r2_fire(cPlayer* pl)
{
    static void (*func_tbl[])(cPlayer*) = {
        wep50_r3_fire00,
        wep50_r3_fire10,
        0,
    };

    func_tbl[pl->r_no_3](pl);
}

// fire step 0: the shot. trigger() spends the bolt and the weapon object (fire state) launches it. With bolts left
// the motions 0x22..0x24 include the nocking of the next one; the last shot has its own (0x1D/0x1F/0x21).
static void wep50_r3_fire00(cPlayer* pl)
{
    PlArc* arc = pG->pWep;
    cObjWep* wep = pl->Wep->m_pWep;
    f32 pitch;

    wep->trigger();
    if (wep->bulletNum()) {
        mot3.set(pl, PL_ARC_PTR(arc, 0x22), PL_ARC_PTR(arc, 0x23), PL_ARC_PTR(arc, 0x24), 0, 0, 0, 4, 0);
    } else {
        mot3.set(pl, PL_ARC_PTR(arc, 0x1D), PL_ARC_PTR(arc, 0x1F), PL_ARC_PTR(arc, 0x21), 0, 0, 0, 4, 0);
        wep->etcflag.on(cObjWep::ETC_ADABOW_NOARROW);
    }
    mot3.move(m3r);
    MotionMove(pl, 0);
    pl->m_Work5 = 1;
    pl->m_Work4 = 1;
    wep->setStat(cObjWep::S_FIRE);
    pitch = m3r;
    PlWepLockRand(pl, 2, &pitch, &pl->m_Fwork0);
    m3r = pitch;
    pl->r_no_3 = 1;
}

// fire step 1: the shot motion with the lock-on control. With bolts left: the next one in the hand at frame 22, on
// the bowgun at 32, then the pump SEs; the aim can be left from frame 65 (25 after the last shot).
static void wep50_r3_fire10(cPlayer* pl)
{
    int endFrame = 65;
    cObjWep* hand = pl->Wep->m_pWepHand;

    if (pl->Wep->m_pWep->bulletNum()) {
        if (MotionCheckCrossFrame(&pl->Motion, 22.0f)) {
            if (hand) {
                hand->setDisp(1, 1);
            }
        } else if (MotionCheckCrossFrame(&pl->Motion, 32.0f)) {
            if (hand) {
                hand->setDisp(1, 0);
            }
            BOW(pl)->setDispAllow(1);
            BOW_SE(pl, 0x15);
        } else if (MotionCheckCrossFrame(&pl->Motion, 50.0f)) {
            BOW_SE(pl, 0x16);
        } else if (MotionCheckCrossFrame(&pl->Motion, 55.0f)) {
            BOW_SE(pl, 0x17);
        } else if (MotionCheckCrossFrame(&pl->Motion, 71.0f)) {
            BOW_SE(pl, 9);
        }
    } else {
        endFrame = 25;
    }
    PlWepLockCtrl(pl);
    if (pl->motionMove()) {
        pl->setRno(0, 6, 1, 0);
    } else if (pl->Motion.Seq_frame >= (f32) endFrame && joyKamae() == 0) {
        pl->setRno(0, 6, 3, 0xD);
    }
}

// r_no_2 == 3: the down (holster) state, one frame: the holster motion 0x1B (from frame r_no_3) into footwork
// sub-routine 2 when a motion may be set, else the idle with m_Hokan = 0xF.
static void wepDown(cPlayer* pl)
{
    pl->Wep->m_pWep->setStat(cObjWep::S_DOWN);
    if (dmMotCk()) {
        pl->motionSet(WEP_ARC_PTR(0x1B), 0xF, pl->r_no_3, 1, 0);
        pl->setRno(0, 0, 2, 0);
    } else {
        pl->setRno(0, 0, 0, 1);
        pl->m_Hokan = 0xF;
        pl->m_Frame = 0;
    }
    pl->motionMove();
}

// Aim left during the reload: crouch 0x11, or the holster.
static void reloadLeave(cPlayer* pl)
{
    if (pl->stat.check(cPlayer::F_CROUCH)) {
        pl->setRno(0, 0x11, 0, 0);
    } else {
        wepDown(pl);
        pl->r_no_3 = 1;
    }
}

// r_no_2 == 4: the reload. Step 0 starts the motion 0x25; step 1 shows the bolt (hand at frame 9, bowgun at 19) with
// its SEs and, past PlReloadEndTbl's frame, goes back to the aim or down; steps 2 and 3 blend from the level pose
// of the motion to an aim that looks up or down.
static void wep50_r2_reload(cPlayer* pl)
{
    PlArc* arc = pG->pWep;
    cObjWep* hand = pl->Wep->m_pWepHand;

    switch (pl->r_no_3) {
    case 0:
        MotionSetCore(pl, &pl->Motion, WEP_ARC_PTR(0x25), 0, 3, 1, 0);
        pl->motionMove();
        pl->r_no_3 = 1;
        pl->Wep->m_pWep->setStat(cObjWep::S_RELOAD);
        break;
    case 1: {
        f32 pitch = m3r;
        int end;

        if (MotionCheckCrossFrame(&pl->Motion, 9.0f)) {
            if (hand) {
                hand->setDisp(1, 1);
            }
        } else if (MotionCheckCrossFrame(&pl->Motion, 19.0f)) {
            if (hand) {
                hand->setDisp(1, 0);
            }
            BOW(pl)->setDispAllow(1);
            pl->Wep->m_pWep->etcflag.off(cObjWep::ETC_ADABOW_NOARROW);
            BOW_SE(pl, 0x15);
        } else if (MotionCheckCrossFrame(&pl->Motion, 37.0f)) {
            BOW_SE(pl, 0x16);
        } else if (MotionCheckCrossFrame(&pl->Motion, 42.0f)) {
            BOW_SE(pl, 0x17);
        } else if (MotionCheckCrossFrame(&pl->Motion, 58.0f)) {
            BOW_SE(pl, 9);
        }
        end = pl->Motion.Mot_frame >= PlReloadEndTbl[pG->weapon_no][pG->weapon_lv_reload];
        if (pitch < -0.1f || pitch > 0.1f) {
            if (end) {
                if (joyKamae()) {
                    pl->r_no_3 = 2;
                } else {
                    reloadLeave(pl);
                }
            }
        } else if (joyKamae() == 0 && end) {
            reloadLeave(pl);
        } else if (pl->Motion.Seq_frame >= (f32) (pl->Motion.Seq_frame_num - 1)) {
            pl->setRno(0, 6, 1, 0);
        }
        pl->motionMove();
        break;
    }
    case 2:
        mot3.set(pl, PL_ARC_PTR(arc, 0x1C), PL_ARC_PTR(arc, 0x1E), PL_ARC_PTR(arc, 0x20), 0, 9, 0, 4, 0);
        pl->m_Work0 = 0;
        pl->r_no_3 = 3;
    case 3:
        pl->m_Work0++;
        if ((int) pl->m_Work0 >= 9) {
            pl->setRno(0, 6, 1, 0);
        }
        mot3.move(m3r);
        pl->motionMove();
        break;
    }
}
