#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "atari.h"
#include "event.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "flag_rsf.h"
#include "global.h"
#include "sce.h"
#include "sce_sys.h"
#include "sce_at.h"
#include "scroll.h"
#include "obj.h"
#include "esp.h"
#include "est.h"
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "pl_sub.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "emdoor.h"
#include "emwindow.h"
#include "act_btn.h"
#include "TexRender.h"
#include "rnd.h"
#include "mes.h"

// Room 5-1b, Separate Ways. Written from the PS2's st5_0.rel (R51bInit 31FA8): the two things to open with
// their item events, three enemies on area 10 (or when enemy 183 is gone), and the hatch (object 50) that
// the hanging model of the room knocks open on area 5.

struct R51bWork {
    cEmWrap em[3];   // 0x00
    cObj* obj;       // 0x24  the room's own model (arc 0x1F / 0x20)
    u32 x28;
};

static R51bWork* r51b_work;

static void r51b_setEm();
static void r51b_open_main(int no, int mode);
static void r51b_opened(int no);
static void r51b_open(int no);
static void r51b_hatchEvent();
static void r51b_callSe();
static void r51b_mes();
static void r51b_checkEm();

// pos and the parts angle of a model move by `dp` / `da` (the PS2's two vector adds).
static inline void r51b_add(cModel* m, Vec* dp, Vec* da)
{
    m->pos.x += dp->x;
    m->pos.y += dp->y;
    m->pos.z += dp->z;
    m->pList->ang.x += da->x;
    m->pList->ang.y += da->y;
    m->pList->ang.z += da->z;
}

static inline void r51b_scale(Vec* out, Vec* in, f32 s)
{
    out->x = in->x * s;
    out->y = in->y * s;
    out->z = in->z * s;
}

void R51bInit()
{
    r51b_work = (R51bWork*) MEM_CALLOC(sizeof(R51bWork), 1, 0xd);
    SceSetItemEvent(3, 0x80, 0, 3, (TaskFunc) r51b_open, (TaskFunc) r51b_opened, (void*) 0, 0);
    SceSetItemEvent(4, 0x81, 1, 4, (TaskFunc) r51b_open, (TaskFunc) r51b_opened, (void*) 1, 0);
    if (RsfCheck(G_ROOM_ID, 5) == 0) {
        EmReadSearch((u8) GetEmIdFromList(0xB4), 0, 0);
        SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r51b_setEm, 0, 1);
        SceExec(0x12, (TaskFunc) r51b_checkEm, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    PlRegistMotion(ROOM_ARC_PTR(pG->pRoom, 0x23), ROOM_ARC_PTR(pG->pRoom, 0x24), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    {
        Vec pos = {-3242.0f, 3863.0f, -1793.0f};
        Vec rot = {0.0f, 0.0f, 0.0f};

        r51b_work->obj = SetObjSmd(ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20), &pos, &rot, 0x10, 1);
    }
    if (RsfCheck(G_ROOM_ID, 3) == 0) {
        Vec dp = {0.0f, 0.0f, 0.0f};
        Vec da = {0.0f, 0.0f, 0.0f};
        cObj* obj = SmdGetObjPtr(0x32);

        da.x = 1.570796f;
        if (obj != 0) {
            obj->be_flag |= 0x20;
            r51b_add(obj, &dp, &da);
        }
        SceAtDataSet_exec(5, SCE_LEVEL10, 0, (TaskFunc) r51b_hatchEvent, 0, 1);
        SceAtSetEnable(6, 0);
    } else {
        SceExec(0x12, (TaskFunc) r51b_callSe, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceAtDataSet_exec(0, SCE_LEVEL10, 0, (TaskFunc) r51b_mes, 0, 1);
}

void R51bMain()
{
}

// Area 10 once (32290, Room_flg bit 5): enemies 180, 181, 182.
static void r51b_setEm()
{
    if (RsfCheck(G_ROOM_ID, 5)) {
        SceExit();
    }
    RsfSet(G_ROOM_ID, 5);
    r51b_work->em[0].setEm(0xB4, -1, 1, 1, 1);
    r51b_work->em[1].setEm(0xB5, -1, 1, 1, 1);
    r51b_work->em[2].setEm(0xB6, -1, 1, 1, 1);
    SceExit();
}

// Opens thing `no` (32370): 0 = object 48 slides 300 along z with the item of area 0x80 on it, 1 = object 49
// turns 2.79 rad on y, 2 = object 50 turns 1.57 rad on x; in 30 frames with a room sound, or at once (mode 1).
static void r51b_open_main(int no, int mode)
{
    Vec dp = {0.0f, 0.0f, 0.0f};
    Vec da = {0.0f, 0.0f, 0.0f};
    Vec sp;
    Vec sa;
    cObj* obj = 0;
    cModel* item = 0;
    int se = 0;
    int i;

    switch (no) {
    case 0:
        obj = SmdGetObjPtr(0x30);
        item = SceAtItemModelPtr(0x80);
        dp.z = 300.0f;
        se = 0x1B;
        break;
    case 1:
        obj = SmdGetObjPtr(0x31);
        da.y = 2.792527f;
        se = 0x18;
        break;
    case 2:
        obj = SmdGetObjPtr(0x32);
        da.x = 1.570796f;
        se = 0x13;
        break;
    default:
        SceExit();
        break;
    }
    if (obj == 0) {
        return;
    }
    obj->be_flag |= 0x20;
    if (mode == 1) {
        r51b_add(obj, &dp, &da);
        if (item != 0) {
            r51b_add(item, &dp, &da);
        }
    } else {
        r51b_scale(&sp, &dp, 0.033333335f);
        r51b_scale(&sa, &da, 0.033333335f);
        RoomSeCall((u16) se, 0, 0, 0, 0);
        for (i = 0; i < 30; i++) {
            r51b_add(obj, &sp, &sa);
            if (item != 0) {
                r51b_add(item, &sp, &sa);
            }
            SceSleep(1);
        }
    }
}

// Item-event "already opened" (325B0).
static void r51b_opened(int no)
{
    r51b_open_main(no, 1);
    SceExit();
}

// Item-event opener (325D8).
static void r51b_open(int no)
{
    r51b_open_main(no, 0);
}

// Area 5 once (325F8): cut 5, the room's model plays its motion and is removed while the hatch (object 50)
// swings open and bounces; message 3, Room_flg bit 3, area 6 on.
static void r51b_hatchEvent()
{
    Vec dp = {0.0f, 0.0f, 0.0f};
    Vec da = {0.0f, 0.0f, 0.0f};
    Vec sp;
    Vec sa;
    cObj* obj;
    int i;

    SceAtSetEnable(5, 0);
    SceEventStart(0);
    CamCtrl.CutCall(5);
    RoomSeCall(0, &r51b_work->obj->pos, 0, 0, 0);
    r51b_work->obj->motionSet(ROOM_ARC_PTR(pG->pRoom, 0x21), 0xA, 0, 4, 0);
    EstSet(0, -1, 0, 0, EFF_ROOM, 0, 0x10, ESP_CORE_KIND_NONE, 0, 0);
    SceSleep(30);
    obj = SmdGetObjPtr(0x32);
    da.x = -1.570796f;
    r51b_scale(&sp, &dp, 0.33333334f);
    r51b_scale(&sa, &da, 0.33333334f);
    for (i = 0; i < 3; i++) {
        r51b_add(obj, &sp, &sa);
        if (i == 2) {
            ObjMgr.destroy(r51b_work->obj);
            EffectEspgenDelete(0x10, 0, 0);
        }
        SceSleep(1);
    }
    SndCall(6, 0x14, &obj->pos, 0, 0, 0);
    da.x = 0.5235988f;
    r51b_scale(&sp, &dp, 0.33333334f);
    r51b_scale(&sa, &da, 0.33333334f);
    for (i = 0; i < 3; i++) {
        r51b_add(obj, &sp, &sa);
        SceSleep(1);
    }
    da.x = -0.5235988f;
    r51b_scale(&sp, &dp, 0.2f);
    r51b_scale(&sa, &da, 0.2f);
    for (i = 0; i < 5; i++) {
        r51b_add(obj, &sp, &sa);
        SceSleep(1);
    }
    SceSleep(10);
    SceMesSet(3, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    RsfSet(G_ROOM_ID, 3);
    SceEventEnd(0);
    SceAtSetEnable(6, 1);
    SceExit();
}

// After the hatch event (32970): the room sound 0 at the room's model.
static void r51b_callSe()
{
    SceSleep(1);
    RoomSeCall(0, &r51b_work->obj->pos, 0, 0, 0);
    SceExit();
}

// Area 0 (329B8): message 4.
static void r51b_mes()
{
    SceMesSet(4, 0, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    SceExit();
}

// Until the three enemies are set (32A10, Room_flg bit 5): once enemy 183 of the list exists but is no longer
// active, they are set at once and area 10 goes off.
static void r51b_checkEm()
{
    SceSleep(1);
    for (;;) {
        cEm* em;

        if (RsfCheck(G_ROOM_ID, 5)) {
            break;
        }
        em = GetEmPtrFromList(0xB7);
        if (em != 0) {
            cEmWrap w;

            w.setPtr(em, 1);
            if (w.isActive() == 0) {
                SceExec(0x12, (TaskFunc) r51b_setEm, 0, 0, SCE_PRIO_DEF_2, 0);
                SceAtSetEnable(10, 0);
                break;
            }
        }
        SceSleep(1);
    }
    SceExit();
}
