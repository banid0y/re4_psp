// Stage 5 (Separate Ways) common code, from the PS2's st5_0.rel (1F30, 1FF0): enemy set / far delete used by many rooms.

#include "types.h"
#include "global.h"
#include "em.h"
#include "em_set.h"
#include "em_wrap.h"
#include "player.h"
#include "camera.h"
#include "geometry.h"
#include "st5_ps2.h"

// PS2 cEmWrap::getType (B20): the enemy's model type.
static u8 st5_emGetType(cEmWrap* w)
{
    if (w->isAlive() == 1) {
        return w->pEm->type;
    }
    w->err("EM_SET_NO(%d) cEmWrap::getType error", w->no);
    return 0;
}

// 1F30: creates list entry `list_no` into wrap[wrap_no]; with a mode the enemy is flagged and sent to the player
// (16: it already knows where the player is).
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap)
{
    cEm* em = EmSetFromList2(list_no, 1);

    if (em == errEm) {
        return;
    }
    wrap[wrap_no].setPtr(em, 1);
    if (mode == 0) {
        return;
    }
    wrap[wrap_no].setFlag(1);
    if (mode == 16) {
        wrap[wrap_no].setFindPL();
    } else {
        wrap[wrap_no].setGoto(&pPL->pos, mode);
    }
}

// 1FF0: while more than `max` Ganados are alive, removes the active enemy of wrap[0 .. wrap_num) that is farthest
// from the player (with flag 1: and outside the camera's view). Returns how many were removed.
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap)
{
    int alive = SceCountEmAliveGanado();
    int over;
    int n;

    if (!(max < alive)) {
        return 0;
    }
    over = alive - max;
    for (n = 0; n < over; n++) {
        int far_no = -1;
        f32 far_dist = 0.0f;
        int i;

        for (i = 0; i < wrap_num; i++) {
            cEmWrap* w = &wrap[i];
            f32 dist;

            if (w->isActive() != 1) {
                continue;
            }
            if (st5_emGetType(w) == 22 || st5_emGetType(w) == 2 || st5_emGetType(w) == 5 || st5_emGetType(w) == 6 ||
                st5_emGetType(w) == 10 || st5_emGetType(w) == 13 || st5_emGetType(w) == 26) {
                continue;
            }
            if (w->getPtr()->id == 75 || w->getPtr()->id == 78) {
                continue;
            }
            if (w->getPtr() != NULL && (w->getPtr()->flag & 0x10000000)) {
                continue;
            }
            {
                cEm* em = w->getPtr();
                f32 dx = em->pos.x - pPL->pos.x;
                f32 dy = em->pos.y - pPL->pos.y;
                f32 dz = em->pos.z - pPL->pos.z;

                dist = dx * dx + dy * dy + dz * dz;
            }
            if (!(3000.0f < dist)) {
                continue;
            }
            if (!(far_dist < dist)) {
                continue;
            }
            if (flag == 1) {
                GEOM_SPHERE sph;
                GEOM_HEXAHEDRON* view = CameraViewFrustumPtr(&pG->Camera);
                cEm* em = w->getPtr();

                sph.pos = em->pos;
                sph.pos.y += 1000.0f;
                sph.radius = 1000.0f;
                if (collision_sphere_hexahedron(&sph, view) == (int) flag) {
                    continue;
                }
            }
            far_dist = dist;
            far_no = i;
        }
        if (far_no == -1) {
            return n;
        }
        wrap[far_no].destroy();
    }
    return n;
}
