#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "light.h"
#include "event.h"
#include "map_obj.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "main.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "em.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "read.h"
#include "datactrl.h"
#include "esp.h"
#include "est.h"
#include "player.h"
#include "math_sub.h"
#include "mes.h"
#include "cam_ctrl.h"
#include "sscrn.h"
#include "fade.h"
#include "snd.h"

// PS2-only, declared in st5_ps2.h (not included: cc1.sh compiles against build/tree/include, which has no copy
// of it yet, and the header does not compile as it stands: MtxP is undefined):
int SceCountEmAliveGanado();                    // SceCountEmAliveGanado__Fv
void SceSetMissionEnd(int chapter, int next);   // SceSetMissionEnd__F10CHAPTER_NOi

// Room 5-03, Separate Ways: the church interior (r117's map and its light mechanism). Written from the PS2's
// st5_0.rel (R503Init EEF8): the three light dials (pattern 2-2-2), the gate that comes down when they are solved
// and the r503s00 event that ends the mission; two messages, the sound area switch and the battle music.

struct R503Work {
    union {
        u16 stepMode;     // 0x00  step + mode as one halfword (LightMechanism clears both)
        struct {
            u8 step;      // 0x00  r503_lightMechTbl index
            u8 mode;      // 0x01  LightMechanismMove state
        };
    };
    s8 sel;               // 0x02  selected light (0..2)
    s8 cur[3];            // 0x03  current quarter turn of each beam
    s8 tgt[3];            // 0x06  quarter turn of each light object
    u8 pad_9[3];
    cObj* light[3];       // 0x0C  the light objects (smd 0x32, 0x30, 0x31)
    cEsp* esp[3];         // 0x18  the light beams
    u32 pad_24[6];
    u32 se;               // 0x3C  RoomSeCall handle of the mechanism sound
    struct {
        Vec pos;
        u32 pad;
    } gate[2];            // 0x40  the positions of the gate objects 1 and 2 at room init
    cObj* smd;            // 0x60  the chandelier / rope object
    u32 pad_64[3];
};

static R503Work* r503_work;
#define W r503_work

static const Vec r503_smdPos = {0.0f, 9826.0f, -2072.0f};
static const Vec r503_smdRot = {0.0f, 0.0f, 0.0f};

// The beam is done when bit 2 of its state byte is set (PS2 cEsp +337, the port's +0xF9: r117).
static inline int r503_espEnd(cEsp* esp)
{
    int on = 0;

    if (((u8*) esp)[0xF9] & 4) {
        on = 1;
    }
    return on;
}

static void r503_MechanismInit();
static void r503_LightSet(int n);
static void r503_MechanismDisarm();
static void r503_GateReset();
static void r503_LightDirCalc(int n);
static void r503_LightMechanism();
static void r503_LightMechanismInit();
static void r503_LightMechanismMove();
static void r503_LightMechanismEndProc(int mode);
static void r503_LightRotate(int no, f32 dir);
static void r503_Mes0();
static void r503_Mes1();
static void r503_checkSeAt();
static void r503_checkBattleBgm();
static void r503_EventEnd() __attribute__((unused));

// Room init (EEF8).
void R503Init()
{
    W = (R503Work*) MEM_CALLOC(sizeof(R503Work), 1, 0xd);
    W->smd = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), (Vec*) &r503_smdPos, (Vec*) &r503_smdRot, 0x10, 1);
    W->smd->be_flag |= 0x1000;
    SceAtSetEnable(0x17, 0);
    r503_MechanismInit();
    r503_MechanismDisarm();
    W->gate[0].pos = SmdGetObjPtr(1)->pos;
    W->gate[1].pos = SmdGetObjPtr(2)->pos;
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r503_Mes0, 0, 1);
    SceAtDataSet_exec(0x11, SCE_LEVEL10, 0, (TaskFunc) r503_Mes1, 0, 1);
    SceAtSetEnable(0x13, 0);
    SceExec(0x12, (TaskFunc) r503_checkSeAt, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r503_checkBattleBgm, 0, 0, SCE_PRIO_DEF_2, 0);
}

// The mechanism state from the room flags (F090): bit 1 = solved, bit 2 = started; bits 3..14 hold the three
// current quarter turns (4 flags each), bits 15..26 the three object turns.
static void r503_MechanismInit()
{
    int i;

    if (RsfCheck(G_ROOM_ID, 1)) {
        W->cur[0] = 0;
        W->cur[1] = 0;
        W->cur[2] = 0;
        r503_MechanismDisarm();
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x25, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        for (i = 0; i < 4; i++) {
            if (RsfCheck(G_ROOM_ID, i + 0xF)) {
                W->tgt[0] = i;
            }
            if (RsfCheck(G_ROOM_ID, i + 0x13)) {
                W->tgt[1] = i;
            }
            if (RsfCheck(G_ROOM_ID, i + 0x17)) {
                W->tgt[2] = i;
            }
        }
    } else {
        SceAtDataSet_exec(8, SCE_LEVEL10, 8, (TaskFunc) r503_LightMechanism, 0, 1);
        if (RsfCheck(G_ROOM_ID, 2) == 0) {
            W->cur[0] = 1;
            W->cur[1] = 3;
            W->cur[2] = 0;
            for (i = 3; i < 0xF; i++) {
                RsfClear(G_ROOM_ID, i);
            }
            RsfSet(G_ROOM_ID, W->cur[0] + 3);
            RsfSet(G_ROOM_ID, W->cur[1] + 7);
            RsfSet(G_ROOM_ID, W->cur[2] + 0xB);
            W->tgt[0] = 0;
            W->tgt[1] = 0;
            W->tgt[2] = 0;
            for (i = 0xF; i < 0x1B; i++) {
                RsfClear(G_ROOM_ID, i);
            }
            RsfSet(G_ROOM_ID, W->tgt[0] + 0xF);
            RsfSet(G_ROOM_ID, W->tgt[1] + 0x13);
            RsfSet(G_ROOM_ID, W->tgt[2] + 0x17);
        } else {
            for (i = 0; i < 4; i++) {
                if (RsfCheck(G_ROOM_ID, i + 3)) {
                    W->cur[0] = i;
                }
                if (RsfCheck(G_ROOM_ID, i + 7)) {
                    W->cur[1] = i;
                }
                if (RsfCheck(G_ROOM_ID, i + 0xB)) {
                    W->cur[2] = i;
                }
                if (RsfCheck(G_ROOM_ID, i + 0xF)) {
                    W->tgt[0] = i;
                }
                if (RsfCheck(G_ROOM_ID, i + 0x13)) {
                    W->tgt[1] = i;
                }
                if (RsfCheck(G_ROOM_ID, i + 0x17)) {
                    W->tgt[2] = i;
                }
            }
            EstSet(0, -1, 0, 0, EFF_ROOM, 0, 1, ESP_CORE_KIND_ROOM00, 0, 0);
            EstSet(0, -1, 0, 0, EFF_ROOM, 1, 1, ESP_CORE_KIND_ROOM00, 0, 0);
            EstSet(0, -1, 0, 0, EFF_ROOM, 2, 1, ESP_CORE_KIND_ROOM00, 0, 0);
            EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, ESP_CORE_KIND_ROOM00, 0, 0);
            r503_LightSet(1);
        }
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x11, 1, ESP_CORE_KIND_ROOM01, 0, 0);
        SceAtSetEnable(5, 0);
    }
    W->light[0] = SmdGetObjPtr(0x32);
    W->light[0]->ang.z = (f32) W->tgt[0] * 1.5707964f;
    W->light[0]->matUpdate();
    W->light[1] = SmdGetObjPtr(0x30);
    W->light[1]->ang.z = (f32) W->tgt[1] * 1.5707964f;
    W->light[1]->matUpdate();
    W->light[2] = SmdGetObjPtr(0x31);
    W->light[2]->ang.z = (f32) W->tgt[2] * 1.5707964f;
    W->light[2]->matUpdate();
}

// The three light beams for step n (FBF8): 0 = off, 1..4 = the effect sets 5/13/9 .. 8/16/12.
static void r503_LightSet(int n)
{
    u8 type[3];

    if (W->esp[0] != 0) {
        PushEsp(W->esp[0]);
    }
    if (W->esp[1] != 0) {
        PushEsp(W->esp[1]);
    }
    if (W->esp[2] != 0) {
        PushEsp(W->esp[2]);
    }
    switch (n) {
    case 1:
        type[0] = 5;
        type[1] = 0xD;
        type[2] = 9;
        break;
    case 2:
        type[0] = 6;
        type[1] = 0xE;
        type[2] = 0xA;
        break;
    case 3:
        type[0] = 7;
        type[1] = 0xF;
        type[2] = 0xB;
        break;
    case 4:
        type[0] = 8;
        type[1] = 0x10;
        type[2] = 0xC;
        break;
    default:
        W->esp[2] = 0;
        W->esp[1] = 0;
        W->esp[0] = 0;
        break;
    }
    if (n != 0) {
        if (EspEstSetSelect(EFF_ROOM, type[0], 0, &W->esp[0], 1) == 1) {
            W->esp[0]->m_Ang.z = (f32) W->cur[0] * 1.5707964f;
        } else {
            W->esp[0] = 0;
        }
        if (EspEstSetSelect(EFF_ROOM, type[1], 0, &W->esp[1], 1) == 1) {
            W->esp[1]->m_Ang.z = (f32) W->cur[1] * 1.5707964f;
        } else {
            W->esp[1] = 0;
        }
        if (EspEstSetSelect(EFF_ROOM, type[2], 0, &W->esp[2], 1) == 1) {
            W->esp[2]->m_Ang.z = (f32) W->cur[2] * 1.5707964f;
        } else {
            W->esp[2] = 0;
        }
    }
}

// The mechanism is out of the way (FE68): areas 9/0xA/0xC/0xD/4/3 off, the gate objects 1/2 hidden, area 5 on.
static void r503_MechanismDisarm()
{
    SceAtSetEnable(9, 0);
    SceAtSetEnable(0xA, 0);
    SmdGetObjPtr(1)->be_flag &= ~2;
    SmdGetObjPtr(2)->be_flag &= ~2;
    SceAtSetEnable(0xC, 0);
    SceAtSetEnable(0xD, 0);
    SceAtSetEnable(4, 0);
    SceAtSetEnable(3, 0);
    SceAtSetEnable(5, 1);
}

// The gate objects 1/2 shown at the positions they had at room init (FF08).
static void r503_GateReset()
{
    SmdGetObjPtr(1)->be_flag |= 2;
    SmdGetObjPtr(2)->be_flag |= 2;
    SmdGetObjPtr(1)->pos = W->gate[0].pos;
    SmdGetObjPtr(2)->pos = W->gate[1].pos;
}

// Per frame (FFA8), once the mechanism was started (Room_flg bit 2): the three light objects follow their beams.
void R503Main()
{
    if (RsfCheck(G_ROOM_ID, 2)) {
        r503_LightDirCalc(0);
        r503_LightDirCalc(1);
        r503_LightDirCalc(2);
    }
}

// Turn light object n (smd 0x1B / 0x19 / 0x1A) toward its beam (10000).
static void r503_LightDirCalc(int n)
{
    Vec dir;
    Vec rot;
    Mtx m;
    Vec axis = {0.0f, 1.0f, 0.0f};
    u32 id;

    switch (n) {
    case 0:
        id = 0x1B;
        break;
    case 1:
        id = 0x19;
        break;
    case 2:
        id = 0x1A;
        break;
    default:
        return;
    }
    PSVECSubtract(&SmdGetObjPtr(id)->pos, &W->esp[n]->m_Pos, &dir);
    SetOrientationZX(&dir, &axis, m);
    Matrix2AxisAngle(m, &rot);
    SmdGetObjPtr(id)->ang = rot;
    SmdGetObjPtr(id)->matUpdate();
}

static void (*r503_lightMechTbl[2])() = {r503_LightMechanismInit, r503_LightMechanismMove};

// Area 8: the mechanism task (10108).
static void r503_LightMechanism()
{
    W->stepMode = 0;
    for (;;) {
        r503_lightMechTbl[W->step]();
        SceSleep(1);
    }
}

// Mechanism step 0 (10160): event start; the first time (Room_flg bit 2) camera cut 4 shows the beams lighting up
// (LightSet(1), four effects, SE 0xF); then camera cut 2 on the dials and -> step 1 (Move).
static void r503_LightMechanismInit()
{
    SceEventStart(1);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x29, 1, ESP_CORE_KIND_ROOM02, 0, 0);
        CamCtrl.CutCall(4);
        SceSleep(30);
        r503_LightSet(1);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 1, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 2, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 3, 1, ESP_CORE_KIND_ROOM00, 0, 0);
        RoomSeCall(0xF, 0, 0, 0, 0);
        RsfSet(G_ROOM_ID, 2);
        while (CamCtrl.IsMotionEnd() == 0) {
            SceSleep(1);
        }
        SceSleep(30);
    }
    EffectEspDelete(1, ESP_CORE_KIND_ROOM02, 0, 0);
    EffectEspgenDelete(1, ESP_CORE_KIND_ROOM02, 0);
    EffectEfmDelete(1, ESP_CORE_KIND_ROOM02, 0);
    CamCtrl.CutCall(2);
    W->step++;
}

// The mechanism menu (10388): pick a light (mode 0), turn it (mode 1), check the pattern (mode 2), the gate comes
// down and the event runs (mode 3).
static void r503_LightMechanismMove()
{
    u8 effTbl[4][4][4] = {
        {{0x17, 0x18, 0x16, 0x15}, {0x21, 0x24, 0x23, 0x22}, {0x1D, 0x20, 0x1F, 0x1E}, {0x19, 0x1C, 0x1B, 0x1A}},
        {{0x1A, 0x19, 0x1C, 0x1B}, {0x15, 0x17, 0x18, 0x16}, {0x22, 0x21, 0x24, 0x23}, {0x1E, 0x1D, 0x20, 0x1F}},
        {{0x1F, 0x1E, 0x1D, 0x20}, {0x1B, 0x1A, 0x19, 0x1C}, {0x16, 0x15, 0x17, 0x18}, {0x23, 0x22, 0x21, 0x24}},
        {{0x24, 0x23, 0x22, 0x21}, {0x20, 0x1F, 0x1E, 0x1D}, {0x1C, 0x1B, 0x1A, 0x19}, {0x18, 0x16, 0x15, 0x17}},
    };
    f32 angTbl[4] = {0.0f, 1.0f, 2.0f, 3.0f};
    cEsp* esp2;
    int i;
    int j;
    int sel;

    switch (W->mode) {
    case 0:
        // the PS2's attribute word is 0x100052 (r117's too, 0x100012 in the port's r117)
        cMes.MesSet(3, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1, 0x100012, 0, 0, 4);
        sel = SceMesGetSelection();
        switch (sel) {
        case -1:
        case 5:
            r503_LightMechanismEndProc(0);
            SceExit();
            W->step++;
            break;
        case 4:
            W->mode = 2;
            break;
        default:
            W->mode++;
            W->sel = sel - 1;
            break;
        }
        break;
    case 1: {
        s8 oldCur = W->cur[W->sel];
        s8 oldTgt = W->tgt[W->sel];

        cMes.MesSet(4, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1, 0x100012, 0, 0, 4);
        if (SceMesGetSelection() != 1) {
            W->mode--;
        } else {
            W->cur[W->sel]--;
            W->tgt[W->sel]--;
            W->cur[W->sel] = W->cur[W->sel] < 0 ? 3 : (W->cur[W->sel] > 3 ? 0 : W->cur[W->sel]);
            W->tgt[W->sel] = W->tgt[W->sel] < 0 ? 3 : (W->tgt[W->sel] > 3 ? 0 : W->tgt[W->sel]);
            r503_LightRotate(W->sel, -1.0f);
            RsfClear(G_ROOM_ID, W->sel * 4 + oldCur + 3);
            RsfClear(G_ROOM_ID, W->sel * 4 + oldTgt + 0xF);
            RsfSet(G_ROOM_ID, W->sel * 4 + W->cur[W->sel] + 3);
            RsfSet(G_ROOM_ID, W->sel * 4 + W->tgt[W->sel] + 0xF);
        }
        break;
    }
    case 2: {
        cEsp* esp;

        CamCtrl.CutCall(6);
        r503_LightSet(2);
        esp = W->esp[0];
        while (r503_espEnd(esp) == 0) {
            SceSleep(1);
        }
        EffectEspDelete(1, ESP_CORE_KIND_ROOM01, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM01, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM01, 0);
        r503_LightSet(4);
        if (EspEstSetSelect(EFF_ROOM, effTbl[W->cur[0]][W->cur[1]][W->cur[2]], 0, &esp2, 1) == 1) {
            esp2->m_Ang.z = angTbl[W->cur[0]] * 1.5707964f;
        }
        if (W->cur[0] == 2 && W->cur[1] == 2 && W->cur[2] == 2) {
            RoomSeCall(4, 0, 0, 0, 0);
            EstSet(0, -1, 0, 0, EFF_ROOM, 4, 1, ESP_CORE_KIND_ROOM00, 0, 0);
            SceSleep(60);
            W->mode++;
        } else {
            SceSleep(15);
            SceMesSet(5, 0x20, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
            CamCtrl.CutCall(7);
            r503_LightSet(3);
            EstSet(0, -1, 0, 0, EFF_ROOM, 0x11, 1, ESP_CORE_KIND_ROOM01, 0, 0);
            esp = W->esp[0];
            while (r503_espEnd(esp) == 0) {
                SceSleep(1);
            }
            r503_LightSet(1);
            while (CamCtrl.IsMotionEnd() == 0) {
                SceSleep(1);
            }
            CamCtrl.CutCall(2);
            W->mode = 0;
        }
        break;
    }
    case 3: {
        RsfSet(G_ROOM_ID, 1);
        SceAtDataReset(8);
        RsfClear(G_ROOM_ID, 2);
        SceSleep(15);
        f32 step[10] = {1.0f, 3.0f, 6.0f, 10.0f, 15.0f, 20.0f, 25.0f, 6.0f, 3.0f, 1.0f};
        SceSleep(15);
        RoomSeCall(5, 0, 0, 0, 0);
        for (i = 0; i < 10; i++) {
            f32 d = step[i] * 0.017453292f * -2.0f;

            for (j = 0; j < 3; j++) {
                W->esp[j]->m_Ang.z -= d;
            }
            SceSleep(1);
        }
        SceSleep(30);
        CamCtrl.CutCall(5);
        W->se = RoomSeCall(0xD, 0, 0, 0, 0);
        SceSetEventCancel(1, (TaskFunc) r503_LightMechanismEndProc, (void*) 1, -1, 1);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x2A, 1, ESP_CORE_KIND_ROOM02, 0, 0);
        SmdGetObjPtr(1)->be_flag |= 2;
        SmdGetObjPtr(2)->be_flag |= 2;
        SmdGetObjPtr(1)->pos.y += 2640.0f;
        SmdGetObjPtr(2)->pos.y += 2640.0f;
        for (i = 30; i < 150; i++) {
            SmdGetObjPtr(1)->pos.y -= 22.0f;
            SmdGetObjPtr(1)->matUpdate();
            SmdGetObjPtr(2)->pos.y -= 22.0f;
            SmdGetObjPtr(2)->matUpdate();
            SceSleep(1);
        }
        RoomSeCall(0xE, 0, 0, 0, 0);
        while (CamCtrl.IsMotionEnd() == 0) {
            SceSleep(1);
        }
        SceSleep(15);
        SceSetEventCancel(0, 0, 0, -1, 1);
        r503_LightMechanismEndProc(1);
        SceExit();
        break;
    }
    }
}

// Leave the mechanism (10EE0). mode 1 (solved, or the gate cut cancelled): the gate stands, the lights are off,
// the r503s00 event runs and the mission ends.
static void r503_LightMechanismEndProc(int mode)
{
    if (mode != 0) {
        SndStop(W->se, 0);
        r503_GateReset();
        RsfClear(G_ROOM_ID, 2);
        EffectEspDelete(1, ESP_CORE_KIND_ROOM00, 0, 0);
        EffectEspgenDelete(1, ESP_CORE_KIND_ROOM00, 0);
        EffectEfmDelete(1, ESP_CORE_KIND_ROOM00, 0);
        r503_LightSet(0);
        EstSet(0, -1, 0, 0, EFF_ROOM, 0x25, 0x801, ESP_CORE_KIND_ROOM00, 0, 0);
        EvtMgr.EvtReadExec("event/evd/r503s00.evd", 0, EvtReadFlagFadeOut);
        RsfSet(G_ROOM_ID, 27);
        SceSetEventCancel(0, 0, 0, -1, 1);
        SceSetMissionEnd(20, 21);
        SceEventEnd(0);
    } else {
        SceEventEnd(0);
    }
    CamCtrl.Comeback(0);
    SceExit();
}

// Turn beam and object `no` a quarter turn in direction `dir` over 10 frames (11048).
static void r503_LightRotate(int no, f32 dir)
{
    f32 step[10] = {1.0f, 3.0f, 6.0f, 10.0f, 15.0f, 20.0f, 25.0f, 6.0f, 3.0f, 1.0f};
    int i;

    RoomSeCall(5, 0, 0, 0, 0);
    for (i = 0; i < 10; i++) {
        f32 d = step[i] * 0.017453292f * dir;

        W->esp[no]->m_Ang.z += d;
        W->light[no]->ang.z += d;
        W->light[no]->matUpdate();
        SceSleep(1);
    }
    W->esp[no]->m_Ang.z = (f32) W->cur[no] * 1.5707964f;
    W->light[no]->ang.z = (f32) W->tgt[no] * 1.5707964f;
    W->light[no]->matUpdate();
}

// Area 0 (11228): room SE 1 and message 0.
static void r503_Mes0()
{
    RoomSeCall(1, 0, 0, 0, 0);
    SceMesSet(0, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Area 0x11 (11298): room SE 0 and message 1.
static void r503_Mes1()
{
    RoomSeCall(0, 0, 0, 0, 0);
    SceMesSet(1, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Sound area 0 (11308): off while the player stands in the flag area (pG->Room_flg[2] bit 0), on again outside.
static void r503_checkSeAt()
{
    u32 old = 0;

    for (;;) {
        if ((pG->Room_flg[2] & 0x80000000) != old) {
            if (pG->Room_flg[2] & 0x80000000) {
                SeAtSetOnOff(0, 0);
            } else {
                SeAtSetOnOff(0, 1);
            }
        }
        old = pG->Room_flg[2] & 0x80000000;
        SceSleep(1);
    }
}

// Battle music (11380): from the moment an enemy sees the player until no Ganado is alive.
static void r503_checkBattleBgm()
{
    for (;;) {
        while (!SceCkFindPL(0)) {
            SceSleep(1);
        }
        SndRoomStrStart(1, 3, 1);
        while (SceCountEmAliveGanado() != 0) {
            SceSleep(1);
        }
        SndRoomStrStop(3);
        SceSleep(90);
    }
}

// 113F0, referenced by nothing in the module: the r503s00 event, the scenario fade to black and the soft reset flag.
static void r503_EventEnd()
{
    EvtMgr.EvtReadExec("event/evd/r503s00.evd", 0, EvtReadFlagFadeOut);
    FadeSetW(1, 0, 0, 0);
    SceSleep(10);
    SysFlagOn(pG, SYS_SOFT_RESET);
    SceExit();
}
