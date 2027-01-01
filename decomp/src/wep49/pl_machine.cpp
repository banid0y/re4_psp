// The machine gun routines of wep49. Ada's Chicago Typewriter never reloads: on the PS2 cObjTompsonAda overrides
// the virtual reloadable() with 0; here reloadable() is not virtual, so the shared source is given the 0 itself.

#include "pl_wep.h"
#include "wep_mod.h"

static inline int wep49NoReload() { return 0; }
#define reloadable() bulletNum() * wep49NoReload()
#include "wep/pl_machine.cpp"
