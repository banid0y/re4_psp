// game/st5_ps2: functions of the PS2 program (SLUS_211.34) that Separate Ways' rooms (src/st5) call and the
// GameCube code does not have. The comments give the PS2 address; the offsets in them are the PS2's.
#include "types.h"
#ifdef RE4_PSP
#include "atari.h"
#include "atari_init.h"
#include "light.h"
#include "event.h"
#include "map_obj.h"
#include "widget.h"
#include "card.h"
#include "dmg.h"
#include "global.h"
#include "main.h"
#include "main_sub.h"
#include "main_mem.h"
#include "scheduler.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "sce.h"
#include "em.h"
#include "em_set.h"
#include "emhit.h"
#include "emwindow.h"
#include "obj.h"
#include "player.h"
#include "pl_sub.h"
#include "pl_wep.h"
#include "cam_ctrl.h"
#include "cam_extra.h"
#include "cockpit.h"
#include "id_sys.h"
#include "texture.h"
#include "mes.h"
#include "snd.h"
#include "fade.h"
#include "pad.h"
#include "esp.h"
#include "est.h"
#include "flr_at.h"
#include "motion.h"
#include "act_btn.h"
#include "scroll.h"
#include "room_data.h"
#include "cDataSwap.h"
#include "dvd.h"
#include "rnd.h"
#include "math_sub.h"
#include "sscrn.h"
#include "option.h"
#include "game.h"
#include "db_log.h"
#include "em4e.h"
#include "objBattery.h"
#include "st5_ps2.h"
#include <dolphin/os.h>

extern "C" {
void* __builtin_new(unsigned int size);
void __builtin_delete(void* p);
}

static const Vec st5VecZero = { 0.0f, 0.0f, 0.0f };

int EspEstSetSelect(int owner, int id, int no, cEsp** out, int bNoSuspend);   // esp_sub.cpp

// EstSet on a model (owner `own`, effect `id`), the effect's parent being the model itself.
static inline void estModel(cModel* m, int own, u8 id)
{
    EstSet(m, -1, 0, 0, own, id, 0, ESP_CORE_KIND_NONE, m, 0);
}

// ---------------------------------------------------------------------------------------------------------------
// cEm4e (em4e module): called through the table its _prolog fills.
Em4eFuncs sw_em4e_funcs;

void sw_Em4eSetSnipePos(cEm* em, Vec* pos, u32 n)
{
    if (em && sw_em4e_funcs.SetSnipePos) {
        sw_em4e_funcs.SetSnipePos(em, pos, n);
    }
}

void sw_Em4eSetDelay(cEm* em, u32 a, u32 b)
{
    if (em && sw_em4e_funcs.SetDelay) {
        sw_em4e_funcs.SetDelay(em, a, b);
    }
}

void sw_Em4eSniperModeStart(cEm* em, Vec* pos)
{
    if (em && sw_em4e_funcs.SniperModeStart) {
        sw_em4e_funcs.SniperModeStart(em, pos);
    }
}

void sw_Em4eSniperModeEnd(cEm* em)
{
    if (em && sw_em4e_funcs.SniperModeEnd) {
        sw_em4e_funcs.SniperModeEnd(em);
    }
}

void sw_Em4eSetMotionNo(cEm* em, u32 no)
{
    if (em && sw_em4e_funcs.SetMotionNo) {
        sw_em4e_funcs.SetMotionNo(em, no);
    }
}

void sw_Em4eSetGatlingSound(cEm* em, int on)
{
    if (em && sw_em4e_funcs.SetGatlingSound) {
        sw_em4e_funcs.SetGatlingSound(em, on);
    }
}

void sw_Em4eSetBreak(cEm* em)
{
    if (em && sw_em4e_funcs.setBreak) {
        sw_em4e_funcs.setBreak(em);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Small ones

// 271010
int SceCountEmAliveGanado()
{
    int cnt = 0;

    for (u32 i = 0; i < EmMgr.getArrayNum(); i++) {
        cEm* em = EmMgr.fastAt(i);
        if (IsGanado(em->id) == 1 && SceCheckEmAlive(em) == 1) {
            cnt++;
        }
    }
    return cnt;
}

// 26abb8
void SceAtSetActType(u32 at_no, u8 type)
{
    SCE_AT_DATA* w = SceAtPtr(at_no);

    if (w) {
        w->act_type = type;
    }
}

// 26aa80 (sce_at.cpp has a static one)
int SceAtCheckEnable(u32 at_no)
{
    SCE_AT_DATA* w = SceAtPtr(at_no);

    return w ? w->be_flg & 1 : 0;
}

// 217358: switches the floor attribute record whose number is `no`.
void FlrAtSetOnOff(u32 no, u8 on)
{
    if (pFlrSys == 0 || pFlrSys->pHead == 0 || pFlrSys->pData == 0) {
        return;
    }
    for (int i = 0; i < pFlrSys->pHead->num; i++) {
        FLR_AT_DATA* d = &pFlrSys->pData[i];
        if (d->no == no) {
            if (on == 1) {
                d->flag |= 1;
            } else {
                d->flag &= ~1;
            }
            return;
        }
    }
}

void EffSetRoomSeFunc(int no, void (*func)(Vec*));   // esp_app.cpp

// 1eb3d8: the PS2's argument order of esp_app.cpp's function (esp44 calls the table).
void EffSetRoomSeFunc(void (*func)(Vec*), u32 no)
{
    EffSetRoomSeFunc((int) no, func);
}

// 16ea20: stops every sound block but the core, the player and the BGM ones; with the partner aboard and dead, only
// the room blocks below 8.
void SndSeStopDoor()
{
    for (int i = 0; i < 14; i++) {
        if (i == 0 || i == 1 || i == 3 || i == 4) {
            continue;
        }
        if ((pG->Status_flg[1] & 0x10000) && pSUB && (s16) pG->ashley_life <= 0 && i >= 8) {
            continue;
        }
        SndBlkStop(i);
    }
}

// 22f638: undoes MotionPause.
void MotionPlay(cModel* m)
{
    if (m) {
        m->Motion.Mot_attr &= ~8;
    }
}

// 207470
void sw_EvtPosSet(f32 x, f32 y, f32 z, f32 ry)
{
    Vec pos;
    Vec ang;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    ang.x = 0.0f;
    ang.y = ry;
    ang.z = 0.0f;
    if (pPL) {
        pPL->zeroPartsPosInit(&pos, &ang);
    }
}

// 206840: STA_70 / STA_71 are the PS2's STA_DIV_EVENT_SET / STA_DIV_EVENT_ING.
void sw_EvtDivEvent(int on)
{
    if (on) {
        StaFlagOn(pG, STA_70);
        StaFlagOff(pG, STA_71);
    } else {
        StaFlagOff(pG, STA_70);
        StaFlagOff(pG, STA_71);
        cMes.roomInit();
        cMes.loadStageFont();
    }
}

void sw_EventFlgOnStatus(Event* e, int flag)
{
    if (e) {
        e->FlgOnStatus(flag);
    }
}

void sw_EventActBtnInit(Event* e)
{
    SpfFlagOff(pG, SPF_ACTBTN);
    DpfFlagOff(pG, DPF_MESSAGE);
    if (e && !(e->StatusFlag & EvtStfBit(EvtStfActMesClear))) {
        e->StatusFlag |= EvtStfBit(EvtStfActMesClear);
        for (int i = 0; i < 16; i++) {
            cMes.Delete(i);
        }
    }
}

// 248a48: the dress' parts straight again.
void sw_PlAdaDressMotReset()
{
    if (pPL == 0 || pG->pl_type != 2 || pG->pl_costume != 3) {
        return;
    }
    for (int i = 90; i < 98; i++) {
        cParts* p = pPL->getPartsPtr(i);
        if (p) {
            p->ang = st5VecZero;
        }
    }
}

void sw_EmWindowSetAtariOff(cEmWindow* w)
{
    if (w) {
        w->SetAtariOff();
    }
}

// ---------------------------------------------------------------------------------------------------------------
// The grapple gun ("wire"): a type 21 area runs SceAdaHookShot with its payload's wire id. The ids' motions are set by
// Ada's module (id 0, copied to the others) and then by the rooms. This lives here because pl02 and st5 are modules.

#define WIRE_NUM 12

struct WIRE_DATA {
    u32 mode;       // 0: four motion stages (shoot, fly, ...), 1: one motion
    u32 str;        // stream
    u8 eff[8];      // effects of each stage: player, gun (0 = none)
    u8 frame[2];    // motion frames of the two sounds (0 = none)
    u8 se[2];
};

// Type 21 area payload (as in the PS2 file).
struct WIRE_AT {
    Vec pos0;       // the start
    f32 pad0;
    Vec pos1;       // the second stage's position
    f32 pad1;
    f32 pad2[4];
    f32 ang_y;
    u8 id;
};

static u32 WireModTbl[2];
static u32 WireMotTbl[WIRE_NUM][8];

// 32a8c8
static const WIRE_DATA WireDataTbl[WIRE_NUM] = {
    { 0, 0x106, { 0x00, 0x1A, 0x00, 0x1B, 0x1C, 0x00, 0x1D, 0x00 }, { 0x1A, 0x1C }, { 0x0E, 0x0D } },
    { 1, 0x107, { 0x21, 0x20, 0, 0, 0, 0, 0, 0 }, { 0x4D, 0x4F }, { 0x0E, 0x0D } },
    { 0, 0x106, { 0x00, 0x1A, 0x00, 0x1B, 0x1C, 0x00, 0x26, 0x00 }, { 0x21, 0x23 }, { 0x0E, 0x0D } },
    { 0, 0x106, { 0x00, 0x1A, 0x00, 0x1B, 0x1C, 0x00, 0x26, 0x00 }, { 0x21, 0x23 }, { 0x0E, 0x0D } },
    { 0, 0x106, { 0x00, 0x1A, 0x00, 0x1B, 0x1C, 0x00, 0x26, 0x00 }, { 0x21, 0x23 }, { 0x0E, 0x0D } },
    { 1, 0x107, { 0x2A, 0x29, 0, 0, 0, 0, 0, 0 }, { 0x4D, 0x4F }, { 0x0E, 0x0D } },
    { 0, 0x106, { 0x00, 0x22, 0x00, 0x23, 0x24, 0x00, 0x25, 0x00 }, { 0x21, 0x00 }, { 0x14, 0x00 } },
    { 0, 0x106, { 0x00, 0x22, 0x00, 0x23, 0x24, 0x00, 0x25, 0x00 }, { 0x21, 0x00 }, { 0x14, 0x00 } },
    { 1, 0x108, { 0x28, 0x27, 0, 0, 0, 0, 0, 0 }, { 0x71, 0x00 }, { 0x14, 0x00 } },
    { 1, 0x107, { 0x2A, 0x29, 0, 0, 0, 0, 0, 0 }, { 0x4D, 0x4F }, { 0x0E, 0x0D } },
    { 1, 0x107, { 0x2B, 0x29, 0, 0, 0, 0, 0, 0 }, { 0x4D, 0x4F }, { 0x0E, 0x0D } },
    { 1, 0x107, { 0x2C, 0x29, 0, 0, 0, 0, 0, 0 }, { 0x4D, 0x4F }, { 0x0E, 0x0D } },
};

// The gun's model.
void WireSetMod(u32 bin, u32 tpl)
{
    WireModTbl[0] = bin;
    WireModTbl[1] = tpl;
}

// 26f708: motions of wire `id` (player, gun per stage); 0 keeps the one it has.
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7)
{
    u32 m[8] = { m0, m1, m2, m3, m4, m5, m6, m7 };

    if ((u32) id >= WIRE_NUM) {
        return;
    }
    for (int i = 0; i < 8; i++) {
        if (m[i] != 0) {
            WireMotTbl[id][i] = m[i];
        }
    }
}

// Every other wire starts with the motions of wire 0.
void WireSetMotInit()
{
    for (int i = 1; i < WIRE_NUM; i++) {
        memcpy(WireMotTbl[i], WireMotTbl[0], sizeof(WireMotTbl[0]));
    }
}

// One stage: both motions, their effects, the player at `pos`, then waits for the player's motion to end.
static void wireStage(int id, int stage, cObj* obj, Vec* pos, int se)
{
    const WIRE_DATA* d = &WireDataTbl[id];
    u32 pl = WireMotTbl[id][stage * 2];
    u32 gun = WireMotTbl[id][stage * 2 + 1];

    if (pl) {
        MotionSetCore(pPL, &pPL->Motion, (void*) pl, 0, 0, 513, 0);
    }
    if (gun && obj) {
        MotionSetCore(obj, &obj->Motion, (void*) gun, 0, 0, 513, 0);
    }
    if (d->eff[stage * 2]) {
        estModel(pPL, EFF_PL00, d->eff[stage * 2]);
    }
    if (d->eff[stage * 2 + 1] && obj) {
        estModel(obj, EFF_PL00, d->eff[stage * 2 + 1]);
    }
    pPL->setPos(pos);
    if (pl == 0) {
        return;   // no motion: it would never end
    }
    while (MotionGetState(pPL) == 0) {
        if (se) {
            for (int i = 0; i < 2; i++) {
                if (d->frame[i] && MotionCheckCrossFrame(&pPL->Motion, (f32) d->frame[i])) {
                    SndCall(5, d->se[i], &pPL->pList->world, 0, 0, pPL);
                }
            }
        }
        SubScreenWait(20);
        SceSleep(1);
    }
}

// 26f840: task of a type 21 area: Ada shoots the wire and flies to the other side.
void SceAdaHookShot(void* at_data)
{
    WIRE_AT* at = (WIRE_AT*) ((SCE_AT_DATA*) at_data)->data;
    Vec ang;
    Vec zero = { 0.0f, 0.0f, 0.0f };
    int id = at->id;
    cObj* obj;

    if (pPL == 0 || pG->pl_type != 2 || pPL->r_no_0 == 4 || id >= WIRE_NUM) {
        SceExit();
        return;
    }
    ang.x = 0.0f;
    ang.y = at->ang_y;
    ang.z = 0.0f;
    KeyStop(0xEFCF1000);
    SubScreenWait(20);
    pPL->dmg.set(0, 128);
    SceSleep(1);
    SndStrPlayBlock(1, WireDataTbl[id].str, 0.0f);
    pPL->beginEvent(0);
    MotionClear(pPL, 1);
    pPL->setPos(&at->pos0);
    pPL->setAng(&ang);
    pPL->setLeftHand(7);
    pPL->dmg.set(0, 128);
    pPL->be_flag &= ~0x10;
    pPL->be_flag |= 0x200000;
    pPL->matUpdate();

    obj = ObjMgr.createBack(cObjMgr::ID_PL_WEAPON);
    if (obj && (WireModTbl[0] == 0 || obj->modelInit((void*) WireModTbl[0], (void*) WireModTbl[1]) == 0)) {
        ObjMgr.destroy(obj);
        obj = 0;
    }
    if (obj) {
        ((cObjWep*) obj)->parentSet(pPL, 16, &zero, &zero);
        obj->setNoSuspend(1);
        obj->be_flag |= 0x1000;
        obj->setPos(&zero);
    }
    // (the PS2 ends the task here when there is no gun, with the player still held; here the move goes on without it)

    if (WireDataTbl[id].mode == 1) {
        wireStage(id, 0, obj, &at->pos0, 1);
    } else {
        MotionClear(pPL, 1);
        wireStage(id, 0, obj, &at->pos0, 0);
        MotionClear(pPL, 1);
        wireStage(id, 1, obj, &at->pos1, 0);
        wireStage(id, 2, obj, &at->pos0, 0);
        wireStage(id, 3, obj, &at->pos1, 1);
    }

    SpfFlagOff(pG, SPF_KEY);
    pPL->be_flag |= 0x10;
    pPL->dmg.clear();
    pPL->endEvent(2);
    pPL->setNoSuspend(0);
    if (obj) {
        ObjMgr.destroy(obj);
        pPL->setLeftHand(99);
    }
    SubScreenWait(20);
    SceExit();
}

// ---------------------------------------------------------------------------------------------------------------
// The battery's camera (105d30: CameraControl::startBattery / endBattery), r0 routine 0x12 of CameraControl::Move.

class CameraBattery : public cCamera {
public:
    MtxPtr m_pMat;      // the barrel
    int m_type;
    int m_target;       // the target id is on

    CameraBattery(MtxPtr mtx, int type, int target) : m_pMat(mtx), m_type(type), m_target(target)
    {
        if (m_target) {
            IdSys.set((ID_FILE_HEADER*) CORE_ARC(41), 0xFF, IDC_BATTERY_TARGET, 0x13, 5, 0);
        }
    }
    virtual ~CameraBattery()
    {
        if (m_target) {
            IdSys.kill(0xFF, IDC_BATTERY_TARGET);
        }
    }
    virtual void move();
};

// Behind the barrel, looking along it (the same numbers for both types).
void CameraBattery::move()
{
    Vec pos = { 0.0f, 600.0f, -1020.0f };
    Vec at = { 0.0f, 0.0f, 10000.0f };

    if (m_pMat) {
        PSMTXMultVec(m_pMat, &pos, &param.Campos);
        PSMTXMultVec(m_pMat, &at, &param.Target);
    }
    param.Roll = 0.0f;
    param.Fovy = 40.0f;
}

void sw_CamStartBattery(MtxPtr mtx, int a, int b)
{
    if (mtx == 0) {
        return;
    }
    if (CamCtrl.r0 == 0x12 && CamCtrl.m_pProc) {
        delete CamCtrl.m_pProc;
    }
    CamCtrl.m_pProc = new (CamCtrl.m_Free) CameraBattery(mtx, a, b);
    CamCtrl.r0 = 0x12;
    CamCtrl.AreaCheckOnOff(0);
}

void sw_CamEndBattery()
{
    if (CamCtrl.r0 == 0x12 && CamCtrl.m_pProc) {
        delete CamCtrl.m_pProc;
        CamCtrl.m_pProc = 0;
        CamCtrl.r0 = 0;      // Comeback's Check may keep the routine: it must not run without the camera
    }
    CamCtrl.Comeback(0);
}

// ---------------------------------------------------------------------------------------------------------------
// cObjBattery (13dfd8..13f9dc): the gun Ada fires in r513; `type` 0 the gatling, 1 the cannon. Room archive motions
// 53 / 54 (cannon), 55..58 (gatling).

#define BATTERY_MOT(m, no, flg) MotionSetCore(m, &(m)->Motion, ROOM_ARC_PTR(pG->pRoom, no), 0, 0, flg, 0)

cObj* SetObjBattery(u32 bin, u32 tpl, Vec* pos, Vec* ang, u32 no)
{
    static const Vec p0 = { 0.0f, 0.0f, 0.0f };
    static const Vec p1 = { 3000.0f, 3000.0f, 3000.0f };
    static const f32 box[3][6] = {
        { 500.0f, -900.0f, 750.0f, 600.0f, 2100.0f, 100.0f },
        { -500.0f, -900.0f, 750.0f, 600.0f, 2100.0f, 100.0f },
        { 0.0f, -900.0f, -300.0f, 1500.0f, 2100.0f, 1000.0f },
    };
    Vec hp;
    Vec ha;
    cObj* obj = ObjMgr.create(cObjMgr::ID_PL_BATTERY);

    if (obj == 0) {
        return 0;
    }
    if (obj->modelInit((void*) bin, (void*) tpl) == 0) {
        pLog->err(0, 0, "SetObjBattery() failed.");
        ObjMgr.destroy(obj);
        return 0;
    }
    FREE_BATTERY* w = BATTERY_WK(obj);
    memset(w, 0, sizeof(*w));
    w->type = no;
    obj->LightInfo.init2(0, 1, &p0, &p1, 4);
    AtariInit(&obj->atari, 0.0f, 1000.0f, 0.0f, 600.0f, 600.0f, 600.0f, 1000.0f, 0, 0x2000, 10);
    obj->atari.setPriority(PRI_LV3);
    obj->atari.offSca();
    obj->pos = pos ? *pos : st5VecZero;
    obj->pos_old = obj->pos;
    obj->ang = ang ? *ang : st5VecZero;
    for (int i = 0; i < 3; i++) {
        hp = st5VecZero;
        ha = st5VecZero;
        cEmHit* hit = SetEmHit(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &hp, &ha, 1);
        w->pHit[i] = hit;
        if (hit) {
            hit->setParent(obj, 0, 0);
            YarareInitCube(hit, box[i][0], box[i][1], box[i][2], box[i][3], box[i][4], box[i][5], 1, YAT_FLAG_ON);
        }
    }
    sw_ObjBatteryYarareOnOff(obj, 0);
    obj->setRno(1, 0, 0, 0);
    return obj;
}

// The hit boxes take shots only while Ada is at the gun.
void sw_ObjBatteryYarareOnOff(cObj* obj, int on)
{
    if (obj == 0) {
        return;
    }
    FREE_BATTERY* w = BATTERY_WK(obj);
    for (int i = 0; i < 3; i++) {
        if (w->pHit[i]) {
            if (on == 1) {
                w->pHit[i]->hitInfo.flag |= 1;
            } else {
                w->pHit[i]->hitInfo.flag &= ~1;
            }
        }
    }
}

static void batteryHitDelete(cObj* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);

    for (int i = 0; i < 3; i++) {
        if (w->pHit[i]) {
            w->pHit[i]->hp = 0;
            w->pHit[i] = 0;
        }
    }
    obj->be_flag &= ~2;
}

void sw_ObjBatterySetBreak(cObj* obj)
{
    if (obj) {
        batteryHitDelete(obj);
    }
}

// The matrix of parts 1 (the barrel).
MtxPtr sw_ObjBatteryGetBarrelMtx(cObj* obj)
{
    cParts* p = obj ? obj->getPartsPtr(1) : 0;

    return p ? p->mat : 0;
}

// Parts 0 (yaw) and 1 (pitch) straight.
static void batteryPartsReset(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);

    for (int i = 0; i < 2; i++) {
        cParts* p = obj->getPartsPtr(i);
        if (p) {
            p->pos = st5VecZero;
            p->ang = st5VecZero;
        }
    }
    w->yaw = 0.0f;
    w->pitch = 0.0f;
}

static void batteryActBtn()
{
    ActBtn.set(ACT_FIRE, 5, 0, 0, ACTCTR_ENFORCE_EXEC, DISP_STICK_A, ACT_FUNC_NORMAL, 0);
    SpfFlagOff(pG, SPF_ACTBTN);
}

// 13e4d8
static void batteryGatling(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);

    w->fireOn = 0;
    if (obj->r_no_2 != 0) {
        if (obj->r_no_2 != 2 && (Key.trg & KEY_A)) {
            BATTERY_MOT(obj, 57, 4);
            SndCall(6, 16, &obj->pos, 0, 0, 0);
            obj->r_no_2 = 2;
        }
        batteryActBtn();
    }
    switch (obj->r_no_2) {
    case 0:
        BATTERY_MOT(obj, 55, 4);
        obj->r_no_2++;
        batteryPartsReset(obj);
        break;
    case 1:
        break;
    case 2:
        if (Key.on & KEY_A) {
            w->hold = 5;
        }
        if (w->hold) {
            w->hold--;
            w->fireOn = 1;
        } else {
            BATTERY_MOT(obj, 56, 4);
            w->wait = 15;
            obj->r_no_2++;
        }
        break;
    case 3:
        if (w->wait) {
            w->wait--;
        } else {
            BATTERY_MOT(obj, 58, 0);
            SndCall(6, 17, &obj->pos, 0, 0, 0);
            obj->r_no_2++;
        }
        break;
    case 4:
        if (MotionGetState(obj)) {
            BATTERY_MOT(obj, 55, 4);
            obj->r_no_2 = 1;
        }
        break;
    }
    if (w->fireOn) {
        if (w->fireCnt == 0) {
            w->shot = 1;
            estModel(obj, EFF_ROOM, 10);
        }
        if (++w->fireCnt == 3) {
            w->fireCnt = 0;
        }
    } else {
        w->fireCnt = 0;
    }
}

// 13e890
static void batteryCannon(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);

    switch (obj->r_no_2) {
    case 0:
        BATTERY_MOT(obj, 53, 4);
        obj->r_no_2++;
        batteryPartsReset(obj);
        // fall through
    case 1:
        if (Key.trg & KEY_A) {
            BATTERY_MOT(obj, 54, 0);
            w->shot = 1;
            estModel(obj, EFF_ROOM, 4);
            obj->r_no_2++;
        }
        batteryActBtn();
        break;
    case 2:
        if (MotionGetState(obj)) {
            BATTERY_MOT(obj, 53, 4);
            obj->r_no_2 = 1;
        }
        break;
    }
}

// One axis of the aim: the speed builds up with the stick `add` (radians), else brakes; the angle stops at lo / hi.
static void batteryTurn(f32* ang, f32* spd, int active, f32 add, f32 brake, f32 max, f32 lo, f32 hi)
{
    if (active) {
        *spd += add;
        if (*spd < -max) {
            *spd = -max;
        }
        if (*spd > max) {
            *spd = max;
        }
    } else if (*spd <= -brake) {
        *spd += brake;
    } else if (*spd >= brake) {
        *spd -= brake;
    } else {
        *spd = 0.0f;
    }
    *ang += *spd;
    if (*ang < lo) {
        *ang = lo;
        *spd = 0.0f;
    }
    if (*ang > hi) {
        *ang = hi;
        *spd = 0.0f;
    }
}

// 13ec70: stick / direction buttons -> yaw of parts 0, pitch of parts 1.
static void batteryAim(cObjBattery* obj, int first)
{
    static f32 ramp = 0.0f;
    static f32 yawSpd = 0.0f;
    static f32 pitchSpd = 0.0f;
    FREE_BATTERY* w = BATTERY_WK(obj);
    JOY* joy = &Joy[0];
    f32 acc = w->type == 1 ? 0.016f : 0.02f;
    f32 max = w->type == 1 ? 0.02f : 0.03f;
    f32 brake = acc * 0.0628319f;
    f32 add;
    cParts* p;

    if (joy->stickX != 0 || joy->stickY != 0 || (joy->on & 0xF)) {
        if (ramp < 7.0f) {
            ramp += 1.0f;
        }
    } else {
        ramp = 0.0f;
    }
    if (first) {
        yawSpd = 0.0f;
        pitchSpd = 0.0f;
    }

    add = acc * (f32) joy->stickX * -0.05f * 0.01745329f;
    if (joy->on & JOY_LEFT) {
        add += brake * ramp / 7.0f;
    }
    if (joy->on & JOY_RIGHT) {
        add -= brake * ramp / 7.0f;
    }
    batteryTurn(&w->yaw, &yawSpd, joy->stickX != 0 || (joy->on & (JOY_LEFT | JOY_RIGHT)), add, brake, max, -1.570796f, 1.570796f);

    add = acc * (f32) joy->stickY * -0.05f * 0.01745329f;
    if (joy->on & JOY_UP) {
        add -= brake * ramp / 7.0f;
    }
    if (joy->on & JOY_DOWN) {
        add += brake * ramp / 7.0f;
    }
    if ((s32) pSys->Config_flg < 0) {   // inverted aim
        add = -add;
    }
    batteryTurn(&w->pitch, &pitchSpd, joy->stickY != 0 || (joy->on & (JOY_UP | JOY_DOWN)), add, brake, max, -0.785398f, 0.523599f);

    p = obj->getPartsPtr(1);
    if (p) {
        p->ang.x = w->pitch;
        p->ang.y = 0.0f;
        p->ang.z = 0.0f;
    }
    p = obj->getPartsPtr(0);
    if (p) {
        p->ang.x = 0.0f;
        p->ang.y = w->yaw;
        p->ang.z = 0.0f;
    }
}

// 13f310: the gatling's tracer.
static void batteryTracer(Vec* from, Vec* to)
{
    cEsp* esp;
    Vec d;

    if (!EspEstSetSelect(EFF_ROOM, 12, 0, &esp, 0)) {
        return;
    }
    PSVECSubtract(to, from, &d);
    esp->m_Pos = *from;
    if (d.x == 0.0f && d.y == 0.0f && d.z == 0.0f) {
        esp->m_Speed = d;
    } else {
        PSVECNormalize(&d, &esp->m_Speed);
        PSVECScale(&esp->m_Speed, &esp->m_Speed, 3000.0f);
    }
    if (StaFlagChk(pG, STA_ESP_COMPULSION_NOSUSPEND)) {
        esp->info.Core_flg |= 1;
    }
}

// 13f450: the shot's hit line: from the barrel (gatling) or down the camera's axis (cannon).
static void batteryFire(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);
    Vec from;
    Vec to;
    Vec cross;
    Vec nrm = { 0.0f, 1.0f, 0.0f };
    Vec ang;
    Vec v;
    u32 attr = 0;
    f32 h;

    SndCall(6, w->type == 1 ? 18 : 15, &obj->pos, 0, 0, 0);
    from.x = 0.0f;
    from.y = 0.0f;
    if (w->type == 1) {
        from.z = -3750.0f;
        to.x = 0.0f;
        to.y = 0.0f;
        to.z = -50000.0f;
        PSMTXMultVec(pG->Camera.mat, &from, &from);
        PSMTXMultVec(pG->Camera.mat, &to, &to);
        PlWepHitCheck2(0, &from, &to, 13, 3, 6000.0f);
    } else {
        cParts* p = obj->getPartsPtr(1);
        if (p == 0) {
            return;
        }
        from.z = 1500.0f;
        to.x = fRand1_1() * 1000.0f;
        to.y = fRand1_1() * 1000.0f;
        to.z = 50000.0f;
        PSMTXMultVec(p->mat, &from, &from);
        PSMTXMultVec(p->mat, &to, &to);
        PlWepHitCheck2(0, &from, &to, 15, 3, 6000.0f);
        batteryTracer(&from, &to);
    }
    cross = to;
    EmAtkLineHitCk(&from, &to, &cross, &nrm, &attr);
    if (w->type == 1) {
        ang.x = 0.0f;
        ang.y = 1.0f;
    } else {
        ang.x = -atan2f(nrm.y, sqrtf(nrm.x * nrm.x + nrm.z * nrm.z));
        ang.y = atan2f(nrm.x, nrm.z);
    }
    ang.z = 0.0f;
    PSVECScale(&nrm, &v, 30.0f);
    PSVECAdd(&cross, &v, &cross);
    if (w->type == 1) {
        EstSet(0, -1, &cross, &ang, EFF_ROOM, 5, 0, ESP_CORE_KIND_NONE, 0, 0);
        SndCall(6, 5, &cross, 0, 0, 0);
    } else if (GetWaterHeight(&cross, &h) && cross.y <= h) {
        cross.y = h;
        EstSet(0, -1, &cross, 0, EFF_ROOM, 13, 0, ESP_CORE_KIND_NONE, 0, 0);
    } else {
        EstSet(0, -1, &cross, &ang, EFF_ROOM, 11, 0, ESP_CORE_KIND_NONE, 0, 0);
    }
}

// 13eb00: r_no_1 0, working.
static void batteryActive(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);
    int first = obj->r_no_2 == 0;

    w->shot = 0;
    if (w->type == 0) {
        batteryGatling(obj);
    } else if (w->type == 1) {
        batteryCannon(obj);
    }
    if (w->shot == 1) {
        batteryFire(obj);
    }
    batteryAim(obj, first);
    MotionMove(obj, 0);
    RotMatrix(obj->l_mat, &obj->ang);
    TransMatrix(obj->l_mat, &obj->pos);
    ScaleMatrix(obj->l_mat, &obj->scale);
    PSMTXCopy(obj->l_mat, obj->mat);
    if (obj->Motion.pMot == 0) {
        obj->partsMatCalc();
    }
    obj->partsWorldCalc();
}

// 13ebb8: r_no_1 1, broken.
static void batteryBreak(cObjBattery* obj)
{
    FREE_BATTERY* w = BATTERY_WK(obj);

    if (obj->r_no_2 == 0) {
        if (w->sndId) {
            SndStop(w->sndId, 0);
        }
        batteryHitDelete(obj);
        obj->atari.off();
        if (w->pSat) {
            w->pSat->setDisable();
        }
        obj->r_no_2++;
    }
}

// 13e428
void cObjBattery::move()
{
    FREE_BATTERY* w = BATTERY_WK(this);

    if (!(be_flag & 0x20)) {
        return;
    }
    // 13f868: the pad shakes when the enemies' guns hit the battery
    for (int i = 0; i < 3; i++) {
        cEmHit* hit = w->pHit[i];
        if (hit) {
            int wep = hit->ckDmgWeapon();
            EMHIT_WK(hit)->Status = 0;
            if (wep == 12) {
                VibSet(5, 0x20, 0, 1);
            } else if (wep == 18) {
                VibSet(10, 0xFF, 0, 1);
            }
        }
    }
    if (r_no_1 == 0) {
        batteryActive(this);
    } else if (r_no_1 == 1) {
        batteryBreak(this);
    }
    atari.move();
    if (w->pSat) {
        if (be_flag & 2) {
            w->pSat->setEnable();
            w->pSat->setCoord(&pos, &ang);
        } else {
            w->pSat->setDisable();
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------
// cObjGon (142d68..143838): the gondolas of r513 / r532, moving platforms that carry Ada and the Ganados.

cObj* SetObjGon(u32 bin, u32 tpl, Vec* pos, Vec* ang, u32 no)
{
    static const Vec p0 = { 0.0f, 0.0f, 0.0f };
    static const Vec p1 = { 3000.0f, 3000.0f, 3000.0f };
    static const u8 satTbl[2][4] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 } };
    static const u8 eatTbl[4] = { 0xC, 0xB, 0xA, 0xD };
    static const u8 atTbl[4] = { 0x27, 0x28, 0x29, 0x2A };
    Vec zp = { 0.0f, 0.0f, 0.0f };
    Vec za = { 0.0f, 0.0f, 0.0f };
    cObj* obj;
    FREE_GON* w;

    if (no > 3) {
        return 0;
    }
    obj = ObjMgr.create(cObjMgr::ID_GON);
    if (obj == 0) {
        return 0;
    }
    if (obj->modelInit((void*) bin, (void*) tpl) == 0) {
        pLog->err(0, 0, "SetObjGon() failed.");
        ObjMgr.destroy(obj);
        return 0;
    }
    w = GON_WK(obj);
    memset(w, 0, sizeof(*w));
    obj->LightInfo.init2(0, 1, &p0, &p1, 16);
    obj->atari.off();
    obj->pos = pos ? *pos : st5VecZero;
    obj->pos_old = obj->pos;
    obj->ang = ang ? *ang : st5VecZero;
    obj->matCalc();
    obj->partsMatCalc();
    obj->partsWorldCalc();
    w->pSat[0] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &zp, &za, satTbl[0][no]);
    w->pSat[1] = SatMgr.create(ROOM_ARC_PTR(pG->pRoom, 5), 0, &zp, &za, satTbl[1][no]);
    w->pEat[0] = EatMgr.create(ROOM_ARC_PTR(pG->pRoom, 18), 0, &zp, &za, eatTbl[no]);
    w->pAtObj = SetObjSmd(CORE_ARC(CORE_DUMMY_BIN), CORE_ARC(CORE_DUMMY_TPL), &zp, &za, 16, 1);
    if (w->pAtObj) {
        if (SceAtPtr(atTbl[no])) {
            SceAtSetParent((int) atTbl[no], w->pAtObj, 0);
        }
        w->pAtObj->be_flag &= ~2;
    }
    w->no = no;
    obj->setRno(0, 0, 0, 0);
    return obj;
}

// Nonzero before its first frame: the gondola starts moving at once (else MotionPlay starts it).
void sw_ObjGonSetWork28(cObj* obj, u32 v)
{
    if (obj) {
        GON_WK(obj)->moveOn = v;
    }
}

// 143520: model `m` standing on the gondola (its floor is at `old`) moves with it. Returns 1 when it does.
// (The PS2 also keeps the step in the enemy and in the weapon it holds, be_flag 0x100000, for its own
// interpolation; the GameCube enemies have no such fields.)
static int gonCarry(cModel* m, Vec* old, Vec* d)
{
    Vec p;

    if (!(old->x - 1100.0f <= m->pos.x && m->pos.x <= old->x + 1100.0f) ||
        !(old->z - 1600.0f <= m->pos.z && m->pos.z <= old->z + 1600.0f) || !(fabsf(old->y - m->pos.y) <= 1000.0f)) {
        return 0;
    }
    PSVECAdd(&m->pos, d, &p);
    m->setPos(&p);
    if (m->kindid == 0) {
        PSVECAdd(&((cEm*) m)->Catch_at_adj, d, &((cEm*) m)->Catch_at_adj);
    }
    return 1;
}

// 1432d8: the riders and the collision pieces follow; `old` is the floor's position before this frame's motion.
static void gonSatMove(cObjGon* obj, Vec* old)
{
    FREE_GON* w = GON_WK(obj);
    Vec zero = { 0.0f, 0.0f, 0.0f };
    Vec now = { 0.0f, 100.0f, 0.0f };
    Vec d;

    PSMTXMultVec(obj->getPartsPtr(1)->mat, &now, &now);
    PSVECSubtract(&now, old, &d);
    if (pPL && !(pPL->m_Flag & 0x100) && gonCarry(pPL, old, &d) == 1) {
        pG->quake_ofs = d;
        CamCtrl.m_QuasiFPS.setPlayerLocation(pPL->mat, pPL->pFloor_norm);
        StaFlagOn(pG, STA_RIDE_GONDOLA);
    }
    for (u32 i = 0; i < EmMgr.getArrayNum(); i++) {
        cEm* em = EmMgr.fastAt(i);
        if (em->isAlive() && IsGanado(em->id) && em->id != 24) {
            gonCarry(em, old, &d);
        }
    }
    for (int i = 0; i < 2; i++) {
        if (w->pSat[i]) {
            w->pSat[i]->setCoord(old, &zero);
        }
        if (w->pEat[i]) {
            w->pEat[i]->setCoord(old, &zero);
        }
    }
    if (w->pAtObj) {
        w->pAtObj->setPos(old);
    }
}

// 143168
void cObjGon::move()
{
    FREE_GON* w = GON_WK(this);
    cParts* p = getPartsPtr(1);

    if (p == 0) {
        return;
    }
    if (r_no_0 == 0) {
        // the four share one motion, 250 frames apart
        MotionSetCore(this, &Motion, ROOM_ARC_PTR(pG->pRoom, 36), 0, 0, 4, (u16) (w->no * 250));
        if (w->moveOn == 0) {
            MotionPause(this);
        }
        setRno(1, 0, 0, 0);
    } else if (r_no_0 == 1) {
        Vec old = { 0.0f, 100.0f, 0.0f };

        PSMTXMultVec(p->mat, &old, &old);
        MotionMove(this, 0);
        partsWorldCalc();
        gonSatMove(this, &old);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// The end of a Separate Ways chapter: like sce_com.cpp's SceSetChapterEnd / SceChapterEnd, with Ada's result card
// (SS/xxx/ada_cNN.dat) and Ada's report before the save prompt.

// option.cpp num() over the units that exist.
static void missionNum(int no, int digits, int bottom)
{
    int d[8];
    int show = 0;
    int i;

    for (i = 0; i < digits; i++) {
        d[i] = no % 10;
        no /= 10;
    }
    for (i = digits - 1; i >= 0; i--) {
        ID_UNIT* u = IdSys.unitPtr((u8) (bottom + i), IDC_TITLE);

        if (d[i] != 0 || i == 0) {
            show = 1;
        }
        if (u == 0) {
            continue;
        }
        if (show == 0) {
            u->be_flag &= ~8;
        } else {
            u->be_flag |= 8;
            u->tex_flag |= 2;
            u->texNo = d[i];
        }
    }
}

static void missionRate(u32 hit, u32 shot, int bottom)
{
    ID_UNIT* u = IdSys.unitPtr((u8) (bottom - 1), IDC_TITLE);

    missionNum(shot != 0 ? (int) ((f32) hit * 100.0f / (f32) shot + 0.5f) : 0, 4, bottom);
    if (u) {
        u->tex_flag |= 2;
        u->texNo = 0xA;   // %
    }
}

// IDAdaMissionEnd (117df8 init, 117e78 move)
static void missionCardSet(void* data)
{
    u32* ofs = (u32*) data;

    IdTexRelease(TEX_OWNER_ID_COCKPIT);
    IdSys.roomInit();
    IdTexDataLoad((u8*) data + ofs[4], TEX_OWNER_ID_TITLE);
    IdSys.set((ID_FILE_HEADER*) ((u8*) data + ofs[5]), 0xFF, IDC_TITLE, 0x13, 6, 0);
    missionRate(pG->c_hit_cnt, pG->c_shot_cnt, 1);
    missionRate(pG->g_hit_cnt, pG->g_shot_cnt, 17);
    missionNum(pG->c_kill_cnt, 4, 33);
    missionNum(pG->g_kill_cnt, 4, 49);
    missionNum(pG->c_continue_cnt > 999 ? 999 : pG->c_continue_cnt, 3, 65);
    missionNum(pG->g_continue_cnt > 999 ? 999 : pG->g_continue_cnt, 3, 81);
}

static void fadeWait0()
{
    while (Fade[0].flags & 1) {
        SceSleep(1);
    }
}

// The result card, until a button.
static void missionCard(int chapter_no)
{
    static char name[0x20];
    cDataSwap swap;
    u32 len = 0;
    void* data = 0;
    int req;
    int i;

    sprintf(name, "SS/___/ada_c%02d.dat", chapter_no - 19);
    setLangExt3(name + 3);
    if (Dvd.FileExistCheck(name, &len) < 0) {
        pLog->err(0, 0, "SceMissionEnd(): %s not found", name);
        return;
    }
    swap.SwapOut((u32) pG->pRoom, len + 0xC + 0x20000, 0);
    req = DvdReadN(name, 0, 0, 0, 0, 5, __FILE__, __LINE__);
    Dvd.ReadCheck(req, 0, 0, &data);
    if (data) {
        missionCardSet(data);
        FadeKillAll();
        FadeSetW(0x80000000, 10, 0, 0);
        for (i = 0; i < 90; i++) {
            if (Key.trg & 0x20000000) {
                IdSys.setTime(0, 90);   // skips the card's animation
                break;
            }
            SceSleep(1);
        }
        while (!(Key.trg & 0x80001000)) {
            SceSleep(1);
        }
        FadeSetW(0, 10, 0, 0);
        fadeWait0();
        SceSleep(2);
        Cckpt.roomInit();
        Cckpt.move();
    }
    swap.SwapIn();
}

// 2733c0
static void SceMissionEnd()
{
    static u32 stop_bak;
    static u32 disp_bak;
    EventMgr* ev = &EvtMgr;
    char* key = ev->GetNowExeEvtNamePtr();
    int chapter = SceSys.m_chapter_no;
    SCE_AT_DATA* door = 0;
    void* report;
    Vec plPos;
    Vec plAng;
    u16 room = 0;
    u8 part = 0;
    int sel;

    pG->chapter = chapter + 1;
    if (ev->IsAliveEvt(key, 0, 1)) {
        void* evt;
        ev->GetEvt(key, &evt);
        ev->DelEvt(evt, 0);
    }
    disp_bak = pG->Disp_flg;
    pG->Disp_flg = 0xFFFFFFFF;
    DpfFlagOff(pG, DPF_ID_SYSTEM);
    DpfFlagOff(pG, DPF_MESSAGE);
    DpfFlagOff(pG, DPF_COCKPIT);
    stop_bak = pG->Stop_flg;
    pG->Stop_flg = 0xFFFFFFFF;
    SpfFlagOff(pG, SPF_SCE);
    SpfFlagOff(pG, SPF_ID_SYSTEM);
    SceSleep(2);

    missionCard(chapter);

    report = sw_AdasReportNew();
    if (report) {
        sw_AdasReportRead(report);
        sw_AdasReportRoomInit(report, 1);
        sw_AdasReportSetNo(report, chapter - 20);
        FadeKillAll();
        for (;;) {
            SubScreenWait(5);
            if (sw_AdasReportMove(report) == 0) {
                break;
            }
            SceSleep(1);
        }
    }
    if (!(pSys->Extra_flg & 0x10000)) {
        pSys->dummy32[0] |= 0x400000;
    }
    pSys->Extra_flg |= 0x10000;
    fadeWait0();
    FadeSetW(0, 0, 0, 0);
    SceSleep(2);
    if (report) {
        sw_AdasReportDump(report);
    }

    SceMesSet(MES_CORE(0x80), 1, 1, 100, 336 - cMes.getLineGap(0) - cMes.getFontHeight(0) + 3);
    if (SceSys.m_chapter_door >= 0) {
        door = SceAtPtr(SceSys.m_chapter_door);
    }
    if (door) {
        plPos = pPL->pos;
        plAng = pPL->ang;
        room = pG->room_id;
        part = pG->Part;
        if (door->id == SCEAT_ID_DOOR) {   // the save starts behind the door
            pPL->pos = door->door.next_pos;
            pPL->ang.y = door->door.next_ang_y;
            pG->room_id_prev = pG->room_id;
            pG->Part_old = pG->Part;
            pG->stage_no = door->door.next_stage_no;
            pG->room_no = door->door.next_room_no;
            pG->Part = door->door.next_part_no;
            pG->JumpPoint = 0;
            pG->r_continue_cnt = 0;
        } else {
            pLog->err(0, 0, "SceMissionEnd(): Door at faild");
        }
    }
    pG->c_continue_cnt = 0;
    pG->c_kill_cnt = 0;
    pG->c_hit_cnt = 0;
    pG->c_shot_cnt = 0;
    pG->pl_life = pG->pl_life_max;   // 2733a8
    GameSave.save(pSaveData, 2);
    sel = SceMesGetSelection();
    SndCall(0, sel == 1 ? 4 : 5, 0, 0, 0, 0);
    if (sel == 1) {
        CardSave(0, 10);
        SceSleep(1);
    }
    pG->Disp_flg = disp_bak;
    pG->Stop_flg = stop_bak;
    FadeSetW(0, 0, 0, 0);
    FadeKill(FADE_NO_ROOM);
    if (door) {
        pPL->pos = plPos;
        pPL->ang = plAng;
        pG->room_id = room;
        pG->Part = part;
        door->door.fade_eff = 2;
        SceAtExecute(SceSys.m_chapter_door);
    } else {
        SndRoomBgmStartCheck(1);
        SndRoomStrStartCheck();
        SndSePauseAll(0);
        FadeSetW(0x80000000, 10, 0, 0);
        SceSys.clearChapterEnd();
    }
}

// 273c88: room: end of chapter `chapter`; door area `next` is taken afterwards (-1 = none).
void SceSetMissionEnd(int chapter, int next)
{
    FadeSetW(0, 0, 0, 0);
    SndRoomStrStop(1);
    SndRoomBgmStop(0, 0);
    SndRoomBgmStop(1, 0);
    if (SceSys.m_chapter_door >= 0) {   // (the previous chapter's, as the PS2 does: it is set below)
        SndSeStopDoor();
    } else {
        SndSePauseAll(1);
    }
    SceEventStart(0);
    SpfFlagOff(pG, SPF_SCE);
    SceSys.setChapterEnd(chapter, next);
    SetGameTime();
    SceExec(5, (TaskFunc) SceMissionEnd, 0, 0, SCE_PRIO_DEF_2, 0);
    SceSleep(1);
    SceEventEnd(0);
}

#endif
