#ifndef OBJ41_H
#define OBJ41_H

#include "types.h"
#ifdef RE4_PSP
#include "vec.h"
#include "obj.h"
#include "pendulum.h"

class cEm;
class cEmHit;

// Separate Ways (PSP port): the two tentacle objects of the boss em3f (PS2 cObj41, SLUS 13c358..13df70; the
// enemy itself is the module src/em3f) and the other functions of the PS2 main program that module calls.

// Work of the tentacle, from cObj + 0x328 (PS2: from cObj + 1008). The comments give the PS2 offsets, which
// the port keeps (Tip_pos is padded to the PS2's 16 bytes).
struct FREE_OBJ41 {
    u32 Be_flg;          // 0x00  never used
    cEm* pEm;            // 0x04  the boss
    s32 Parts;           // 0x08  parts of the boss the object hangs on (type 0: 36)
    u32 Rno;             // 0x0C  the boss's routine the motion was set for (MotSetObj41)
    f32 Timer;           // 0x10  frames since MotSetObj41
    f32 Atk_start;       // 0x14  attack window, in Timer frames
    f32 Atk_end;         // 0x18
    u32 Atk_no;          // 0x1C  obj41_atk_tbl row
    Vec Tip_pos;         // 0x20  world position of parts 14 (type 0)
    u32 pad_02C;
    void* Se_mot[4];     // 0x30  timed sounds: the motion they belong to
    f32 Se_frame[4];     // 0x40
    u8 Se_no[4];         // 0x50
    u8 Se_done[4];       // 0x54
    u8 Se_flag[4];       // 0x58  bit0: at the object (else at the boss)
    s16 Se_cnt;          // 0x5C
    u16 pad_05E;
    cEmHit* pHit[5];     // 0x60  hit targets on parts 2, 4, 6, 8, 11 (type 0)
    u8 Mot_set;          // 0x74  the motion was set this frame: do not advance it yet
    u8 Est_on;           // 0x75  MotSetObj41 `flag`: effect 30 every frame until the motion ends
};

// `type` (cModel): 0 the tentacle on the boss's parts, 1 the second model, which follows the boss itself.
class cObj41 : public cObj {
public:
    u8 free[OBJ_WORK_SIZE - 0x328];   // 0x328  FREE_OBJ41

    virtual void move();
};

#define OBJ41_WK(o) ((FREE_OBJ41*) ((cObj41*) (o))->free)

cObj41* SetObj41(cEm* em, u32 no);                       // 13c358  SetObj41__FP3cEmUi
void MotSetObj41(u32 rno, cObj* obj, u32 mot, u8 flag);  // 13caf8  MotSetObj41__FUiP4cObjUiUc
int Obj41CatchCk(cObj41* obj);                           // 13d500  Obj41CatchCk__FP6cObj41
void em3fPlSEReset();                                    // 13dc10  em3fPlSEReset__Fv
int em3fPlSECtrl(u16* tbl);                              // 13dc20  em3fPlSECtrl__FPUs

void Em3fClothSet1(cEm* em, CLOTH_INFO* c);              // 1bca38  Em3fClothSet1__FP3cEmP10CLOTH_INFO
void Em3fClothMove1(cEm* em, CLOTH_INFO* c);             // 1bcb40
void Em3fClothSet2(cEm* em, CLOTH_INFO* c);              // 1bcb60
void Em3fClothMove2(cEm* em, CLOTH_INFO* c);             // 1bcc38
void Em3fClothReset(cEm* em);                            // 1bcc58

#endif
#endif
