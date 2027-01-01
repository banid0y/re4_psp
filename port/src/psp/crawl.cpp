// Test switch crawl.txt (game folder): plays the rooms alone. Skips every scene, stands in each event area of the room in
// turn and presses the action button, then takes the enemies out and looks at the areas that appeared, then takes the
// door to the room seen least. With scenetest.txt "only" the prompts are answered too. Writes "crawl:" lines to the log.
// crawl.txt: "N [STOP]" = reads in each area (default 70), no more input after read STOP. For finding crashes in a mode without a player.
#include "player.h"
#include "em.h"
#include "global.h"
#include "sce_at.h"
#include "area.h"
#include "act_btn.h"
#include "scheduler.h"
#include <stdlib.h>
#include <string.h>

extern "C" int glue_switch_text(const char *name, char *text, int size);
extern "C" void glue_log(const char *, ...);
extern "C" unsigned glue_shot_req;
extern "C" void re4_test_teleport(float x, float y, float z, float ry);

static u8 s_visits[256];      // by room number, one stage
static u32 s_done[8];         // areas of this room already tried

static int area_used(int type)
{
    switch (type) {
    case SCEAT_ID_EXEC: case SCEAT_ID_ITEM: case SCEAT_ID_FLG: case SCEAT_ID_MES: case SCEAT_ID_PLANTER: case SCEAT_ID_JUMP:
    case SCEAT_ID_SKEY: case SCEAT_ID_LADDER: case SCEAT_ID_USE: case SCEAT_ID_HIDE: case SCEAT_ID_POS_JUMP:
    case SCEAT_ID_ITEM_PARENT: case SCEAT_ID_ADA_WIRE:
        return 1;
    }
    return 0;
}
static void stand_in(SCE_AT_DATA *w)
{
    Vec p = {0.0f, 0.0f, 0.0f};
    if (w->id == SCEAT_ID_ITEM) {
        p = ((SCE_AT_DATA_ITEM *)w->data)->item_pos;
        p.x += 300.0f;
    } else if (w->area.type == AREA_TYPE_XZ4) {
        for (int i = 0; i < 4; i++) {
            p.x += w->area.xz4.p[i].x * 0.25f;
            p.z += w->area.xz4.p[i].z * 0.25f;
        }
        p.y = w->area.xz4.floor + 50.0f;
    } else {
        p.x = w->area.cylinder.x;
        p.z = w->area.cylinder.z;
        p.y = w->area.cylinder.floor + 50.0f;
    }
    float ry = w->id == SCEAT_ID_ITEM ? -1.57f : w->hit_dir_ang * 2 * 3.14159f / 180.0f;
    glue_log("crawl: r%03x area %d type %d trg %x at %.0f %.0f %.0f\n", pG->room_id, w->no, w->id, w->trg_type, p.x, p.y, p.z);
    re4_test_teleport(p.x, p.y, p.z, ry);
}
static SCE_AT_DATA *pick(int doors)
{
    SCE_AT_DATA *best = 0;
    int least = 1000;
    for (SCE_AT_DATA *w = sceAtSetOtStart(); (w = sceAtGetOtAddr(w)) != 0;) {
        u32 bit = 1u << (w->no & 31);
        if (!(w->be_flg & 1) || !(w->target_type & 1) || (s_done[w->no >> 5] & bit)) {
            continue;
        }
        if (!doors) {
            if (area_used(w->id)) {
                return w;
            }
        } else if (w->id == SCEAT_ID_DOOR) {
            SCE_AT_DATA_DOOR *d = (SCE_AT_DATA_DOOR *)w->data;
            int n = s_visits[d->next_room_no] + (d->next_stage_no != pG->room_id >> 8 ? 500 : 0);
            if (n < least) {
                least = n;
                best = w;
            }
        }
    }
    return best;
}
static int kill_all()
{
    int n = 0;
    for (int i = 0; i < (int)EmMgr.getArrayNum(); i++) {
        cEm *em = EmMgr.fastAt(i);
        if (em && em->isAlive() && em != pPL && em != (cEm *)pSUB && em->hp > 0 && em->r_no_0 == 1 && (IsGanado(em->id) || (em->id >= 0x21 && em->id < 0x40 && em->id != 0x2A))) {
            em->hp = 0;
            em->r_no_0 = 3;
            em->r_no_1 = em->r_no_2 = em->r_no_3 = 0;
            n++;
        }
    }
    return n;
}

// pad buttons of this read (PADRead): 1 left 2 right 4 down 8 up, 0x100 A 0x200 B 0x1000 START
extern "C" unsigned re4_crawl(unsigned read_no)
{
    static int on = -1;
    static unsigned room, next, event, phase;
    static SCE_AT_DATA_DOOR jump;
    static unsigned stop;
    if (on < 0) {
        char t[16];
        char *more = t;
        on = glue_switch_text("crawl.txt", t, sizeof t) ? (int)strtol(t, &more, 10) : 0;
        stop = on ? strtoul(more, 0, 10) : 0;
        if (on == 1) {
            on = 70;
        }
    }
    if (on <= 0 || read_no < 420 || (stop && read_no > stop) || pG == 0) {
        return 0;
    }
    unsigned r = read_no % 24;
    unsigned b = r < 2 ? 0x100 : r >= 12 && r < 14 ? 0x200 : 0;
    if (pPL == 0 || pG->Rno0 != 3) {
        next = read_no + 40;
        if (pPL && pG->Rno0 == 6) {   // OPTIONS
            return r < 2 ? 0x200 : 0;
        }
        return r < 2 ? 0x100 : 0;   // result screens, "Continue: Yes"
    }
    if (pG->room_id != room) {
        room = pG->room_id;
        s_visits[room & 255]++;
        memset(s_done, 0, sizeof s_done);
        phase = 0;
        event = 0;
        next = read_no + 60;
        glue_log("crawl: read %u room r%03x visit %d\n", read_no, room, s_visits[room & 255]);
    }
    pG->pl_life = pG->pl_life_max;
    if (StaFlagChk(pG, STA_EVENT) || StaFlagChk(pG, STA_SUB_SCRN) || StaFlagChk(pG, STA_MOVIE_ON)) {
        next = next < read_no + 20 ? read_no + 20 : next;
        if (++event % 400 == 0) {
            glue_log("crawl: read %u r%03x waits: event %d screen %d movie %d\n", read_no, room, StaFlagChk(pG, STA_EVENT) != 0,
                     StaFlagChk(pG, STA_SUB_SCRN) != 0, StaFlagChk(pG, STA_MOVIE_ON) != 0);
            glue_shot_req = read_no;
        }
        if (StaFlagChk(pG, STA_SUB_SCRN)) {   // out of any page: B, X, Y in turn, sometimes A
            static const unsigned out[8] = {0x200, 0x400, 0x200, 0x800, 0x200, 0x100, 0x200, 0x1000};
            return r < 2 ? out[read_no / 24 & 7] : 0;
        }
        if (event > 300) {   // a puzzle waits for a choice: along the row, then A or B
            unsigned k = read_no / 24 % 8;
            return r >= 2 ? 0 : k < 3 ? 0x1 : k == 3 ? 0x100 : k < 6 ? 0x2 : k == 6 ? 0x100 : 0x200;
        }
        return event % 60 == 30 || event % 60 == 31 ? 0x1000 : b;
    }
    if (read_no < next) {
        return b;
    }
    event = 0;
    next = read_no + on;
    SCE_AT_DATA *w = pick(0);
    if (w == 0 && phase == 0) {
        int n = kill_all();
        glue_log("crawl: read %u r%03x areas done, %d enemies out\n", read_no, room, n);
        phase = 1;
        next = read_no + 150;
        return b;
    }
    if (w == 0 && phase >= 1 && phase < 4 && kill_all()) {
        phase++;
        next = read_no + 150;
        return b;
    }
    if (w == 0) {
        w = pick(1);
        if (w) {
            jump = *(SCE_AT_DATA_DOOR *)w->data;
            next = read_no + on * 2;
        } else {
            glue_log("crawl: read %u r%03x stuck: no door opens\n", read_no, room);
            glue_shot_req = read_no;
            if (jump.next_stage_no) {   // a locked door: through it
                Vec a = {0.0f, jump.next_ang_y, 0.0f};
                SceAtExecRoomJump((u16)(jump.next_stage_no << 8 | jump.next_room_no), &jump.next_pos, &a, 0);
                jump.next_stage_no = 0;
            }
            memset(s_done, 0, sizeof s_done);
            phase = 0;
            next = read_no + 300;
            return b;
        }
    }
    s_done[w->no >> 5] |= 1u << (w->no & 31);
    stand_in(w);
    return b;
}
