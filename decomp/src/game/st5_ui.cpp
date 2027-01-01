#ifdef RE4_PSP
#include "types.h"
#include "main_mem.h"
#include "main.h"
#include "main_sub.h"
#include "global.h"
#include "event.h"
#include "sce.h"
#include "sce_sys.h"
#include "room_data.h"
#include "datactrl.h"
#include "fade.h"
#include "snd.h"
#include "snd_drv.h"
#include "mes.h"
#include "id_sys.h"
#include "texture.h"
#include "dvd.h"
#include "option.h"
#include "cockpit.h"
#include "sofdec.h"
#include <dolphin/mtx.h>
#include "st5_ps2.h"

// Separate Ways (PSP port): the screens of the PS2 program (SLUS_211.34) that the stage 5 rooms open and the GameCube
// code does not have: Ada's result (IDAdaResult, 1181F8), Ada's report (AdasReport, 118618), the mission start card
// (AdaMissionStart, 1199D0) and the movie browser's player (MovieBrowserExec, 12E830). A screen whose file is missing or
// not as expected does nothing: its move says "done" at once.

// A screen file (SS/<lang>/ada_*.dat): u32 number of blocks, 12 bytes, then the offsets of the blocks.
struct SwDat {
    u32 num;        // 0x00
    u32 pad_4[3];
    u32 ofs[1];     // 0x10
};

#define DAT_PTR(dat, n) ((void*) ((u8*) (dat) + (dat)->ofs[n]))

// The file when it has at least `num` blocks, else 0.
static SwDat* sw_checkDat(void* data, u32 num)
{
    SwDat* dat = (SwDat*) data;

    if (dat == 0 || dat->num < num) {
        pLog->err(0, 0, "st5_ui: screen data missing or wrong [%x]", data);
        return 0;
    }
    return dat;
}

// Reads `name` ("SS/___/x.dat", the language filled in); 0 when it is not on the disc or cannot be read.
static SwDat* sw_readDat(char* name, u32 num, int line)
{
    void* p = 0;
    SwDat* dat;

    setLangExt3(name + 3);
    if (Dvd.FileExistCheck(name, 0) == -1) {
        pLog->err(0, 0, "st5_ui: no file [%s]", name);
        return 0;
    }
    Dvd.ReadCheck(DvdReadN(name, 0, 0, 0, 0, 5, "D:/ps2/Bio4/Prog/eye_of_ada.cpp", line), 0, 0, &p);
    dat = sw_checkDat(p, num);
    if (dat == 0 && p != 0) {
        Mem_free(p);
    }
    return dat;
}

// ---- IDAdaResult: the result after the last room (SS/<lang>/ada_res.dat, read by r51e)

class IDAdaResult {
public:
    SwDat* m_data;  // 0x00  [0] textures, [1] the result's ids, [2] the unlock page's ids
    u32 m_cnt;      // 0x04
};

static u32 s_resultTime = 255;      // 2EFFE4
static u32 s_omakeTime = 300;       // 2EFFE8

// 117CC8: `digits` digits of `val` in the units base, base + 1, .. (base - 1, .. with `down`), units digit first;
// `zeroOff`: no leading zeros.
static void sw_dispNum(int val, int digits, int zeroOff, u8 base, ID_CLASS classNo, int down)
{
    u8 d[8];
    int i;
    int on = zeroOff != 1;
    ID_UNIT* u;

    for (i = 0; i < digits; i++) {
        d[i] = val % 10;
        val /= 10;
    }
    for (i = digits - 1; i >= 0; i--) {
        u = IdSys.unitPtr((u8) (down ? base - i : base + i), classNo);
        if (!on && d[i] == 0 && i != 0) {
            u->be_flag &= ~8;
            continue;
        }
        on = 1;
        u->be_flag |= 8;
        u->tex_flag |= 2;
        u->texNo = d[i];
    }
}

// __builtin_new(8)
void* sw_IDAdaResultNew()
{
    IDAdaResult* p = new IDAdaResult;

    if (p != 0) {
        p->m_data = 0;
        p->m_cnt = 0;
    }
    return p;
}

// __builtin_delete
void sw_IDAdaResultDelete(void* p)
{
    delete (IDAdaResult*) p;
}

// 1181F8
void sw_IDAdaResultInit(void* p, void* data)
{
    IDAdaResult* r = (IDAdaResult*) p;

    if (r == 0) {
        return;
    }
    r->m_cnt = 0;
    r->m_data = sw_checkDat(data, 3);
    IdTexRelease(TEX_OWNER_ID_COCKPIT);
    IdSys.roomInit();
    if (r->m_data == 0) {
        return;
    }
    IdTexDataLoad(DAT_PTR(r->m_data, 0), TEX_OWNER_ID_TITLE);
    IdSys.set((ID_FILE_HEADER*) DAT_PTR(r->m_data, 1), 0xFF, IDC_TITLE, 0x13, 6, 0);
}

// 118278: hit rate, kills, continues, play time; 1 after 255 frames or a frame after A / START.
int sw_IDAdaResultMove(void* p)
{
    IDAdaResult* r = (IDAdaResult*) p;
    ID_UNIT* u;
    int rate;
    int cont;
    u32 h;
    u32 m;
    u32 s;

    if (r == 0 || r->m_data == 0) {
        return 1;
    }
    rate = 0;
    if (pG->g_shot_cnt != 0) {
        rate = (int) ((f32) pG->g_hit_cnt * 100.0f / (f32) pG->g_shot_cnt + 0.5f);
    }
    sw_dispNum(rate, 4, 1, 1, IDC_TITLE, 0);
    u = IdSys.unitPtr(0, IDC_TITLE);    // the % sign
    u->tex_flag |= 2;
    u->texNo = 10;
    sw_dispNum(pG->g_kill_cnt, 4, 1, 33, IDC_TITLE, 0);
    cont = pG->g_continue_cnt;
    if (cont >= 999) {
        cont = 999;
    }
    sw_dispNum(cont, 4, 1, 49, IDC_TITLE, 0);
    SecToTime(pG->play_time, &h, &m, &s);
    sw_dispNum(h, 2, 0, 21, IDC_TITLE, 0);
    sw_dispNum(m, 2, 0, 19, IDC_TITLE, 0);
    sw_dispNum(s, 2, 0, 17, IDC_TITLE, 0);

    r->m_cnt++;
    if (r->m_cnt > s_resultTime) {
        r->m_cnt = s_resultTime;
        return 1;
    }
    if (Key.trg & 0x10000) {
        r->m_cnt = s_resultTime;
    }
    return 0;
}

// 1184D0
void sw_IDAdaResultQuit(void* p)
{
    Cckpt.roomInit();
    Cckpt.move();
}

// 118500: the unlock page (`second`: the other one, without unit 32).
void sw_IDAdaResultOmakeInit(void* p, void* data, int second)
{
    IDAdaResult* r = (IDAdaResult*) p;

    if (r == 0) {
        return;
    }
    r->m_cnt = 0;
    r->m_data = sw_checkDat(data, 3);
    IdTexRelease(TEX_OWNER_ID_COCKPIT);
    IdSys.roomInit();
    IdTexRelease(TEX_OWNER_ID_TITLE);
    if (r->m_data == 0) {
        return;
    }
    IdTexDataLoad(DAT_PTR(r->m_data, 0), TEX_OWNER_ID_TITLE);
    IdSys.set((ID_FILE_HEADER*) DAT_PTR(r->m_data, 2), 0xFF, IDC_TITLE, 0x13, 6, 0);
    if (second == 1) {
        IdSys.unitPtr(32, IDC_TITLE)->be_flag &= ~8;
    }
}

// 1185C0: 1 after 300 frames or a frame after a button.
int sw_IDAdaResultOmakeMove(void* p)
{
    IDAdaResult* r = (IDAdaResult*) p;

    if (r == 0 || r->m_data == 0) {
        return 1;
    }
    r->m_cnt++;
    if (r->m_cnt > s_omakeTime) {
        r->m_cnt = s_omakeTime;
        return 1;
    }
    if (Key.trg & 0xC0010000) {
        r->m_cnt = s_omakeTime;
    }
    return 0;
}

// ---- AdaMissionStart: the card at the start of a mission (SS/<lang>/ada_sub.dat)

class AdaMissionStart {
public:
    SwDat* m_data;  // 0x00  [0] textures, [1] ids
    u32 m_cnt;      // 0x04
    u32 m_state;    // 0x08  0 opening, 1 waiting for a button, 2 closing
    u32 m_snd;      // 0x0C  the stream's request number
};

static char s_subName[] = "SS/___/ada_sub.dat";             // 2F0130
static const u8 s_missionUnit[5] = { 1, 2, 3, 4, 5 };       // 3A8860  [1..4]: missions 1 to 4
static const u8 s_missionUnit2[5] = { 17, 18, 19, 20, 21 }; // 3A8868

// __builtin_new(16)
void* sw_AdaMissionStartNew()
{
    AdaMissionStart* p = new AdaMissionStart;

    if (p != 0) {
        p->m_data = 0;
        p->m_cnt = 0;
        p->m_state = 0;
        p->m_snd = 0;
    }
    return p;
}

// __builtin_delete
void sw_AdaMissionStartDelete(void* p)
{
    delete (AdaMissionStart*) p;
}

// 1199D0
void sw_AdaMissionStartRead(void* p)
{
    if (p != 0) {
        ((AdaMissionStart*) p)->m_data = sw_readDat(s_subName, 2, 1436);
    }
}

// 119A50
void sw_AdaMissionStartDump(void* p)
{
    AdaMissionStart* m = (AdaMissionStart*) p;

    if (m != 0 && m->m_data != 0) {
        Mem_free(m->m_data);
        m->m_data = 0;
    }
}

// 119A70: chapter 21 .. 24 = missions 1 .. 4.
void sw_AdaMissionStartInit(void* p, int chapter)
{
    AdaMissionStart* m = (AdaMissionStart*) p;
    ID_UNIT* u;
    ID_UNIT* u2;
    int i;

    if (m == 0 || m->m_data == 0) {
        return;
    }
    IdSys.roomInit();
    IdTexRoomInit();
    IdTexDataLoad(DAT_PTR(m->m_data, 0), TEX_OWNER_ID_EVENT);
    IdSys.set((ID_FILE_HEADER*) DAT_PTR(m->m_data, 1), 0xFF, IDC_EVENT, 0x13, 6, 0);
    for (i = 1; i < 5; i++) {
        u = IdSys.unitPtr(s_missionUnit[i], IDC_EVENT);
        u2 = IdSys.unitPtr(s_missionUnit2[i], IDC_EVENT);
        if (i == chapter - 20) {
            u->be_flag |= 8;
            u2->be_flag |= 8;
        } else {
            u->be_flag &= ~8;
            u2->be_flag &= ~8;
        }
    }
    IdSys.unitPtr(254, IDC_EVENT)->be_flag &= ~8;
    u = IdSys.unitPtr(253, IDC_EVENT);
    u->be_flag &= ~8;
    u->rev_flag |= 0xF;
    m->m_cnt = 0;
    m->m_state = 0;
    m->m_snd = SndStrReq(0, 80, 0x80000003, 0, 0, 0.0f);
}

// 119C60: 0 when the card has closed.
int sw_AdaMissionStartMove(void* p)
{
    AdaMissionStart* m = (AdaMissionStart*) p;
    ID_UNIT* u;
    int i;

    if (m == 0 || m->m_data == 0) {
        return 0;
    }
    m->m_cnt++;
    switch (m->m_state) {
    case 0:
        if (m->m_cnt < 162) {
            if ((Key.trg & 0xC0010000) == 0) {
                break;
            }
            // a button: straight to the open card
            u = IdSys.unitPtr(253, IDC_EVENT);
            u->be_flag |= 8;
            u->rev_flag &= 0xF0;
            for (i = 1; i < 5; i++) {
                IdSys.setTime(IdSys.unitPtr(s_missionUnit[i], IDC_EVENT), 162);
            }
            IdSys.unitPtr(16, IDC_EVENT)->be_flag &= ~8;
        }
        m->m_state = 1;
        break;
    case 1:
        if ((Key.trg & 0xC0010000) == 0) {
            break;
        }
        u = IdSys.unitPtr(254, IDC_EVENT);
        u->be_flag |= 8;
        IdSys.setTime(u, 0);
        m->m_cnt = 0;
        m->m_state = 2;
        SndStrReq(m->m_snd, 4, 400, 0);
        break;
    case 2:
        if (m->m_cnt >= 45) {
            return 0;
        }
        break;
    }
    return 1;
}

// 119E28
void sw_AdaMissionStartQuit(void* p)
{
    Cckpt.roomInit();
}

// ---- MovieBrowserExec: the scenes of the movie browser (and, from 87 on, of Ada's report)

// 2F1398: up to 8 events per scene, played one after the other.
static const char* const s_movieEvent[92][8] = {
    { "event/evd/r120s99.evd" },   // 0
    { "event/evd/r120s00.evd", "event/evd/r120s01.evd", "event/evd/r100s40.evd" },
    { "event/evd/r100s03.evd" },
    { "event/evd/r100s20.evd" },
    { "event/evd/r100s30.evd" },
    { "event/evd/r101s21.evd" },   // 5
    { "event/evd/r101s30.evd" },
    { "event/evd/r106s00.evd" },
    { "event/evd/r104s00.evd", "event/evd/r104s01.evd" },
    { "event/evd/r104s20.evd" },
    { "event/evd/r105s00.evd" },   // 10
    { "event/evd/r105s10.evd" },
    { "event/evd/r10bs00.evd" },
    { "event/evd/r10bs10.evd" },
    { "event/evd/r10bs20.evd", "event/evd/r10bs22.evd" },
    { "event/evd/r11bs00.evd" },   // 15
    { "event/evd/r119s00.evd" },
    { "event/evd/r119s10.evd" },
    { "event/evd/r117s00.evd" },
    { "event/evd/r117s10.evd" },
    { "event/evd/r11cs00.evd" },   // 20
    { "event/evd/r11cs10.evd" },
    { "event/evd/r11fs00.evd", "event/evd/r11fs02.evd" },
    { "event/evd/r200s00.evd" },
    { "event/evd/r203s00.evd" },
    { "event/evd/r201s00.evd" },   // 25
    { "event/evd/r204s00.evd" },
    { "event/evd/r209s00.evd" },
    { "event/evd/r20bs00.evd" },
    { "event/evd/r206s00.evd" },
    { "event/evd/r206s10.evd" },   // 30
    { "event/evd/r206s20.evd" },
    { "event/evd/r212s00.evd" },
    { "event/evd/r213s00.evd" },
    { "event/evd/r214s00.evd" },
    { "event/evd/r215s00.evd", "event/evd/r215s01.evd" },   // 35
    { "event/evd/r221s00.evd" },
    { "event/evd/r22bs00.evd" },
    { "event/evd/r227s00.evd", "event/evd/r227s01.evd" },
    { "event/evd/r228s00.evd", "event/evd/r228s01.evd", "event/evd/r228s02.evd" },
    { "event/evd/r22as00.evd" },   // 40
    { "event/evd/r300s00.evd" },
    { "event/evd/r304s00.evd" },
    { "event/evd/r30as10.evd" },
    { "event/evd/r30cs00.evd" },
    { "event/evd/r30bs00.evd" },   // 45
    { "event/evd/r310s00.evd" },
    { "event/evd/r316s00.evd" },
    { "event/evd/r30as00.evd" },
    { "event/evd/r317s00.evd", "event/evd/r317s07.evd", "event/evd/r317s09.evd", "event/evd/r317s11.evd", "event/evd/r317s01.evd", "event/evd/r317s03.evd", "event/evd/r317s13.evd", "event/evd/r317s05.evd" },
    { "event/evd/r31bs00.evd" },   // 50
    { "event/evd/r31cs00.evd" },
    { "event/evd/r31cs02.evd" },
    { "event/evd/r31cs01.evd" },
    { "event/evd/r320s00.evd", "event/evd/r320s01.evd" },
    { "event/evd/r321s00.evd" },   // 55
    { "event/evd/r325s00.evd" },
    { "event/evd/r329s00.evd" },
    { "event/evd/r330s00.evd" },
    { "event/evd/r331s00.evd" },
    { "event/evd/r332s00.evd" },   // 60
    { "event/evd/r332s20.evd" },
    { "event/evd/r332s41.evd", "event/evd/r332s30.evd" },
    { "event/evd/r331s10.evd" },
    { "event/evd/r333s00.evd" },
    { "event/evd/r333s10.evd" },   // 65
    { "event/evd/r333s20.evd" },
    { "event/evd/r500s10.evd", "event/evd/r500s03.evd" },
    { "event/evd/r503s00.evd" },
    { "event/evd/r506s00.evd" },
    { "event/evd/r507s00.evd" },   // 70
    { "event/evd/r506s10.evd" },
    { "event/evd/r506s11.evd", "event/evd/r508s00.evd", "event/evd/r508s01.evd" },
    { "event/evd/r509s00.evd" },
    { "event/evd/r50es00.evd", "event/evd/r50es01.evd" },
    { "event/evd/r510s00.evd" },   // 75
    { "event/evd/r50cs00.evd", "event/evd/r206s00.evd", "event/evd/r50cs01.evd" },
    { "event/evd/r30as00.evd", "event/evd/r511s00.evd" },
    { "event/evd/r517s01.evd", "event/evd/r317s05.evd" },
    { "event/evd/r518s00.evd" },
    { "event/evd/r325s00.evd" },   // 80
    { "event/evd/r51cs00.evd" },
    { "event/evd/r51cs10.evd" },
    { "event/evd/r329s00.evd" },
    { "event/evd/r51ds00.evd", "event/evd/r51es00.evd" },
    { "event/evd/r51es10.evd" },   // 85
    { "event/evd/r51es20.evd" },
    { "event/evd/r503s10.evd" },
    { "event/evd/r509s10.evd" },
    { "event/evd/r50cs10.evd" },
    { "event/evd/r517s10.evd" },   // 90
    { "event/evd/r51es30.evd" },
};

// 2F1F18: EvtReadFlag bits of the scene's last event, the room whose music table it uses, and 1 when DivEvent is not
// called around the events.
static const struct { u32 flag; u16 room; u32 noDivide; } s_movieEtc[92] = {
    { 0, 0x120, 1 }, { 0, 0x120, 1 }, { 0, 0x100, 1 }, { 0, 0x100, 1 }, { 0, 0x100, 1 },
    { 0, 0x101, 1 }, { 0, 0x101, 1 }, { 0, 0x106, 1 }, { 0, 0x104, 1 }, { 0, 0x104, 1 },
    { EvtReadFlagFadeOut, 0x105, 1 }, { 0, 0x105, 1 }, { 0, 0x10B, 1 }, { 0, 0x10B, 1 }, { EvtReadFlagFadeOut, 0x10B, 1 },
    { 0, 0x11B, 1 }, { 0, 0x119, 1 }, { 0, 0x119, 1 }, { 0, 0x117, 1 }, { 0, 0x117, 1 },
    { 0, 0x11C, 1 }, { EvtReadFlagFadeOut, 0x11C, 1 }, { 0, 0x11F, 1 }, { EvtReadFlagFadeOut, 0x200, 1 }, { 0, 0x203, 1 },
    { 0, 0x201, 1 }, { EvtReadFlagFadeOut, 0x204, 1 }, { 0, 0x209, 1 }, { 0, 0x20B, 1 }, { 0, 0x206, 1 },
    { 0, 0x206, 1 }, { 0, 0x206, 1 }, { 0, 0x212, 1 }, { 0, 0x213, 1 }, { 0, 0x214, 1 },
    { 0, 0x215, 1 }, { 0, 0x221, 1 }, { 0, 0x22B, 1 }, { 0, 0x227, 1 }, { 0, 0x228, 1 },
    { EvtReadFlagFadeOut, 0x22A, 1 }, { 0, 0x300, 1 }, { 0, 0x304, 1 }, { 0, 0x30A, 1 }, { 0, 0x30C, 1 },
    { 0, 0x30B, 1 }, { 0, 0x310, 1 }, { 0, 0x316, 1 }, { 0, 0x30A, 1 }, { 0, 0x317, 0 },
    { 0, 0x31B, 1 }, { 0, 0x31C, 1 }, { 0, 0x31C, 1 }, { 0, 0x31C, 1 }, { 0, 0x320, 1 },
    { 0, 0x321, 1 }, { 0, 0x325, 1 }, { 0, 0x329, 1 }, { 0, 0x330, 1 }, { 0, 0x331, 1 },
    { 0, 0x332, 1 }, { 0, 0x332, 1 }, { 0, 0x332, 1 }, { 0, 0x331, 1 }, { 0, 0x333, 1 },
    { 0, 0x333, 1 }, { 0, 0x333, 1 }, { 0, 0x500, 1 }, { 0, 0x503, 1 }, { 0, 0x506, 1 },
    { 0, 0x507, 1 }, { 0, 0x506, 1 }, { 0, 0x506, 1 }, { 0, 0x509, 1 }, { 0, 0x50E, 1 },
    { 0, 0x510, 1 }, { 0, 0x50C, 1 }, { 0, 0x30A, 1 }, { 0, 0x517, 1 }, { 0, 0x518, 1 },
    { 0, 0x325, 1 }, { 0, 0x51C, 1 }, { 0, 0x51C, 1 }, { 0, 0x329, 1 }, { 0, 0x51D, 1 },
    { 0, 0x51E, 1 }, { 0, 0x51E, 1 }, { 0, 0x503, 1 }, { 0, 0x509, 1 }, { 0, 0x50C, 1 },
    { 0, 0x517, 1 }, { 0, 0x51E, 1 },
};

static int s_movieStr = -1;     // 3D6F90

// 1719C8 (SndBgmTblSet2): SndBgmTblSet of any room's table into the running one.
static int sw_SndBgmTblSet2(u16 room_no, int tbl_no)
{
    SndBgmRoom* r = 0;
    u16* rl;
    int i;
    u32 j;
    int k;

    if (SndMem.bgm_tbl == 0) {
        return 0;
    }
    rl = (u16*) ((u8*) SndMem.bgm_tbl + SndMem.bgm_tbl->list_ofs);
    for (i = 0; *rl != 0xFFFF; i++, rl++) {
        if (*rl == room_no) {
            u8* tbl = (u8*) SndMem.bgm_tbl + SndMem.bgm_tbl->room_ofs;
            r = (SndBgmRoom*) (tbl + ((u32*) tbl)[i]);
            break;
        }
    }
    if (r == 0) {
        return 0;
    }
    for (j = 0; j < r->num; j++) {
        if (r->e[j].id == tbl_no) {
            for (k = 0; k < 6; k++) {
                pSnd->room_bgm_tbl[k] = r->e[j].bgm[k];
                pSnd->room_str_tbl[k] = r->e[j].str[k];
            }
            return 1;
        }
    }
    return 0;
}

// 12EC20, 12EC88, 12ECF0: the scene's stream starts at one frame.
static void sw_movieR317S00(Event* e, u32)
{
    if (e->GetFuncType() == 1 && e->GetNowCut() == 3 && e->GetNowFrame() == 1) {
        s_movieStr = SndStrReq(0, 71, 0x80000003, 0, 0, 0.0f);
    }
}

static void sw_movieR317S03(Event* e, u32)
{
    if (e->GetFuncType() == 1 && e->GetNowCut() == 5 && e->GetNowFrame() == 1) {
        s_movieStr = SndStrReq(0, 72, 0x80000003, 0, 0, 0.0f);
    }
}

static void sw_movieR10bS10(Event* e, u32)
{
    if (e->GetFuncType() == 1 && e->GetNowCut() == 6 && e->GetNowFrame() == 10) {
        s_movieStr = SndStrReq(0, 4, 0x80000003, 0, 0, 0.0f);
    }
}

// 12ED58
static void sw_movieR209S00(Event* e, u32)
{
    if (e->GetFuncType() == 0) {
        sw_SndBgmTblSet2(0x209, 1);
    }
}

// 12ED98: black from frame 120 of cut 7 to the cut's end.
static void sw_movieR320S00(Event* e, u32)
{
    if (e->GetFuncType() == 1 && e->GetNowCut() == 7 && e->GetNowFrame() == 120) {
        FadeSetW(2, e->GetMaxFrame() - 120, 0, 0);
    }
}

// 12EE40
static void sw_movieR320S01(Event* e, u32)
{
    switch (e->GetFuncType()) {
    case 1:
        if (e->GetNowCut() == 0 && e->GetNowFrame() == 0) {
            FadeSetW(0x80000002, 30, 0, 0);
        }
        break;
    case 2:
        FadeSetW(2, 0, 0, 0);
        break;
    }
}

// 12E830: list number of a category's entry `no` (categories 0 .. 5; 6 = Ada's report).
int GetMovieBrowserListNo(int cat, int no)
{
    static const u8 top[7] = { 0, 15, 24, 32, 41, 67, 87 };     // 3AB4F0

    if (cat < 0 || cat > 6) {
        return 0;
    }
    return top[cat] + no;
}

// 12E878: plays scene `no` to its end (a task: it sleeps); a skip ends the whole scene.
void MovieBrowserExec(int no)
{
    int num;
    int i;
    u32 flag;

    if (no < 0 || no >= 92) {
        return;
    }
    // ? PS2 STA bit 86 (STA_56): its EventMgr::Run then also takes cancel as the skip, and its ScenarioMove runs the
    // events when the scenario is stopped. Nothing of ours reads it.
    StaFlagOn(pG, STA_56);
    SceEventStart(1);
    StaFlagOff(pG, STA_EVENT_CANCEL);
    EvtMgr.SetFunc((char*) "evt_r10bs10_func", (void*) sw_movieR10bS10);
    EvtMgr.SetFunc((char*) "evt_r317s00_func", (void*) sw_movieR317S00);
    EvtMgr.SetFunc((char*) "evt_r317s03_func", (void*) sw_movieR317S03);
    EvtMgr.SetFunc((char*) "evt_r209s00_func", (void*) sw_movieR209S00);
    EvtMgr.SetFunc((char*) "evt_r320s00_func", (void*) sw_movieR320S00);
    EvtMgr.SetFunc((char*) "evt_r320s01_func", (void*) sw_movieR320S01);
    for (num = 0; num < 8 && s_movieEvent[no][num] != 0; num++) {
    }
    for (i = 0; i < num; i++) {
        EvtMgr.EvtReadMram((char*) s_movieEvent[no][i], 0, 0, 0, 0);
    }
    if (s_movieEtc[no].noDivide == 0) {
        sw_EvtDivEvent(1);
    }
    s_movieStr = -1;
    sw_SndBgmTblSet2(s_movieEtc[no].room, 0);
    for (i = 0; i < num; i++) {
        if (StaFlagChk(pG, STA_EVENT_CANCEL)) {
            break;
        }
        flag = 0;
        if (i + 1 == num) {
            flag = s_movieEtc[no].flag;
        }
        EvtMgr.EvtReadExec((char*) s_movieEvent[no][i], 0, flag | EvtReadFlagSceEventStartTrue);
    }
    if (StaFlagChk(pG, STA_EVENT_CANCEL)) {
        SndAllStop();
    } else {
        SndAllFadeOut();
    }
    if (s_movieEtc[no].noDivide == 0) {
        sw_EvtDivEvent(0);
    }
    for (i = 0; i < num; i++) {
        EvtMgr.EvtFree((char*) s_movieEvent[no][i]);    // those already freed by EvtReadExec only log
    }
    DC.deleteAll();
    StaFlagOff(pG, STA_EVENT_CANCEL);
    SndBgmTblSet(0x51F, 0);
    SceEventEnd(0);
    StaFlagOff(pG, STA_56);
}

// ---- AdasReport: the list of five reports; each one is a scene and then 5 pages of text (SS/<lang>/ada_rep.dat)

class AdasReport {
public:
    SwDat* m_data;      // 0x00  [0] font (Japanese only), [1] text, [2] textures, [3..6] the id tables below
    u32 m_mode;         // 0x04  room_init's argument
    s8 m_rno0;          // 0x08  0 list, 1 scene, 2 text, 3 closing
    s8 m_rno1;          // 0x09  step
    s8 m_rno2;          // 0x0A
    s8 m_rno3;          // 0x0B
    void* m_idList;     // 0x0C
    void* m_idScene;    // 0x10  shown before the scene
    void* m_idText;     // 0x14
    void* m_idWait;     // 0x18  shown for 30 frames while the next page comes
    void* m_font;       // 0x1C
    void* m_mes;        // 0x20
    s8 m_no;            // 0x24  report under the cursor, 5 = exit
    u32 m_cnt;          // 0x28
    int m_first;        // 0x2C  1: the list (scene) is entered from black
    u32 m_wait;         // 0x30
};

// Highest report unlocked (PS2 SystemSave + 13, a byte our SYSTEM_SAVE_WORK has as padding).
#define REPORT_MAX (SystemSave.__ssd_padding0[0])

#define REPORT_EXIT 5
#define REPORT_PAGES 5              // 2EFFF8: 5 pages for every report in every language

static char s_repName[] = "SS/___/ada_rep.dat";             // 2F0088
static const int s_reportMes[5] = { 0, 5, 10, 15, 20 };     // 2F0070  first message of each report

// The list has 160 units; the port's pool is the GameCube's 128 (the PS2 has 496). The report runs on a pool of its
// own (static: a reset in the middle of the report must not leave IdSys on freed memory).
#define REPORT_UNITS 168
static ID_UNIT s_reportUnit[REPORT_UNITS];
static ID_UNIT* s_unitSave;
static s32 s_maxSave;

static void sw_reportPool(int on)
{
    if (on != 0 && IdSys.m_IdUnit != s_reportUnit) {
        IdSys.roomInit();
        s_unitSave = IdSys.m_IdUnit;
        s_maxSave = IdSys.m_maxId;
        IdSys.m_IdUnit = s_reportUnit;
        IdSys.m_maxId = REPORT_UNITS;
        IdSys.roomInit();
    } else if (on == 0 && IdSys.m_IdUnit == s_reportUnit) {
        IdSys.roomInit();
        IdSys.m_IdUnit = s_unitSave;
        IdSys.m_maxId = s_maxSave;
        IdSys.roomInit();
    }
}

static inline ID_UNIT* sw_repUnit(int no)
{
    return IdSys.unitPtr((u8) no, IDC_EVENT);
}

static inline void sw_repDisp(int no, int on)
{
    ID_UNIT* u = sw_repUnit(no);

    if (on) {
        u->be_flag |= 8;
    } else {
        u->be_flag &= ~8;
    }
}

static inline void sw_repSet(void* id)
{
    IdSys.set((ID_FILE_HEADER*) id, 0xFF, IDC_EVENT, 0x13, 6, 0);
}

// 118748 (the PS2 also turns the id textures' repeat on, IDSystem::m_wrap_mode: ours always repeat when they can)
static void sw_reportInit(AdasReport* r)
{
    IdTexRoomInit();
    sw_reportPool(1);
    IdSys.roomInit();
    IdTexDataLoad(DAT_PTR(r->m_data, 2), TEX_OWNER_ID_TITLE);
}

// __builtin_new(52)
void* sw_AdasReportNew()
{
    AdasReport* r = new AdasReport;

    if (r != 0) {
        memclr_asm(r, sizeof(AdasReport));
    }
    return r;
}

// 118618
void sw_AdasReportRead(void* p)
{
    if (p != 0) {
        ((AdasReport*) p)->m_data = sw_readDat(s_repName, 7, 744);
    }
}

// 118698: mode 0 starts with the list, 1 with the scene of report 0.
void sw_AdasReportRoomInit(void* p, u32 mode)
{
    AdasReport* r = (AdasReport*) p;

    if (r == 0) {
        return;
    }
    r->m_mode = mode;
    switch (mode) {
    case 0:
        r->m_rno0 = 0;
        r->m_rno1 = 4;
        r->m_rno2 = 0;
        r->m_rno3 = 0;
        break;
    case 1:
        r->m_rno0 = 1;
        r->m_rno1 = 0;
        r->m_rno2 = 0;
        r->m_rno3 = 0;
        break;
    }
    r->m_no = 0;
    r->m_first = 1;
    r->m_cnt = 0;
    if (r->m_data == 0) {
        return;
    }
    r->m_idList = DAT_PTR(r->m_data, 3);
    r->m_idScene = DAT_PTR(r->m_data, 4);
    r->m_idText = DAT_PTR(r->m_data, 5);
    r->m_idWait = DAT_PTR(r->m_data, 6);
    r->m_font = DAT_PTR(r->m_data, 0);
    r->m_mes = DAT_PTR(r->m_data, 1);
    sw_reportInit(r);
}

// 118970: the covers of the locked reports, the cursor on the chosen line (from its first frame with `reset`), the two
// strips that scroll in the background.
static void sw_reportDispList(AdasReport* r, int reset)
{
    static const s16 scroll[2] = { 300, 500 };      // 2F00A0
    ID_UNIT* u;
    ID_UNIT* cur;
    f32 v;
    int i;

    for (i = 0; i < 6; i++) {
        u = sw_repUnit(i + 1);
        if (1)   // PSP port: the whole list (title.cpp titleExtraInit); the PS2: EXT_GET_TOMPSON or REPORT_MAX >= i
        {
            u->be_flag &= ~8;
        } else {
            u->be_flag |= 8;
        }
        if (r->m_no == i) {
            cur = sw_repUnit(0);
            cur->pos0 = u->pos0;
            if (reset) {
                IdSys.setTime(cur, 0);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        u = sw_repUnit(i - 3);
        v = (f32) (r->m_cnt % (u32) scroll[i]) / (f32) scroll[i];
        if (i == 0) {
            v = -v;
        }
        u->v0 = v;
        u->v1 = v + 1.0f;
    }
}

// 118B80: the list; 1 a report was chosen, 2 exit.
// PSP port: all five are open from the start, as the other extras are: no system file keeps what was unlocked
#define REPORT_OPEN 4
static int sw_reportList(AdasReport* r)
{
    static int chosen;      // 3CE130
    static int wait;        // 2F00A4
    int old;
    int i;

    switch (r->m_rno1) {
    case 0:
        if (Fade[0].flags & 1) {
            break;
        }
        FadeSetW(0x80000000, 10, 0, 0);
        if (r->m_first != 0) {
            r->m_rno1 = 4;
            break;
        }
        r->m_rno1++;
        // falls through
    case 1:
        sw_reportInit(r);
        sw_repSet(r->m_idList);
        if (r->m_first == 0) {
            for (i = 249; i <= 252; i++) {
                IdSys.setTime(sw_repUnit(i), 45);
            }
        } else {
            SndCall(0, 27, 0, 0, 0, 0);
        }
        r->m_first = 0;
        sw_repDisp(7, 0);
        r->m_rno1++;
        // falls through
    case 2:
        old = r->m_no;
        if (Key.trg & 0x40000000) {
            if (r->m_no == REPORT_EXIT) {
                r->m_rno1 = 3;
                chosen = 0;
                SndCall(0, 3, 0, 0, 0, 0);
                break;
            }
            r->m_no = REPORT_EXIT;
        } else if (Key.trg & 0x80000000) {
            r->m_rno1 = 3;
            if (r->m_no == REPORT_EXIT) {
                chosen = 0;
                SndCall(0, 3, 0, 0, 0, 0);
                break;
            }
            chosen = 1;
            SndCall(0, 4, 0, 0, 0, 0);
            r->m_wait = 0;
            sw_repDisp(7, 1);
            IdSys.setTime(sw_repUnit(7), 0);
        } else if (Key.rep & 0x01000000) {
            if (r->m_no == REPORT_EXIT) {
                r->m_no = REPORT_OPEN;
            } else if (r->m_no > 0) {
                r->m_no--;
            }
        } else if (Key.rep & 0x02000000) {
            if (r->m_no == REPORT_OPEN) {
                r->m_no = REPORT_EXIT;
            } else if (r->m_no < REPORT_EXIT) {
                r->m_no++;
            }
        }
        sw_reportDispList(r, old != r->m_no);
        if (old != r->m_no) {
            SndCall(0, 6, 0, 0, 0, 0);
        }
        break;
    case 3:
        return chosen != 0 ? 1 : 2;
    case 4:
        sw_reportInit(r);
        sw_repSet(r->m_idWait);
        r->m_rno1++;
        wait = 0;
        SndCall(0, 2, 0, 0, 0, 0);
        // falls through
    case 5:
        wait++;
        if (wait >= 30) {
            r->m_rno1 = 1;
        }
        break;
    }
    return 0;
}

// 118FC0: the report's scene; 1 when it is over.
static int sw_reportScene(AdasReport* r)
{
    static int wait;        // 2F00A8
    int i;

    switch (r->m_rno1) {
    case 0:
        if (r->m_first != 0) {
            if (Fade[0].flags & 1) {
                break;
            }
            FadeSetW(0x80000000, 10, 0, 0);
            r->m_rno1 = 6;
            break;
        }
        r->m_wait++;
        if (r->m_wait < 17) {
            break;
        }
        r->m_rno1++;
        // falls through
    case 1:
        sw_reportInit(r);
        sw_repSet(r->m_idScene);
        r->m_rno1++;
        // falls through
    case 2:
        if (Fade[0].flags & 1) {
            break;
        }
        r->m_rno1++;
        wait = 0;
        // falls through
    case 3:
        wait++;
        if (wait < 2) {
            break;
        }
        r->m_rno1++;
        // falls through
    case 4:
        sw_repDisp(0, 0);
        MovieBrowserExec(GetMovieBrowserListNo(6, r->m_no));
        r->m_rno1++;
        // falls through
    case 5:
        if (Sofdec.IsActive()) {
            break;
        }
        FadeKill(2);
        return 1;
    case 6:
        sw_reportInit(r);
        sw_repSet(r->m_idWait);
        r->m_rno1++;
        wait = 0;
        SndCall(0, 2, 0, 0, 0, 0);
        // falls through
    case 7:
        wait++;
        if (wait >= 30) {
            r->m_rno1 = 8;
        }
        break;
    case 8:
        sw_reportInit(r);
        sw_repSet(r->m_idList);
        for (i = 248; i <= 252; i++) {
            sw_repDisp(i, 0);
        }
        r->m_first = 0;
        r->m_wait = 0;
        r->m_rno1 = 0;
        break;
    }
    return 0;
}

// 1193E8: "page / pages" and the arrows.
static void sw_reportDispPage(AdasReport* r, int page)
{
    ID_UNIT* u;

    // one digit each (the PS2 has nothing for 10 pages or more)
    sw_repDisp(16, 0);
    sw_repDisp(19, 0);
    u = sw_repUnit(17);
    u->tex_flag |= 2;
    u->texNo = (page + 1) % 10;
    u = sw_repUnit(18);
    u->tex_flag |= 2;
    u->texNo = REPORT_PAGES % 10;
    sw_repDisp(1, page != 0);
    sw_repDisp(2, page != REPORT_PAGES - 1);
    sw_repDisp(3, page == REPORT_PAGES - 1);
}

// 1195F0: the report's text; 1 when it is closed.
static int sw_reportText(AdasReport* r)
{
    static int px;          // 3CE138
    static int py;          // 3CE13C
    static u32 attr;        // 3CE140
    static int page;        // 3CE144
    ID_UNIT* u;
    int old;

    switch (r->m_rno1) {
    case 0:
        FadeSetW(0x80000000, 10, 0, 0);
        r->m_rno1++;
        // falls through
    case 1:
        sw_reportInit(r);
        sw_repSet(r->m_idText);
        u = sw_repUnit(254);        // where the text goes
        px = (int) ((u->pos0.x + 320.0f) * 0.8f);
        py = (int) ((240.0f - u->pos0.y) * 0.8f);
        if (pSys->language == 0) {
            cMes.setupFont(28, 28, (u8*) r->m_font, 3);
        }
        MesData.registData(2, (u8*) r->m_mes);
        cMes.setLayout(1, LAYOUT_FILE);
        attr = 0x1030054;
        page = -1;
        r->m_rno1++;
        // falls through
    case 2:
        if (Key.trg & 0x40000000) {
            cMes.Delete(1);
            r->m_rno1++;
            break;
        }
        old = page;
        if ((Key.trg & 0x80000000) || ((Key.trg & 0x04000000) && page != REPORT_PAGES - 1)) {
            page++;
        } else if (Key.trg & 0x08000000) {
            page--;
        }
        if (page < 0) {
            page = 0;
        } else if (page > REPORT_PAGES - 1) {
            page = REPORT_PAGES - 1;
        }
        if (page != old) {
            if (r->m_no >= 0 && r->m_no < 5) {
                cMes.MesSet(s_reportMes[r->m_no] + page, px, py, attr, 1, 0, 3);
            }
            SndCall(0, 34, 0, 0, 0, 0);
        }
        sw_reportDispPage(r, page);
        break;
    case 3:
        FadeSetW(0, 10, 0, 0);
        return 1;
    }
    return 0;
}

// 118798: one frame; 0 when the report has closed.
int sw_AdasReportMove(void* p)
{
    AdasReport* r = (AdasReport*) p;
    int ret = 1;

    if (r == 0 || r->m_data == 0) {
        return 0;
    }
    switch (r->m_rno0) {
    case 0:
        switch (sw_reportList(r)) {
        case 1:
            r->m_rno0 = 1;
            r->m_rno1 = 0;
            break;
        case 2:
            FadeSetW(0, 10, 0, 0);
            r->m_rno0 = 3;
            r->m_rno1 = 0;
            break;
        }
        break;
    case 1:
        if (sw_reportScene(r) == 1) {
            r->m_rno0 = 2;
            r->m_rno1 = 0;
        }
        break;
    case 2:
        if (sw_reportText(r) == 1) {
            r->m_rno0 = 0;
            r->m_rno1 = 0;
        }
        break;
    case 3:
        if ((Fade[0].flags & 1) == 0) {
            sw_reportPool(0);       // the room does not call quit
            ret = 0;
        }
        break;
    }
    r->m_cnt++;
    return ret;
}

// 1188E8
void sw_AdasReportQuit(void* p)
{
    sw_reportPool(0);
    IdSys.roomInit();
}

// 118910
void sw_AdasReportDump(void* p)
{
    AdasReport* r = (AdasReport*) p;

    sw_AdasReportQuit(p);
    if (r != 0 && r->m_data != 0) {
        Mem_free(r->m_data);
        r->m_data = 0;
    }
}

// 118940: report `no` (0 .. 4) is unlocked, and the cursor is on it.
void sw_AdasReportSetNo(void* p, int no)
{
    if (p != 0) {
        ((AdasReport*) p)->m_no = no;
    }
    if (REPORT_MAX < (s8) no) {
        REPORT_MAX = no;
    }
}

#endif
