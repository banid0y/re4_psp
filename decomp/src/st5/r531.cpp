#include "types.h"
#include "main_mem.h"
#include "st_room.h"

// Room 5-31, Separate Ways. Written from the PS2's st5_0.rel (R531Init 38900): the room has no script of its
// own, only the one-byte work.

struct R531Work {
    u8 pad[1];
};

static R531Work* r531_work;

// Room init (38900): the work.
void R531Init()
{
    r531_work = (R531Work*) MEM_CALLOC(1, 1, 0xd);
}

// Per frame (38940): nothing.
void R531Main()
{
}
