#include "types.h"
#include "main_mem.h"
#include "st_room.h"

// Room 5-11, Separate Ways. Written from the PS2's st5_0.rel (R511Init 21F88): the room has no script of its
// own, only the one-byte work.

struct R511Work {
    u8 pad[1];
};

static R511Work* r511_work;

// Room init (21F88): the work.
void R511Init()
{
    r511_work = (R511Work*) MEM_CALLOC(1, 1, 0xd);
}

// Per frame (21FC8): nothing.
void R511Main()
{
}
