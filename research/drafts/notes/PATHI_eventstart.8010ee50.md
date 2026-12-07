# PATHI_eventstart (row 30): notes

## loop12 mO2, 2026-12-07: 160 (draft unchanged), read and probed only

Probes: scratch/loop12/mO2/e1..e6.cpp. The SROA'd `saved = *track` copy keeps the original's field ranks out of reach
(orig +24/+26/+28 r31..r29 > track r28 > ... > +20 r25; ours +20 on top, track r25; index r22 vs r21, queued r24 vs
r22), nmap verdict STUCK in earlier runs (scratch/loop6/thr, cB). Tried with the struct-copy index rule (copy placed
around other statements): `PATHTRACK saved = *track;` / `saved(*track)` at the copy: 551 (len -27);
trans/back read before the copy: 546; copy between trans and back: 177; event/track read order swapped: 160 (inert);
flag initialisers after the copy: 315.
