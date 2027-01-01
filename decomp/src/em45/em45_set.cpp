// em45: the per-enemy object of a Separate Ways Ganado module (PS2 only), linked with the shared
// em10.cpp. From the PS2's em45.rel (Em45Init / Em45Set / Em45WeaponSet / _prolog); it registers Em45Init and
// Em45Set, which fill the cEm10 motion table by model type. The PS2 has no arc header for this module:
// the archive entries are plain numbers (PS2 `*(u32*)(arc + 4 * n) + arc` = ARC(n)).

#include "types.h"
#include "atari.h"
#include "global.h"
#include "cManager.h"
#include "em10.h"
#include <dolphin/os.h>
#include "em_mod.h"

void Em45Init(cEm* em);
void Em45Set(cEm10* em);
void Em45WeaponSet(cEm10* em);

// Module entry (PS2 07f368): registers Em45Init as the enemy constructor (EmInitFunc) and Em45Set as
// em10.cpp's per-enemy set function (Em10SetFunc). The PS2 _prolog prints nothing; the OSReport is the
// one of the other Ganado modules.
extern "C" void _prolog()
{
    OSReport("em10 prolog Ok\n");
    EmInitFunc = Em45Init;
    Em10SetFunc = Em45Set;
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
void Em45Init(cEm* em)
{
    new (em) cEm10();
}

// Em10SetFunc of this module (PS2 07f460): Ganado class 0: model types 0 (default: 2, 4..10 and unknown types are forced to 0; voice 0), 1 (voice 1), 3 (voice 2),
// 12 (voice 3) and 11 (voice 1). Fills the work's motion table mot[0..40] (body / head / hand
// models, cloth and accessory models, event motions) from the enemy archive for the model type, picks
// the voice table (Em10SetSeTbl), sets the Ganado class and calls Em45WeaponSet.
void Em45Set(cEm10* em)
{
    FREE_EM10* w = EM10_WK(em);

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
        Em10SetSeTbl(em, 0);
        break;
    case 1:
        w->mot[0] = ARC(0x1D9);
        w->mot[1] = ARC(0x1D8);
        w->mot[2] = ARC(0x1DA);
        w->mot[5] = ARC(0x1D9);
        w->mot[3] = ARC(0x1DB);
        w->mot[4] = ARC(0x1DB);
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
        Em10SetSeTbl(em, 2);
        break;
    case 12:
        em->type = 12;
        w->mot[0] = ARC(0x1CE);
        w->mot[1] = ARC(0x1CD);
        w->mot[2] = ARC(0x1CF);
        w->mot[3] = ARC(0x1D0);
        w->mot[4] = ARC(0x1D0);
        w->mot[5] = ARC(0x1CE);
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
        w->mot[23] = ARC(0x1D3);
        w->mot[24] = ARC(0x1D4);
        w->mot[25] = ARC(0x1D5);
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
        Em10SetSeTbl(em, 3);
        break;
    case 11:
        em->type = 11;
        w->mot[0] = ARC(0x1CA);
        w->mot[1] = ARC(0x1C9);
        w->mot[2] = ARC(0x1CB);
        w->mot[3] = ARC(0x1CC);
        w->mot[4] = ARC(0x1CC);
        w->mot[5] = ARC(0x1CA);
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
        w->mot[21] = ARC(0x1D1);
        w->mot[22] = ARC(0x1D2);
        w->mot[23] = ARC(0x1D3);
        w->mot[24] = ARC(0x1D4);
        w->mot[25] = ARC(0x1D5);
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
        Em10SetSeTbl(em, 1);
        break;
    }
    w->Ganado = 0;
    Em45WeaponSet(em);
}

// Weapon model table of the module (PS2 080590): mot[41..78] = the bin / tpl pairs em10MakeWeapon uses;
// 0 = the weapon does not exist in this module.
void Em45WeaponSet(cEm10* em)
{
    FREE_EM10* w = EM10_WK(em);

    w->mot[41] = ARC(0x254);
    w->mot[42] = ARC(0x255);
    w->mot[43] = 0;
    w->mot[44] = 0;
    w->mot[45] = 0;
    w->mot[46] = 0;
    w->mot[47] = 0;
    w->mot[48] = 0;
    w->mot[49] = 0;
    w->mot[50] = 0;
    w->mot[51] = 0;
    w->mot[52] = ARC(0x25F);
    w->mot[53] = ARC(0x260);
    w->mot[54] = ARC(0x261);
    w->mot[55] = 0;
    w->mot[56] = 0;
    w->mot[57] = 0;
    w->mot[58] = ARC(0x265);
    w->mot[59] = ARC(0x266);
    w->mot[60] = ARC(0x267);
    w->mot[61] = ARC(0x268);
    w->mot[62] = ARC(0x269);
    w->mot[63] = ARC(0x26A);
    w->mot[64] = ARC(0x26B);
    w->mot[65] = ARC(0x26C);
    w->mot[66] = ARC(0x26D);
    w->mot[67] = ARC(0x104);
    w->mot[68] = ARC(0x105);
    w->mot[69] = 0;
    w->mot[70] = 0;
    w->mot[71] = ARC(0x270);
    w->mot[72] = ARC(0x271);
    w->mot[73] = 0;
    w->mot[74] = 0;
    w->mot[75] = 0;
    w->mot[76] = 0;
    w->mot[77] = ARC(0x1D6);
    w->mot[78] = ARC(0x1D7);
}
