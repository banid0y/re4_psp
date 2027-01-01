#ifndef EM3F_H
#define EM3F_H

#include "types.h"
#include "vec.h"
#include "em.h"
#include "emhit.h"
#include "obj.h"
#include "esp.h"
#include "pl_cloth.h"
#include "model.h"

// em3f (PS2 em3f.rel, Separate Ways only): the boss of the last chapter, fought in room r51d.

class cObj41;
class cModelInfo;

// Effect owner of the module's effect file (archive entry 4). The PS2 ESP_OWNER enum has EFF_EM3F = 52 between
// EM3E and EM4E; in the GC enum of esp.h 52 is EFF_WEP00, so the port's EFF_EM3F has a slot of its own.
#ifndef EM3F_EFF
#define EM3F_EFF EFF_EM3F
#endif

// Work of the em3f enemy, overlaid on cEm from 0x3E0 (PS2: from cEm + 1232). The comments give the PS2 offsets,
// relative to the work. Up to 0x120 the port keeps them (the two Vec are padded to the PS2 16 bytes); after the
// hit boxes only Se_id .. Phase_go are put back on their PS2 offsets, because the room r51d reads Die_end (0x11E),
// Phase_end (0x560) and Phase_go (0x561) by offset.
struct FREE_EM3F {
    u32 Be_flg;            // 0x000  EM3F_BE_*
    f32 Route_dis;         // 0x004  RouteCkPosToPosDis to the player
    f32 L_pl;              // 0x008  straight distance to the player
    f32 H_pl;              // 0x00C  pos.y - player pos.y
    Vec Pl_pos;            // 0x010  route point towards the player (RouteCkToPos)
    u32 pad_01C;
    f32 Pl_dir;            // 0x020
    f32 Pl_rot;            // 0x024
    f32 Head_dir;          // 0x028
    f32 Head_rot;          // 0x02C
    cModelInfo* pModInfo;  // 0x030
    f32 Neck_x;            // 0x034  neck look angles (parts 3)
    f32 Neck_y;            // 0x038
    f32 Waist_y;           // 0x03C  waist look angle (parts 1)
    f32 Blend;             // 0x040  up / down blend of the aimed motions
    u32 Hokan;             // 0x044
    u32 Frame;             // 0x048
    u32 StrId;             // 0x04C  stream handle (SndStrReq)
    f32 Act_start;         // 0x050  action button window, in Timer frames
    f32 Act_end;           // 0x054
    cObj41* pObj41[2];     // 0x058  the two tentacle objects (SetObj41)
    Vec Turn_pos;          // 0x060  turn target
    u32 pad_06C;
    f32 Turn_rate;         // 0x070
    f32 Turn_time;         // 0x074
    f32 Timer;             // 0x078  routine timer, +1 per frame (cEm3f::move)
    f32 Gauge;             // 0x07C
    f32 Wait;              // 0x080
    f32 Shot_wait;         // 0x084
    f32 f_088;             // 0x088
    f32 Dmg_pt;            // 0x08C
    f32 Dmg_pt2;           // 0x090
    f32 Hp_rate;           // 0x094  hp / hp_max
    f32 Speed;             // 0x098
    u32 HoseiCnt;          // 0x09C  frames the model moved less than half of what it wanted
    s16 Rno;               // 0x0A0  routine id (em3f_rno_tbl), and the two before it
    s16 Rno_old;           // 0x0A2
    s16 Rno_old2;          // 0x0A4
    s16 L_rank;            // 0x0A6  L_pl as 0..5
    s16 Route_rank;        // 0x0A8  Route_dis as 0..5
    s16 Dmg_cnt;           // 0x0AA
    s16 Shot_cnt;          // 0x0AC
    u8 Act_type;           // 0x0AE  0: L+R, 1: A+B
    u8 Atk_sw;             // 0x0AF
    u8 EffId;              // 0x0B0  effect owner (EM3F_EFF)
    u8 EffKind;            // 0x0B1  EspPullCoreKind
    u8 Catch_cnt;          // 0x0B2
    u8 Sub_mot;            // 0x0B3
    u8 Act_done;           // 0x0B4  the player answered the action button
    u8 Catch_ng;           // 0x0B5
    u8 Guard_ng;           // 0x0B6
    u8 b_0B7;              // 0x0B7
    f32 Atk_timer;         // 0x0B8
    s32 Atk_cnt;           // 0x0BC
    u32 Se_mot[8];         // 0x0C0  timed sound table (em3fSeAdd / em3fSeMove)
    f32 Se_frame[8];       // 0x0E0
    u8 Se_no[8];           // 0x100
    u8 Se_done[8];         // 0x108
    u8 Se_flag[8];         // 0x110
    s16 Se_cnt;            // 0x118
    u16 Flash_cnt;         // 0x11A
    u8 Repeat;             // 0x11C  times the same routine was set again
    u8 b_11D;              // 0x11D
    u8 Die_end;            // 0x11E  the death routine is over (read by r51d)
    u8 Movie_set;          // 0x11F
    YARARE_INFO hit[10];   // 0x120  extra hit boxes (PS2 64 bytes each)
    CLOTH_INFO cloth1;     // 0x3A0
    CLOTH_INFO cloth2;     // 0x400
    MOTION_INFO Sub;       // 0x460  second motion work (PS2 240 bytes)
    u8 pad_550[0x554 - 0x120 - 10 * sizeof(YARARE_INFO) - 2 * sizeof(CLOTH_INFO) - sizeof(MOTION_INFO)];
    u32 Se_id;             // 0x554
    u8 Se_keep[8];         // 0x558
    u8 Phase_end;          // 0x560  set by the boss (read by r51d)
    u8 Phase_go;           // 0x561  set by r51d
};

#define EM3F_WK(em) ((FREE_EM3F*) (((cEm3f*) (em))->free))

class cEm3f : public cEm {
public:
    u8 free[0xDE0 - 0x3E0];   // 0x3E0  this class's own work (EM3F_WK); PS2 sizeof(cEm3f) from the cEm part 1232
    cEm3f() {}
    virtual ~cEm3f();
    virtual void move();
};

typedef void (*Em3fFunc)(cEm3f*);
typedef void (*PlEm3fFunc)(cPlayer*);

void Em3fInit(cEm* em);

#endif
