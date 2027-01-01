#include "types.h"
#include "room_data.h"
#include "map_obj.h"
#include "light.h"
#include "widget.h"
#include "atari.h"
#include "global.h"
#include <dolphin/os.h>
#include "db_log.h"

// Stage 5 room module entry: Separate Ways (PSP port, after the PS2's st5_0.rel; the GameCube has no stage 5).
// Registers the Init/Main pair of every room that has been written (a room without code keeps a null pair:
// the declarations are weak).

extern void (*_ctors[])(void);
extern void (*_dtors[])(void);

void R500Init() __attribute__((weak));
void R500Main() __attribute__((weak));
void R501Init() __attribute__((weak));
void R501Main() __attribute__((weak));
void R502Init() __attribute__((weak));
void R502Main() __attribute__((weak));
void R503Init() __attribute__((weak));
void R503Main() __attribute__((weak));
void R504Init() __attribute__((weak));
void R504Main() __attribute__((weak));
void R505Init() __attribute__((weak));
void R505Main() __attribute__((weak));
void R506Init() __attribute__((weak));
void R506Main() __attribute__((weak));
void R507Init() __attribute__((weak));
void R507Main() __attribute__((weak));
void R508Init() __attribute__((weak));
void R508Main() __attribute__((weak));
void R509Init() __attribute__((weak));
void R509Main() __attribute__((weak));
void R50aInit() __attribute__((weak));
void R50aMain() __attribute__((weak));
void R50bInit() __attribute__((weak));
void R50bMain() __attribute__((weak));
void R50cInit() __attribute__((weak));
void R50cMain() __attribute__((weak));
void R50dInit() __attribute__((weak));
void R50dMain() __attribute__((weak));
void R50eInit() __attribute__((weak));
void R50eMain() __attribute__((weak));
void R50fInit() __attribute__((weak));
void R50fMain() __attribute__((weak));
void R510Init() __attribute__((weak));
void R510Main() __attribute__((weak));
void R511Init() __attribute__((weak));
void R511Main() __attribute__((weak));
void R512Init() __attribute__((weak));
void R512Main() __attribute__((weak));
void R513Init() __attribute__((weak));
void R513Main() __attribute__((weak));
void R514Init() __attribute__((weak));
void R514Main() __attribute__((weak));
void R515Init() __attribute__((weak));
void R515Main() __attribute__((weak));
void R516Init() __attribute__((weak));
void R516Main() __attribute__((weak));
void R517Init() __attribute__((weak));
void R517Main() __attribute__((weak));
void R518Init() __attribute__((weak));
void R518Main() __attribute__((weak));
void R519Init() __attribute__((weak));
void R519Main() __attribute__((weak));
void R51aInit() __attribute__((weak));
void R51aMain() __attribute__((weak));
void R51bInit() __attribute__((weak));
void R51bMain() __attribute__((weak));
void R51cInit() __attribute__((weak));
void R51cMain() __attribute__((weak));
void R51dInit() __attribute__((weak));
void R51dMain() __attribute__((weak));
void R51eInit() __attribute__((weak));
void R51eMain() __attribute__((weak));
void R51fInit() __attribute__((weak));
void R51fMain() __attribute__((weak));
void R530Init() __attribute__((weak));
void R530Main() __attribute__((weak));
void R531Init() __attribute__((weak));
void R531Main() __attribute__((weak));
void R532Init() __attribute__((weak));
void R532Main() __attribute__((weak));
void R533Init() __attribute__((weak));
void R533Main() __attribute__((weak));
void R534Init() __attribute__((weak));
void R534Main() __attribute__((weak));

static void set(int no, void (*init)(), void (*main)())
{
    St5_data_tbl[no].pInit = init;
    St5_data_tbl[no].pMain = main;
}

static void setTbl()
{
    set(0x00, R500Init, R500Main);
    set(0x01, R501Init, R501Main);
    set(0x02, R502Init, R502Main);
    set(0x03, R503Init, R503Main);
    set(0x04, R504Init, R504Main);
    set(0x05, R505Init, R505Main);
    set(0x06, R506Init, R506Main);
    set(0x07, R507Init, R507Main);
    set(0x08, R508Init, R508Main);
    set(0x09, R509Init, R509Main);
    set(0x0a, R50aInit, R50aMain);
    set(0x0b, R50bInit, R50bMain);
    set(0x0c, R50cInit, R50cMain);
    set(0x0d, R50dInit, R50dMain);
    set(0x0e, R50eInit, R50eMain);
    set(0x0f, R50fInit, R50fMain);
    set(0x10, R510Init, R510Main);
    set(0x11, R511Init, R511Main);
    set(0x12, R512Init, R512Main);
    set(0x13, R513Init, R513Main);
    set(0x14, R514Init, R514Main);
    set(0x15, R515Init, R515Main);
    set(0x16, R516Init, R516Main);
    set(0x17, R517Init, R517Main);
    set(0x18, R518Init, R518Main);
    set(0x19, R519Init, R519Main);
    set(0x1a, R51aInit, R51aMain);
    set(0x1b, R51bInit, R51bMain);
    set(0x1c, R51cInit, R51cMain);
    set(0x1d, R51dInit, R51dMain);
    set(0x1e, R51eInit, R51eMain);
    set(0x1f, R51fInit, R51fMain);
    set(0x30, R530Init, R530Main);
    set(0x31, R531Init, R531Main);
    set(0x32, R532Init, R532Main);
    set(0x33, R533Init, R533Main);
    set(0x34, R534Init, R534Main);
}

extern "C" void _prolog()
{
    void (**p)(void);

    for (p = _ctors; *p; p++) {
        (*p)();
    }
    setTbl();
    OSReport("prolog...\n");
}

extern "C" void _epilog()
{
    void (**p)(void);

    for (p = _dtors; *p; p++) {
        (*p)();
    }
    OSReport("epilog...\n");
}

extern "C" void _unresolved()
{
    OSReport("unresolved...\n");
    HALT();
}
