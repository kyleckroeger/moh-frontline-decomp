# GetWayPointInfo's info 4 returns stale stack bytes (for the PC port)

Found while comparing the original with the PC port update by update (the parity trace, `docs/Emulator.md`), 2026-12-19.

`BIFunc_GetWayPointInfo` (`bsbifunc.cpp`), info 4, ends with `bool flag = false; result = *(int*)&flag;`. The original
does `stb r0, 0x10(r1)` and then `lwz r0, 0x10(r1)`. That word's first byte is the bool, which is the high byte on the
GameCube. Its other three bytes are whatever an earlier call left on the stack there. No other code in the function writes
that slot. The script gets `0x00XXXXXX`.

A probe that logs the built-in's result in Dolphin (a copy of `BSOpCodeFunc_BIFNCALL` in the parity trace) saw 107 calls
on `route_5_4`, `route_1_4`, `route_2_2` and `route_carry_1_3`. The values ran from 0x00026c60 to 0x00f49900, a different
one almost every call, and none was 0. The scripts test the result as a condition, so on the GameCube they always take the
true branch. In `route_5_4` at update 2984, a soldier's script then asks for info 3, the angle difference. With 0 it asks
for info 2, the angle to the waypoint, and passes that angle to `turn_cb`. The turn there was 0.13 rad different.

## What the port does

The port had changed the read to `result = flag` (0), because the host's stack bytes aren't the GameCube's. It now returns
the constant 0x00a16b00, a value Dolphin returned once. It has the same form, so scripts take the same branch every run.
