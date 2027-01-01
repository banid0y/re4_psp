#include "types.h"
#include "main_mem.h"
#include "st_room.h"

// Room 5-33, Separate Ways. Written from the PS2's st5_0.rel (R533Init 39CD0): the room has no script of its
// own, only the one-byte work.

struct R533Work {
    u8 pad[1];
};

static R533Work* r533_work;

// Room init (39CD0): the work.
void R533Init()
{
    r533_work = (R533Work*) MEM_CALLOC(1, 1, 0xd);
}

// Per frame (39D10): nothing.
void R533Main()
{
}
