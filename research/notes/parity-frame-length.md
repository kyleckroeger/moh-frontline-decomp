# Frame lengths in the parity trace (for the PC port)

Found while comparing the original with the PC port update by update (the parity trace, `docs/Emulator.md`), 2026-12-19.

`clock_probe.cpp` prints `SLIP frame vsyncs` for every frame that took longer than the three retraces it should. Most
happen while a level loads. The game's clock counts retraces, so a long frame moves game time on by its length, not by
one frame.

The port has to repeat these lengths, not only the disc reads' ends (`PT u D`). Without them, the port's loads took about
20 retraces fewer than Dolphin's. After a load, game time on the port then stood about a third of a second earlier at
every update.

That shows up in sound before it shows up anywhere else:

- The sound system's 100 Hz tick and the AX frames run on game time, so a sound could end, and the script waiting on it
  move on, one update sooner.
- In `route_3_2`, a sound-schedule event came at update 3396 instead of 3397. That led to a scripted sound and an extra
  `rand` draw two updates later, and the route's `rand` state diverged from there.

The port's `--dvd-schedule` reads the `SLIP` lines along with the `D` lines and holds each such frame for Dolphin's
count. That moved `route_3_2`'s first difference from update 3540 to 5880.
