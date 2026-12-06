# Port-first decomp work (2026-12-05)

The port session (moh-frontline-pc) recommended, and the maintainer accepted on 2026-12-05 ("finish, then
pivot"): the running tier B/C matching agents (research/plans/tierBC-agents.md) finish their capped boxes; no new
matching lanes are launched after them. Matching items already done: tier A (research/plans/tierA-agents.md) and the
known-unmatched list (research/notes/known-unmatched.md). Decomp work now goes, most useful to the port first:

1. **Shared class headers.** About 790 files still declare their own view of shared classes. clang builds class
   layouts and vtables from those declarations, so any view that disagrees can cause PC-only bugs; this is the
   biggest thing stopping a PC link. Moves stay byte-checked (research/tools/try_header.py, move_header.py,
   one_unit.py), so agents verify their own work. Status per class: research/notes/shared-headers.md.
2. **Route coverage.** About 17 levels have no recorded route. Each route proves the drafts it reaches and later
   doubles as a test the port reuses (docs/PortReadiness.md "Routes").
3. **Disc-file struct conversions.** 32-bit pointer and big-endian conversions of the structs loaded from disc
   files, done in the decomp one file format at a time.
4. **Unowned data.** Named tables and buffers that no source file defines yet (research/tools/unowned_data.py);
   the port can't link without them.

Agents: one per item, shared-checkout protocol and landing lock as research/plans/matching-agents.md, run directory
`scratch/port1/NAME/`, commit tag `[port NAME]`. Everything image-identical (land.sh). PC-only work (hooks, SDK)
stays in moh-frontline-pc.

## State

- 2026-12-05: hA (item 1, shared headers) started; items 2-4 start as the matching agents finish.
