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

// Room 5-14, Separate Ways. Written from the PS2's st5_0.rel (R514Init 2C020): door 8 that is locked until
// it is unlocked from its inner side (area 10), and four areas (5, 6, 7, 8) that refill the room with
// Ganados according to how many are still alive.

// PS2-only, not written yet:
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);     // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap (st5_0.rel 1F30)
int EmFarDelete(int max, int wrap_num, u32 view_ck, cEmWrap* wrap);   // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap (st5_0.rel 1FF0)

struct R514Work {
    cEmWrap em[23];   // 0x000  the room's enemies (EmSetSub / EmFarDelete handles)
    cEmDoor* door;    // 0x114  door 8
};

static R514Work* r514_work;

static void r514_setEmA();
static void r514_setEmB();
static void r514_setEmC();
static void r514_setEmD();
static void r514_checkDoor();

void R514Init()
{
    r514_work = (R514Work*) MEM_CALLOC(sizeof(R514Work), 1, 0xd);
    PlRegistMotion(0, 0, 0, 0, 0, 0, 0, 0, ROOM_ARC_PTR(pG->pRoom, 0x1F), ROOM_ARC_PTR(pG->pRoom, 0x20),
                   ROOM_ARC_PTR(pG->pRoom, 0x21), ROOM_ARC_PTR(pG->pRoom, 0x22));
    EmReadSearch(0x1D, 0, 0);
    if (RsfCheck(G_ROOM_ID, 0) == 0) {
        getRoomEtcDoor(8, &r514_work->door, 1);
        if (r514_work->door != 0) {
            r514_work->door->setCloseLock();
            SceAtDataSet_exec(10, SCE_LEVEL10, 0, (TaskFunc) r514_checkDoor, 0, 1);
        } else {
            SceAtSetEnable(10, 0);
        }
    } else {
        SceAtSetEnable(10, 0);
    }
    SceAtDataSet_exec(5, SCE_LEVEL10, 0, (TaskFunc) r514_setEmA, 0, 1);
    SceAtDataSet_exec(6, SCE_LEVEL10, 0, (TaskFunc) r514_setEmB, 0, 1);
    SceAtDataSet_exec(7, SCE_LEVEL10, 0, (TaskFunc) r514_setEmC, 0, 1);
    SceAtDataSet_exec(8, SCE_LEVEL10, 0, (TaskFunc) r514_setEmD, 0, 1);
    EmSetSub(0, 40, 0, r514_work->em);
    EmSetSub(1, 43, 0, r514_work->em);
}

void R514Main()
{
}

// Area 5 (2C228): at most 2 Ganados stay (the far ones go), then up to four more by the number alive.
static void r514_setEmA()
{
    EmFarDelete(2, 23, 1, r514_work->em);
    switch ((u32) SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        EmSetSub(5, 47, 0, r514_work->em);
        SceSleep(1);
    case 6:
        EmSetSub(4, 46, 0, r514_work->em);
        SceSleep(1);
    case 7:
        EmSetSub(3, 45, 0, r514_work->em);
        SceSleep(1);
    case 8:
        EmSetSub(2, 44, 0, r514_work->em);
        break;
    }
    SceExit();
}

// Area 6 (2C308): at most 4 stay, then up to seven more.
static void r514_setEmB()
{
    EmFarDelete(4, 23, 1, r514_work->em);
    switch ((u32) SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
        EmSetSub(7, 49, 0, r514_work->em);
        SceSleep(1);
    case 3:
        EmSetSub(6, 48, 0, r514_work->em);
        SceSleep(1);
    case 4:
        EmSetSub(13, 55, 0, r514_work->em);
        SceSleep(1);
    case 5:
        EmSetSub(12, 54, 0, r514_work->em);
        SceSleep(1);
    case 6:
        EmSetSub(10, 52, 0, r514_work->em);
        SceSleep(1);
    case 7:
        EmSetSub(9, 51, 0, r514_work->em);
        SceSleep(1);
    case 8:
        EmSetSub(8, 50, 0, r514_work->em);
        break;
    }
    SceExit();
}

// Area 7 (2C448): at most 3 stay, then up to six more.
static void r514_setEmC()
{
    EmFarDelete(3, 23, 1, r514_work->em);
    switch ((u32) SceCountEmAlive(0x10, 0x20)) {
    case 0:
    case 1:
    case 2:
    case 3:
        EmSetSub(20, 62, 0, r514_work->em);
        SceSleep(1);
    case 4:
        EmSetSub(18, 60, 0, r514_work->em);
        SceSleep(1);
    case 5:
        EmSetSub(17, 59, 0, r514_work->em);
        SceSleep(1);
    case 6:
        EmSetSub(16, 58, 0, r514_work->em);
        SceSleep(1);
    case 7:
        EmSetSub(15, 57, 0, r514_work->em);
        SceSleep(1);
    case 8:
        EmSetSub(14, 56, 0, r514_work->em);
        break;
    }
    SceExit();
}

// Area 8 (2C568): at most 6 stay, then up to three more.
static void r514_setEmD()
{
    int n;

    EmFarDelete(6, 23, 1, r514_work->em);
    n = SceCountEmAlive(0x10, 0x20);
    switch (n) {
    default:
        if (n < 0 || n > 8) {
            break;
        }
        EmSetSub(22, 64, 0, r514_work->em);
        SceSleep(1);
    case 7:
        EmSetSub(21, 63, 0, r514_work->em);
        SceSleep(1);
    case 8:
        EmSetSub(19, 61, 0, r514_work->em);
        break;
    }
    SceExit();
}

// Area 10, door 8 (2C630): from its inner side (x below 5795.16) the door is unlocked for good (Room_flg bit 0,
// the PS2's key flag 151); from the other side only the "locked" message.
static void r514_checkDoor()
{
    if (pPL->pos.x < 5795.16f) {
        SndCall(6, 1, 0, 0, 0, 0);
        SceMesSet(0xB3, 1, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
        SceAtSetEnable(10, 0);
        RsfSet(G_ROOM_ID, 0);
        r514_work->door->setNormal();
        SwKeyOn(151);   // ? PS2 pG +0x8230 |= 0x100: word 4 of the PS2's Key_flg (ours has 2 words)
    } else {
        SndCall(6, 2, 0, 0, 0, 0);
        SceMesSet(0xB2, 1, 1, 0x64, 0x150 - cMes.getLineGap(0) - cMes.getFontHeight(0) - 1);
    }
    SceExit();
}
