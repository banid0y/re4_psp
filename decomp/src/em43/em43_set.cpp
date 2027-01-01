// em43: the per-enemy object of a Separate Ways Ganado module (PS2 only), linked with the shared
// em10.cpp. From the PS2's em43.rel (Em43Init / Em43Set / Em43WeaponSet / _prolog); it registers Em43Init and
// Em43Set, which fill the cEm10 motion table by model type. The PS2 has no arc header for this module:
// the archive entries are plain numbers (PS2 `*(u32*)(arc + 4 * n) + arc` = ARC(n)).

#include "types.h"
#include "atari.h"
#include "global.h"
#include "cManager.h"
#include "em10.h"
#include <dolphin/os.h>
#include "em_mod.h"

void Em43Init(cEm* em);
void Em43Set(cEm10* em);
void Em43WeaponSet(cEm10* em);

// Module entry (PS2 07f368): registers Em43Init as the enemy constructor (EmInitFunc) and Em43Set as
// em10.cpp's per-enemy set function (Em10SetFunc). The PS2 _prolog prints nothing; the OSReport is the
// one of the other Ganado modules.
extern "C" void _prolog()
{
    OSReport("em10 prolog Ok\n");
    EmInitFunc = Em43Init;
    Em10SetFunc = Em43Set;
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
void Em43Init(cEm* em)
{
    new (em) cEm10();
}

// Em10SetFunc of this module (PS2 07f460): Ganado class 2: the only model type is 14 (every type is forced to it, after the first two entries
// as on the PS2; voice 0). Fills the work's motion table mot[0..40] (body / head / hand
// models, cloth and accessory models, event motions) from the enemy archive for the model type, picks
// the voice table (Em10SetSeTbl), sets the Ganado class and calls Em43WeaponSet.
void Em43Set(cEm10* em)
{
    FREE_EM10* w = EM10_WK(em);

    switch (em->type) {
    case 14:
    default:
        w->mot[0] = ARC(0x230);
        w->mot[1] = ARC(0x22F);
        em->type = 14;
        w->mot[2] = ARC(0x231);
        w->mot[3] = ARC(0x233);
        w->mot[4] = ARC(0x233);
        w->mot[5] = ARC(0x232);
        w->mot[6] = ARC(0x234);
        w->mot[7] = ARC(0x235);
        w->mot[8] = ARC(0x236);
        w->mot[9] = ARC(0x237);
        w->mot[10] = ARC(0x237);
        w->mot[11] = ARC(0x238);
        w->mot[12] = ARC(0x239);
        w->mot[13] = ARC(0x23A);
        w->mot[14] = ARC(0x23B);
        w->mot[15] = ARC(0x23C);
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
    }
    w->Ganado = 2;
    Em43WeaponSet(em);
}

// Weapon model table of the module (PS2 07f808): mot[41..78] = the bin / tpl pairs em10MakeWeapon uses;
// 0 = the weapon does not exist in this module.
void Em43WeaponSet(cEm10* em)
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
    w->mot[65] = 0;
    w->mot[66] = 0;
    w->mot[67] = 0;
    w->mot[68] = 0;
    w->mot[69] = 0;
    w->mot[70] = 0;
    w->mot[71] = 0;
    w->mot[72] = 0;
    w->mot[73] = 0;
    w->mot[74] = 0;
    w->mot[75] = 0;
    w->mot[76] = 0;
    w->mot[77] = 0;
    w->mot[78] = 0;
}
