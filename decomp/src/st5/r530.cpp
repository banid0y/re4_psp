#include "types.h"
#include "main_mem.h"
#include "st_room.h"

// Room 5-30, Separate Ways. Written from the PS2's st5_0.rel (R530Init 388B8): the room has no script of its
// own, only the one-byte work.

struct R530Work {
    u8 pad[1];
};

static R530Work* r530_work;

// Room init (388B8): the work.
void R530Init()
{
    r530_work = (R530Work*) MEM_CALLOC(1, 1, 0xd);
}

// Per frame (388F8): nothing.
void R530Main()
{
}
