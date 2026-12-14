# Dolphin SDK units

Frontline links a Dolphin SDK build dated **Dec 17 2001** (the only SDK date
string in `Moh2RelGC.elf`). That is between the two public reconstructions this
project uses:

| Source tree | Upstream | SDK | Notes |
| --- | --- | --- | --- |
| `src/dolphin/`, `include/dolphin-sdk/` | Rising Sun's adaptation of [dolsdk2004](https://github.com/doldecomp/dolsdk2004) | 2004 era | Built with `-DSDK_REVISION=1`; `SDK_REVISION=0` did not fix any Frontline difference |
| `src/dolsdk2001/`, `include/dolsdk2001/` | [dolsdk2001](https://github.com/doldecomp/dolsdk2001) | May 22 2001 | Closer to Frontline; unit manifests set `source_root` |

Every accepted SDK unit is built with CodeWarrior **GC 1.2.5n**, `-O4,p
-inline auto`, matching the profile Rising Sun found for its SDK. GC 1.2.5
produces identical sizes but different epilogue scheduling (`mtlr` order), so
size comparisons alone cannot pick the compiler. `AX` and `GXStubs` also
verify with 1.2.5 and are recorded as built. A working profile is not proof of
the original compiler release.

## Local modifications to dolsdk2001

Frontline's Dec 2001 SDK already contains some changes found in later SDKs.
Each change below was required by, and verified against, the original bytes.
Upstream is commit `eb1234c` of dolsdk2001.

| File | Change | Evidence |
| --- | --- | --- |
| `gx/__gx.h` | Struct head `vNumNot`, `bpSentNot`, 16-bit `vNum`/`vLim`; `tevTcEnab` added after `tcsManEnab` (later fields +4) | `dirtyState` at `0x4F4`; `lhz 4`/`lhz 6` loads in `__GXSendFlushPrim` |
| `gx/*.c` (11 files) | `gx->bpSent = x` → `gx->bpSentNot = !x` | Inverted constants stored at `gx+2` |
| `gx/GXGeometry.c`, `gx/GXDisplayList.c` | Flush test on `vNumNot == 0` | Inverted branch in `GXBegin`/`GXCallDisplayList` |
| `gx/GXMisc.c` | `GXSetMisc` maintains `vNumNot`; `GXFlush` writes 8 words | 2004 code, sizes and bytes |
| `gx/GXTransform.c` | Scissor and viewport offset 342 (was 340) | Immediates and `.sdata2` constant `342.0f` |
| `gx/GXPixel.c` | `GXSetFogRangeAdj` centre offset 342 (was 340) | Immediate `center + 342` |
| `dvd/dvdfs.c` | Dec 2001 `OSPanic` line numbers 376, 739, 745 | `OSPanic` line-number immediates |
| `gx/GXFifo.c` | `CPUFifo`/`GPFifo` private and declared first; `__GXFifoInit` clears them | Local symbols and `.sbss` order |
| `ax/AXAlloc.c` | `__AXPushFreeStack` clears `priority` | 2004 code |
| `ax/AXAux.c` | Aux input getters test the callback; the B getter tests `__AXCallbackAuxA` (an SDK bug fixed later) | Relocation to `__AXCallbackAuxA` at `0x8011fd42` |
| `os/OSAlarm.c`, `os/__os.h` | System-time calls throughout; 2004 `OSSetPeriodicAlarm` and `DecrementerExceptionCallback` | Relocations to `__OSGetSystemTime` |
| `card/CARDUnlock.c` | `DoneCallback` returns after each error callback | 2004 code |
| `include/dolphin/card.h` | `CARDControl` gains `cid` and `diskID` (size `0x110`) | `mulli rX, chan, 272` |
| `gx/GXTev.c` | `GXSetTevOrder` updates `tevTcEnab` on the texcoord test (2004 code); replaces the plain ternary | Read-modify-write of `gx+0x4E0` (`lwz 1248`/`andc`/`or`/`stw 1248`) at `0x8012f600`-`0x8012f63c`; function is 476 bytes, not the 416-byte 2001 ternary |
| `os/OSError.c` | `static OSErrorTable[15]` becomes global `__OSErrorTable[16]` (2004 name); Dec 2001 `__OSUnhandledException` adds scheduler disable/enable+reschedule around the handler, an inline `OSGetTime()` TB report, the memory-protection case, the last-interrupt report and `"DSISR = "` spacing | `.bss` object at `0x80316fc0` size 64; only the global `__OSErrorTable` name satisfies BSS ownership. Code at `0x801126e8`: `bl OSDisableScheduler`/`OSEnableScheduler`/`__OSReschedule`, a second `bl OSGetTime` (not a saved local), `cmplwi r0,15` switch bound, `lhz` from `0xCC005030`/`0xCC005020` and `lwz` from `0xCC006014`, `lha -27008(r13)` |
| `os/OSException.h` | `__OS_EXCEPTION_MEMORY_PROTECTION` (15) added | `__OSUnhandledException` switch bound at `cmplwi r0,15` and its memory-protection case |
| `ax/AXCL.c` | Drop `__AXHRTFHistory` and its three writes in the `__AXNextFrame` mode-1 case | No `__AXHRTFHistory` symbol or relocation in the target; the group's `.bss` is only `__AXCommandList` (1536 bytes at `0x8031ac40`) |
| `ax/AXCL.c` | `__AXNextFrame` switch uses the later cases: 0 writes `7` then `+0x546`; 1 and 4 write `0x11` then `+0x5E6` (replaces the 2001 `case 1` HRTF block and the `0/3/4` group) | Dispatcher compares `__AXClMode` with 1 and 4 and branches both to `0x80120078`; stores immediate `7` with `addi 1350` at `0x80120024` and immediate `0x11` with `addi 1510` at `0x80120078` |
| `ax/AXCL.c` | `AXSetMode` drops the `mode == 1` `memset` of the history buffer | `AXSetMode` is 20 bytes (`0x801203a0`) with no `memset` call, matching the 2004 body |
| `ax/AXOut.c` | `__AXOutInit` clears `__AXOutBuffer`/`__AXOutSBuffer` with the inline `BUFFER_MEMSET` loop instead of `memset`, and adds `__AXDebugSteppingMode = 0` | `mtctr 4`/`mtctr 2` eighty-`stw` loops at `0x80120708`/`0x8012086C`; `__AXDebugSteppingMode` `.sbss` object at `0x8034F25C` with `stw` at `0x80120704`. The 2001 `memset` body is 180 bytes, not 832 |
| `ax/AXOut.c` | `__AXOutNewFrame` drops `old = OSEnableInterrupts()`/`OSRestoreInterrupts(old)` and copies `__AXLocalProfile` with an explicit byte loop instead of `memcpy` (the loop form is inferred from the bytes) | `bl __AXServiceCallbackStack` at `0x80120420` with no `OSEnableInterrupts`, and no `OSRestoreInterrupts` before the epilogue at `0x80120524`; `li r0,7`/`mtctr` plus eight `lbz`/`stb` per iteration at `0x801204CC`-`0x80120520`; `memcpy` remains an external call in accepted 2001 units |
| `ax/AXOut.c` | `__AXOutAiCallback` clears `__AXOutDspReady` before calling `__AXOutNewFrame` (2004 order) using `if`/`else` instead of the 2001 early `return` | `stw r0, __AXOutDspReady` at `0x80120570` precedes `bl __AXOutNewFrame` at `0x80120578`; both branches continue to the shared epilogue |
| `os/OS.c` | Dec 2001 revision: `ClearArena` (268 bytes) without the 2004 `__OSSavedRegionStart/End`; `OSInit` keeps the 2004 sequence but drops the seven perf-counter calls and the trailing `DVDInit`/`DVDInquiryAsync` block, adds `OSInitAlarm`, `BI2DebugFlagHolder`, `__OSInIPL`, `__OSStartTime` and inlines `DisableWriteGatherPipe`; `OSDefaultExceptionHandler` is global, not `static` | `ClearArena` at `0x801102e4` (loads `0x812FDFF0`/`0x812FDFEC`); `OSInit` at `0x801103f0`-`0x8011073c` (`bl 0x80110b54` `OSInitAlarm`, `__OSGetSystemTime`, `PPCMfhid2`/`PPCMthid2`, `__OSInitMemoryProtection`); `OSDefaultExceptionHandler` (`0x80110ab4`) is a global symbol, and with `__OSPSInit` (`0x80110b08`) it closes the file; `.data` strings `Revision: 49`, `Dec 17 2001`, `18:46:45` at `0x8018c778` |
| `os/OSRtc.c` | `UnlockSram` clamps `sram->flags` to two bits before the checksum reset (`if (2u < (sram->flags & 3)) sram->flags &= ~3;`), the 2004 fix without the 2004 `Scb.offset <= 0x14` GBS reset | Original `UnlockSram` at `0x80115258` is 776 bytes (the 2001 body builds 752); `0x80115280`: `lbz r3,19(r31)`/`clrlwi r0,r3,30`/`cmplwi r0,2`/`ble 0x80115298`/`clrrwi r0,r3,2`/`stb r0,19(r31)` (flags at `sram+19`) |
| `os/OSRtc.c` | Add public `OSGetWirelessID`/`OSSetWirelessID` from the 2004 bodies (May 2001 keeps them only as `static GetWirelessID`/`SetWirelessID` in `pad/Pad.c`) | Original global functions `OSGetWirelessID` at `0x80115800` (132 bytes) and `OSSetWirelessID` at `0x80115884` (172 bytes), absent from the 2001 tree; the 2004 bodies compile byte-identical with 2001 types |
| `os/OSFont.c` | `GetFontCode` adds the SJIS range bounds (`> 0x889E && <= 0x9872`, `>= 0x8140 && < 0x879E`), rejects adjusted trail indices `>= 188`, and drops the redundant `else return 0` | 2001 body compiles to 264 bytes, the original symbol is 308; `unit_diff` shows `cmplwi r0,39026`/`cmplwi r0,34718`, a second `cmpwi r3,188` after each `j--`, and no second `li r3,0` path at `0x801128e8` |
| `os/OSFont.c` | `OSLoadFont` gains the SJIS image-table fixup: build `u16 imageT[4] = {0x2ABE, 0x003D, 0x003D, 0x003D}`, call `GetFontCode(0x54)`, then per row `y=4..7` store `imageT[y-4]` and `DCStoreRange(src, 2)` | 2001 body compiles to 236 bytes, the original symbol is 576; original `0x80112d48`-`0x80112eb0` loads `imageT` from `.sdata2` (`lwz -24840(r2)`/`-24836(r2)`), and ends the loop with `li r4,2` / `bl 0x801118b4` (`DCStoreRange`) |
| `os/OSFont.c` | `OSGetFontWidth` guards the width store with `if (width)` | 2001 body compiles to 264 bytes, the original symbol is 272; original `0x801135a8` tests `cmplwi r31,0` / `beq` before `bl GetFontCode` |
| `ax/AXVPB.c` | `__AXMixCycles` indices 5-7 and 13-15 take the Dec 2001 values, not the May 2001 ones | `.data` at `0x8018e200`: words 5-7 are `0x116C 0x116C 0x1A22` (2001 `0xE74 0xE74 0x1432`) and 13-15 are `0x1D2E 0x1D2E 0x2BC5` (2001 `0x183D 0x183D 0x21E3`) |
| `ax/AXVPB.c` | `__AXServiceVPB` zeros the 16-word ITD buffer through `pvpb->itdBuffer` (word stores), and feeds the current address back on the non-loop path (the `else` after the `COPYADDR` test) | Original `lwz r8,308(r3)` (`pvpb->itdBuffer`) plus sixteen `stw` in the `COPYITD` case where 2001 stores sixteen `sth` through `dst`; two `lhz`/`sth` at offsets `122`/`124` in the outer `else` |
| `ax/AXVPB.c` | `__AXVPBInit` uses the 2004 inline `BUFFER_MEMSET` word clears (word counts `0xC00`/`0x400`/`0x1F80`, i.e. `sizeof(...)/4`) and sets `pvpb->priority = 1`; the next-pointer needs `sizeof(AXPB)` | `li r0,384`/`mtctr` at `0x801218a8`, `li r0,896` before the 9-`stw` `AXVPB` loop, `stw r0,12(r27)`; original is 512 bytes, the 2001 `memset` body is 384 |
| `gx/GXInit.c` | Dec 2001 splits the single 2001 `GXInit` into `GXInit` (`0x7C8` bytes: FIFO/register setup plus the texture-region and perf-counter setup) and the global `__GXInitGX` (`0x884` bytes: render-state setup). The four `GXInitTexCacheRegion`/`GXInitTlutRegion` loops stay in `GXInit` instead of moving with the state setup | `__GXInitGX` at `0x80129DD8` size `0x884`; `bl __GXSetTmemConfig` (`0x80129DB8`) then `bl __GXInitGX` (`0x80129DBC`) end `GXInit`; the region-loop calls at `0x80129C24`/`0x80129C88`/`0x80129CD4`/`0x80129D20` lie inside `GXInit` |
| `gx/GXInit.c` | `GXInit` clears the added `gx->tevTcEnab`; `__GXInitGX` gains the `for (i = GX_VA_POS; i <= GX_LIGHT_ARRAY; i++) GXSetArray(i, gx, 0)` loop, the `VI_EURGB60` case (`GXEurgb60Hz480IntDf`) and the ending `GXSetGPMetric(GX_PERF0_NONE, GX_PERF1_NONE)`/`GXClearGPMetric()` | `stw r31,0x4E0(gx)` at `0x80129664`; `li r30,9`/`cmplwi r30,0x18`/`bl GXSetArray` at `0x80129F84`-`0x80129FAC`; `cmpwi r3,5`/`GXEurgb60Hz480IntDf` at `0x80129E24`/`0x80129E50`; `GXSetGPMetric(0x23,0x16)` at `0x8012A634` and `bl GXClearGPMetric` at `0x8012A640` |
| `gx/GXInit.c` | `GXInit` adds the perf-counter block and `__GXSetTmemConfig(0)` (the 2004 revision passes `2`); `EnableWriteGatherPipe`/`DisableWriteGatherPipe` are `inline`, so the Mfhid2/Mtwpar/Mthid2 sequence appears in `GXInit`; a retained (unused) `GXRenderModeObj *rmode` local reproduces the original `0x48` stack frame (the body is otherwise instruction-identical without it) | `GX_SET_CP_REG(3,0)` (`sth r12,6(__cpReg)`) at `0x80129D44`; `addi gx+0x4EC`/perfSel writes at `0x80129D50`-`0x80129DB4`; `li r3,0` then `bl __GXSetTmemConfig` at `0x80129D80`/`0x80129DB8`; `bl PPCMfhid2` at `0x801296A8`; original `stwu r1,-0x48`/`stmw r26,0x30(r1)` vs `-0x40`/`0x28` without the local |
| `gx/GXInit.c` | Local `GX_SET_CP_REG` macro plus `__GXInitGX`/`__GXSetTmemConfig` prototypes and a `GXEurgb60Hz480IntDf` declaration, which the 2001 headers omit | Relocations to `__GXSetTmemConfig` at `0x80129DB8` and to `GXEurgb60Hz480IntDf` at `0x80129E50`; `__GXInitGX` symbol at `0x80129DD8` |
| `gx/GXFrameBuf.c` | Add the later `GXGetYScaleFactor` and its `static __GXGetNumXfbLines` from the 2004 tree; `GXSetDispCopyYScale` returns `__GXGetNumXfbLines(ht, iScale)` | `GXGetYScaleFactor` at `0x8012c9c0` (568 bytes); `GXSetDispCopyYScale` at `0x8012cbf8` is 212 bytes with the line-count helper inlined; no `__GXGetNumXfbLines` symbol |
| `gx/GXFrameBuf.c` | Add `GXEurgb60Hz480IntDf` after `GXPal524IntAa`, written like `GXNtsc480IntDf` with `viTVmode` 20. Its place among the stripped render modes, and any other EURGB60 modes the Dec 2001 file defined, are unknown | Global `GXEurgb60Hz480IntDf` at `0x801901d4` (60 bytes) follows `GXPal528IntDf`; its bytes equal `GXNtsc480IntDf`'s except the first word, `0x14`. Only the four `*IntDf` modes are kept (`stripped_objects`) |
| `gx/GXPerf.c` | `GXSetGPMetric` uses the 2004 case order (`GX_PERF0_CLOCKS` first, `GX_PERF1_TC_MISS` before `GX_PERF1_CLOCKS`) and the 2004 `0x2300xxxx` TRIANGLES register values | `GXSetGPMetric` at `0x80130684` is 2,200 bytes; it loads `lis 0x2301` 15 times and never `0x2304` (the 2001 `0x2303xxxx` values); jump tables `@242` (92 bytes) and `@241` (144) at `.data:0x801902b8` |
| `dsp/dsp.c` | `__DSP_first_task`, `__DSP_last_task`, `__DSP_curr_task` and `__DSP_tmp_task` are `extern`: Dec 2001 defines them in `dsp_task.c`, as the 2004 tree does. `BUILD_DATE`/`BUILD_TIME` are `Dec 17 2001`/`18:25:00` | dsp.c's `.sbss` is only `__DSP_init_flag` (`0x8034f2a8`, 4 bytes); the four globals lie at `0x8034f2b8`-`0x8034f2c4` inside the verified `dsp_task` unit, compiled from the unmodified 2004 file. `.data` at `0x8018fc80` holds `Dec 17 2001` and `18:25:00` |
| `gx/GXAttr.c` | `SETVCDATTR`'s `GX_VA_NRM`/`GX_VA_NBT` cases set both normal flags in each branch (2004 form) | `0x8012b1e4`: `cmpwi r4,0`/`beq`, then `stb` of 1 to `hasNrms` (`1052`), 0 to `hasBiNrms` (`1053`) and `stw` of `nrmType`; the else branch stores 0 to `hasNrms`. `GXSetVtxDesc` at `0x8012b08c` is 864 bytes. The dead jump tables of the discarded `*v`/`GXGetVtxDesc` functions are `stripped_objects` |
| `gx/GXTexture.c` | `GXInitTexObj` picks the mipmap min filter by format (`0xA0` for formats 8/9/10, else `0xC0`); `__GXSetSUTexRegs` also tests `gx->tevTcEnab & (1 << i)`. Both are the 2004 code | `GXInitTexObj` at `0x8012da0c` is 628 bytes (2001 builds 596); `__GXSetSUTexRegs` at `0x8012e408` is 380 bytes (2001 builds 364); both compare byte-identical |
| `os/__start.c` | Add `__check_pad3` (from the 2004 file) and its call after `OSInit` when the device-code test passes; `Pad3Button` is a 2001-style absolute variable at `0x800030E4` | File-local `__check_pad3` at `0x80007100` (64 bytes) in the `__start.c` record; `__start` at `0x80007140` is 276 bytes and tests `lhz 0(0x800030E6)` before `bl __check_pad3` (2001 builds 240). The 2004 file's BBA debug code is absent |

## Local modifications to the 2004 tree

Other units are verified from `src/dolphin/` (the 2004 adaptation).
`mtx44.c`, `dsp_task.c` and `mtx.c` need no change; `mtx.c` and `OSMemory.c` were imported
from upstream at the pinned commit, because the local copies lacked them. The files below keep behaviour that the 2004 source
later changed (the `card` units, `pad/Padclamp.c`'s Dec 2001 `PADClampRegion`,
`exi/EXIUart.c`), so they are edited against the original bytes.

| File | Change | Evidence |
| --- | --- | --- |
| `card/CARDCheck.c` | `VerifyID` tests `encode` before the serial checks, using `OSGetFontEncode` | Check order in the original; relocation to `OSGetFontEncode` |
| `card/CARDFormat.c` | Format progress stays at the mount-step offset (`formatStep` = `mountStep`); `OSGetFontEncode` | Relocation to `OSGetFontEncode`; shared progress field |
| `card/CARDWrite.c` | `__CARDAccess` instead of `__CARDIsWritable` | Relocation to `__CARDAccess` |
| `card/CARDRead.c` | `CARDReadAsync` uses `__CARDAccess` and the `CARD_RESULT_NOPERM`/`__CARDIsPublic` test instead of `__CARDIsReadable` | Relocations to `__CARDAccess`/`__CARDIsPublic`; original `CARDReadAsync` is 328 bytes, `__CARDIsReadable` compiles to 324 |
| `card/CARDStat.c` | `CARDGetStatus` keeps the pre-2004 `__CARDAccess` + `__CARDIsPublic` fallback (instead of `__CARDIsReadable`); `CARDSetStatusAsync` uses `__CARDAccess` instead of `__CARDIsWritable` | Relocations to `__CARDAccess` at `0x80128f54` and `0x801290c4`, to `__CARDIsPublic` at `0x80128f68` |
| `pad/Padclamp.c`, `include/dolphin-sdk/dolphin/pad.h` | `PADClampRegion` drops the unused `radStick`/`radSubstick` (8 bytes); `ClampRegion` is non-const (`.sdata`); `ClampTrigger` takes only the trigger and reads `ClampRegion` itself | Region at `.sdata:0x8034e4c0` size 8; original PADClamp loads `-29856(r13)` and `1(r29)`, and reloads `minTrigger` after the store. The `ClampTrigger` signature is inferred from that inlined code; the function itself is dead-stripped |
| `exi/EXIUart.c` | `WriteUARTN` does not disable/restore interrupts (2004's `OSDisableInterrupts`/`OSRestoreInterrupts` calls removed) | Original `WriteUARTN` at `0x80145d68` is 512 bytes with no relocation to either function; the 2004 source builds 540 bytes |
| `card/CARDMount.c` | `CARDProbeEx` and `DoMount` inline the Dec 2001 ID test instead of calling `IsCard`; `DoMount` keeps the size/`sectorSize`/`cBlock` checks after assigning `cid` and `size`. `IsCard` and `__CARDDisable` are unreferenced and dead-stripped | No `IsCard`/`__CARDDisable` symbol in the target. The test `(id == 0x80000004 && __CARDVendorID != 0xFFFF) || !((id & 0xFFFF0000) || (id & 3))` appears inlined at `0x80126848`-`0x80126974` (`CARDProbeEx`) and `0x80126944`-`0x80126a74` (`DoMount`); the `cmpwi` switch 4/8/16/32/64/128 at `0x80126a90`-`0x80126adc`, `sectorSize == 0` at `0x80126b04` and `cBlock < 8` at `0x80126b2c`. `CARDProbe` (56 bytes) and `CARDUnmount` (172 bytes) are neighbours the source already covers |
| `card/CARDMount.c` | `__CARDMountCallback`'s `CARD_RESULT_UNLOCKED` case calls `DoMount` directly; the 2004 `EXILock`/`__CARDUnlockedHandler` block is removed | Original `CARD_RESULT_UNLOCKED` path at `0x80126f18` is 16 bytes with no relocation to `EXILock`/`__CARDUnlockedHandler`; the function is 264 bytes, the 2004 source builds 312 |
| `dvd/dvdlow.c` | `__DVDInterruptHandler` cancels `AlarmForTimeout` once at entry, before the `LastCommandWasRead` block, instead of inside `if (cause)` | `addi r3,r30,104`/`bl OSCancelAlarm` at `0x80116ebc` precede the `LastCommandWasRead` load at `0x80116ec4`; the Dec 2001 `if (cause)` block at `0x80116f5c` only stores `ResetOccurred = FALSE` and `__DIRegs[0]`. Original is 756 bytes, the unmodified 2004 source builds 736 |
| `dvd/dvdlow.c` | `DVDLowClearCallback` drops the 2004 `WaitingCoverClose = FALSE` (2001 body) | Original `DVDLowClearCallback` at `0x80117c4c` is 24 bytes; the 2004 source builds 28 |
| `card/CARDBios.c` | No `__CARDVersion` string/pointer; `CARDInit` does not call `OSRegisterVersion` | Target `.data` at `0x8018fdf8` is 16 bytes with no `__CARDVersion` object and no relocation to `OSRegisterVersion`; with the version string and call the 2004 source builds a 172-byte `CARDInit` and 88 bytes of `.data` |
| `card/CARDBios.c` | `CARDInit` does not assign `__CARDEncode = OSGetFontEncode()` | No relocation to `OSGetFontEncode` in the target; the store has to go for `CARDInit` at `0x801238f0` to reach its 156 bytes |
| `si/SIBios.c` | `SIInit` drops `OSRegisterVersion(__SIVersion)` and the `__SIVersion` definition | Original `SIInit` at `0x8014683c` is 164 bytes; the 2004 body with `OSRegisterVersion` compiles to 180. The unit's `.data` (`0x80190dd0`, size `0xD0`) begins with `Si` and contains no version string, and the unit has no relocation to `OSRegisterVersion` |
| `exi/EXIBios.c` | `EXISync` tests only `__OSGetDIConfig`, `exi->immLen == 4`, `__EXIRegs[chan*5] & 0x70` and `__EXIRegs[chan*5+4] == 0x01010000` (2004's `OSGetConsoleType` term, the `0x05070000`/`0x04220001` compares and the `__OSDeviceCode == 0x8200` test removed) | Original `EXISync` at `0x80144938` is 520 bytes, not 588; its condition at `0x80144ab0`-`0x80144b28` has one `addis r0,r3,-257` (`0x01010000`) compare after the mask test, with no `bl OSGetConsoleType` and no `lhz` of `__OSDeviceCode` |
| `exi/EXIBios.c` | `EXTIntrruptHandler` masks `0x700000U >> (chan * 3)` and clears `__EXIRegs[chan * 5]` (2004 uses `0x500000U` and omits the clear) | Original `EXTIntrruptHandler` at `0x80145590` is 200 bytes: `lis r3,112` (`0x700000`) at `0x801455b8` and `mulli r0,r30,20; lis r4,-13312; stwx` clearing `__EXIRegs` at `0x801455c0` |
| `exi/EXIBios.c` | `EXIInit` drops the 2004 busy-wait and the `__OSInIPL`/`EXIProbeReset`/`__OSEnableBarnacle`/`OSRegisterVersion` sequence; after the eight handler registrations it calls `EXIProbeReset()` under `if (OSGetConsoleType() & 0x10000000)`, and the call is inlined | Original `EXIInit` at `0x80145658` is 276 bytes; it ends with `bl OSGetConsoleType`/`rlwinm. r0,r3,0,3,3` guarding inlined `__gUnknown800030C0`/`idTime` clears and two `bl __EXIProbe`, and has no relocation to `__OSInIPL`, `__OSEnableBarnacle` or `OSRegisterVersion` |
| `exi/EXIBios.c` | `EXIGetID` drops the `IDSerialPort1` early return and the `OSDisableInterrupts`/`OSRestoreInterrupts` pair around `EXILock` (the inlined `__EXIAttach` disables and restores interrupts itself) | Original `EXIGetID` at `0x8014597c` is 892 bytes; its prologue branches straight to the `chan < 2 && dev == 0` test with no `IDSerialPort1` load, and no `bl OSDisableInterrupts` precedes `bl EXILock` at `0x80145abc` |
| `exi/EXIBios.c` | `EXIDetach` masks `0x700000U >> (chan * 3)` (2004 uses `0x500000U`) | Original `EXIDetach` at `0x80144fb8` is 188 bytes with `lis r3,112` (`0x700000`) at `0x80145018` |
| `exi/EXIBios.c` | `CompleteTransfer`, `__EXIAttach` and `EXIProbeReset` are inlined in Frontline's build, and `EXISelectSD`, `EXIGetType` and `EXIGetTypeString` are absent | No original symbols for any of the six (the manifest's `discarded_functions`); the `__EXIAttach` body appears inline in `EXIGetID` at `0x80145a00`-`0x80145a78`, and the `EXIProbeReset` body in `EXIInit` at `0x80145730`-`0x80145754`. The out-of-line `EXIProbeReset` is dead-stripped |
| `vi/vi.c` | `timing[10]` → `timing[8]`; `getTiming` drops `case 24`/`case 26` | `getTiming` at `0x8011b038` is 144 bytes; its jump table dispatches `0..21` and the last case body returns `timing[7]` (`addi r3,r5,266`), with `timing` at `0x8018df38` (stride 38, 8 entries) |
| `vi/vi.c` | `__VIRetraceHandler` uses the short `inter & (4\|8)` branch (`OSSetCurrentContext(context); return;`), no `PositionCallback` call | Handler at `0x8011adcc` is 552 bytes; at `0x8011ae7c` it branches straight to `OSSetCurrentContext` with no `__VIGetCurrentPosition`/callback block |
| `vi/vi.c` | `__VIInit` tests `mode != VI_TVMODE_NTSC_PROG && mode != 3` (no `&& mode != 26`) | `0x8011b28c`: `cmpwi r29,2` / `cmpwi r29,3`, two branches to the progressive path, no `26` compare |
| `vi/vi.c` | `VIInit` drops the `IsInitialized` early return, `OSRegisterVersion`/`__VIVersion`, the `0xCC` `tvInBootrom`/EURGB60 fix-up, `NextBufAddr`/`CurrBufAddr`; sets `encoderType` (not `IsInitialized`) | `VIInit` at `0x8011b2c0` is 1144 bytes; `stw r0,-26704(r13)` with `r0=1` is `encoderType`, read by `VIConfigure` at `0x8011bf64`; no `0xCC` read and no `OSRegisterVersion` relocation |
| `vi/vi.c` | `VIConfigure` drops the `tvInBootrom` switch/`OSPanic`, tests `HorVer.tv == 4 \|\| == 5` (no `== 6`) and `viTVmode == 2 \|\| == 3` (no `== 26`) | `0x8011bc00` is 1948 bytes; `tv` assignment at `0x8011bce0`/`0x8011bce8`, `tv` field test at `0x8011c02c`, clksel test at `0x8011c078` |
| `vi/vi.c` | `VIFlush` drops `NextBufAddr = HorVer.bufAddr;` | `0x8011c39c` is 284 bytes and ends with `flushFlag = 1` then `OSRestoreInterrupts`; no store to `-26656` |
| `vi/vi.c` | `VIGetNextField` calls `getCurrentFieldEvenOdd()` and applies `^ 1` after `OSRestoreInterrupts`; `getCurrentHalfLine` reads `__VIRegs[22]`/`[23]` itself instead of calling `GetCurrentDisplayPosition` | `0x8011c608` is 168 bytes with the half-line loop inlined and `xori r3,r31,1` after the restore; `getCurrentFieldEvenOdd` at `0x8011c5a0` is 104 bytes with the loop inlined |
| `vi/vi.c` | `VIGetTvFormat` omits `case 6` | `0x8011c748` is 124 bytes; the comparison tree handles `0..5` and sends `6` to the default |
| `vi/vi.c` | `setVerticalRegs` tests `equ >= 10` (2001 form), not `regs[54] & 1` | `0x8011ba60` is 416 bytes; `clrlwi r0,r5,24` / `cmplwi r0,10` at `0x8011ba6c` compares the `equ` argument |
| `vi/vi.c` | Drops `VIGetNextFrameBuffer`, `VIGetCurrentFrameBuffer`, `__VIEnableRawPositionInterrupt`, `__VIDisableRawPositionInterrupt` and the `PositionCallback`/`NextBufAddr`/`CurrBufAddr`/`IsInitialized` statics | The original `.sbss` layout ends at `CurrTvMode` (`-26660`), `FBSet` (`-26656`), `message` (`-26652`); there is no `.sbss` object for those statics, and no relocation to the functions |
| `pad/Pad.c` | Drop `__PADVersion` and its `OSRegisterVersion` call | `OSRegisterVersion` exists neither in the target nor in the 2001 tree. The dead `Initialized`, `CmdTypeAndStatus` and `OnReset`'s `recalibrated` stay in the source and are declared `stripped_objects`; `ResetFunctionInfo`'s `.data` is a stripped section |
| `dvd/dvd.c` | Dec 2001 globals: `tmpBuffer`/`currID`/`bootInfo`, no `BB2`/`CurrDiskID`/`IDShouldBe`, and no optional-command or DMA/imm-command tables or their 2004-only accessors | `.bss` `tmpBuffer` 128 at `0x80317b40`, `DummyCommandBlock` 48, `ResetAlarm` 40; `.sbss` `currID` at `0x8034f0a4`; no `BB2`/`CurrDiskID`/`IDShouldBe`/`checkOptionalCommand`/`IsDmaCommand`/`IsImmCommandWithResult` symbols. The unused `CancelAllSyncComplete`/`ResetCount` and the `DVDChangeDiskAsync` company-name message stay and are `stripped_objects` |
| `dvd/dvd.c` | `DVDInit` keeps the 2001 boot-magic reports and adds `OSInitAlarm`/`__DVDInitWA`; no `OSRegisterVersion` | `bl 0x80110b54` `OSInitAlarm` at `0x80118470`, `bl 0x80116e54` `__DVDInitWA` at `0x80118484`; four `.data` reports (21/10/25/9 bytes) and no `__DVDVersion` |
| `dvd/dvd.c` | `stateReadingFST` reads FST length/position from `tmpBuffer[2]`/`tmpBuffer[1]`; `cbForStateReadingFST` drops `__DVDFSInit`; `stateCheckID2` reads into `tmpBuffer` | `lwz r4,8(r5)`/`lwz r5,4(r5)` with `r5 = 0x80317b40`; no `__DVDFSInit` relocation in the callback; `DVDLowRead(&tmpBuffer, 0x20, 0x420, ...)` at `0x80118e64` |
| `dvd/dvd.c` | `cbForStateError` drops `__DVDPrintFatalMessage`; `stateTimeout` inlines its body (156 bytes) | No relocation to `__DVDPrintFatalMessage`; error finalization inlined at `0x801186c0` |
| `dvd/dvd.c` | `stateCheckID` uses `memcmp` (0x1C then 0x20) against `executing->id`/`currID` instead of `DVDCompareDiskID` | `bl memcmp` at `0x80118d84`/`0x80118dec` with `li r5,28`; function is 228 bytes |
| `dvd/dvd.c` | `stateReady` keeps the 2001 `ResumeFromHere` cases 1/2/3/7/4/6/5; `stateBusy` drops the 2004 zero-length read and optional-command default; `cbForStateBusy` tests the DMA/imm commands directly | 8-entry jump table `@293` at `0x8018ddb4`; `stateBusy` is 704 bytes with `cmplwi r0,15` ending at the epilogue; direct `CurrCommand == 1/4/5/14` and `== 9/10/11/12` compares |
| `dvd/dvd.c` | `DVDCancelAsync` and `DVDCheckDisk` drop later-2004 additions | `DVDCancelAsync` has no `executing = &DummyCommandBlock` in the cover/motor case (624 bytes); `DVDCheckDisk` has no `ResumeFromHere` test in the END/PAUSING case (228 bytes) |
| `ar/ar.c` | Drop `__ARVersion` and its `OSRegisterVersion` call | `ARInit` at `0x8011e7d4` is 188 bytes; the 2004 body with the call is 196 |
| `ar/ar.c` | Dec 2001 `__ARChecksize`: the 2004 preamble (wait for the controller, fixed 16 MB internal size, `__AR_ExpansionSize`) without the 2004 ARAM save/restore buffers; five dummy writes, then one test write and read, then the expansion probes, each read followed by `PPCSync` and no invalidate. The mode bits keep the 2004 spellings (`ARAM_mode \|= 0 << 1`, `4 << 1`, ...), which the final register write's code depends on. Reconstructed from the disassembly | `__ARChecksize` at `0x8011e910` is 2,324 bytes with a 312-byte frame (three 63-byte pads; 2004 builds 6,132, 2001 3,788); inlined `__ARWriteDMA`/`__ARReadDMA` with the 2004 `__ARClearInterrupt` sequence (`li -137`/`ori 32`); stores to `__AR_InternalSize` (`-26544(r13)`) and `__AR_ExpansionSize` (`-26540`) |
| `os/OSInterrupt.c` | Restore `OSDisableInterrupts`, `OSEnableInterrupts`, `OSRestoreInterrupts` and the `static` `ExternalInterruptHandler` (`asm`, copied from dolsdk2001), which the local copy had left out | Functions at `0x801135cc` (20 bytes), `0x801135e0` (20), `0x801135f4` (36), and file-local `ExternalInterruptHandler` at `0x80113de8` (76) in the `OSInterrupt.c` record; `__RAS_OSDisableInterrupts_begin`/`_end` labels at `0x801135cc`/`0x801135dc` |
| `os/OSSync.c` | Restore the `static asm` `SystemCallVector` from dolsdk2001, which the local copy had left out | File-local `SystemCallVector` at `0x80115930` (32 bytes) in the `OSSync.c` record, bracketed by `__OSSystemCallVectorStart`/`End` |
| `card/CARDStatEx.c` | Frontline's intermediate revision: `__CARDAccess(card, ent)` (two arguments) with the `CARD_RESULT_NOPERM` → `__CARDIsPublic` fallback instead of `__CARDIsReadable`/`__CARDIsWritable`, and no permission-dependent `memset`s in `__CARDSetStatusExAsync` | `__CARDGetStatusEx` at `0x801291dc` and `__CARDSetStatusExAsync` at `0x80129298` (784 bytes) |
| `card/CARDNet.c` | Replace `CARDSetAttributesAsync` with Frontline's older revision (no permission checks: it only reads the status, sets the permission byte and writes it back); `CARDSetAttributes` inlines it | `CARDSetAttributes` at `0x801294ec` (132 bytes) in the `CARDNet.c` record, the only linked function of the file |
| `card/CARDOpen.c` | Frontline's intermediate revision: `__CARDAccess(card, ent)` reads `card->diskID` directly, `__CARDIsPublic` returns instead of `__CARDIsWritable`/`__CARDIsReadable`, and `CARDFastOpen` uses the `CARD_RESULT_NOPERM` → `__CARDIsPublic` fallback. The unit is compiled with `-char signed`: `__CARDCompareFileName` compares sign-extended characters (`extsb`) in the original, and no source change was invented to get that | All 8 functions from `__CARDCompareFileName` at `0x80127a50` to `__CARDIsOpened` (1,460 bytes) |
| `os/OSCache.c` | Restore the cache `asm` functions from dolsdk2001 (`DCEnable` through `LCDisable`), which the local copy had left out; the ones Frontline does not link are discarded | `DCEnable`, `DCInvalidateRange`, `DCFlushRange`, `DCStoreRange`, `DCFlushRangeNoSync`, `DCStoreRangeNoSync`, `ICInvalidateRange`, `ICFlashInvalidate`, `ICEnable`, `LCDisable` at `0x8011183c`-`0x801119cc` (400 bytes) in the `OSCache.c` record |
| `base/PPCArch.c` (dolsdk2001) | Declare `PPCMtdec` and `PPCHalt` `__declspec(weak)`, as the Pikmin 2 and Mario Kart: Double Dash!! decompilations do | Both are weak symbols in the target (`0x80110188`, `0x80110198`); the other 10 linked functions of the 112-byte `PPCArch.c` record are global |
| `os/OSTime.c` (dolsdk2001) | Add `__OSTimeToSystemTime` after `__OSGetSystemTime` (missing from the 2001 source; the body follows the later SDK, with the 2001 file's literal `0x800030D8` system-time address) | `__OSTimeToSystemTime` at `0x80116ac4` (88 bytes) in the `OSTime.c` record |
| `os/OS.c` (dolsdk2001) | Add `__OSGetDIConfig` at the end (`(u8)__DIRegs[9]`; absent from the 2001 source) | `__OSGetDIConfig` at `0x80110b40` (20 bytes) in the `OS.c` record |
| `gx/GXTexture.c` (dolsdk2001) | Add `__GXSetTmemConfig` at the end: Frontline's revision has two configurations (`case 1` and the default) rather than the later three; register values from the later SDK | `__GXSetTmemConfig` at `0x8012e584` (576 bytes) in the `GXTexture.c` record; the manifest's hand-kept `.data` entry (`stripped_objects`) is unchanged |
| `os/OSMemory.c` | `__OSErrorTable` is `extern`. `__OSInitMemoryProtection` selects `Config24MB`/`Config48MB` right after disabling interrupts, before the MEM register setup, and its 24 MB test sets `__MEMRegs[20]` without `DCInvalidateRange` | `__OSErrorTable` belongs to `OSError.c`; `__OSInitMemoryProtection` at `0x80114210` is 288 bytes (upstream builds 280) with the `RealMode` calls before `sth` to `__MEMRegs[16]`, and no `DCInvalidateRange` relocation |

## Porting workflow

```sh
python3 tools/port_unit.py <id> <source> --like <manifest-or-template> [--original-file X.c] [--compiler 1.2.5n]
# add "<id>.json" to config/GMFE69/project.json, then:
python3 tools/reconstruct.py
python3 tools/unit_diff.py <id>        # if verification reports differing bytes
```

`port_unit.py` compiles the source and drafts a manifest by pairing each
compiled relocation with the original relocation at the same offset. This is
possible because Frontline preserves `.rela.*`. It fixes every section address
and external without guesswork. The draft earns nothing until `reconstruct.py`
verifies the complete image. `--like` copies compiler settings and provenance
from an existing manifest (a Rising Sun manifest, or a template with
`source_root` and `upstream` for dolsdk2001).

## CodeWarrior linker behavior

The original was linked by the MW linker, unlike Rising Sun's ProDG link:

- **Dead stripping of functions.** Functions absent from the original are compiled
  and discarded (`strip_unused`, `discarded_functions`), as in Rising Sun.
- **Dead stripping of data.** MW also removes unreferenced data. A compiler
  section that only discarded code references is declared in
  `stripped_sections`. SN's linker has no `/DISCARD/`, so those sections are
  parked at `0x10000000 + n * 0x100000`, outside main memory, and never enter the
  rebuilt image. `verify_unit` checks they are parked; retained code that used
  them would fail the byte comparison.
- **Trimmed data.** When MW removed unused objects at the start or end of a data
  section, the manifest section names the kept slice (`linked_offset`,
  `linked_size`). The whole compiled section is linked at the shifted base, only
  the kept bytes are compared and credited, the trimmed part must hold whole
  compiler objects, and retained code may not refer into it.
- **Stripped objects.** For unused objects inside a section, the manifest
  section lists them in `stripped_objects` (C names; MW's numbered function
  statics match by identifier, and anonymous literals by their `@N` label).
  `tools/data_strip.py` moves each one, with its trailing padding, after the
  section's other bytes in a copy of the object (`input.o`; `compiled.o` stays
  the hashed compiler output). The trimmed-tail rules then apply. A listed name
  may not exist in the target, and retained code may not refer to it.
  The kept objects close up but keep their alignment, as MW's linker left a
  hole where it dropped a 4-byte constant in front of an 8-aligned double: an
  object's alignment is the largest power of two, up to the section's, that
  divides both its size and its compiled offset. The hole is zeros; when it
  makes the section longer, the rewritten section grows and the manifest's
  `linked_size` is the grown size (`port_unit.py` drafts it).
  `port_unit.py` drafts the exception records of code a unit drops (discarded
  statics, weak and file duplicates) as stripped objects, or trims them at a
  section's ends: an object whose first word points at dropped code (its
  `extabindex` entry) and the numbered objects it reaches (its `extab` record)
  belong to that code, so they are never kept for pointing at a kept
  destructor or for matching the size of a numbered record at the placed
  address.
  Use it instead of `linked_offset` for leading objects too when the shifted
  base would break the section's alignment; SN then pads the start (`dsp_task`
  `.sbss`, `GXTexture` `.data`).
- **Linker-stripped classes.** MW's linker could remove a class whole (its
  functions, virtual table and type record) while its type-name string
  survived in the file's pooled string block, which retained code addresses
  by offset (`Screen.cpp`'s `CScreenFrameMode` and `CScreenFieldModePAL`).
  The source then keeps minimal stubs of such classes (empty bodies, attested
  by those names) so that the block holds the names in their places, and the
  unit lists the stubs in `linker_stripped`: `functions` (which must also be
  `discarded_functions`) and `objects` (virtual tables and type records), by
  their compiled names. Each name must be exactly one compiled function or data
  object, or the build fails; none may exist in the target. `data_strip.py`
  removes, object by object, the listed objects, each listed function's
  exception records (the `extabindex` entry that points at it and the `extab`
  entry that entry names) and each listed type record's base list (the
  anonymous object its second word points at); the type-name strings stay.
  It moves them after their sections' kept bytes like stripped objects, and
  fails if one would land inside a section's kept slice. The trimmed-tail
  checks then apply, and SN's unused-code stripping drops the functions.
  `port_unit.py --linker-stripped NAME` (functions and objects alike)
  applies the same move before matching and drafts the list; a moved record
  is never kept for matching the size of a numbered record that follows the
  unit in the original. The list also takes an unreferenced weak template
  instance that the original linker removed and the compiler emitted between
  kept functions (`compartment.cpp`'s `dwi::fast_vec<int>` destructor after
  `CCompartment::HandleExplosion`): its exception records move out of the
  middle of `extab` and `extabindex`.
- **Small data at 4 mod 8.** MWCC gives `.sdata`, `.sbss`, `.sdata2` and
  `.rodata` 8-byte alignment, but MW's linker placed some of these input
  sections at addresses that are 4 mod 8 (`smixfx` `.sbss` at `0x8034f4d4`).
  SN's linker would pad the start or round the size up. A manifest section then
  sets `input_alignment: 4`; `data_strip.py` lowers only that section header's
  alignment from 8 to 4 in `input.o`. `validate_units` accepts the field only on
  a data section whose linked base is 4 mod 8, so it cannot hide a misplaced
  section, and the bytes are compared with the original as usual.
  `port_unit.py` adds the field when a placement needs it.
- **Odd-address static guards.** A function-static object's one-byte guard
  (`init$2454`) is its own `.sbss` object, and MW's linker packed these at odd
  addresses (`player.cpp`'s at `0x8034eb17`). A zero-initialized `.sbss` or
  `.bss` section may therefore set `input_alignment` to 2 or 1, when its base
  needs exactly that and every object in it has a size that allows it (the
  largest power of two dividing each object's size, up to 8, is the object's
  natural alignment). Code that refers to the guards is compared byte for byte
  as usual.
- **Leading filler.** The compiler lays out a file's `.bss` objects one after
  another, so where an object lands depends on the file's earlier data. A
  fragment without that data can place its objects at different relative
  offsets. For example, `player.cpp`'s `standingAxis` sits 0x18 after its
  destructor record, but only 0x10 after it in a fragment, because the record
  follows `fadeOut` at 8 mod 16. A unit may then set `leading_filler: N`.
  `compile_sdk` passes the compiler a generated `-prefix` file that declares
  `static char __leading_filler[N];`, the compiled section's first object.
  The source stays untouched. The `.bss` section trims exactly that object
  (`linked_offset: N`), so the filler is never compared or credited.
  Validation accepts only the smallest filler over 8 bytes (smaller objects
  go to `.sbss`) that gives the base the original's phase modulo the compiled
  section alignment. The address must not already be aligned, the trimmed
  bytes must lie in the original section, and the original file must have
  `.bss` objects before the fragment. Pass `--leading-filler N` to
  `port_unit.py`.
- **Weak duplicates.** MW's linker keeps the first definition of a weak
  function and drops later copies. When a unit compiles a weak function whose
  original copy came from an earlier file (such as a template's inline
  destructor), the unit lists it in `weak_duplicates` and in `externals` at the
  retained copy's address. `data_strip.py` renames the compiled copy to
  `<name>$duplicate` and points every relocation to it at a new undefined
  symbol of the original name, so the unit calls the retained copy and SN's
  unused-code stripping drops the duplicate. `validate_units` requires
  stripping and exactly one weak original function of that name;
  `validate_object` treats the duplicate like a discarded function. The
  duplicate's exception records, between kept ones, are `stripped_objects`.
  A weak data object, such as the virtual table of a class with no key
  function (all its virtuals inline), is handled the same way: the copy is
  renamed, references go to the original object (`validate_units` requires
  one weak original object or function of that name), and a compiler data
  section that holds only such copies is a stripped section. Its bytes are
  never placed, compared or counted.
  `port_unit.py --weak-duplicate NAME` drafts all of this.
  A dropped weak table's type record (`__RTTI__...`) is file-local, so it is
  neither a weak nor a file duplicate: its name exists only as other files'
  locals. `port_unit.py` drops every compiled type record whose name only
  other files' records hold (and its base list) and drafts them as
  `stripped_objects`; such records pin nothing (`player`'s `BSGO_Basic`,
  `CFaderControl`, `CFadeOut` and `dwi::IVisitor<ISceneNode>` records in
  `.sdata`).
- **Zero-filled duplicates.** MW's linker sometimes kept a dropped duplicate
  in place as zeros of its size instead of closing up (`compartment.cpp`'s
  `.data` holds 0x128 zero bytes at `0x80183b04`, `ISceneNode`'s and
  `IVolume`'s weak tables). Such an object, a weak or file duplicate of the
  unit in a placed data section, is listed in
  `config/GMFE69/zero_fills.json` (unit, section, object, size and
  `compiled_sha256`, the SHA-256 of its compiled bytes and the relocations in
  it, `data_strip.zero_fill_fingerprint`). `data_strip.py` checks that the
  compiled object is exactly that output, or the build fails, then makes its
  bytes zeros and points its relocations at a new absolute symbol
  `__zero_fill` at 0, so the linked bytes stay zeros and the table keeps no
  function alive. The object must lie in the section's kept bytes, and the
  zeros are compared with the original like every other byte; `compiled.o`
  stays the hashed compiler output and the report lists each unit's entries.
  `port_unit.py --zero-fill NAME` (with `--weak-duplicate NAME`) keeps the
  object in place when it drafts and prints the entry.
- **File duplicates.** A fragment may compile a function of its own source
  file that another fragment places: a static helper it inlines (and calls out
  of line at the deepest inline level of a recursion), or a global function of
  the file that a recursive inline reaches, or a data object such as a
  class's file-local RTTI record. The unit lists it in
  `file_duplicates` and in `externals` at the original copy's address; it is
  renamed and redirected exactly like a weak duplicate, whatever its binding.
  `validate_units` requires stripping and exactly one original function or
  object of that name in the unit's file record (or one global), outside the unit's own
  code. `port_unit.py --file-duplicate NAME` drafts it. Nothing requires
  another unit to place that copy yet: a unit may compile a real function of
  its file only to get the file's table or `.data` order right (its draft body,
  dropped as a file duplicate) while the original copy stays unmatched and
  earns no credit (decision (ch), `compartment.cpp`'s row 4).
- **Weak locals.** CW emits a member-template instance (such as a `list<T>`
  range constructor) weak, while the original linker kept a file-local copy.
  `port_unit.py` matches a compiled weak function with no global original to
  the file record's local copy of that name and lists it in `weak_locals`;
  the build accepts the weak compiled binding for those names only, where the
  original has no global of that name. Bytes are compared as usual.
- **Pooled constants and strings.** MW collects a file's `@N` floats, doubles
  and string literals into shared `.sdata2`, `.rodata` or `.data` pools. A
  fragment compiles only its own entries, so its pool section cannot sit at one
  original address. The unit lists such sections in `pooled_sections` and each
  compiler object that retained code refers to in `pool_references` (compiled
  section, offset and size, and the original address). `data_strip.py` points
  every retained reference at a new undefined symbol `__pool_<address>`, which
  the link script pins there (an `.sdata2` anchor for small-data references),
  and the compiled section is parked like a stripped one. The build requires
  each listed object to equal the original bytes at its address and to hold no
  relocations; a retained reference to an unlisted pooled object fails. Code is
  still compiled and compared byte for byte, and pool bytes earn no credit.
  `port_unit.py --pool .sdata2` drafts it from the original relocations. It
  does not help when code reaches several entries through one pool base plus
  immediate offsets (`PlayGalleryMovie`'s strings): those offsets need the
  whole original pool layout.
  A unit that compiles most of a file's pool (a whole-file merge) may place
  one run of its own objects and keep pool references for the rest: the
  section is then an ordinary placed section whose kept slice is the run
  (`linked_offset`, `size`), and its pool references must lie outside that
  slice (a section with `stripped_objects` takes none). `port_unit.py --pool
  .rodata --pool-run .rodata` drafts the longest run of whole objects that
  equal the original at the base a pool reference gives, that no other unit
  places or pool-references, and whose own references agree with the base
  (`bsbifunc`'s 540 bytes at `0x8016e9e0`).
- **Relocations in removed bytes.** Relocations located in stripped sections,
  trimmed slices or stripped objects are pointed at their own section before
  linking. Otherwise SN keeps a discarded function alive through dead data, such
  as `GXPerf`'s jump tables or `Pad`'s `ResetFunctionInfo` (SN rejects
  `R_PPC_NONE`).
- **Weak definitions.** Frontline has weak globals (for example `PPCHalt`,
  `__start`). External resolution treats them like globals.
- **Declaration-only symbols.** `__declspec(section ".init")` declarations in
  `__os.h` make MW emit unreferenced undefined symbols (`__init_data`, …). In
  Frontline some exist only as `static` functions of `__start.c`. A name in
  `undefined_in_discarded_code` may exist in the target only as another source
  file's private symbol, or as a file-local function the unit itself defines;
  relocations to such a name must use the local definition.
- **Code in `.init`.** A unit may cover `.init` as well as, or instead of,
  `.text` (`__start.c`, `__mem.c`, `__ppc_eabi_init.cpp`). Each code section
  must be tiled exactly by original functions, and discarded functions may sit
  anywhere in it.
- **Assembly labels.** An assembly source file (`targsupp.s`, `__exception.s`,
  `gc_idct.asm`) left only size-0 `NOTYPE` labels in the original, so its code
  has no sized function symbol. A unit compiles it as CodeWarrior `asm`
  functions, each named after the label at its start, with `entry` statements
  for the labels inside it, and lists each in `label_functions` (name, address,
  size, binding). The size is the compiled function's; the original only
  bounds it. `validate_units` requires exactly one original size-0 `NOTYPE`
  label of that name, address and binding in a code section (a local one in the
  unit's file record), no sized original function or object of that name, no
  sized original symbol inside the extent, and the code section tiled by
  `functions` and `label_functions` together. `verify_unit` requires every
  original label inside the extent at its address in the linked unit, and
  every global label the compiled function defines (up to its end) to be an
  original global label at the same address. Local branch labels (`entry
  static`, as `gc_idct`'s second pass) may be extra. The bytes are compared as
  usual, and label functions count as matched code (progress, code map).
  `port_unit.py` drafts the list when a compiled function's original symbol
  is such a label.

`src/game/ShellMenu_block.h` is a layout device for the ShellMenu units whose
code reaches `ShellMenu.cpp`'s constant block as base + immediate offset. That
block holds strings whose users the original linker removed, so no surviving
function can recreate its layout. The header copies the block's strings and
tables from the original into a function with no logic (`ShellMenuBlockStrings`)
and named constants. Each unit discards the function, so it never reaches the
image and earns no credit; the shape is not recovered source. `PlayBriefingMovie`
and `PlayCreditsSlideShow` copy their tables from those constants where the
original probably declared local arrays; the generated code is identical.

## Comparing revisions

Every Dolphin SDK function is now accepted. These notes apply if a unit is revisited:

- SDK files can differ from both reconstructions in some functions. Comparing each
  function's size against the 2001 and 2004 builds shows where to start. `CARDCheck`,
  `CARDFormat`, `CARDWrite` and `Pad` were resolved from the 2004 source that way.
- Compiled code that calls a different function than the original is reported by
  `port_unit.py` (for example `OSGetTime` vs `__OSGetSystemTime`).

# Testing drafts in the Dolphin emulator

`research/tools/dolphin_boot.py` boots a linked image (`research/tools/link_drafts.py`) in
the Dolphin emulator from WSL and checks that drafted code plays like the original
(docs/PortReadiness.md, step 1). Run one Dolphin at a time, and check `free -m` first. A run
of 300 seconds reaches about update 13,000, well onto the beach in Mission 1.

Dolphin's GDB stub (in use since 2026-11-17) gives breakpoints, stacks and write
watchpoints. Set `[General] GDBPort` (e.g. 2345) in Dolphin.ini, start the run, then attach
with `research/tools/dolphin/gdbpeek.ps1 -Port 2345 -Log LOG -Pattern REGEX -Out OUT
[-Watch HEXADDR] [-MaxHits N] [-Timeout SECS]`: it lets the game run until a line of the
Dolphin log matches, stops the CPU and writes the registers and the stack's back chain to
OUT; with `-Watch` it also logs each write to that word (pc, lr, value, chain). The Windows
firewall blocks WSL from the stub's port, so the client runs on the Windows side, from
PowerShell or through `powershell.exe -File` from WSL. The game runs about 10x slower under
the stub. Restore the GDBPort setting afterwards: `dolphin_boot.py` runs fail to start while
the stub waits for a client. Its first use is in research/notes/pure-link.md.

## Input

`research/tools/input_script.py` reads one small script format and writes it out in one of
two forms. The commands are `at`, `wait`, `press`, `hold`, `stick`, `cstick`, `trigger` and
`trace`; its docstring describes them.

- **A probe** (`SCRIPT.txt OUT.cpp`). `research/probes/input_probe.cpp` replaces the pad
  driver's `iPAD_update` and plays the script one step per game update. Times are pad
  updates, so two images replay the script identically whatever their speed. Use this
  form to compare drafts.
- **A Dolphin input movie** (`SCRIPT.txt OUT.dtm`) in Dolphin's DTM format. The movie is a
  256-byte header (game `GMFE69`, controller port 1, memory card in slot A, `bSaveConfig`
  off so Dolphin keeps the harness's settings) followed by 8 bytes per poll of controller
  1 (buttons with `is_connected` set, triggers, and sticks centred on 128). `dolphin_boot.py
  run --movie M.dtm` plays it with `Dolphin.exe -m`. A movie needs no change to the image,
  so it also plays the untouched original. Its times are controller polls, which are
  emulated time and not game updates. While a movie plays, Dolphin reads the disc at the
  real drive's speed, so the intro and loading take longer than in probe runs: the main
  menu appears after about 180 s. To keep the trace, link `input_script.py --real-pad
  OUT.cpp` (the original `iPAD_update` plus the trace). `input_script.py --show M.dtm` prints
  a movie.

Keep stick values within -72..72, a real pad's range. The device manager (`devicemgr.cpp`)
scales them by 1.76 into a byte, so larger values wrap round and turn the wrong way: 127
forward barely moved the player. Default controls found on the beach in Mission 1:

| Input | Action |
| --- | --- |
| R | fire (clip 8 to 7) |
| X | jump |
| D-pad up and down | cycle weapons (14 is the M1 Garand, 6 the Colt) |
| main stick | move |
| C stick | look |

Routes are in `research/probes/scripts/` (probe form) and `research/movies/` (movie form).
`m1_opening.txt` goes from boot to Mission 1. On the beach it walks, turns, fires twice,
jumps, strafes, cycles weapons four times, fires, then advances while firing.

Further routes (dol2) are in `research/movies/` in probe form: `route_menu.txt` (boot, the
title, down the main menu into the Mission Log screens and back with B) and
`route_M_S.txt` for levels 1_2, 2_1, 3_1, 4_1, 5_1 and 6_1. A level route takes the shell
presses of `m1_opening.txt`, and `research/probes/levels/level_M_S.cpp` replaces
`CShellMenu::Get_currentMission` and `Get_currentStage` so that both first store the
route's mission and stage: the new game then loads that level, and every reader of the two
members agrees. Keep the level probe in the control. After the shell come the first
minutes of play from update 3300 (`level_play.txt`): walk, turn, fire, jump, strafe, cycle
weapons and fire or throw each, look up and down, press B, Y, L, Z and A, then advance
while firing. The player has control from about update 2,800.

More routes (dol3): `route_4_2.txt` and `route_5_4.txt` as above;
`route_quit_1_2.txt`, which after the play presses D-pad right (a hint, `DisplayHint`) and
aborts the mission from the pause menu: START, right to QUIT, A, and since "Abort
Mission?" starts on NO, left and A (the selected item is drawn grey, the others white).
The abort ends the level through `SetFinishedLevelData` and the shell saves, then the game
restarts the ELF, so the probe's update count starts again from 0 and the route replays,
now with the first pass's memory-card save. `route_carry_1_3.txt` uses
`research/probes/levels/level_1_3_carry.cpp`, which also records level 1_2 as won (full
health, 20 rounds in every ammunition slot), so 1_3 starts with the carried ammunition
(`CPlayerObject::Init` -> `CPlayerWeaponObject::AddAmo`; the HUD shows 7/14 for the Colt
instead of 1/0). To find which levels can reach a script built-in, extract the level
archives with `research/tools/gcdisc.py` (from the work directory's `patched.iso`, into
`scratch/`) and run `research/tools/bs_find.py DIR --calls NAME` (classes whose code calls
it) or `--uses CLASS` (`M_S_p.bpd` and `levelfile.lfc` name the placed objects).

## Comparison

Every probe build also links `research/probes/clock_probe.cpp`, which removes CPU timing
from the game's state:

- `CScreen::Wait` holds each frame to exactly three vertical retraces (20 updates a second)
  and returns 3 instead of the number that passed. The game scales every update by that number. With the real
  count, a draft that runs faster or slower than the original changes the game's state
  (the 11-09 "drift"). Holding the frame also keeps updates in step with emulated time,
  which paces the audio streams and movies that scripts wait on. Without the hold, the
  landing craft set off one update later in an image whose code ran faster. A frame that
  overruns its budget is logged as `SLIP n vsyncs`. With two retraces the beach slipped
  366 times; with three, only loading screens slip.
- `MathFunSRandom` seeds with a constant. `InitCORE` passes `OSGetTick()`, which depends on
  how long the code before it took.
- Every 30th frame it logs `FRAME n hash h`, an FNV-1a hash of the finished frame in the
  external frame buffer. `prepare` turns off "Store XFB Copies to Texture Only"
  (`GFX.ini [Hacks] XFBToTextureEnable = False`) so that the frame is in main memory.

Images compared frame by frame also link `research/probes/arena_probe.cpp`, which ends the
game's main heap at 0x82000000. The work directory runs with 64 MB of MEM1 (the drafts'
code segment takes heap; with 24 MB Mission 1 runs out), and the main heap then reaches
0x827fce00, with the shell fonts near its top. A TLUT load ignores the upper address bits on
a GameCube, and Dolphin masks the same way (`addr & 0x01FFFFFF`), so a palette above 32 MB is
read 32 MB lower, from ordinary heap that differs between images. Without the cap, the
original and the pure-source image draw the menu's button help text differently and every
menu frame hash differs (2026-11-17). A 32 MB console doesn't work instead: `mallocinit`
keeps 24 MB of any arena over 24 MB out of the heap, and the game hangs at boot.

Every 30 updates the input probe logs a `TRACE` line: pad state, player position, yaw,
pitch, state flags, weapon, the HUD's clip and reserve counts, and a hash of the player
object's first 0x800 bytes.

The control is the same ELF with every patched function restored to its original first
instruction (`dolphin_boot.py control`). It has the same memory layout and the same probes,
but runs the original code.

- `dolphin_boot.py diff TEST.log CONTROL.log` names the first differing TRACE or FRAME line.
- `bisect --reference CONTROL.log [--skip N] [--lines M]` halves the set of patched
  functions until it finds the draft that changes those lines.
- `link_drafts.py --coverage` enters every draft through a stub that logs `COVER name` on
  its first call.
- `dolphin_boot.py prove --route NAME TEST.log CONTROL.log` marks as proven every draft that
  ran inside the identical part of the trace. The mark goes in the `proven` column of
  `research/drafts/status.tsv` as `route@` plus the start of the draft file's SHA-1. A
  draft that already has a mark keeps it (the route that first proved it).
  `check_draft.py --all` keeps a mark only while the draft file is unchanged.

`prepare` also turns the speed limit off (`EmulationSpeed = 0`). Emulated time doesn't
depend on it, and a 240-second run reaches about update 20,000. `run` empties the memory
card folder before each run, because a save left by one run changes the next.

### Results (2026-11-13)

- **Determinism.** The same image gives identical lines on every run: in probe mode, and
  with a movie (953 lines, including the intro movies).
- **Mission 1 route.** With every draft except `CParticleSystem::RenderSystem`, the
  visible state and every in-level frame match the original for 20,000 updates. 48 drafts
  are marked proven.
- **Stale stack.** Some original code reads stack memory it never wrote. A draft whose
  frame size differs from the original's can therefore change the game even when its code
  is right. Calling the original `RenderSystem` 16 bytes deeper changes the player object
  at update 8,070. `SweepAllExtents` caused exactly that difference and was given back its
  32-byte frame. That is why `prove` uses `--no-hash`: the player-object hash also covers
  such fields. One shell frame (1530) differs only when drafts from both halves are active
  (bisect: interaction).
- **`RenderSystem`: a register clobber, fixed (dol2).** Captured per call (below), the
  draft's commands matched the original's byte for byte except each particle's height.
  The compiler had kept `spawnRange.y` in f19 across `CMatrix::Multiply`, and
  `Multiply` calls the hand-written paired-single `PSMultMatrix`, which uses f0-f19 and
  saves none of them. f14-f31 are callee-saved, so the compiler's choice was legal; the
  original callers just never keep anything in f14-f19 across that call. Spelling
  `spawnRange.y` instead of `spawnRange[1]` moves the value back to memory, and the
  first 6,000 calls on the Mission 1 route then match the original byte for byte.
  `research/tools/fprclob.py` checks every draft for this: 118 original functions reach
  `PSMultMatrix` without saving f14-f19 themselves, and no other draft keeps a value in
  those registers across a call to one of them.
- **More routes (dol2).** With every draft but `RenderSystem` (proven by its commands
  instead), the menu route and the six level routes replay identically to their controls
  from boot to the end of the shorter run (2,167 to 4,663 compared lines each, no player
  hash), except shell frame 1530 (below). 29 more drafts are proven: the 17 boot and shell
  drafts and the fixed `__sinit_compartment_cpp` (route_menu), 6 in 1_2 (path streams,
  `UpdateTargetPosition`, `DoTargetCheck`, `ChooseCoverPointByType`) and 5 in 2_1 (the
  buddy drafts). 79 of the 100 drafts are now proven; the other 21 (20,680 bytes) never ran
  on any route: multiplayer, cover-point walking, level end, debug and a few others.
- **`__sinit_compartment_cpp`: a crash, fixed (dol2).** Level 2_1 crashed after the first
  grenade (a call through a null pointer in `CScene::Update`); bisect named the static
  initializer of compartment.cpp. Its view declared `SPR_BEGIN` and `SPR_END` as arrays,
  but they are pointer variables in `.sdata`, so the scratch stack (`g_SPRStack`) started
  at the variables themselves and its users overwrote `.sdata`. Declared as `void*`, the
  route matches the original. `check_draft.py` can't see this (both forms name the same
  symbol); `research/tools/addrval.py` now compares, per global, whether the original and
  the draft take its address or access its memory, and finds no other case.
- **Frame 1530 is a movie frame.** Frames 1410 to 1680 are the intro movies, which play in
  step with the audio stream. With every draft linked, frame 1530 differs on every route
  and nothing else in the shell does (dol1's bisect: no single draft). Movie frames change
  with stream timing alone: the original with a busy-wait added to `STREAM_kill` changes
  movie frame 210 and nothing else. `diff`, `prove` and `bisect` take
  `--ignore-frames 1530` for this, and the boot drafts are proven with it.
- **Frames depend on CPU timing.** With the fixed `RenderSystem`, 25 in-level frame hashes
  out of 150 still differ, and the same happens with no draft at all: the original
  with a busy-wait after each particle system changes 101 frames, starting before the
  first extra frame slip, while the traces stay identical. The GPU reads some memory while the
  CPU is still changing it, so where a draft runs at a different speed in the drawing
  path, its frames can differ while its logic is right. For such a draft, compare its
  command output instead (below). Overwriting the stack after each call also changes
  the original's frames, which is the same timing effect.
- **More routes (dol3).** Nine of the 21 drafts that had never run are proven, with no
  draft bug found: `route_quit_1_2` (`DisplayHint`, `SetFinishedLevelData`, and the
  cover-point walk `BIFunc_AIStartCoverPointWalkToStored`, `CCoverPoint::FlagAsOccupied` and
  `GetPeekLocation`, which a guard does in 1_2's second pass), `route_4_2`
  (`BIFunc_MechFollowPath`, `CreateRootHierObject`: 4_2 places a `starthierobjoninitialize`
  object), `route_5_4` (`CreateDumpObject`) and `route_carry_1_3` (`AddAmo`). 88 of the 100
  drafts are proven. In 5_4 one in-level frame (5850) differs and nothing else: bisect
  finds no single draft (interaction), the timing effect above, so 5_4 is proven with
  `--ignore-frames 1530,5850`. A 13-level sweep (every non-multiplayer level with
  `level_play.txt`) and ten more minutes of moving and firing in 5_4, 1_4 and 2_2 reached
  none of the other twelve:
  - multiplayer, left for last: `InitMultiplayer`, `DrawFragCount`,
    `BIFunc_MPAddPlayerHealth`;
  - unreachable in the game: `YUV_WriteRow` (only `GCSW_VD`, the software movie driver,
    calls it, and `OPTION_PARSING_PLAYER`'s flag that selects it is only ever cleared; landed
    byte-exact 2026-12-07, 2db43553, so it no longer needs a route),
    `RCMP_SYSTEM`'s destructor (registered for destruction at exit, which never happens)
    and `TRKSuppAccessFile` (the MetroTRK debugger's file request);
  - not reached yet: `CCoverPoint::CheckLineCollision` (only from
    `GetClosestUsableCoverPoint` when an AI stores its closest cover point against a target
    and a point in range provides cover), `BIFunc_PlayerScreenFlash` (5_1's blueprint
    pick-ups, 6_2's bunker explosion), `CShellMenu::ResetShell` (shell message 340; its senders are
    in `MissionLog.SCR`, not `master_main.scr`, see below), `CCDBVolBox::TestCollision(CTriangle)` (virtual only),
    `SNDtimeremaining` (sound events with a time output, `PATHX_statusall`) and
    `SFILTER_unpackxalf` (looped XA ADPCM voices, format 10 with a loop start). All six are run by probes now (dol4, next item).
- **Probe routes (dol4).** The six non-multiplayer drafts that no route had run are now run
  by probes, kept identically in the control, on the existing routes. Each test matches its
  control to the end of the shorter run (`diff --no-hash --ignore-frames 1530`), and the
  probes' own log lines (the values the drafts returned) match too. No draft bug was found;
  94 of the 100 drafts are proven. `research/tools/probe_hooks.py PROBE.cpp HOOKS.txt` adds
  per-update hooks to a probe written by `input_script.py` (the hook files are
  `research/movies/hooks_*.txt`); the hooks live in `iPAD_update`, so the control keeps
  them. The tested images were built while the tool grew, so the earlier ones lack the
  later hooks; the current tool adds them disabled.
  - `CShellMenu::ResetShell` (`route_reset_shell`): `m1_opening.txt` with
    `research/probes/shell_reset_probe.cpp` (keep `ResLoadScreen__FUsUs` and
    `UISRegisterMessageFnc`). The probe logs every shell screen load (`SCREEN 0 id`) and
    every shell message (`UISMSG n`), and sends message 340 once, when the Mission Log
    screen first asks for its records (message 140). The game's own sender is the Mission
    Log menu's third item (docs/ShellScripts.md). The routes' presses never reached it
    (`research/probes/uis_event_probe.cpp` logs the studio events: START 0, D-pad up 2, down
    3, left 4, right 5, B 6, A 7, Y 8, X 9, Z 11, main stick up and down 17); the folder's
    item events (2, 3) did nothing on the first screen, so the probe stands in. The new game
    then plays as usual into Mission 1 (12,900 updates compared).
  - `BIFunc_PlayerScreenFlash` (`route_flash_5_1`): `route_5_1.txt` with
    `hooks_flash_5_1.txt`: at updates 3400 and 4500 the hook calls the built-in with the
    arguments of 5_1's blueprint triggers (black, 13) and of 6_2's bunker explosion (grey,
    15), with `g_iCurrentBIFIndex` set to its entry as the script machine does. Moving the
    player to a blueprint doesn't work: 5_1 loads its compartments as the player advances,
    and a player written to the trigger's position (80.3, 50.7, 4.9) stands in the void,
    with no floor. (In `M_S_p.bpd` a placed object's position follows its name: three
    little-endian floats and 1.0 at +0x30 after the name's 4-byte-aligned end.) The
    blueprint trigger needs the player inside it (event 44), then message 86 while facing it
    (`GetObjInfo` 35, the XY dot product of the player's forward and the direction to the
    trigger, above 0.82).
  - `SNDtimeremaining` (`route_sndtr_1_2`): `route_1_2.txt` with `hooks_sndtr_1_2.txt`:
    every 30 updates from 3000 to 7000 the hook asks it about every active voice (`sndgs` +
    0x1d4: 128-byte voice records, the handle at +0, active at +0x5d; the count is the short
    at `sndgs` + 0x170) and logs the answers: 687 calls, -7 (no key playing) and times up
    to 382 hundredths. In the game only `PATHX_statusall` (a dialogue path played from a
    bank, flag +0xe) and `SNDAEMSI_updateplayerbank` (an AEMS bank player whose module has a
    time output) call it.
  - `SFILTER_unpackxalf` (`route_xalf_1_2`): `hooks_xalf_1_2.txt`: at update 3400 the
    hook runs `SFILTER_unpackxalfinit` and then the unpacker on a fixed synthetic EA-XA
    sample (40 blocks of 15 bytes, loop from sample 300 to 1119) for 24 calls of 256
    samples, logging each call's count, position and an output hash; the loop wraps six
    times. The mixer uses this filter only for an in-memory voice of format 10 (EA-XA) with
    a loop start (`MIX_playinit`: format 10 selects entries 6..8 of `sndmix`'s unpacker
    table at +0x18, the in-memory looped one at +0x34).
  - `CCoverPoint::CheckLineCollision` (`route_storecp_1_2`): no level script calls the
    built-in `AIStoreBestCoverPoint` (`bs_find.py --calls`), the only caller of
    `CAIObject::StoreClosestCoverPoint` and so of `GetClosestUsableCoverPoint` with a walk
    mode. `research/probes/storecp_probe.cpp` replaces `BIFunc_AIChooseCoverPoint` (keep
    it in the control) with its source plus a `StoreClosestCoverPoint` call for the same
    AI first, logged as `STORECP index` (1,314 calls in 1_2, none found a usable point).
  - `CCDBVolBox::TestCollision(const CTriangle&)` (`route_boxtri_1_2`): unreachable in
    the game. The triangle slot of the volume vtables (+0x40) is called only by
    `CCSGVolume::TestCollision(const CTriangle&)`, which is itself reached only through
    that slot; the collision database tests its triangles through `CCDBTriangle`'s own
    functions (`TestCollisionWithTriGroups`), and `g_theCollisionTable`
    (src/game/clsn_table.cpp) pairs scene-node collision types, not volume
    shapes, so no pair dispatches to it. `hooks_boxtri_1_2.txt` calls it on 5,000 random
    boxes (some axis-aligned) and triangles (some degenerate) at update 3400: 3,637
    separated, 60 touching, 1,303 overlapping, the same sequence as the original.
- **Re-proving changed drafts (reprove).** A changed draft loses its mark, and `prove`
  skips any draft that still has one, so run `check_draft.py --all` (drops the stale
  marks) before marking. Link the same way as the first proof (every draft but
  `RenderSystem`, `--coverage`, the route's probes), run test and control, and mark only
  the drafts whose marks went stale, with `check_draft.py --prove ROUTE NAMES`, under the
  route that first proved each: the level routes also run most of the Mission 1 drafts,
  so `prove` on them would rename those marks. On 11-13 the 22 drafts changed by the loop
  were re-proven this way: `m1_opening` (13, `--skip 1560`, 1,436 lines including every
  in-level frame), `route_menu` (4, 3,365 lines), `route_1_2` (1, 4,137 lines) and
  `route_2_1` (4, 3,043 lines), all `--no-hash --ignore-frames 1530`, each identical to
  its control to the end of the shorter run. 91 of the 96 drafts are proven. Later on 11-13 the four drafts split2 reordered
  (`PATHI_eventstart`, `PATHI_seeknextnode`, `_AnimTranDoTransition`,
  `CCDBVolBox::TestCollision(CTriangle)`) were re-proven the same way: `m1_opening` (1,394
  lines from 1560), `route_1_2` (4,231) and `route_boxtri_1_2` (`route_1_2.txt` with
  `probe_hooks.py` and `hooks_boxtri_1_2.txt`, 4,271 lines, the 51 BOXTRI lines identical
  too: 3,637/60/1,303, hash 883d3a59). 91 of the 96 drafts are proven again.
  On 11-16 `PATHI_eventstart` (its node view renamed `PATHFINDNODE` after that proof, code
  unchanged) was proven again on `route_1_2` (4,351 lines identical, 67 drafts entered); every
  one of the 91 marks matches its draft file.
- **Route coverage (rA, 2026-12-05).** 27 levels are on the disc: 19 single-player (missions
  1-6) and 8 multiplayer (7_1..7_8). Images now also link `research/probes/arena_probe.cpp`.
  `research/tools/stale_marks.py` lists the drafts whose mark is missing or names an older file
  (the matching runs since 11-24 changed 20 drafts without re-proving them).
  - Re-proof on `m1_opening`: identical to its control (`--no-hash --ignore-frames 1530`) for
    1,464 trace lines, boot to update 21,930. 11 drafts marked again under `m1_opening`, the
    route that first proved them: `BSFileReadClass`, `DMClusterSkelTraverseHeirarchy`,
    `DMMorphBlendDisplayLists`, `CreateDestructable`, `random`, `iSNDrandom`,
    `_unpack_skel_frame`, `_AnimTranDoTransition`, `GetClosestWaypointByType`,
    `PROFILE_UPDATE`, `GetExtents`. 31 of the 43 drafts are proven.
  - New level routes (as `route_4_2.txt`: the shell presses, a level probe, `level_play.txt`;
    240 s runs): `route_1_4` identical to its control including every frame hash, 2,542 lines
    to update 38,190.
- **Route coverage, run 2 (rA2, 2026-12-06).** `input_script.py` gained `pads N`
  (`research/probes/input_probe.cpp` `PADS`; default 1, unchanged probes).
  - Re-proof (rA's images, built with the current draft files; rA2 marked them): `m1_opening`
    (to update 23,010: `aim_cb`, `UpdateBoundingBox`, `CCompartment::DrawNode`), `route_menu`
    (70,530: `SNDVOICEI_alloc`), `route_1_2` (65,790: the `CPathNodeList` constructor),
    `route_5_4` (34,200, both runs to the end: `CreateDumpObject`), `route_reset_shell` (21,090:
    `ResetShell`); all identical to their controls (`--no-hash --ignore-frames 1530,5850`) to the
    end of the shorter run, each draft marked under the route that first proved it.
    `CStaticMesh::DrawNode` (also run by `m1_opening`) is exact source since 84513bf4.
  - More level routes, each identical to its control including every frame hash to the end of
    the shorter run: `route_2_2` (to update 40,050), `route_2_3` (44,970), `route_3_2` (22,320),
    `route_3_3` (28,140), `route_4_3` (59,760), `route_6_2` (38,550, both runs to the end, player
    hash included), `route_5_2` (77,490) and `route_5_3` (49,140). In 5_2 and 5_3 one
    player-object hash differs (updates 35,160 and 20,220) and the next one agrees again, the
    stale-stack effect above, so those two are `--no-hash` proofs.
  - Multiplayer: `route_7_1` with `research/probes/levels/level_7_1.cpp` (fills the shell's
    multiplayer set-up: two players on controllers 0 and 1, shell defaults otherwise) and the
    new `pads N` line of `input_script.py` (controllers 2..N connected and idle; without it the
    game pauses at once for the unplugged controller 2). A real split-screen deathmatch,
    identical to its control including the player hash and every frame to update 22,710. First
    proof of `InitMultiplayer` and `UserInterface::DrawFragCount` (marked `route_7_1`).
  - The other seven multiplayer levels the same way (`route_7_2`..`route_7_8`, `level_7_N.cpp`,
    `pads 2`, 240 s runs): each a two-player deathmatch that moves, identical to its control
    including the player hash and every frame to the end of the shorter run: 7_2 (to update
    17,910), 7_3 (25,170), 7_4 (24,570), 7_5 (17,460), 7_6 (21,240), 7_7 (13,830), 7_8 (42,780).
    All 27 levels on the disc now have a route.
- **Re-proof, 2026-12-14.** `DMMorphBlendDisplayLists` (its draft went from 222 lines to 2 on 12-13) on `m1_opening`, linked
  with the four drafts then left: identical to its control, player hash and every frame included, for 1,421 lines, boot to
  update 21,270. Every draft's mark matches its file again. `dolphin_boot.json` had gone from the work directory;
  `dolphin_boot.py prepare --work DIR --dolphin Dolphin.exe` writes it again.

### Capturing a draft's graphics commands

`research/probes/gx_capture_probe.cpp` wraps the one call site of a drawing function, here
`CPropertyParticleSystem::Link`'s virtual `RenderSystem` call. For the call it redirects the
write-gather pipe into a buffer (`GXRedirectWriteGatherPipe`), logs the length and an
FNV-1a hash (`GXC call this bytes hash`), and replays the buffer with `GXCallDisplayList`
so the frame still draws. `DUMP_FROM` dumps chosen calls as hex (`GXD`), and the first
differing command can then be decoded by hand. Keep the wrapper in the control
(`control --keep ... Link__23CPropertyParticleSystemFP7CDmaTagR10CDmaPacket`) and compare the
`GXC` lines of the two runs. One gotcha: a draft instrumented with `OSReport` calls can
lose the bug, since its registers are allocated differently. That happened here.
