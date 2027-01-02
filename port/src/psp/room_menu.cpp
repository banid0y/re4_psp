// PSP port: a room menu for tests on the console. SELECT + START in the game opens a list of every room of
// debug/roomInfo.dat that has a jump point; Cross starts a fresh game in that room (re4_test_room, as the test scripts'
// ROOM line), Circle closes. The table's own names are only "r101": the names here are this port's, and a line
// "101 Some name" in rooms.txt (game folder) replaces one. Not the PS2's: its debug menu (db_menu.cpp, AREA JUMP) draws
// with eprintf, which this port does not show.
#include "types.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "global.h"
#include "player.h"
#include "main.h"
#include "room_jmp.h"
#include "item.h"
#include "puzzle.h"
#include "sscrn.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
int glue_room_menu_combo(void);                     // port/glue/io.c: SELECT + START was pressed
unsigned glue_room_menu_pad(int open);              // the buttons while the menu is open (the game sees none)
void glue_panel(int n, int sel, const char *const *lines);  // port/glue/gx/on_screen_display.inl
int glue_switch_text(const char *name, char *text, int size);
void glue_log(const char *fmt, ...);
int snprintf(char *s, size_t n, const char *fmt, ...);
void re4_test_room(unsigned room, float x, float y, float z, float ry, unsigned rsf);
int glue_occl_switch(int flip);  // port/glue/occl.c
int glue_test_window(int step);  // port/glue/gx/renderer_state.inl
int glue_opt_file(int write, char *text, int size);  // port/glue/gx/on_screen_display.inl: opcoes.txt
int glue_osd_on(int toggle);
int glue_me_pose_switch(int flip);                    // port/glue/me.c: enemy poses on the Media Engine
extern int glue_stats;                                // port/glue/io.c: the measurements in log.txt
extern int char_shadow_on, char_shadow_max;           // port/glue/gx/character_shadows.inl
extern int specular_on;                               // port/glue/gx/specular.inl
extern int scenery_lights_on;                         // port/glue/gx/scenery_lights.inl
// The Mercenaries stages (r400, r402, r403, r404) allow this many fewer enemies alive at once (0, 2, 4): a choice of
// this port for the frame rate, set in the menu; 0 = the PS2's numbers
int re4_em_less;
int re4_item_check(int id, int *type, int *max);     // game/item.cpp
int glue_switch_present(const char *name);
}

struct RoomName {
    u16 room;
    const char *name;
};
// Only what was seen in this port's tests; the rest shows its area
static const RoomName s_name[] = {
    {0x100, "Start: road and hunter's lodge"},
    {0x101, "Village: square"},
    {0x102, "Farm"},
    {0x104, "Chapter 1-2: start"},
    {0x10C, "Waterfall"},
    {0x112, "Farm (night)"},
    {0x117, "Rainy night"},
    {0x11B, "Lake hut (Leon passes out)"},
    {0x11C, "Cabin: siege with Luis"},
    {0x20D, "Ashley's section 1"},
    {0x20E, "Ashley's section 2"},
    {0x215, "Ashley captured (scene)"},
    {0x501, "Farm"},
};
static const char *const s_area[] = {"", "Village", "Castle", "Island", "Assignment Ada", "Separate Ways"};

#define ROOMS_MAX 176
#define VISIBLE 12
static struct {
    u16 room;
    Vec pos;
    f32 angle;
} s_list[ROOMS_MAX];
static int s_count, s_at, s_open, s_repeat;
static u32 s_stop, s_last;
static char s_file[4096];

static const char *room_name(u16 room, char *own, int size)
{
    // rooms.txt: "101 name" per line
    for (char *p = s_file; *p;) {
        char *q;
        unsigned n = strtoul(p, &q, 16);
        char *e = strpbrk(q, "\r\n");
        int len = e ? (int)(e - q) : (int)strlen(q);
        if (q != p && n == room && len > 1) {
            snprintf(own, size, "%.*s", len - 1, q + 1);
            return own;
        }
        p = e ? e + 1 : q + len;
    }
    for (unsigned i = 0; i < sizeof s_name / sizeof s_name[0]; i++) {
        if (s_name[i].room == room) {
            return s_name[i].name;
        }
    }
    return room >= 0x111 && room <= 0x11F ? "Village (night)" : s_area[room >> 8 < 6 ? room >> 8 : 0];
}

static void build_list()
{
    s_count = 0;
    if (roomInfoAddr == 0) {
        return;
    }
    cRoomJmp jmp(roomInfoAddr);
    // only the table's own stages: past them getIndexNum takes record data for an offset and reads far outside the
    // file. PPSSPP lets that read pass; the PSP stopped with the menu's first opening (2026-12-31)
    for (int st = 0; st < (int)*(u32 *)roomInfoAddr && st < 10; st++) {
        int n = jmp.getIndexNum(st);
        for (int i = 0; i < n && s_count < ROOMS_MAX; i++) {
            CRoomInfo *info = jmp.getRoomInfo(st, i);
            // the first point of each room; a room without a position (Mercenaries, title) is left out
            if (info == 0 || (s_count && s_list[s_count - 1].room == info->roomNo)) {
                continue;
            }
            if (info->roomNo == 0x500) {   // no door leads to the first room of Separate Ways: its start (PS2 27D898)
                static const Vec start = {26161.0f, 1111.0f, 1115.0f};
                s_list[s_count].room = 0x500;
                s_list[s_count].pos = start;
                s_list[s_count].angle = -1.82f;
                s_count++;
                continue;
            }
            if (!(info->flag & 1)) {
                continue;
            }
            s_list[s_count].room = info->roomNo;
            s_list[s_count].pos = info->pos;
            s_list[s_count].angle = info->angle;
            s_count++;
        }
    }
    s_file[0] = 0;
    if (!glue_switch_text("rooms.txt", s_file, sizeof s_file)) {
        glue_switch_text("salas.txt", s_file, sizeof s_file);   // the name of the first builds
    }
    glue_log("room menu: %d rooms\n", s_count);
}

// The options page (Triangle). The first four are kept in opcoes.txt and set again at the next start; the rest are
// measurements and start at their defaults. All of them are this port's, for the frame rate on a PSP.
enum { OPT_ENEMIES, OPT_SHADOWS, OPT_SPECULAR, OPT_LIGHTS, OPT_OSD, OPT_STATS, OPT_MEPOSE, OPT_OCCL, OPT_WINDOW, OPT_COUNT };
static int s_page, s_opt, s_shadow_mode, s_loaded;

static void options_apply()
{
    char_shadow_on = s_shadow_mode != 2;
    char_shadow_max = s_shadow_mode == 1 ? 2 : 5;
}
static void options_file(int write)
{
    char t[48];
    if (write) {
        snprintf(t, sizeof t, "%d %d %d %d\n", re4_em_less, s_shadow_mode, specular_on != 0, scenery_lights_on != 0);
        glue_log("room menu: options.txt %s\n", glue_opt_file(1, t, sizeof t) ? "saved" : "NOT saved");
        return;
    }
    int v[4] = {0, 0, 1, 1}, n = 0;
    if (!glue_opt_file(0, t, sizeof t)) {
        return;
    }
    for (char *p = t, *q; n < 4; p = q, n++) {
        long x = strtol(p, &q, 10);
        if (q == p) {
            break;
        }
        v[n] = (int)x;
    }
    re4_em_less = v[0] == 2 || v[0] == 4 ? v[0] : 0;
    s_shadow_mode = v[1] >= 0 && v[1] <= 2 ? v[1] : 0;
    if (!v[2]) {
        specular_on = 0;
    }
    if (!v[3]) {
        scenery_lights_on = 0;
    }
    options_apply();
    glue_log("room menu: options.txt: enemies -%d, shadows %d, specular %d, scenery lights %d\n", re4_em_less,
             s_shadow_mode, specular_on, scenery_lights_on);
}
static void option_change(int o)
{
    switch (o) {
    case OPT_ENEMIES: re4_em_less = re4_em_less >= 4 ? 0 : re4_em_less + 2; break;
    case OPT_SHADOWS: s_shadow_mode = (s_shadow_mode + 1) % 3; options_apply(); break;
    case OPT_SPECULAR: specular_on = !specular_on; break;
    case OPT_LIGHTS: scenery_lights_on = !scenery_lights_on; break;
    case OPT_MEPOSE: glue_me_pose_switch(1); break;
    case OPT_OSD: glue_osd_on(1); break;
    case OPT_STATS: glue_stats = !glue_stats; break;
    case OPT_OCCL: glue_occl_switch(1); break;
    case OPT_WINDOW: glue_test_window(1); break;
    }
    glue_log("room menu: option %d changed: enemies -%d shadows %d specular %d lights %d stats %d\n", o, re4_em_less,
             s_shadow_mode, specular_on, scenery_lights_on, glue_stats);
    if (o <= OPT_LIGHTS) {
        options_file(1);
    }
}
static void option_text(int o, char *t, int size)
{
    static const char *const less[] = {"default", "2 fewer", "4 fewer"};
    static const char *const shadow[] = {"all", "2 nearest", "off"};
    int occl = glue_occl_switch(0), pose = glue_me_pose_switch(0);
    switch (o) {
    case OPT_ENEMIES: snprintf(t, size, "Mercenaries enemies       %s", less[re4_em_less / 2]); break;
    case OPT_SHADOWS: snprintf(t, size, "Character shadows         %s", shadow[s_shadow_mode]); break;
    case OPT_SPECULAR: snprintf(t, size, "Specular on models        %s", specular_on ? "on" : "off"); break;
    case OPT_LIGHTS: snprintf(t, size, "Scenery lights            %s", scenery_lights_on ? "on" : "off"); break;
    case OPT_MEPOSE: snprintf(t, size, "Test: animation on the ME %s", pose < 0 ? "--" : pose ? "ON" : "off"); break;
    case OPT_OSD: snprintf(t, size, "FPS counter               %s", glue_osd_on(0) ? "on" : "off"); break;
    case OPT_STATS: snprintf(t, size, "Measurements in the log   %s", glue_stats ? "on" : "off"); break;
    case OPT_OCCL: snprintf(t, size, "Test: occlusion           %s", occl < 0 ? "--" : occl ? "on" : "OFF"); break;
    case OPT_WINDOW: snprintf(t, size, "Test: picture window      %d%%", glue_test_window(0)); break;
    }
}

// The item page (Triangle twice): pesetas, the largest life, the case and a list of items for the case. Everything
// goes through the game's own entries: PutInCase (puzzle.cpp, what the start inventories use) finds the place or says
// there is none, the case grows as in SubScreenRoomInit (the case item owned and board_size), a weapon is only offered
// when the character has a file for it (re4_item_check). Nothing here touches the sub screen while it is open.
struct GiveItem {
    u16 id;
    u8 num;   // 0: a full slot (ammunition)
    const char *name;
};
static const GiveItem s_give[] = {
    {0x23, 1, "Handgun"}, {0x25, 1, "Red9"}, {0x21, 1, "Punisher"}, {0x27, 1, "Blacktail"}, {0x03, 1, "Matilda"},
    {0x2C, 1, "Shotgun"}, {0x94, 1, "Riot Gun"}, {0x2D, 1, "Striker"}, {0x2E, 1, "Rifle"},
    {0x2F, 1, "Semi-auto Rifle"}, {0x30, 1, "TMP"}, {0x29, 1, "Broken Butterfly"}, {0x2A, 1, "Killer7"},
    {0x37, 1, "Handcannon"}, {0x34, 1, "Chicago Typewriter"}, {0x36, 1, "Mine Thrower"},
    {0x35, 1, "Rocket Launcher"}, {0x6D, 1, "Infinite Launcher"},
    {0x10, 1, "Bowgun"},   // Ada, Separate Ways
    {0x04, 0, "Ammo: Handgun"}, {0x18, 0, "Ammo: Shotgun"}, {0x07, 0, "Ammo: Rifle"},
    {0x20, 0, "Ammo: TMP"}, {0x00, 0, "Ammo: Magnum"}, {0x1A, 0, "Ammo: Handcannon"},
    {0x46, 0, "Ammo: Mine Thrower"}, {0x11, 0, "Ammo: Bowgun bolts"},
    {0x01, 1, "Hand Grenade"}, {0x02, 1, "Incendiary Grenade"}, {0x0E, 1, "Flash Grenade"},
    {0x05, 1, "First Aid Spray"}, {0x06, 1, "Green Herb"}, {0x19, 1, "Red Herb"},
};
enum { GIVE_N = sizeof(s_give) / sizeof(s_give[0]), IT_MONEY = 0, IT_LIFE, IT_CASE, IT_FIRST };
static int s_it, s_it_top;
static char s_it_note[52];
// The list is the current character's: a weapon is shown only when she or he has a file for it (Ada in Separate Ways:
// Blacktail, Shotgun, Chicago Typewriter, Bowgun; in The Mercenaries and Assignment Ada her own ones), the bolts only
// with the bowgun. Made again on every frame the page is drawn, the character can change between two of them.
static u8 s_vis[GIVE_N];
static int s_vis_n;
#define IT_COUNT (IT_FIRST + s_vis_n)
static void items_list()
{
    int type, max;
    int bow = re4_item_check(0x10, &type, &max) == 1;

    s_vis_n = 0;
    for (int i = 0; i < GIVE_N; i++) {
        if (s_give[i].id == 0x11 ? bow : re4_item_check(s_give[i].id, &type, &max) == 1) {
            s_vis[s_vis_n++] = (u8) i;
        }
    }
}

static int items_allowed()
{
    return pG->pl_type != 1 && SubScreenWk.open_flag == SS_OPEN_NULL && pG->pl_life != 0 && (s16) pG->pl_life > 0;
}
static void item_give(const GiveItem *g)
{
    int type = 0, max = 0;
    int ok = re4_item_check(g->id, &type, &max);
    if (ok != 1) {
        snprintf(s_it_note, sizeof s_it_note, ok == 2 ? "%s: not for this character" : "%s: unknown item", g->name);
        return;
    }
    int n = g->num ? g->num : max;
    if (n < 1 || n > 999) {
        n = 1;
    }
    int size = SubScreenWk.board_size > 3 ? 3 : SubScreenWk.board_size;
    int put = PutInCase(g->id, (u16) n, size);
    snprintf(s_it_note, sizeof s_it_note, put ? "%s: added" : "%s: no room in the case", g->name);
    glue_log("room menu: item %02x x%d (type %d) case %d: %s\n", g->id, n, type, size, put ? "put" : "no room");
}
static void item_page(unsigned trg)
{
    static char text[VISIBLE + 3][52];
    const char *line[VISIBLE + 3];
    int n = 0;

    if (!items_allowed()) {
        snprintf(text[0], sizeof text[0], "ITEMS");
        snprintf(text[1], sizeof text[1], "  Not available now (inventory open,");
        snprintf(text[2], sizeof text[2], "  character with no case, or dead).");
        snprintf(text[3], sizeof text[3], "O close   /\\ rooms");
        for (n = 0; n < 4; n++) {
            line[n] = text[n];
        }
        glue_panel(4, -1, line);
        return;
    }
    items_list();
    if (s_it >= IT_COUNT) {
        s_it = 0;
        s_it_top = 0;
    }
    s_it = (s_it + (trg & 4 ? 1 : 0) - (trg & 8 ? 1 : 0) + IT_COUNT) % IT_COUNT;
    int dir = (trg & 2 ? 1 : 0) - (trg & 1 ? 1 : 0);
    int big = (trg & 0x20 ? 1 : 0) - (trg & 0x40 ? 1 : 0);   // R / L
    if (s_it == IT_MONEY && (dir || big)) {
        int m = (int) pG->peseta + dir * 10000 + big * 1000000;
        pG->peseta = (u32) (m < 0 ? 0 : m > 99999999 ? 99999999 : m);
        s_it_note[0] = 0;
    } else if (s_it == IT_LIFE && (dir || (trg & 0x100))) {
        int m = (s16) pG->pl_life_max;
        if (dir && m >= 600 && m <= 2400) {   // the game's own range: 1200 and 20 steps of 60 (item.cpp use)
            m += dir * 60;
            m = m < 600 ? 600 : m > 2400 ? 2400 : m;
            pG->pl_life_max = (u16) m;
            if ((s16) pG->pl_life > m) {
                pG->pl_life = (u16) m;
            }
        }
        if (trg & 0x100) {
            pG->pl_life = pG->pl_life_max;
        }
        s_it_note[0] = 0;
    } else if (s_it == IT_CASE && (trg & 0x102)) {
        int now = SubScreenWk.board_size;
        if (now < 3) {
            ITEM_ID id = (ITEM_ID) (0x7D + now);
            if (ItemMgr.search(id) || ItemMgr.get(id, 0)) {
                SubScreenWk.board_size = (u8) (now + 1);
                SubScreenWk.board_next = (u8) (now + 1);
                snprintf(s_it_note, sizeof s_it_note, "Case: size %d of 4", now + 2);
                glue_log("room menu: case size %d\n", now + 1);
            } else {
                snprintf(s_it_note, sizeof s_it_note, "Case: could not be enlarged");
            }
        } else {
            snprintf(s_it_note, sizeof s_it_note, "Case: already the largest");
        }
    } else if (s_it >= IT_FIRST && (trg & 0x100)) {
        item_give(&s_give[s_vis[s_it - IT_FIRST]]);
    }
    const int rows = VISIBLE - 1;
    s_it_top = s_it < s_it_top ? s_it : s_it >= s_it_top + rows ? s_it - rows + 1 : s_it_top;
    snprintf(text[n], sizeof text[n], "ITEMS %d/%d  %s", s_it + 1, (int) IT_COUNT, s_it_note);
    line[n] = text[n];
    n++;
    int sel = -1;
    for (int i = s_it_top; i < s_it_top + rows && i < IT_COUNT; i++, n++) {
        char *t = text[n];
        t[0] = i == s_it ? '>' : ' ';
        t[1] = ' ';
        if (i == IT_MONEY) {
            snprintf(t + 2, sizeof text[0] - 2, "Pesetas       %u  (</> 10k, L/R 1M)", (unsigned) pG->peseta);
        } else if (i == IT_LIFE) {
            snprintf(t + 2, sizeof text[0] - 2, "Max health    %d  (</> change, X fill)", (int) (s16) pG->pl_life_max);
        } else if (i == IT_CASE) {
            snprintf(t + 2, sizeof text[0] - 2, "Case          size %d of 4  (X enlarge)", SubScreenWk.board_size + 1);
        } else {
            snprintf(t + 2, sizeof text[0] - 2, "%s", s_give[s_vis[i - IT_FIRST]].name);
        }
        if (i == s_it) {
            sel = n;
        }
        line[n] = t;
    }
    snprintf(text[n], sizeof text[n], "X add   O close   /\\ rooms");
    line[n] = text[n];
    glue_panel(n + 1, sel, line);
}

// weptest.txt (test runs): every 150 frames the next weapon of the list the character can take goes into the case and
// into the hands (the one before leaves), while the script aims and fires.
static void weapon_test()
{
    static int on = -1, frame, at;
    static cItem *last;
    if (on < 0) {
        on = glue_switch_present("weptest.txt");
    }
    if (!on || !items_allowed() || ++frame % 150 || at >= (int) GIVE_N) {
        return;
    }
    if (last) {
        ItemMgr.erase(last);
        last = 0;
    }
    if (SubScreenWk.board_size < 3 && (ItemMgr.search(0x7F) || ItemMgr.get(0x7F, 0))) {   // the largest case
        SubScreenWk.board_size = SubScreenWk.board_next = 3;
    }
    for (; at < (int) GIVE_N; at++) {
        const GiveItem *g = &s_give[at];
        int type, max;
        if (g->num != 1 || re4_item_check(g->id, &type, &max) != 1 || (type != 1 && type != 3)) {
            continue;
        }
        if (PutInCase(g->id, 1, SubScreenWk.board_size) && ItemMgr.newbie() && ItemMgr.newbie()->id == g->id) {
            last = ItemMgr.newbie();
            ItemMgr.arm(last);
            glue_log("weptest: pl_type %d armed %02x %s\n", pG->pl_type, g->id, g->name);
        } else {
            glue_log("weptest: pl_type %d %02x %s: no room\n", pG->pl_type, g->id, g->name);
        }
        at++;
        return;
    }
    glue_log("weptest: done\n");
}

static void menu_close()
{
    pG->Stop_flg = s_stop;
    s_open = 0;
    glue_room_menu_pad(0);
}

extern "C" void re4_room_menu(void)
{
    if (!s_loaded) {
        s_loaded = 1;
        options_file(0);
    }
    if (!s_open && pG->Rno0 == 3 && pPL) {
        weapon_test();
    }
    if (!s_open) {
        if (!glue_room_menu_combo() || pG->Rno0 != 3 || pPL == 0) {
            return;
        }
        if (s_count == 0) {
            build_list();
        }
        if (s_count == 0) {
            return;
        }
        for (int i = 0; i < s_count; i++) {
            if (s_list[i].room == pG->room_id) {
                s_at = i;
            }
        }
        s_stop = pG->Stop_flg;
        pG->Stop_flg |= 0xFFFFBFFF;  // as DbMenuExec: the game stands still
        s_open = 1;
        s_last = ~0u;
        glue_room_menu_pad(1);
        return;
    }
    u32 on = glue_room_menu_pad(1), trg = on & ~s_last;
    if (on == s_last && (on & 0xF)) {  // a held direction repeats
        if (++s_repeat > 10 && (s_repeat & 1)) {
            trg |= on & 0xF;
        }
    } else {
        s_repeat = 0;
    }
    s_last = on;
    int step = (trg & 4 ? 1 : 0) - (trg & 8 ? 1 : 0) + (trg & 2 ? 10 : 0) - (trg & 1 ? 10 : 0);
    if (!s_page && (trg & 0x60)) {  // L / R: the previous / next area
        int stage = s_list[s_at].room >> 8, i = s_at;
        if (trg & 0x20) {
            while (i < s_count && s_list[i].room >> 8 == stage) {
                i++;
            }
            s_at = i < s_count ? i : 0;
        } else {
            while (i > 0 && s_list[i - 1].room >> 8 == stage) {
                i--;
            }
            i = i > 0 ? i - 1 : s_count - 1;
            stage = s_list[i].room >> 8;
            while (i > 0 && s_list[i - 1].room >> 8 == stage) {
                i--;
            }
            s_at = i;
        }
    }
    s_at += s_page ? 0 : step;
    s_at = s_at < 0 ? (step == -1 ? s_count - 1 : 0) : s_at >= s_count ? (step == 1 ? 0 : s_count - 1) : s_at;
    if (trg & 0x800) {  // Triangle: rooms -> options -> items
        s_page = (s_page + 1) % 3;
        s_it_note[0] = 0;
        trg = 0;
        step = 0;
    }
    if (s_page == 2) {
        if (trg & 0x400) {
            menu_close();
            return;
        }
        item_page(trg);
        return;
    }
    if (s_page) {
        if (trg & 0x400) {
            menu_close();
            return;
        }
        s_opt = (s_opt + (trg & 4 ? 1 : 0) - (trg & 8 ? 1 : 0) + OPT_COUNT) % OPT_COUNT;
        if (trg & 0x103) {  // Cross, left, right
            option_change(s_opt);
        }
        static char otext[OPT_COUNT + 3][52];
        const char *oline[OPT_COUNT + 3];
        snprintf(otext[0], sizeof otext[0], "OPTIONS (the first 4 are saved)");
        oline[0] = otext[0];
        for (int o = 0; o < OPT_COUNT; o++) {
            otext[o + 1][0] = o == s_opt ? '>' : ' ';
            otext[o + 1][1] = ' ';
            option_text(o, otext[o + 1] + 2, (int)sizeof otext[0] - 2);
            oline[o + 1] = otext[o + 1];
        }
        snprintf(otext[OPT_COUNT + 1], sizeof otext[0], "X change   O close   /\\ items");
        oline[OPT_COUNT + 1] = otext[OPT_COUNT + 1];
        glue_panel(OPT_COUNT + 2, s_opt + 1, oline);
        return;
    }
    if (trg & 0x400) {  // Circle
        menu_close();
        return;
    }
    if (trg & 0x100) {  // Cross
        int i = s_at;
        menu_close();
        glue_log("room menu: r%03x\n", s_list[i].room);
        re4_test_room(s_list[i].room, s_list[i].pos.x, s_list[i].pos.y, s_list[i].pos.z, s_list[i].angle, 0);
        return;
    }
    static char text[VISIBLE + 3][52];
    const char *line[VISIBLE + 3];
    int top = s_at - VISIBLE / 2;
    top = top > s_count - VISIBLE ? s_count - VISIBLE : top;
    top = top < 0 ? 0 : top;
    snprintf(text[0], sizeof text[0], "ROOMS %d/%d  %s", s_at + 1, s_count,
             s_area[s_list[s_at].room >> 8 < 6 ? s_list[s_at].room >> 8 : 0]);
    line[0] = text[0];
    int n = 1;
    for (int i = top; i < top + VISIBLE && i < s_count; i++, n++) {
        char own[40];
        snprintf(text[n], sizeof text[n], "%c r%03x  %.38s", i == s_at ? '>' : ' ', s_list[i].room,
                 room_name(s_list[i].room, own, sizeof own));
        line[n] = text[n];
    }
    snprintf(text[n], sizeof text[n], "X enter  O close  L/R area  </> 10  /\\ options");
    line[n] = text[n];
    glue_panel(n + 1, s_at - top + 1, line);
}
