// game/em_dm_val.cpp: weapon damage values. Dmg_tbl_* give the base damage of each weapon id
// (0..0x2D) against an enemy class (ganado, dog, ... by enemy id), WeaponLevelTbl / ShotGun the
// firepower upgrade multiplier per weapon and level; GetWepDmVal combines them for a hit.

// The values and the rounding are the PS2 version's (SLUS-21134, GetWepDmVal at 0x1BCC80); the USA GameCube disc has a weaker
// knife and weaker guns, and a stronger Handcannon.

#include "atari.h"
#include "em.h"
#include "global.h"

#ifdef RE4_PSP
#define DMG_WEP_NUM 0x31   // and the PS2-only weapons: 0x2E (P.R.L. 412), 0x2F, 0x30 (Ada's bowgun); tables at 320DF0
#else
#define DMG_WEP_NUM 0x2E
#endif

int Dmg_tbl_em10[DMG_WEP_NUM] = {
    0, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 210, 150, 9999, 0, 150,
    200, 150, 9999, 2500, 200, 500, 0, 0, 100, 0, 200, 150, 150, 150, 150, 0,
    0, 150, 0, 0, 400, 2000, 150, 150, 150, 2500, 0, 150, 150, 2500,
#ifdef RE4_PSP
    250, 250, 150,
#endif
};

int Dmg_tbl_em31[DMG_WEP_NUM] = {
    0, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 12, 15, 4000, 0, 15,
    15, 15, 1000, 125, 15, 100, 0, 0, 0, 0, 15, 15, 15, 15, 15, 0,
    0, 15, 0, 0, 30, 60, 15, 15, 15, 250, 0, 15, 15, 125,
#ifdef RE4_PSP
    29999, 29999, 15,
#endif
};

static int Dmg_tbl_em36[DMG_WEP_NUM] = {
    0, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 9999, 0, 20,
    60, 20, 9999, 500, 20, 100, 0, 0, 0, 0, 60, 20, 20, 20, 20, 0,
    0, 20, 0, 0, 120, 240, 20, 20, 20, 500, 0, 20, 20, 500,
#ifdef RE4_PSP
    250, 250, 20,
#endif
};

int Dmg_tbl_em39[DMG_WEP_NUM] = {
    0, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 12, 15, 4000, 0, 15,
    400, 15, 1000, 250, 15, 50, 0, 0, 0, 0, 400, 15, 15, 15, 15, 0,
    0, 15, 0, 0, 30, 60, 15, 15, 15, 250, 0, 15, 15, 250,
#ifdef RE4_PSP
    400, 400, 15,
#endif
};

static int Dmg_tbl_em3c[DMG_WEP_NUM] = {
    0, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 9999, 0, 15,
    15, 15, 2500, 250, 15, 50, 0, 0, 0, 0, 15, 15, 15, 15, 15, 0,
    0, 15, 0, 0, 30, 60, 15, 15, 15, 250, 0, 15, 15, 250,
#ifdef RE4_PSP
    250, 250, 15,
#endif
};

// ids 0x32, 0x35, 0x38 (GameCube: the em3c table)
static int Dmg_tbl_em32[DMG_WEP_NUM] = {
    0, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 12, 15, 9999, 0, 15,
    30, 15, 2500, 250, 15, 50, 0, 0, 0, 0, 30, 15, 15, 15, 15, 0,
    0, 15, 0, 0, 30, 60, 15, 15, 15, 250, 0, 15, 15, 250,
#ifdef RE4_PSP
    29999, 29999, 15,
#endif
};

static int Dmg_tbl_em2b[DMG_WEP_NUM] = {
    0, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 25, 9999, 0, 30,
    60, 30, 2500, 600, 20, 100, 0, 600, 0, 0, 30, 30, 30, 30, 30, 0,
    0, 30, 0, 0, 40, 80, 30, 30, 30, 600, 0, 30, 30, 600,
#ifdef RE4_PSP
    250, 250, 30,
#endif
};

int Dmg_tbl_em2c[DMG_WEP_NUM] = {
    0, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 9999, 0, 25,
    50, 25, 2500, 750, 200, 25, 0, 0, 25, 0, 50, 25, 25, 25, 25, 0,
    0, 25, 0, 0, 400, 800, 25, 25, 25, 750, 0, 25, 25, 750,
#ifdef RE4_PSP
    29999, 29999, 25,
#endif
};

static int Dmg_tbl_em2d[DMG_WEP_NUM] = {
    0, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 9999, 0, 50,
    100, 50, 9999, 750, 100, 50, 0, 0, 25, 0, 100, 50, 50, 50, 50, 0,
    0, 50, 0, 0, 200, 400, 50, 50, 50, 750, 0, 50, 50, 750,
#ifdef RE4_PSP
    29999, 29999, 50,
#endif
};

static int Dmg_tbl_sml[DMG_WEP_NUM] = {
    9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999,
    9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999,
    9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999,
#ifdef RE4_PSP
    29999, 29999, 9999,
#endif
};

// damage rate per weapon (row) and weapon level (0..6)
#ifdef RE4_PSP
f32 WeaponLevelTbl[0x31][7] = {
#else
f32 WeaponLevelTbl[0x2E][7] = {
#endif
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 0.9f, 1.1f, 1.3f, 1.5f, 1.7f, 1.9f, 1.9f },
    { 1.0f, 1.2f, 1.4f, 1.6f, 1.8f, 2.0f, 2.0f },
    { 1.6f, 1.8f, 2.1f, 2.5f, 3.0f, 3.7f, 6.5f },
    { 1.6f, 1.8f, 2.0f, 2.3f, 2.7f, 3.2f, 4.5f },
    { 13.0f, 15.0f, 17.0f, 20.0f, 24.0f, 28.0f, 50.0f },
    { 25.0f, 30.0f, 35.0f, 35.0f, 35.0f, 35.0f, 35.0f },
    { 4.0f, 4.5f, 5.0f, 6.0f, 7.0f, 8.0f, 8.0f },
    { 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 12.0f, 12.0f },
    { 4.0f, 5.0f, 6.0f, 8.0f, 10.0f, 12.0f, 30.0f },
    { 7.0f, 8.0f, 9.0f, 11.0f, 13.0f, 15.0f, 15.0f },
    { 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 1.2f, 1.8f },
    { 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 30.0f, 35.0f, 40.0f, 45.0f, 50.0f, 60.0f, 99.9f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.5f, 1.7f, 1.9f, 2.1f, 2.3f, 2.5f, 2.5f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f },
    { 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, 50.0f, 50.0f },
    { 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f },
    { 1.0f, 1.2f, 1.4f, 1.6f, 2.0f, 4.0f, 4.0f },
    { 7.0f, 8.0f, 9.0f, 12.0f, 16.0f, 32.0f, 32.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 5.0f, 5.5f, 6.0f, 6.5f, 7.0f, 8.0f, 10.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 4.0f, 5.0f, 6.0f, 8.0f, 10.0f, 12.0f, 18.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 25.0f, 30.0f, 35.0f, 35.0f, 35.0f, 35.0f, 35.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
#ifdef RE4_PSP   // PS2 321750
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 16.6f, 16.6f, 16.6f, 16.6f, 16.6f, 16.6f, 16.6f },
#endif
};

// shotgun rates when flag == 0: rows for weapon 7, 8, 0x21
f32 WeaponLevelTblShotGun[3][7] = {
    { 1.4f, 1.6f, 1.8f, 2.2f, 2.5f, 3.0f, 6.0f },
    { 2.0f, 2.4f, 2.7f, 3.0f, 3.5f, 4.0f, 4.0f },
    { 2.5f, 2.8f, 3.0f, 3.3f, 3.5f, 4.0f, 8.0f },
};

// Damage of weapon `wep` hitting enemy `em`: the enemy class table value x the firepower level
// multiplier (pG->weapon_lv_power, 0..7). flag == 0 is a body hit (shotguns 7 / 8 / 0x21 use
// their own pellet rate table), non-zero a head / special hit. Weapon 0x14 (knife) gets x2 / x5
// / x10 for the mercenary player types 2 / 3 / 4-5. Unknown weapons count as id 2.
int GetWepDmVal(cEm* pEm, u32 wep_no, int near)
{
    int val;
    u32 lv;
    f32 rate;

    if (wep_no >= DMG_WEP_NUM) {
        wep_no = 2;
    }
    switch (pEm->id) {
    case 0x10:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x11:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x12:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x13:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x14:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x15:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x16:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x17:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x18:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x19:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1A:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1B:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1C:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1D:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1E:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x1F:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x20:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x22:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x25:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x3A:
        val = Dmg_tbl_em10[wep_no];
        break;
    case 0x23:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x24:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x27:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x28:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x29:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x2A:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x2B:
        val = Dmg_tbl_em2b[wep_no];
        break;
    case 0x2C:
        val = Dmg_tbl_em2c[wep_no];
        break;
    case 0x2D:
        val = Dmg_tbl_em2d[wep_no];
        break;
    case 0x2E:
        val = Dmg_tbl_sml[wep_no];
        break;
    case 0x31:
        val = Dmg_tbl_em31[wep_no];
        break;
    case 0x32:
        val = Dmg_tbl_em32[wep_no];
        break;
    case 0x35:
        val = Dmg_tbl_em32[wep_no];
        break;
    case 0x36:
        val = Dmg_tbl_em36[wep_no];
        break;
    case 0x38:
        val = Dmg_tbl_em32[wep_no];
        break;
    case 0x39:
        val = Dmg_tbl_em39[wep_no];
        break;
    case 0x3C:
        val = Dmg_tbl_em3c[wep_no];
        break;
    default:
        val = Dmg_tbl_em10[wep_no];
        break;
    }
    lv = pG->weapon_lv_power;
    if (lv > 7) {
        lv = 7;
    }
    rate = WeaponLevelTbl[wep_no][lv];
    if (near == 0) {
        switch (wep_no) {
        case 7:
            rate = WeaponLevelTblShotGun[0][lv];
            break;
        case 8:
            rate = WeaponLevelTblShotGun[1][lv];
            break;
        case 0x21:
            rate = WeaponLevelTblShotGun[2][lv];
            break;
        }
    }
    if (pG->pl_type == 4 && wep_no == 0x14) {
        val *= 10;
    }
    if (pG->pl_type == 5 && wep_no == 0x14) {
        val *= 10;
    }
    if (pG->pl_type == 3 && wep_no == 0x14) {
        val *= 5;
    }
    if (pG->pl_type == 2 && wep_no == 0x14) {
        val *= 2;
    }
    return (int) ((f32) val * rate + 0.5f);
}
