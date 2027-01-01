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

// Room 5-16, Separate Ways (r316's map). Written from the PS2's st5_0.rel (R516Init 2CBD8): Ada's arrival
// (once), the enemies of areas 8 to 11, the heat haze in front of the furnace, the item that stays on the
// shelf until the shelf falls, and the shelf's item event.

struct R516Work {
    cEmWrap em[4];   // 0x00
};

// The item object's per-object work (obj19 leaves it to the room): the fall speed (PS2 +0x3F4, r316's).
struct R516ItemView {
    u8 pad_0[0x32C];
    f32 fallSpd;
};

static R516Work* r516_work;

static void r516_checkFallItem();
static void r516_checkHeatEffect();
static void r516_startIn();
static void r516_openShelf_main(int no, int mode);
static void r516_openedShelf(int no);
static void r516_openShelf(int no);
static void r516_setEmA();
static void r516_setEmB();
static void r516_setEmC();
static void r516_setEmD();

void R516Init()
{
    cEmWindow* win0;
    cEmWindow* win;

    r516_work = (R516Work*) MEM_CALLOC(sizeof(R516Work), 1, 0xd);
    if (getRoomEtcWindow(4, &win0, 1)) {
        win0->SetBreakModel();
    }
    EmReadSearch(0x1E, 0, 0);
    if (RsfCheck(G_ROOM_ID, 2) == 0) {
        RsfSet(G_ROOM_ID, 2);
        SceExec(0x12, (TaskFunc) r516_startIn, 0, 0, SCE_PRIO_DEF_2, 0);
    }
    SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r516_setEmA, 0, 1);
    SceAtDataSet_exec(9, SCE_LEVEL10, 0, (TaskFunc) r516_setEmB, 0, 1);
    SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r516_setEmC, 0, 1);
    SceAtDataSet_exec(11, SCE_LEVEL10, 0, (TaskFunc) r516_setEmD, 0, 1);
    SceSetItemEvent(7, 0x84, 3, 2, (TaskFunc) r516_openShelf, (TaskFunc) r516_openedShelf, 0, 0);
    SceExec(0x12, (TaskFunc) r516_checkHeatEffect, 0, 0, SCE_PRIO_DEF_2, 0);
    SceExec(0x12, (TaskFunc) r516_checkFallItem, 0, 0, SCE_PRIO_DEF_2, 0);
    if (getRoomEtcWindow(0x10, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    if (getRoomEtcWindow(0x11, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    if (getRoomEtcWindow(0x12, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    if (getRoomEtcWindow(0x18, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    if (getRoomEtcWindow(0x19, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    if (getRoomEtcWindow(0x1A, &win, 1)) {
        win->LightInfo.SelectMask &= ~0x10;
    }
    // ? PS2 pG +0x9744 (u8) &= ~2, then &= ~1 (2CE9C): no field of our GLOBAL_WK is known for it, nothing written
}

void R516Main()
{
}

// The item of area 0x83 stays put until etc flag 6 (the shelf tipped over) (2CEF0).
static void r516_checkFallItem()
{
    cModel* m;
    Vec pos;

    SceAtSetEnable(0x83, 1);
    m = SceAtItemModelPtr(0x83);
    if (m == 0) {
        SceExit();
    }
    pos = m->pos;
    while ((*GetEtcFlgPtr(6, G_ROOM_ID) & 1) == 0) {
        ((R516ItemView*) m)->fallSpd = 0.0f;
        m->setPos(&pos);
        SceSleep(1);
    }
    SceExit();
}

// Heat haze in front of the furnace while the player stands in area 6, with the PS2's
// STA_HIGH_TEMPERATURE_THERMO (2CFA0).
static void r516_checkHeatEffect()
{
    int kind = EspPullCoreKind();
    int on = 0;

    for (;;) {
        if (on == 0) {
            if (SceAtHitCheck(6) == 1) {
                EstSet(0, -1, 0, 0, EFF_ROOM, 0, 1, (u8) kind, 0, 0);
                StaFlagOn(pG, STA_55);
                SceSleep(30);
                on = 1;
            }
        } else {
            if (SceAtHitCheck(6) == 0) {
                EffectEspDelete(0, (u8) kind, 0, 0);
                EffectEspgenDelete(0, (u8) kind, 0);
                EffectEfmDelete(0, (u8) kind, 0);
                EstSet(0, -1, 0, 0, EFF_ROOM, 1, 1, ESP_CORE_KIND_NONE, 0, 0);
                StaFlagOff(pG, STA_55);
                SceSleep(30);
                on = 0;
            }
        }
        SceSleep(1);
    }
}

// Arrival, once (2D0E0, Room_flg bit 2): black screen, Ada placed, her routine set, sound 6/59, fade-in.
static void r516_startIn()
{
    Vec pos = {-4588.0f, 5375.0f, -6271.0f};
    Vec se;

    SceSleep(1);
    FadeSetW(1, 0, 0, 0);
    pPL->pos = pos;
    SceSleep(1);
    pPL->setRno(0, 0x13, 0, 0);
    pPL->setRno(0, 0xE, 0, 0);
    SceSleep(2);
    se = pPL->pos;
    SndCall(6, 0x3B, &se, 0, 0, 0);
    SceSleep(8);
    FadeSetW(0x80000001, 36, 0, 0);
    pPL->pos = pos;
    SceSleep(30);
    pPL->ang.y = 0.4f;
    SceExit();
}

// Shelf 0 (object 0x3F, locker type 2) opens (mode 1: posed open) (2D2F0).
static void r516_openShelf_main(int no, int mode)
{
    if (no == 0) {
        OpenBoxMain(2, mode, 0x1C, 0x3F, 0xFFFFFFFF, -1);
    }
}

// Item-event "already opened" (2D320).
static void r516_openedShelf(int no)
{
    r516_openShelf_main(no, 1);
    SceExit();
}

// Item-event opener (2D348).
static void r516_openShelf(int no)
{
    r516_openShelf_main(no, 0);
}

// Area 8 (2D368): enemies 170 and 171.
static void r516_setEmA()
{
    r516_work->em[0].setEm(0xAA, -1, 0, 1, 1);
    SceSleep(1);
    r516_work->em[1].setEm(0xAB, -1, 0, 1, 1);
    SceExit();
}

// Area 9 (2D3D8): enemy 160, started in routine 1 / 67.
static void r516_setEmB()
{
    r516_work->em[2].setEm(0xA0, -1, 0, 1, 1);
    if (r516_work->em[2].isActive()) {
        cEm* em = r516_work->em[2].getPtr();

        em->r_no_0 = 1;
        em->r_no_1 = 0x43;
        em->r_no_2 = 0;
        em->r_no_3 = 0;
    }
    SceExit();
}

// Area 10 (2D458): enemy 165.
static void r516_setEmC()
{
    r516_work->em[3].setEm(0xA5, -1, 0, 1, 1);
    SceExit();
}

// Area 11 (2D498): until handle 2 holds an active enemy, enemy 165 is tried on it every frame the player
// does not face between -0.9 and 0.6 rad.
static void r516_setEmD()
{
    for (;;) {
        SceSleep(1);
        if (r516_work->em[2].isActive()) {
            break;
        }
        if (-0.9f < pPL->ang.y && pPL->ang.y < 0.6f) {
            continue;
        }
        r516_work->em[2].setEm(0xA5, -1, 0, 1, 1);
    }
    SceExit();
}
