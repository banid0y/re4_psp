// em40: the per-enemy object of a Separate Ways Ganado module (PS2 only), linked with the shared
// em10.cpp. From the PS2's em40.rel (Em40Init / Em40Set / Em40WeaponSet / _prolog); it registers Em40Init and
// Em40Set, which fill the cEm10 motion table by model type. The PS2 has no arc header for this module:
// the archive entries are plain numbers (PS2 `*(u32*)(arc + 4 * n) + arc` = ARC(n)).

#include "types.h"
#include "atari.h"
#include "global.h"
#include "cManager.h"
#include "em10.h"
#include <dolphin/os.h>
#include "em_mod.h"

void Em40Init(cEm* em);
void Em40Set(cEm10* em);
void Em40WeaponSet(cEm10* em);

// Module entry (PS2 07f368): registers Em40Init as the enemy constructor (EmInitFunc) and Em40Set as
// em10.cpp's per-enemy set function (Em10SetFunc). The PS2 _prolog prints nothing; the OSReport is the
// one of the other Ganado modules.
extern "C" void _prolog()
{
    OSReport("em10 prolog Ok\n");
    EmInitFunc = Em40Init;
    Em10SetFunc = Em40Set;
}

// Module exit: nothing to undo.
extern "C" void _epilog()
{
}

// SN loader stub for unresolved imports: nothing.
extern "C" void _unresolved()
{
}

// EmInitFunc of the module (PS2 07f418): constructs the shared cEm10 class in the manager's work
// (em10_R0_Init then builds the enemy through Em10SetFunc).
void Em40Init(cEm* em)
{
    new (em) cEm10();
}

// Em10SetFunc of this module (PS2 07f460): model types 0 (default: 2, 5, 6 and unknown types are forced to 0; voice 0), 1 (voice 1), 3 (voice 2), 4 (voice 3), all
// Ganado class 0, and 7 (voice 0 or 2 by emset_no bit0), 8 (voice 3), 9 (voice 0 / 2), Ganado class 1 (the class is
// set to 1 before the switch and again per type). Fills the work's motion table mot[0..40] (body / head / hand
// models, cloth and accessory models, event motions) from the enemy archive for the model type, picks
// the voice table (Em10SetSeTbl), sets the Ganado class and calls Em40WeaponSet.
void Em40Set(cEm10* em)
{
    FREE_EM10* w = EM10_WK(em);

    w->Ganado = 1;
    switch (em->type) {
    case 0:
    default:
        em->type = 0;
        w->mot[0] = ARC(0x1BD);
        w->mot[1] = ARC(0x1BC);
        w->mot[2] = ARC(0x1BE);
        w->mot[3] = ARC(0x1BF);
        w->mot[4] = ARC(0x1BF);
        w->mot[5] = ARC(0x1BD);
        w->mot[6] = ARC(0x1C0);
        w->mot[7] = ARC(0x1C1);
        w->mot[8] = ARC(0x1C2);
        w->mot[9] = ARC(0x1C3);
        w->mot[10] = ARC(0x1C4);
        w->mot[11] = ARC(0x1C5);
        w->mot[12] = ARC(0x1C6);
        w->mot[13] = ARC(0x1C7);
        w->mot[14] = ARC(0x1C8);
        w->mot[15] = ARC(0x1C8);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = 0;
        w->mot[27] = 0;
        w->mot[28] = 0;
        w->mot[29] = 0;
        w->mot[30] = 0;
        w->mot[31] = 0;
        w->mot[32] = 0;
        w->mot[33] = 0;
        w->mot[34] = 0;
        w->mot[35] = 0;
        w->mot[36] = 0;
        w->mot[37] = 0;
        w->mot[38] = 0;
        w->mot[39] = 0;
        w->mot[40] = 0;
        w->Ganado = 0;
        Em10SetSeTbl(em, 0);
        break;
    case 1:
        w->mot[0] = ARC(0x1D9);
        w->mot[1] = ARC(0x1D8);
        w->mot[2] = ARC(0x1DA);
        w->mot[3] = ARC(0x1DB);
        w->mot[4] = ARC(0x1DB);
        w->mot[5] = ARC(0x1D9);
        w->mot[6] = ARC(0x1C0);
        w->mot[7] = ARC(0x1C1);
        w->mot[8] = ARC(0x1C2);
        w->mot[9] = ARC(0x1C3);
        w->mot[10] = ARC(0x1C4);
        w->mot[11] = ARC(0x1C5);
        w->mot[12] = ARC(0x1C6);
        w->mot[13] = ARC(0x1C7);
        w->mot[14] = ARC(0x1C8);
        w->mot[15] = ARC(0x1C8);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = 0;
        w->mot[27] = 0;
        w->mot[28] = 0;
        w->mot[29] = 0;
        w->mot[30] = 0;
        w->mot[31] = 0;
        w->mot[32] = 0;
        w->mot[33] = 0;
        w->mot[34] = 0;
        w->mot[35] = 0;
        w->mot[36] = 0;
        w->mot[37] = 0;
        w->mot[38] = 0;
        w->mot[39] = 0;
        w->mot[40] = 0;
        w->Ganado = 0;
        Em10SetSeTbl(em, 1);
        break;
    case 3:
        w->mot[0] = ARC(0x1DD);
        w->mot[1] = ARC(0x1DC);
        w->mot[2] = ARC(0x1DE);
        w->mot[3] = ARC(0x1DF);
        w->mot[4] = ARC(0x1DF);
        w->mot[5] = ARC(0x1DD);
        w->mot[6] = ARC(0x1C0);
        w->mot[7] = ARC(0x1C1);
        w->mot[8] = ARC(0x1C2);
        w->mot[9] = ARC(0x1C3);
        w->mot[10] = ARC(0x1C4);
        w->mot[11] = ARC(0x1C5);
        w->mot[12] = ARC(0x1C6);
        w->mot[13] = ARC(0x1C7);
        w->mot[14] = ARC(0x1C8);
        w->mot[15] = ARC(0x1C8);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = 0;
        w->mot[27] = 0;
        w->mot[28] = 0;
        w->mot[29] = 0;
        w->mot[30] = 0;
        w->mot[31] = 0;
        w->mot[32] = 0;
        w->mot[33] = 0;
        w->mot[34] = 0;
        w->mot[35] = 0;
        w->mot[36] = 0;
        w->mot[37] = 0;
        w->mot[38] = 0;
        w->mot[39] = 0;
        w->mot[40] = 0;
        w->Ganado = 0;
        Em10SetSeTbl(em, 2);
        break;
    case 4:
        w->mot[0] = ARC(0x1E1);
        w->mot[1] = ARC(0x1E0);
        w->mot[2] = ARC(0x1E2);
        w->mot[3] = ARC(0x1E3);
        w->mot[4] = ARC(0x1E3);
        w->mot[5] = ARC(0x1E1);
        w->mot[6] = ARC(0x1C0);
        w->mot[7] = ARC(0x1C1);
        w->mot[8] = ARC(0x1C2);
        w->mot[9] = ARC(0x1C3);
        w->mot[10] = ARC(0x1C4);
        w->mot[11] = ARC(0x1C5);
        w->mot[12] = ARC(0x1C6);
        w->mot[13] = ARC(0x1C7);
        w->mot[14] = ARC(0x1C8);
        w->mot[15] = ARC(0x1C8);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = 0;
        w->mot[27] = 0;
        w->mot[28] = 0;
        w->mot[29] = 0;
        w->mot[30] = 0;
        w->mot[31] = 0;
        w->mot[32] = 0;
        w->mot[33] = 0;
        w->mot[34] = 0;
        w->mot[35] = 0;
        w->mot[36] = 0;
        w->mot[37] = 0;
        w->mot[38] = 0;
        w->mot[39] = 0;
        w->mot[40] = 0;
        w->Ganado = 0;
        Em10SetSeTbl(em, 3);
        break;
    case 7:
        em->type = 7;
        w->mot[0] = ARC(0x1FD);
        w->mot[1] = ARC(0x1FC);
        w->mot[2] = ARC(0x1FE);
        w->mot[3] = ARC(0x1FF);
        w->mot[4] = ARC(0x200);
        w->mot[5] = ARC(0x201);
        w->mot[6] = ARC(0x204);
        w->mot[7] = ARC(0x205);
        w->mot[8] = ARC(0x206);
        w->mot[9] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[11] = ARC(0x208);
        w->mot[12] = ARC(0x209);
        w->mot[13] = ARC(0x20A);
        w->mot[14] = ARC(0x20B);
        w->mot[15] = ARC(0x20C);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = ARC(0x202);
        w->mot[27] = ARC(0x203);
        w->mot[28] = ARC(0x20D);
        w->mot[29] = ARC(0x20E);
        w->mot[30] = ARC(0x20F);
        w->mot[31] = ARC(0x210);
        w->mot[32] = ARC(0x211);
        w->mot[33] = ARC(0x212);
        w->mot[34] = ARC(0x213);
        w->mot[35] = ARC(0x214);
        w->mot[36] = ARC(0x215);
        w->mot[37] = ARC(0x216);
        w->mot[38] = ARC(0x217);
        w->mot[39] = ARC(0x218);
        w->mot[40] = ARC(0x219);
        w->Ganado = 1;
        if (em->emset_no & 1) {
            Em10SetSeTbl(em, 0);
        } else {
            Em10SetSeTbl(em, 2);
        }
        break;
    case 8:
        em->type = 8;
        w->mot[0] = ARC(0x21A);
        w->mot[1] = ARC(0x1FC);
        w->mot[2] = ARC(0x21B);
        w->mot[3] = ARC(0x1FF);
        w->mot[4] = ARC(0x200);
        w->mot[5] = ARC(0x21C);
        w->mot[6] = ARC(0x204);
        w->mot[7] = ARC(0x205);
        w->mot[8] = ARC(0x206);
        w->mot[9] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[11] = ARC(0x208);
        w->mot[12] = ARC(0x209);
        w->mot[13] = ARC(0x20A);
        w->mot[14] = ARC(0x20B);
        w->mot[15] = ARC(0x20C);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = ARC(0x202);
        w->mot[27] = ARC(0x203);
        w->mot[28] = ARC(0x20D);
        w->mot[29] = ARC(0x20E);
        w->mot[30] = ARC(0x20F);
        w->mot[31] = ARC(0x210);
        w->mot[32] = ARC(0x211);
        w->mot[33] = ARC(0x212);
        w->mot[34] = ARC(0x213);
        w->mot[35] = ARC(0x214);
        w->mot[36] = ARC(0x215);
        w->mot[37] = ARC(0x216);
        w->mot[38] = ARC(0x217);
        w->mot[39] = ARC(0x218);
        w->mot[40] = ARC(0x219);
        w->Ganado = 1;
        Em10SetSeTbl(em, 3);
        break;
    case 9:
        w->mot[0] = ARC(0x21E);
        w->mot[1] = ARC(0x21D);
        w->mot[2] = ARC(0x21F);
        w->mot[3] = ARC(0x1FF);
        w->mot[4] = ARC(0x200);
        w->mot[5] = ARC(0x201);
        w->mot[6] = ARC(0x204);
        w->mot[7] = ARC(0x205);
        w->mot[8] = ARC(0x206);
        w->mot[9] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[10] = ARC(0x207);
        w->mot[11] = ARC(0x208);
        w->mot[12] = ARC(0x209);
        w->mot[13] = ARC(0x20A);
        w->mot[14] = ARC(0x20B);
        w->mot[15] = ARC(0x20C);
        w->mot[16] = 0;
        w->mot[17] = 0;
        w->mot[18] = 0;
        w->mot[19] = 0;
        w->mot[20] = 0;
        w->mot[21] = 0;
        w->mot[22] = 0;
        w->mot[23] = 0;
        w->mot[24] = 0;
        w->mot[25] = 0;
        w->mot[26] = ARC(0x202);
        w->mot[27] = ARC(0x203);
        w->mot[28] = ARC(0x20D);
        w->mot[29] = ARC(0x20E);
        w->mot[30] = ARC(0x20F);
        w->mot[31] = ARC(0x210);
        w->mot[32] = ARC(0x211);
        w->mot[33] = ARC(0x212);
        w->mot[34] = ARC(0x213);
        w->mot[35] = ARC(0x214);
        w->mot[36] = ARC(0x215);
        w->mot[37] = ARC(0x216);
        w->mot[38] = ARC(0x217);
        w->mot[39] = ARC(0x218);
        w->mot[40] = ARC(0x219);
        w->Ganado = 1;
        if (em->emset_no & 1) {
            Em10SetSeTbl(em, 0);
        } else {
            Em10SetSeTbl(em, 2);
        }
        break;
    }
    Em40WeaponSet(em);
}

// Weapon model table of the module (PS2 0810f0): mot[41..78] = the bin / tpl pairs em10MakeWeapon uses;
// 0 = the weapon does not exist in this module.
void Em40WeaponSet(cEm10* em)
{
    FREE_EM10* w = EM10_WK(em);

    w->mot[41] = 0;
    w->mot[42] = 0;
    w->mot[43] = 0;
    w->mot[44] = 0;
    w->mot[45] = 0;
    w->mot[46] = 0;
    w->mot[47] = 0;
    w->mot[48] = 0;
    w->mot[49] = 0;
    w->mot[50] = 0;
    w->mot[51] = 0;
    w->mot[52] = 0;
    w->mot[53] = 0;
    w->mot[54] = 0;
    w->mot[55] = 0;
    w->mot[56] = 0;
    w->mot[57] = 0;
    w->mot[58] = 0;
    w->mot[59] = 0;
    w->mot[60] = 0;
    w->mot[61] = 0;
    w->mot[62] = 0;
    w->mot[63] = 0;
    w->mot[64] = 0;
    w->mot[65] = ARC(0x276);
    w->mot[66] = ARC(0x277);
    w->mot[67] = 0;
    w->mot[68] = 0;
    w->mot[69] = ARC(0x26E);
    w->mot[70] = ARC(0x26F);
    w->mot[71] = ARC(0x270);
    w->mot[72] = ARC(0x271);
    w->mot[73] = ARC(0x272);
    w->mot[74] = ARC(0x273);
    w->mot[75] = ARC(0x274);
    w->mot[76] = ARC(0x275);
    w->mot[77] = 0;
    w->mot[78] = 0;
}
