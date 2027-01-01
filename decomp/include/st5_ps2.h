#ifndef ST5_PS2_H
#define ST5_PS2_H

// Separate Ways (PSP port): what the PS2's st5_0.rel calls in the PS2 program (SLUS_211.34) and the GameCube code
// does not have. Methods of classes that do not exist here are plain functions (sw_...); the PS2 name is in the comment.
// Until one is written the linker stubs it (build/stubbed.txt).

#include "types.h"
#include <dolphin/mtx.h>
#ifndef ST5_MTXP
#define ST5_MTXP
typedef MtxPtr MtxP;   // some rooms wrote this before including

#endif

class cEm;
class cObj;
class cModel;
class Event;
class cEmWindow;

// cEm4e (PS2 em4e.rel)
void sw_Em4eSetSnipePos(cEm* em, Vec* pos, u32 n);          // SetSnipePos__5cEm4eP6tagVecUi
void sw_Em4eSetDelay(cEm* em, u32 a, u32 b);                // setDelay__5cEm4eUiUi
void sw_Em4eSniperModeStart(cEm* em, Vec* pos);             // SniperModeStart__5cEm4eP6tagVec
void sw_Em4eSniperModeEnd(cEm* em);                         // SniperModeEnd__5cEm4e
void sw_Em4eSetMotionNo(cEm* em, u32 no);                   // setMotionNo__5cEm4eUi
void sw_Em4eSetGatlingSound(cEm* em, int on);               // setGatlingSound__5cEm4ei
void sw_Em4eSetBreak(cEm* em);                              // setBreak__5cEm4e

// cObjBattery, cObjGon (the battleship's guns)
cObj* SetObjBattery(u32 bin, u32 tpl, Vec* pos, Vec* ang, u32 no);   // SetObjBattery__FUiUiP6tagVecT2Ui
cObj* SetObjGon(u32 bin, u32 tpl, Vec* pos, Vec* ang, u32 no);       // SetObjGon__FUiUiP6tagVecT2Ui
MtxPtr sw_ObjBatteryGetBarrelMtx(cObj* obj);                  // getBarrelMtx__11cObjBattery
void sw_ObjBatteryYarareOnOff(cObj* obj, int on);           // yarareOnOff__11cObjBatteryb
void sw_ObjBatterySetBreak(cObj* obj);                      // setBreak__11cObjBattery
void sw_ObjGonSetWork28(cObj* obj, u32 v);                  // PS2 cObjGon +1008+28: nonzero = its motion starts running
void sw_CamStartBattery(MtxPtr mtx, int a, int b);            // startBattery__13CameraControlPA3_fib
void sw_CamEndBattery();                                    // endBattery__13CameraControl

// the hook shot ("wire")
// id, then 8 motions (the 8th goes on the stack on the PS2: the pseudo-C does not show it, read the `sw ..,0(sp)` before the call)
void WireSetMot(int id, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5, u32 m6, u32 m7);   // WireSetMot__F10WireIdEnumUiUiUiUiUiUiUiUi

void WireSetMod(u32 bin, u32 tpl);                          // WireSetMod__FUiUi (Ada's module, pl02)
void WireSetMotInit();                                      // WireSetMotInit__Fv: every wire id gets the motions of id 0
void SceAdaHookShot(void* at_data);                         // SceAdaHookShot__FP11SCE_AT_DATA (task of the type 21 areas)

// scenario
int SceCountEmAliveGanado();                                // SceCountEmAliveGanado__Fv
void SceSetMissionEnd(int chapter, int next);               // SceSetMissionEnd__F10CHAPTER_NOi
void SceAtSetActType(u32 at_no, u8 type);                   // SceAtSetActType__FUiUc
int SceAtCheckEnable(u32 at_no);                            // SceAtCheckEnable__FUi
void SceAtItemEmItemDelete();                               // SceAtItemEmItemDelete__Fv
void FlrAtSetOnOff(u32 no, u8 on);                          // FlrAtSetOnOff__FUiUc
void SndSeStopDoor();                                       // SndSeStopDoor__Fv
void EffSetRoomSeFunc(void (*func)(Vec*), u32 no);          // EffSetRoomSeFunc__FPFP6tagVec_vUi
void MotionPlay(cModel* m);                                 // MotionPlay__FP6cModel

// events
void sw_EvtPosSet(f32 x, f32 y, f32 z, f32 ry);             // EvtPosSet__8EventMgrffff
void sw_EvtDivEvent(int on);                                // DivEvent__8EventMgrb
void sw_EventFlgOnStatus(Event* e, int flag);               // FlgOnStatus__5EventQ25Event13EvtStatusFlag
void sw_EventActBtnInit(Event* e);                          // ActBtnInit__5Event

// player
void sw_PlAdaDressMotReset();                               // adaDressMotReset__7cPlayer (pPL)
void sw_EmWindowSetAtariOff(cEmWindow* w);                  // SetAtariOff__9cEmWindow

// Ada's report, movie browser (room 51f)
void* sw_AdasReportNew();
void sw_AdasReportRead(void* r);                            // read__10AdasReport
void sw_AdasReportRoomInit(void* r, u32 a);                 // room_init__10AdasReportUi
int sw_AdasReportMove(void* r);                             // move__10AdasReport
void sw_AdasReportQuit(void* r);                            // quit__10AdasReport
void sw_AdasReportDump(void* r);                            // dump__10AdasReport
void sw_AdasReportSetNo(void* r, int no);                   // setReportNo__10AdasReporti
void MovieBrowserExec(int no);                              // MovieBrowserExec__Fi
int GetMovieBrowserListNo(int a, int b);                    // GetMovieBrowserListNo__Fii


// mission start card (PS2 class AdaMissionStart, 16 bytes, made with a plain new)
void* sw_AdaMissionStartNew();
void sw_AdaMissionStartDelete(void* p);
void sw_AdaMissionStartRead(void* p);                       // read__15AdaMissionStart
void sw_AdaMissionStartInit(void* p, int chapter);          // init__15AdaMissionStart10CHAPTER_NO
int sw_AdaMissionStartMove(void* p);                        // move__15AdaMissionStart
void sw_AdaMissionStartQuit(void* p);                       // quit__15AdaMissionStart
void sw_AdaMissionStartDump(void* p);                       // dump__15AdaMissionStart

// Ada's result screen (PS2 class IDAdaResult, 8 bytes, made with a plain new; room 51e)
void* sw_IDAdaResultNew();
void sw_IDAdaResultDelete(void* p);
void sw_IDAdaResultInit(void* p, void* data);               // init__11IDAdaResultPUi
int sw_IDAdaResultMove(void* p);                            // move__11IDAdaResult
void sw_IDAdaResultQuit(void* p);                           // quit__11IDAdaResult
void sw_IDAdaResultOmakeInit(void* p, void* data, int second);   // omake_init__11IDAdaResultPUib
int sw_IDAdaResultOmakeMove(void* p);                       // omake_move__11IDAdaResult

// stage 5 common code (st5/st5_com.cpp; PS2 st5_0.rel 1F30, 1FF0)
class cEmWrap;
void EmSetSub(int wrap_no, int list_no, u32 mode, cEmWrap* wrap);        // EmSetSub__F10EM_WRAP_NO10EM_LIST_NOUiP7cEmWrap
int EmFarDelete(int max, int wrap_num, u32 flag, cEmWrap* wrap);         // EmFarDelete__Fi10EM_WRAP_NOUiP7cEmWrap

#endif
