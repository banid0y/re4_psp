#include "types.h"
#include "main_mem.h"
#include "st_room.h"
#include "global.h"

// Room 5-34, Separate Ways: a room without a script. Written from the PS2's st5_0.rel (R534Init 39D18): only its
// one-byte work. The two functions that follow it in the module (39D60, 39D88) are the module's room table
// (St5_data_tbl[no] = Init / Main), which is st5.cpp's set() / setTbl() here; the rest is the C runtime.

struct R534Work {
    u8 x0;
};

static R534Work* r534_work;

// 39D18
void R534Init()
{
    r534_work = (R534Work*) MEM_CALLOC(sizeof(R534Work), 1, 0xd);
}

// 39D58
void R534Main()
{
}
