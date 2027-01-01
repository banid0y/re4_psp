#include "types.h"
#include "main_mem.h"
#include "main.h"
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
#include "read.h"
#include "datactrl.h"
#include "fade.h"
#include "player.h"
#include "sscrn.h"
#include "snd.h"
#include "cam_ctrl.h"
#include "em_wrap.h"
#include "etc_model.h"
#include "mes.h"
#include "id_sys.h"
#include "texture.h"
#include "dvd.h"
#include "option.h"
#include "cockpit.h"
#include "card.h"
#include "sofdec.h"
// st5_ps2.h declares sw_AdasReportMove void; the PS2's move__10AdasReport returns 0 when the report is closed and
// the room's task tests it, so the header's declaration is renamed away and the int one is declared here.
#define sw_AdasReportMove sw_AdasReportMove_hdr
#include "../../include/st5_ps2.h"      // = "st5_ps2.h"; by path because build/tree/include only gets its copy at the next build
#undef sw_AdasReportMove
int sw_AdasReportMove(void* r);         // move__10AdasReport

// Room 5-1f, Separate Ways: no map, the room of the title menu's extras. Written from the PS2's st5_0.rel
// (R51fInit 37028): the movie browser (class MovieBrowser, id table SS/<lang>/id51f.dat: 6 categories of movie
// thumbnails, 3 per row, and an exit tab) or Ada's report (AdasReport, PS2 main program); when either closes the
// game soft-resets (System_flg bit 5). The PS2 chooses by System_flg bits 8 and 17; the port by re4_sw_extra
// (title.cpp): bit 8 is SYS_INVISIBLE here and would hide the models of the browser's scenes.
// PSP port: chapter list complete from the start, as the other extras (no system file keeps what was unlocked); the PS2
// shows the last entry once Separate Ways is finished (Extra_flg bit 3, our EXT_GET_TOMPSON)
#define SW_ALL_OPEN 1
extern int re4_sw_extra;        // 1 the movie browser, 2 Ada's report
extern u32 re4_extra_seen;      // PS2 pG +20: the "new" marks whose entry was opened

// id51f.dat (the PS2 reads only these two offsets)
struct R51fData {
    u8 pad_0[0x10];
    u32 ofsTex;         // 0x10  IdTexDataLoad(.., 7)
    u32 ofsId;          // 0x14  IdSys.set(.., 0xFF, IDC_EVENT, ..)
};

#define RES_PTR(d, ofs) ((void*) ((d)->ofs + (u32) (d)))

class MovieBrowser {
public:
    R51fData* m_data;   // 0x00
    u32 m_state;        // 0x04  move() step
    int m_cat;          // 0x08  category 0..5, 6 = the exit tab
    int m_no;           // 0x0C  movie list number of the cursor (GetMovieBrowserListNo)
    int m_col;          // 0x10  cursor column 0..2
    int m_row;          // 0x14  cursor row in the category
    int m_top;          // 0x18  first row shown (3 rows are shown)

    MovieBrowser() {}
    void read();
    void room_init();
    void init();
    int move();
    void quit();
};

struct R51fWork {
    u8 pad_0[0x10];
    MovieBrowser* mb;   // 0x10
    void* report;       // 0x14  AdasReport (0x34 bytes on the PS2)
};

static R51fWork* r51f_work;

// module data 3C630 .. 3C6B8
static u8 r51f_thumb[9] = {0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22};   // 3C630  the 9 thumbnail units
static u8 r51f_tab[7] = {0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F};                 // 3C640  texture donors per category; [6]: the empty slot
static int r51f_rows[6] = {5, 3, 3, 3, 9, 7};                                       // 3C648  rows per category
static int r51f_lastCols[6] = {0, 0, 2, 0, 2, 2};                                   // 3C660  movies in the last row (0 = a full row)
static int r51f_count[6] = {15, 9, 8, 9, 26, 20};                                   // 3C678  movies per category
static int r51f_end[6] = {15, 24, 32, 41, 67, 87};                                  // 3C690  list number after the category's last movie
static char r51f_fname[] = "SS/___/id51f.dat";                                      // 3C6A8

static void r51f_main();
static void r51f_dispTab(MovieBrowser* mb, int sel);
static void r51f_dispCursor(MovieBrowser* mb, int on);
static void r51f_resetThumb();
static void r51f_dispThumb(MovieBrowser* mb, int a1, int a2, int a3);
static void r51f_window(int open);
static int r51f_windowEnd();
static void r51f_moveTab(MovieBrowser* mb);
static void r51f_moveList(MovieBrowser* mb);

// 37028
void R51fInit()
{
    R51fWork* w;

    r51f_work = w = (R51fWork*) MEM_CALLOC(sizeof(R51fWork), 1, 0xd);
    if (re4_sw_extra == 1) {        // PS2 System_flg bit 8
        w->mb = new MovieBrowser;
        r51f_work->mb->read();
        r51f_work->mb->room_init();
    }
    if (re4_sw_extra == 2) {        // PS2 System_flg bit 17
        r51f_work->report = sw_AdasReportNew();
        sw_AdasReportRead(r51f_work->report);
        sw_AdasReportRoomInit(r51f_work->report, 0);
    }
    SceExec(0x12, (TaskFunc) r51f_main, 0, 0, SCE_PRIO_DEF_2, 0);
}

// 37120
void R51fMain()
{
}

// The room's task (37128): the game stopped and hidden, the browser / the report stepped every frame until one of
// them closes; then black, the system save when a new extra was unlocked, and the soft reset.
static void r51f_main()
{
    SpfFlagOn(pG, SPF_PL);
    SpfFlagOn(pG, SPF_EM);
    SpfFlagOn(pG, SPF_SUBCHAR);
    SpfFlagOn(pG, SPF_OBJ);
    SpfFlagOn(pG, SPF_ESP);
    DpfFlagOn(pG, DPF_EM);
    DpfFlagOn(pG, DPF_PL);
    DpfFlagOn(pG, DPF_SUBCHAR);
    DpfFlagOn(pG, DPF_OBJ);
    DpfFlagOn(pG, DPF_SCR);
    DpfFlagOn(pG, DPF_ESP);
    DpfFlagOn(pG, DPF_SHADOW);
    for (;;) {
        SubScreenWait(5);
        if (re4_sw_extra == 1) {
            if (r51f_work->mb == 0 || r51f_work->mb->m_data == 0 || r51f_work->mb->move() == 0) {
                break;
            }
        }
        if (re4_sw_extra == 2) {
            if (sw_AdasReportMove(r51f_work->report) == 0) {
                break;
            }
        }
        SceSleep(1);
    }
    IdSys.roomInit();       // mb->quit(): the PS2 calls it without a browser too
    FadeSetW(0, 0, 0, 0);
    // PS2 pSys +40 (our SYSTEM_SAVE_WORK::dummy32[0], which the GameCube never uses): the "new" marks. An entry opened
    // for the first time takes its mark out of the system file (PS2 107B78, in the card code)
    if (pSys->dummy32[0] & re4_extra_seen & 0x01C00000) {
        pSys->dummy32[0] &= ~re4_extra_seen;
        FadeSetW(2, 0, 0, 0);
        SceSleep(2);
        Cckpt.roomInit();
        CardSysSave();
    }
    DpfFlagOff(pG, DPF_EM);
    DpfFlagOff(pG, DPF_PL);
    DpfFlagOff(pG, DPF_SUBCHAR);
    DpfFlagOff(pG, DPF_OBJ);
    DpfFlagOff(pG, DPF_SCR);
    DpfFlagOff(pG, DPF_ESP);
    DpfFlagOff(pG, DPF_SHADOW);
    SpfFlagOff(pG, SPF_PL);
    SpfFlagOff(pG, SPF_EM);
    SpfFlagOff(pG, SPF_SUBCHAR);
    SpfFlagOff(pG, SPF_OBJ);
    SpfFlagOff(pG, SPF_ESP);
    SysFlagOn(pG, SYS_SOFT_RESET);
    SceExit();
}

// The category tabs (37518): tab 5 shown only with Extra_flg bit 3; the names take the colour of unit 19 (the
// chosen one) or 18; the chosen one's frame (only with `sel`) and marker shown.
static void r51f_dispTab(MovieBrowser* mb, int sel)
{
    u8 name[7] = {0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x05};     // 3E9B0
    u8 mark[6] = {0x14, 0x15, 0x16, 0x17, 0x18, 0x19};           // 3E9B8
    u8 frame[7] = {0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x06};    // 3E9C0
    ID_UNIT* off;
    ID_UNIT* on;
    ID_UNIT* u;
    int i;

    if (!SW_ALL_OPEN) {      // PS2 Extra_flg bit 3 (our enum: EXT_GET_TOMPSON)
        IdSys.unitPtr(name[5], IDC_EVENT)->be_flag &= ~8;
    } else {
        IdSys.unitPtr(name[5], IDC_EVENT)->be_flag |= 8;
    }
    off = IdSys.unitPtr(0x12, IDC_EVENT);
    on = IdSys.unitPtr(0x13, IDC_EVENT);
    for (i = 0; i < 7; i++) {
        u = IdSys.unitPtr(name[i], IDC_EVENT);
        if (mb->m_cat == i) {
            u->col0[0] = on->col0[0];
            u->col0[1] = on->col0[1];
            u->col0[2] = on->col0[2];
            u->col0[3] = on->col0[3];
        } else {
            u->col0[0] = off->col0[0];
            u->col0[1] = off->col0[1];
            u->col0[2] = off->col0[2];
            u->col0[3] = off->col0[3];
        }
    }
    for (i = 0; i < 7; i++) {
        u = IdSys.unitPtr(frame[i], IDC_EVENT);
        if (sel != 0 && mb->m_cat == i) {
            u->be_flag |= 8;
        } else {
            u->be_flag &= ~8;
        }
    }
    for (i = 0; i < 6; i++) {
        u = IdSys.unitPtr(mark[i], IDC_EVENT);
        if (mb->m_cat == i) {
            u->be_flag |= 8;
        } else {
            u->be_flag &= ~8;
        }
    }
}

// The list cursor, unit 7 (37798): on the thumbnail under the cursor, or hidden.
static void r51f_dispCursor(MovieBrowser* mb, int on)
{
    ID_UNIT* cur = IdSys.unitPtr(7, IDC_EVENT);

    if (on != 0) {
        ID_UNIT* u = IdSys.unitPtr(r51f_thumb[(mb->m_row - mb->m_top) * 3 + mb->m_col], IDC_EVENT);

        cur->pos0 = u->pos0;
        cur->be_flag |= 8;
    } else {
        cur->be_flag &= ~8;
    }
}

// The 9 thumbnails' animations restarted (37860; the list scrolled).
static void r51f_resetThumb()
{
    int i;

    for (i = 0; i < 9; i++) {
        ID_UNIT* u = IdSys.unitPtr(r51f_thumb[i], IDC_EVENT);

        IdSys.setTime(u, 0);
        u->rev_flag &= 0xF0;
    }
}

// The 9 thumbnails (378F0). a2: their animation (the one under the cursor plays forward when a1 is on and it is
// a movie, every other one runs back); a3: their pictures (the category's texture, frame = movie index; the
// empty slot's past the category's last movie) and the scroll bar (unit 2, between units 3 and 4).
static void r51f_dispThumb(MovieBrowser* mb, int a1, int a2, int a3)
{
    int top3 = mb->m_top * 3;
    int cur = (mb->m_row - mb->m_top) * 3 + mb->m_col;
    ID_UNIT* tex = IdSys.unitPtr(r51f_tab[mb->m_cat], IDC_EVENT);
    ID_UNIT* none = IdSys.unitPtr(r51f_tab[6], IDC_EVENT);
    int i;

    for (i = 0; i < 9; i++) {
        ID_UNIT* u = IdSys.unitPtr(r51f_thumb[i], IDC_EVENT);

        if (a2 != 0) {
            if (i == cur && a1 != 0 && mb->m_no < r51f_end[mb->m_cat]) {
                IdSys.setTime(u, 0);
                u->rev_flag &= 0xF0;
            } else {
                u->rev_flag |= 0xF;
            }
        }
        u->tex_flag |= 2;
        if (a3 != 0) {
            if (top3 + i < r51f_count[mb->m_cat]) {
                u->texNo = top3 + i;
                u->texId = tex->texId;
            } else {
                u->texNo = 0;
                u->texId = none->texId;
            }
        }
    }
    if (a3 != 0) {
        ID_UNIT* bar = IdSys.unitPtr(2, IDC_EVENT);
        ID_UNIT* u3 = IdSys.unitPtr(3, IDC_EVENT);
        ID_UNIT* u4 = IdSys.unitPtr(4, IDC_EVENT);

        if (r51f_rows[mb->m_cat] < 4) {
            bar->be_flag &= ~8;
        } else {
            bar->size_H = (3.0f / (f32) r51f_rows[mb->m_cat]) * (u3->pos0.y - u4->pos0.y);     // ? PS2 +292
            bar->pos0.y = u3->pos.y                                                          // ? PS2 +212 (pos.y)
                - ((f32) mb->m_top / (f32) r51f_rows[mb->m_cat]) * (u3->pos0.y - u4->pos0.y);
            bar->be_flag |= 8;
        }
    }
}

// The window, units 0 and 1 (37B90): opened (animations forward, sound 27) or closed (animations back).
static void r51f_window(int open)
{
    ID_UNIT* u0 = IdSys.unitPtr(0, IDC_EVENT);
    ID_UNIT* u1 = IdSys.unitPtr(1, IDC_EVENT);

    if (open != 0) {
        u0->rev_flag &= 0xF0;
        u1->rev_flag &= 0xF0;
        SndCall(0, 27, 0, 0, 0, 0);
    } else {
        u0->rev_flag |= 0xF;
        u1->rev_flag |= 0xF;
    }
}

// 1 when the first animation of units 0 and 1 has ended (37C48).
static int r51f_windowEnd()
{
    ID_UNIT* u0 = IdSys.unitPtr(0, IDC_EVENT);
    ID_UNIT* u1 = IdSys.unitPtr(1, IDC_EVENT);

    if ((u0->anima_state & 1) == 0) {
        return 0;
    }
    if ((u1->anima_state & 1) == 0) {
        return 0;
    }
    return 1;
}

// 37CF0
void MovieBrowser::read()
{
    void* p = 0;

    m_data = 0;
    setLangExt3(r51f_fname + 3);
    if (Dvd.FileExistCheck(r51f_fname, 0) == -1) {
        return;
    }
    Dvd.ReadCheck(DvdReadN(r51f_fname, 0, 0, 0, 0, 5, "D:/ps2/Bio4/Prog/r51f.cpp", 564), 0, 0, &p);
    m_data = (R51fData*) p;
}

// 37D70
void MovieBrowser::room_init()
{
    m_state = 0;
    m_cat = 0;
    m_no = 0;
    m_col = 0;
    m_row = 0;
    m_top = 0;
    init();
}

// The id table set (37DA0): thumbnails closed and drawn, tab frames hidden, the window opened.
void MovieBrowser::init()
{
    int i;

    if (m_data == 0) {
        return;
    }
    IdTexRoomInit();
    IdSys.roomInit();
    IdTexDataLoad(RES_PTR(m_data, ofsTex), TEX_OWNER_ID_TITLE);
    IdSys.set((ID_FILE_HEADER*) RES_PTR(m_data, ofsId), 0xFF, IDC_EVENT, 0x13, 6, 0);
    for (i = 0; i < 9; i++) {
        IdSys.unitPtr(r51f_thumb[i], IDC_EVENT)->rev_flag |= 0xF;
    }
    r51f_dispThumb(this, 0, 0, 1);
    for (i = 0; i < 7; i++) {
        IdSys.unitPtr(r51f_tab[i], IDC_EVENT)->be_flag &= ~8;
    }
    r51f_window(1);
}

// One frame (37ED0); 0 when the browser has closed.
int MovieBrowser::move()
{
    switch (m_state) {
    case 0:
        r51f_moveTab(this);
        break;
    case 1:
        r51f_moveList(this);
        break;
    case 3:
        if (Fade[0].flags & 1) {
            break;
        }
        FadeKill(0);
        quit();
        m_state++;
        break;
    case 4:
        MovieBrowserExec(m_no);
        m_state++;
        // falls through
    case 5:
        if (Sofdec.IsActive() == 0) {
            FadeKill(2);
            m_state++;
        }
        // falls through (the PS2 runs step 6's code from step 5 whether the movie still plays or not)
    case 6:
        FadeSetW(0x80000000, 5, 0, 0);
        init();
        r51f_dispTab(this, 0);
        r51f_dispCursor(this, 1);
        r51f_dispThumb(this, 1, 1, 1);
        m_state++;
        break;
    case 7:
        if (Fade[0].flags & 1) {
            break;
        }
        FadeKill(0);
        m_state = 1;
        break;
    case 2:
    case 8:
        if (r51f_windowEnd() != 1) {
            break;
        }
        FadeSetW(0, 5, 0, 0);
        m_state++;
        break;
    case 9:
        if (Fade[0].flags & 1) {
            break;
        }
        quit();
        return 0;
    }
    return 1;
}

// 38100
void MovieBrowser::quit()
{
    IdSys.roomInit();
}

// Step 0, the category tabs (38120): cancel goes to the exit tab, and on it closes the browser (step 8); decide /
// right opens the category's list (step 1; on the exit tab decide closes); up / down change the category (tab 5
// skipped without Extra_flg bit 3).
static void r51f_moveTab(MovieBrowser* mb)
{
    int list = 0;       // s3
    int tab = 1;        // s0
    int redraw = 0;     // s2

    if (Key.trg & 0x40000000) {
        if (mb->m_cat != 6) {
            mb->m_cat = 6;
            SndCall(0, 6, 0, 0, 0, 0);
        } else {
            mb->m_state = 8;
            SndCall(0, 57, 0, 0, 0, 0);
        }
    } else if ((Key.trg & 0x80000000) || (Key.rep & 0x04000000)) {
        if (mb->m_cat != 6) {
            mb->m_state = 1;
            list = 1;
            tab = 0;
            SndCall(0, 6, 0, 0, 0, 0);
        } else if ((Key.rep & 0x04000000) == 0) {
            mb->m_state = 8;
            SndCall(0, 57, 0, 0, 0, 0);
        }
    } else if (Key.rep & 0x03000000) {
        int old = mb->m_cat;
        int cat;

        if (Key.rep & 0x02000000) {
            mb->m_cat = old + 1;
        }
        if (Key.rep & 0x01000000) {
            mb->m_cat--;
        }
        if (!SW_ALL_OPEN && mb->m_cat == 5) {
            if (Key.rep & 0x02000000) {
                mb->m_cat = 6;
            }
            if (Key.rep & 0x01000000) {
                mb->m_cat--;
            }
        }
        cat = mb->m_cat;
        if (cat < 0) {
            cat = 0;
        } else if (cat >= 7) {
            cat = 6;
        }
        mb->m_cat = cat;
        if (cat != old) {
            mb->m_col = 0;
            mb->m_row = 0;
            mb->m_top = 0;
            SndCall(0, 10, 0, 0, 0, 0);
            if (cat != 6) {
                redraw = 1;
            }
        }
    }
    r51f_dispTab(mb, 1);
    r51f_dispCursor(mb, tab ^ 1);
    r51f_dispThumb(mb, tab ^ 1, list, redraw);
}

// Step 1, the category's list (38380): cancel, or left on column 0, goes back to the tabs; decide on a movie
// closes the window (step 2, then the movie plays); the cursor moves by column and row inside the category
// (the last row may be short), the list scrolls to keep the cursor in the 3 rows shown.
static void r51f_moveList(MovieBrowser* mb)
{
    int anim = 0;       // s2
    int list = 1;       // s3
    int old;            // s0
    int back = 0;
    int v;

    if (Key.trg & 0x40000000) {
        back = 1;
    } else if (Key.trg & 0x80000000) {
        if (mb->m_no < r51f_end[mb->m_cat]) {
            r51f_window(0);
            mb->m_state = 2;
            SndCall(0, 8, 0, 0, 0, 0);
        }
    } else if ((Key.rep & 0x0C000000) && (Key.rep & 0x08000000)) {
        if (mb->m_col == 0) {
            back = 1;
        } else {
            mb->m_col--;
        }
    } else if ((Key.rep & 0x0C000000) && (Key.rep & 0x04000000)) {
        v = ++mb->m_col;
        if (mb->m_row == r51f_rows[mb->m_cat] - 1 && r51f_lastCols[mb->m_cat] != 0) {
            int max = r51f_lastCols[mb->m_cat] - 1;

            if (v < 0) {
                v = 0;
            } else if (max < v) {
                v = max;
            }
        } else {
            if (v < 0) {
                v = 0;
            } else if (v >= 3) {
                v = 2;
            }
        }
        mb->m_col = v;
    } else if (Key.rep & 0x03000000) {
        if (Key.rep & 0x02000000) {
            mb->m_row++;
        }
        if (Key.rep & 0x01000000) {
            mb->m_row--;
        }
        v = mb->m_row;
        if (v < 0) {
            v = 0;
        } else if (r51f_rows[mb->m_cat] - 1 < v) {
            v = r51f_rows[mb->m_cat] - 1;
        }
        mb->m_row = v;
        if (v == r51f_rows[mb->m_cat] - 1 && r51f_lastCols[mb->m_cat] != 0) {
            int max = r51f_lastCols[mb->m_cat] - 1;

            v = mb->m_col;
            if (v < 0) {
                v = 0;
            } else if (max < v) {
                v = max;
            }
            mb->m_col = v;
        }
        if (mb->m_top + 2 < mb->m_row) {
            mb->m_top = mb->m_row - 2;
            r51f_resetThumb();
        }
        if (mb->m_row < mb->m_top) {
            mb->m_top = mb->m_row;
            r51f_resetThumb();
        }
    }
    if (back) {
        mb->m_state = 0;
        list = 0;
        anim = 1;
        SndCall(0, 10, 0, 0, 0, 0);
    }
    old = mb->m_no;
    mb->m_no = GetMovieBrowserListNo(mb->m_cat, mb->m_row * 3 + mb->m_col);
    if (mb->m_no != old) {
        SndCall(0, 6, 0, 0, 0, 0);
        anim = 1;
    }
    r51f_dispTab(mb, 0);
    r51f_dispCursor(mb, list);
    r51f_dispThumb(mb, list, anim, 1);
}
