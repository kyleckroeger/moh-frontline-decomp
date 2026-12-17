# Game and EA code

Frontline's own code is in `src/game/` (the game and its engine) and `src/ea/` (EA's shared libraries: the "REAL"
runtime, sound, files, fonts and the movie player). Both are reconstructions: no published source matches them. This
page gives the compiler settings, the source's conventions, how to change a file, and an index of every unit.

Related pages: [SourceForms.md](SourceForms.md) for what the maintainer accepts in source,
[Manifests.md](Manifests.md) for the unit manifests, [Remaining.md](Remaining.md) for what is inferred or missing.

## One source file per original file

A **unit** is one source file plus its manifest, `config/GMFE69/<id>.json`, which gives its compiler settings,
functions and section addresses. `original_file` in the manifest is the file name the original's symbol table records.
Nearly every original file is one unit. Two are still split:

| Original file | Units | What stops a merge |
| --- | --- | --- |
| `matrix.cpp` | `matrix_ps`, `matrix_rotate`, `matrix` | `CMatrix::Rotate`'s float registers ([note](../research/notes/merge-matrix.md)) |
| `AIObject.cpp` | `AIObject`, `AIObject_ctor` | the compiler expands a call in the destructor that the original keeps ([note](../research/notes/merge-AIObject.md)) |

`filesys.cpp` also names two units, but they are two original files: the game's (`src/game/filesys.cpp`) and the EA
library's (`src/ea/filesys.cpp`). Some unit names still end like a piece of a file (`plane_ctor`, `TibText`'s
neighbours, `dvdStatus_base`); each is the only unit of its original file.

## Compiler settings

The compiler is Metrowerks CodeWarrior for GameCube. A setting that reproduces the code is a working profile, not
proof of the original build's settings. Each manifest records its own flags.

**Common to both.** `-O4,p -proc gekko -align powerpc -enum int -fp hardware`. The compiler is `GC/1.3.2`, except for
nine EA files that need `GC/1.3`. On `propdat.cpp`, GC/1.3 and 2.0p1 give different code from the original, while
1.3.2, 1.3.2r, 2.0, 2.5, 2.6 and 2.7 all reproduce it, so the exact release is not known.

**Game code** also uses:

- `-Cpp_exceptions on`: the original has exception tables for these files.
- `-fp_contract on`: float code uses fused multiply-adds. (`bstimer.cpp` compiles the same without it.)
- `-str reuse,readonly`: string literals are in `.rodata`.
- `-use_lmw_stmw on`.
- `-pragma "inline_max_total_size(6300)"`: an inferred limit on how much the compiler inlines into one function, shared
  by the C++ files. The C files of the UI studio don't need it.
- `-inline` and `-RTTI` per file. With `-inline auto`, functions come out in source order and only earlier
  definitions are inlined. With `deferred`, functions come out in **reverse** source order and later
  definitions are inlined too, so those source files are written last function first.

**EA code** differs: `-Cpp_exceptions off` (except `pathxSND.c`), `-str reuse` without `readonly` in most files
(strings are in `.data` or `.sdata`), and `-use_lmw_stmw off` in the sound library. Many files named `.c` have C++
symbol names and are compiled with `-lang c++`.

## Conventions in the source

- **Names.** A function or global name in the symbol table is the original's. A class name that appears in a symbol,
  virtual table or type record is too. Member names, local names and the names of inlined helpers are inferred,
  unless a comment says otherwise. Members whose meaning is not known keep a placeholder (`unknown1c`, `field_20`).
- **Types** live in `include/game/`, one definition each. The exceptions are listed in [Remaining.md](Remaining.md#types-and-names).
  A type named `...View` or `...Struct_` with a comment is this project's name for a layout read from the code.
- **`CVector3`** keeps its components in a union: `v.d.v[0]`, `[1]` and `[2]` are x, y and z. The original copies
  vectors as two doubles, which the union reproduces, and this compiler has no anonymous structs, so `v.x` is not possible.
- **Pointers in loaded files** are declared `GAME_PTR32(T)`, see [PortReadiness.md](PortReadiness.md#files-loaded-from-the-disc).
- **Gap functions.** The original's linker removed functions that nothing calls. Where such a function's strings or
  constants are still in the image, the source may hold a reconstruction of it, marked as inferred and as stripped.
- **No-op statements** appear where the compiler needs them to produce the original's code. Each carries a comment.

## What decides this compiler's output

Findings that a change to a matched function is likely to run into. The full list is in
[matching-rules.md](../research/notes/matching-rules.md) and [matching-tricks.md](../research/notes/matching-tricks.md).

- Registers follow declaration order. Reordering two locals can change a whole function.
- Stack slots of inlined temporaries are grouped by inline depth, deepest lowest, in source order within a depth.
- A template not declared `inline` is emitted at the end of the file as a weak function and is not inlined automatically.
- A by-value parameter or a user-declared copy constructor keeps a `CVector3` in memory, which changes scheduling and
  which multiply-adds are fused.
- An extern object's declared size decides whether it is addressed as small data.
- Constants are numbered in the order the compiler meets them, so a file's constant pool shows the order of its functions,
  including ones the linker later removed.

## Changing a file

1. Edit the source and check the unit: `python3 research/tools/one_unit.py <id>`. Read its output; it names the
   first function or section that differs. `tools/unit_diff.py <id>` shows the instructions side by side.
2. For a shared header, check every file that includes it: `python3 research/tools/header_change.py include/game/X.h`
   (its docstring gives the steps).
3. Run the full verification and refresh the snapshot ([Progress.md](Progress.md#after-a-change)).

The sibling project [moh-rising-sun](https://github.com/lifewillbeokay/moh-rising-sun) reconstructs EA's next game on
the same engine. It was built with another compiler, so its bytes never match, but its structure and names are a good
guide. Manifests name the Rising Sun files a unit follows in `adapted_from`.

## Endian conversions

`propdat.cpp` has an `EndianSwap` for each property record, with one `ChangeEndian` call per converted field.
The original inlines every conversion, so the overloads are read from the code they leave:

- `ChangeEndian(short&)`, `ChangeEndian(int&)` and `ChangeEndian(unsigned int&)` copy the value to a local byte array and
  swap it. The 32-bit form is written as two explicit pair swaps.
- A `ChangeEndian` template converts other 32-bit types (pointers, `unsigned long`) through `int`. Floats go through
  `ChangeEndian(float&)`, which calls the weak `EndianSwap(float&, bool)`; what its `bool` means is unknown.
- The order of the stack slots shows which fields are direct `int`s, which go through the template and which are
  floats. Where only one group appears, the field types are not established.

## Unit index

Generated by `tools/sync_docs.py`: the counts come from the manifests and the description is the opening comment of the
source file, cut short where it is long. The address is the unit's first function, or its first data section if it
has no code. A name in brackets is the original file's where it differs.

### `src/game/`

<!-- sync_docs:game_units -->
| File | Functions | Bytes | Address | What it is |
| --- | ---: | ---: | --- | --- |
| `Moh2.cpp` | 93 | 16,872 | `0x80016e80` | The game's main module, as one unit: the DVD error task, the status screen, the shell and level loops (main), the per-frame game loop, level loading and restart, engine start-up (InitCORE), the render-list and screen helpers, the file's globals (scene, camera, fog, viewports, render list, pause, shell, fades, config, … |
| `real_bridge.cpp` | 3 | 196 | `0x8001b068` | Starts, updates and shuts down EA's REAL runtime (timers, threads, tasks, pad, file system). Return values of the callees are not used here. |
| `Screen.cpp` | 33 | 3,728 | `0x8001b12c` | The screen classes. CScreen holds the render mode, the two frame buffers and the clear state. |
| `surfacetype.cpp` | 5 | 116 | `0x8001bfbc` | Surface-type queries over the collision database's surface table. Only the table pointer at CDB +0x34 (m\_materials, game/CDBFile.h) and the 12-byte entry fields used here are established; entry field names are descriptive. |
| `volume_query_test.cpp` | 18 | 264 | `0x8001c030` | The whole of volume\_query\_test.cpp as linked: only inline code survives, the weak destructors of dwi::IVisitor&lt;ISceneNode> and IVolume, then IVolume's Create, TransformedCopy, every TestCollision overload (no collision), TestVisibility and GetExtents. |
| `configfile.cpp` | 6 | 1,176 | `0x8001c138` | CConfigFile: a loaded text file split into "[section]" blocks, with "key = value" lookups in the current section (GetString copies the value up to the end of its line, GetBool compares its first four characters with "true"; both find the value through the inline FindValue). |
| `debug_picker.cpp` | 1 | 60 | `0x8001c5d0` | The whole of debug\_picker.cpp as linked: only the weak CLine3 destructor survives (nothing to destroy; the object freed when asked). CLine3 is named by the mangled symbol; its members are not part of this view. |
| `filesys.cpp` | 4 | 592 | `0x8001c60c` | The game's file layer over the Dolphin DVD library: seeking and writing are not supported (they fail); closing a file closes its DVD handle, frees its slot and counts it out. |
| `MallocInit.cpp` | 1 | 144 | `0x8001c85c` | Sets up the main heap: the OS arena, less 24 MB when it is larger than that. |
| `memory.cpp` | 7 | 748 | `0x8001c8ec` | DWI allocation entry points and the global operator new/delete on the REAL memory manager. Every allocation is cleared; the operator new forms clear the block a second time after the inlined DWI\_alloc. |
| `system.cpp` | 3 | 208 | `0x8001cbd8` | EA system module start-up and shutdown. |
| `toilet.cpp` | 20 | 5,200 | `0x8001cca8` | It loads the level's data. TLT\_Init loads the level big file (its name built from the mission and stage, TLT\_LoadFileNormal inlined), the level contents, re-adds the compartment big file and loads its header, then sizes the file's string repository for the level big file's entry count. |
| `bsbifunc.cpp` | 316 | 93,236 | `0x8001e0f8` | The functions scripts call (the BIFunc\_ built-ins) and their table. A built-in reads its arguments from the script stack, pops them (BIFEntry::argumentCount) and leaves its result there. |
| `bsevents.cpp` | 16 | 3,452 | `0x80034d2c` | Behaviour-script events, bsevents.cpp: the process-state flag, the event memory blocks taken from g\_pMemBlockAllocator, the declared-state search and the event processing (hash buckets moved to the execution list, the immediate queue). |
| `bsfile.cpp` | 5 | 4,048 | `0x80035aa8` | Behaviour-script class files: reading a class's code (.sin) and class (.cbs) files into memory (byte-swapping the header, strings, codes, states and their event and message handlers, then inheriting the parent class's lists), looking up a loaded class by name (reading it again if it is not yet loaded, or reading and … |
| `bsmachin.cpp` | 55 | 12,556 | `0x80036a78` | The behaviour-script virtual machine (the opcode handlers, thread creation, execution and destruction, the machine's set-up and shutdown), its memory requirement and the property-data readers (LoadPropertyData and the per-structure \_LoadPropertyData overloads), which return a field of a level object's property … |
| `bsmessage.cpp` | 8 | 2,280 | `0x80039b84` | BSMessageIsGroupCategoryMember reports whether two trigger objects share a group of the category in the high half of the match value: both group lists (on the object's core at +68, a count word followed by sorted values whose high half is the category) are skipped to the category and then merged. |
| `bsobject.cpp` | 6 | 984 | `0x8003a46c` | Behaviour-script objects: creation from a script class, event triggering, updating and destruction. |
| `bsschedule.cpp` | 12 | 1,316 | `0x8003a844` | Behaviour-script schedules: circular lists of registration records (from a pool of 128) for objects run by a schedule's callback. BSSchedule, BSObject and BSScheduleRegistrationRecord\_struct are named by the mangled symbols; the members and the inline record search are inferred. |
| `bstimer.cpp` | 6 | 2,020 | `0x8003ad68` | Behaviour-script timers. Structure and names follow the Rising Sun reconstruction (EA's later revision of this file); field names are descriptive, and only the accessed fields and strides are established. |
| `bsutil.cpp` | 16 | 2,596 | `0x8003b54c` | Behaviour-script utilities. |
| `objcreate.cpp` | 56 | 19,708 | `0x8003bf70` | The script's game objects (the whole file). It holds the pools they and their collision volumes come from, creates the object a level's trigger record describes, queues soldiers that can't be created yet and objects that are to be destroyed, and keeps the list of dropped pickups and weapons (the "dump objects"). |
| `propdat.cpp` | 43 | 16,592 | `0x80040c6c` | The level property data. The property-record byte-order conversions (EndianSwap for each record type; structure after Rising Sun's src/bpd/endian.cpp, CC0: every field converted with ChangeEndian; field types and names are views, offsets established by the loads and types by how each conversion is inlined, see … |
| `proxtrig.cpp` | 6 | 7,820 | `0x80044d3c` | The proximity triggers. IsPointInTrigger tests a point against a trigger's shape, chosen by the type in its core: 0 a sphere, 1 an upright cylinder (radius, top and bottom heights), 2 a box oriented by the core's rotation quaternion (the third axis reuses the second half size as its upper bound, as in the original). |
| `soundschedule.cpp` | 10 | 3,296 | `0x80046bc8` | The sound schedule. SoundSchedule::Update refreshes every scheduled sound that is not delayed. |
| `AIObject.cpp` | 81 | 30,264 | `0x800478a8` | CAIObject, the state of one AI character: its target, aim, senses and walks. All but the constructor and destructors (AIObject\_ctor.cpp). Targets: SetTarget and SetNonAITarget keep a count of the attackers on the target. |
| `AIObject_ctor.cpp` (`AIObject.cpp`) | 3 | 652 | `0x8004eee0` | One of AIObject.cpp's two units (0x8004eee0): CAIObject's destructor, its constructor and the empty destructor of CAIObjectParameters. The destructor drops the target as SetTarget(0) does, leaves the global list and deletes the search nodes. |
| `AIPlayerObject.cpp` | 7 | 432 | `0x8004f16c` | CAIPlayerObject, the AI-side view of the player. The whole file: the weak IsPlayer, IsCrouching, Init, Update, PreUpdate, the destructor (its table pointer, then CAIObject's destructor, and the object freed when asked) and the constructor (CAIObject's constructor, its table pointer, the owner kept at +8), with the … |
| `AISoldierObject.cpp` | 10 | 1,912 | `0x8004f31c` | CAISoldierObject, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_16CAISoldierObject; the destructor is the key function). SetUpperLocation keeps a position at +1864. |
| `AISplinePath.cpp` | 20 | 8,764 | `0x8004fa94` | The AI's spline paths. The path manager holds twice the given count of paths: each generated path and, in the second half of the array and tagged with bit 24 of its id, its reverse. It also allocates and frees the buffers used while generating. |
| `AIStatus.cpp` | 3 | 444 | `0x80051cd0` | CAIStatus::MatchStatusList and the empty destructor and constructor, the last functions of the file. MatchStatusList checks each match record (variable, value, comparison) against the status. |
| `AITankObject.cpp` | 10 | 1,344 | `0x80051e8c` | CAITankObject, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_13CAITankObject; the destructor is the key function). |
| `CoverPoint.cpp` | 9 | 4,548 | `0x800523cc` | The AI's cover points. GetTypes maps a cover point record's byte-swapped flag word through a table of {flag, peek type} pairs to the peek types it offers (1 left, 2 right, 4 over the top). GetAvailablePeekPosition keeps those not flagged occupied, reduced to 'avail & (1 - avail)' when more than one bit is left. |
| `LinkedList.cpp` | 8 | 424 | `0x80053590` | A singly linked list with head, tail and count. |
| `ObstacleAvoidance.cpp` | 9 | 4,312 | `0x80053738` | CObstacleAvoidance:: DetermineNewObjectivePosition (state 3 and unknown states keep the objective; state 4 keeps it and, once the owner is within the clearance of the avoidance position, returns to state 3 and triggers script event 144; state 0 finds the line sector of the objective's angle, keeps the objective when … |
| `PathNodeList.cpp` | 10 | 6,072 | `0x80054810` | The level's path nodes and the map from a 5-unit grid cell to the nodes in and around it. The constructor (file base, file offset of the nodes, count) byte-swaps the nodes loaded from the disc and their neighbour lists, then enters every node under the keys of its own cell and the eight around it. |
| `SearchNode.cpp` | 9 | 1,100 | `0x80055fc8` | CSearchNode, A\* search nodes from a fixed pool of 4096 with a free list (class operator new and delete), linked to path nodes, with the cost so far, the estimate to the goal and their sum. Reset links the whole pool into the free list (built in a register by an inferred inline helper). |
| `SearchNodeList.cpp` | 6 | 788 | `0x80056414` | Search-node queue: a binary min-heap of search nodes ordered by cost, with the element count in the first word and the 1-based heap entries after it (so entry i is the word at index i); each node records its heap index. CSearchNodeList is a CLinkedList with nothing of its own. |
| `buddy.cpp` | 25 | 10,692 | `0x80056728` | The buddies, soldiers who follow the player along a path of their own. The built-in script functions SetBuddyPathGroup (stores a path base in g\_buddy\_path\_base), UpdateBuddyCheckpoints (records the player's checkpoint, gives every active attached buddy its orders, then dumps the attached list through DebugMsg), … |
| `AIDoodad.cpp` | 4 | 140 | `0x800590ec` | CAIDoodad, the whole of AIDoodad.cpp: the weak default scene node (none), an empty Init, the destructor (its table pointer reset, the object freed when asked) and the constructor (its table pointer, +4 cleared and four pointers into the doodad's own storage at +32, +44, +56 and +68). |
| `AIPlayerDoodad.cpp` | 7 | 452 | `0x80059178` | CAIPlayerDoodad, the AI doodad that drives a player object through a CAIFilterPlayerObject. The whole file. |
| `AISoldierDoodad.cpp` | 9 | 1,096 | `0x8005933c` | CAISoldierDoodad, the AI doodad that drives a soldier through a CAIFilterSoldierObject placed in the soldier's memory. The whole file, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_16CAISoldierDoodad; the destructor is the key function). GetSceneNode returns the soldier at +80. |
| `AITankDoodad.cpp` | 7 | 496 | `0x80059784` | CAITankDoodad, the AI doodad that drives a tank through a CAIFilterTankObject placed in the tank's memory. The whole file. |
| `alarm.cpp` | 11 | 2,716 | `0x80059974` | The alarm list builtins (SetAlarmActivated, IsAlarmActivated, AlarmIsAvailable, GetClosestAlarm, SetAlarmOccupy, UnregisterAlarm, RegisterAlarm), the weak dwi::list&lt;AlarmInfo> copies emitted here (reserve, the destructor, the range constructor) and the static initialisation of g\_alarms. |
| `AIFilter.cpp` | 79 | 14,920 | `0x8005a410` | The layer between the game's objects and the AI. A CAIFilterObject belongs to a game-side doodad (soldier, tank or player) and owns the CAIObject that thinks for it: every frame it copies the game object's state into the AI object, lets that update, and copies the results back. |
| `anim_callback.cpp` | 14 | 11,080 | `0x8005de58` | CAnimCallbacks' state-selection callbacks and their set-up. Compiled with -inline auto,deferred: functions are emitted in reverse source order, so the source runs from the end of the image to its start. |
| `animated.cpp` | 22 | 3,104 | `0x800609a0` | CAnimated, the animated mesh behind the game's animated objects, and its matrix cache. The weak destructor and defaults (no rotation or translation to extract, an empty rotation setter and a null morph cast). |
| `animchan.cpp` | 10 | 1,668 | `0x800615c0` | Animation channels: per-object arrays of 136-byte channel records driven by state. First the accessors and AnimChanSwitchAnimByDuration, which switches a running channel to another animation, keeping its position within the old duration. |
| `animdb.cpp` | 9 | 1,424 | `0x80061c44` | CAnimDatabase: the loaded animation files in two object-type groups (up to 20 files each), with state lookups forwarded to the files, and the ARAM pool that holds the animation frames. The group record and the inline group search are inferred; CAnimDatabase and the parameter types are named by the mangled symbols. |
| `animemot.cpp` | 19 | 9,012 | `0x800621d4` | Copying an animation file's meta-data into the dynamic anim-copy block (header, frame table, animation list, emotion animations with their compressed 'SKEL' data, the state list and each state definition with its transition and animation lists and data blobs), all through one bump allocator that counts the … |
| `animintf.cpp` | 4 | 1,940 | `0x80064508` | The animation system's start-up and shutdown, which register the user-opcode handlers with the animation module. CAnimCallbacks is named by the mangled symbols. \_AnimIntfOpcodeSkip follows them, then \_AnimIntfOpcodeProcess. |
| `animmorph.cpp` | 11 | 2,588 | `0x80064c9c` | CAnimMorph, an animated mesh with morph targets (the soldier's head). |
| `animmot.cpp` | 6 | 2,524 | `0x800656b8` | The motion blending of the weight m\_frames. AnimMotCalcFloatingBone, AnimMotCalcAnimPos and AnimMotCalcAnimRot blend the floating bone (m\_frames flagged 16: position and orientation), the position (m\_frames flagged 4 or 8, bits 2/3 of the frame's byte at +8, for x/y and z) and the rotation (flagged 2). |
| `animseq.cpp` | 9 | 2,416 | `0x80066094` | Animation sequences, per-channel playback state over an opcode stream. AnimSeqGetOpcodeParameter, AnimSeqScaleDuration, AnimSeqSetRate, AnimSeqGetFrameCount, AnimSeqGetLife and AnimSeqGrow (the time steps by the rate and the next frame is parsed); AnimSeqStart starts a sequence on a frame list. |
| `animskinned.cpp` | 13 | 1,432 | `0x80066a04` | The weak CAnimSkinned::AsAnimSkinned (the object itself) comes first. CAnimSkinned's UpdateSkeletonMatrices traverses the skeleton (+3252) for the frame (+3280) under a unit matrix pushed on g\_matStack, then widens the bounds it reports (when asked for) by 0.1 on each side. |
| `animst.cpp` | 15 | 4,628 | `0x80066f9c` | Animation states: each object carries four 104-byte state slots. The file starts with the slot accessors and AnimStProcess, which runs each active slot's delay, weight and callbacks, stops finished states and compacts the slots. The state records are the shared game/AnimRuntime.h. |
| `animtran_quickscan.cpp` (`animtran.cpp`) | 2 | 2,888 | `0x800681b0` | animtran.cpp (0x800681b0): \_AnimTranQuickScan checks whether an object's animation set has a transition for its current state (the database fills the transition list array). |
| `animwgt.cpp` | 10 | 1,232 | `0x80068cf8` | Animation weights: a weight moving toward a target each frame, either held constant, linearly over a number of frames, faded in and out, or dropped when stopping. AnimWgtInfo\_t is the shared game/AnimRuntime.h; the per-type parameter records and the inline set-up helper are inferred. |
| `anim.cpp` | 11 | 532 | `0x800691c8` | The animation module's start-up, user-opcode callbacks and the global animation database. Callback signatures are inferred from the calls; their return values are passed through. |
| `skeleton.cpp` | 5 | 2,212 | `0x800693dc` | Character skeletons: joint lookup by name, CharRelocateSkeleton (converts the byte order once, relocates the joint, hierarchy and bone pointers, converts each bone's matrix and walks the joint hierarchy to relocate its nodes), the weak EndianSwap(CharSkel\_t&), CharTraverseSkeleton (recursive; the compiler inlines it … |
| `skelblend.cpp` | 2 | 2,464 | `0x80069c80` | \_unpack\_skel\_frame and BlendSkelFrames. \_unpack\_skel\_frame unpacks one weighted motion frame. |
| `cdbgeom.cpp` | 28 | 21,516 | `0x8006a620` | Collision tests between a collision-database triangle (CCDBTriangle) or box (CCDBVolBox) and the volumes, lines and planes. Functions are in the reverse of the image's order (deferred code generation). |
| `cdbobject.cpp` | 48 | 13,428 | `0x8006fa2c` | CCDBObject, a collision database (a tree of planes over groups of triangles) as a collision volume: its loading, its tests against the other volumes and lines, and the triangles near a sphere. Functions are in the reverse of the image's order (deferred code generation). |
| `location_collision.cpp` | 3 | 3,104 | `0x80072ea0` | The CObjLocationCollisionMap constructor, which builds its location records (24, through the weak empty LocationInfo constructor emitted after it) and, for each collision box, looks up the box's name (at +80, at most 31 characters copied) in the file's location table g\_ClsnMap and copies the matching entry's two words … |
| `compartment.cpp` | 67 | 15,196 | `0x80073ac0` | CCompartment, one streamed piece of the world, and the render bins that draw it. - Init relocates a loaded compartment (offsetPtr turns file offsets into pointers), constructs its material bins in place and builds the vertex-array setup in front of each display list. |
| `draw_context.cpp` | 1 | 260 | `0x8007761c` | CDrawContext's constructor: keep the four source matrices, clear the state, and build the combined matrices (local-to-view, view-to-screen and their product), then load the projection and view matrices into GX. CMatrix and CDrawContext are named by the mangled symbols. |
| `light.cpp` | 45 | 4,892 | `0x80077720` | CLight and its animated lights, with the vtables of CLight, CPropertyAnimLight and CInstancedAnimLight (and the weak one of CAnimLightManager), the RTTI records of their chains, the default light set and its volume, the animated-light manager and its static initialisation. |
| `lightvolman_volumes.cpp` (`lightvolman.cpp`) | 7 | 1,808 | `0x80078a3c` | lightvolman.cpp (0x80078a3c): CLightVolumeManager, which keeps up to four active light volumes ordered by priority (the first one lights the scene; the list is full when the fourth slot is used). GetVolume returns the first volume (or the default one) unless a fade is under way. |
| `viewport.cpp` | 3 | 660 | `0x8007914c` | CViewport: a rectangle in normalised screen coordinates. It converts to a GX viewport and scissor for a screen, and caches the clip-to-view matrix. CViewport, CScreen, CMatrix and CVector3 are named by the mangled symbols. |
| `camera.cpp` | 29 | 4,632 | `0x800793e0` | The view frustum and the camera. CFrustum::Transform moves the ten planes by a matrix and renormalises them; CFrustum::Set builds them from the camera (near, far, the four side planes from the half-width and half-height slopes, and four more from the screen's pixel size). CCamera. |
| `mainloop.cpp` | 6 | 4,892 | `0x8007a5f8` | Gameloop\_Restart restarts the level in place: it silences and stops the sound and music, resets the publisher, destructor queue, lights and scene, clears the scene-node links of the global camera, the player's camera, the sky box and the world (+4/+8), resets the compartments, re-acquires the world's four id sets, … |
| `fader.cpp` | 12 | 2,024 | `0x8007b914` | Screen fades. The fader's render bin (CFaderBin: its destructor, IsUsed (the fade colour's alpha is not zero) and Link (under a temporary orthographic projection of the 640x448 screen and an identity view pushed back to -1200, one untextured quad covering the screen in the fade colour, each channel doubled and … |
| `font.cpp` | 22 | 4,464 | `0x8007c0fc` | CFont, a render bin that draws text, and CFontDriver, the font library's driver callbacks. |
| `motionblur.cpp` | 6 | 296 | `0x8007d26c` | The whole of motionblur.cpp: the motion-blur render bin, a CRenderBin registered with the render list whose IsUsed reports whether a blur amount is set (its destructor, IsUsed and an empty Link), CMotionBlur's SetAmount and Init, and the static initialisation of the bin. |
| `particlesystem.cpp` | 79 | 16,568 | `0x8007d394` | The particle systems. A CPropertyParticleSystem is described by a level's particle record; a CInstancedParticleSystem is a copy of a registered record with its own place and seed. CParticleSystemManager is both a render bin (drawn with the render list) and, privately, a scene node (updated and drawn with the scene). |
| `shadow.cpp` | 6 | 1,096 | `0x8008144c` | CCharacterShadow's weak IsDrawEnabled (inline in the original; defined out of line first to keep the text order), then CCharacterShadow::Draw (unless the configuration's switch at +2 disables shadows or drawing is off: copies the owner's (+100) world box, fades the alpha (+108, from +104) by the camera distance over … |
| `sprite.cpp` | 14 | 4,128 | `0x80081894` | 2D sprites. CSprite, a render bin holding a shape file's texture: Init (weak: clears two counters and initialises every render bin in the list it holds), Unload (closes the loaded file), Link (under a temporary orthographic projection of the 640x448 viewport and an identity view pushed back to -1200, with direct … |
| `texpack.cpp` | 6 | 428 | `0x800828b4` | A texture pack: a name table sorted for bsearch and a parallel table of textures, both stored as offsets from the pack and fixed up on construction. |
| `texture_load.cpp` (`texture.cpp`) | 3 | 1,516 | `0x80082a60` | texture.cpp (0x80082a60): CTexture::Load loads the texture's palette (when it has one) into TLUT 0 and its texture object into map 0, and returns 0 (the packet and render list are unused). |
| `decal.cpp` | 22 | 3,888 | `0x8008304c` | CBulletDecalManager and CBulletDecalTextureBin: bullet decals on the world's surfaces. The manager is a scene node and a render bin with 13 texture bins; 512 decals are recycled. |
| `devicemgr.cpp` | 11 | 2,524 | `0x80083f7c` | CDeviceManager and the controller device, CGCDevice: the manager holds four controller devices. |
| `input.cpp` | 14 | 2,416 | `0x80084958` | CInputManager: per-player key value tables, rumble feedback and keymaps. Init initialises the device manager and updates the input (for up to 10000 tries) until any device is ready. |
| `UISActionProcess.c` | 3 | 1,148 | `0x800852c8` | UI thread actions: a downward-growing stack of queued actions (action id, a 16-byte group record, a parameter count and the parameters), run in order or, for the activation pass, only the control activations. |
| `UISEvent.c` | 5 | 840 | `0x80085744` | UI rate functions: a per-UI table of 52-byte entries that animate a control value toward a target, keyed by function id and control. UISInfo\_t, UISScreen\_t and UISControlInfo\_t are named by the mangled symbols; the members are inferred from offsets and are not original. |
| `UISStack.c` | 1 | 8,236 | `0x80085a8c` | UISStackProcess, the UI script interpreter. A screen script is byte code run on a downward-addressed parameter stack (UISStackInfo\_t: pc at +16, stack top at +12); each opcode byte selects one case. The opcode numbers, the called functions and the type names come from the mangled symbols and the original jump table. |
| `UIStudio.c` | 28 | 9,612 | `0x80087ab8` | The UI studio (screens, controls, maps, initialisers, rate functions, modal screens and thread actions). Like the other UIS files it is compiled with deferred inlining, which emits the functions in reverse source order, so they are defined here from the end of the image to its start. |
| `UISUtils.c` | 15 | 3,984 | `0x8008a044` | UI studio utilities. The file's inlining is deferred, which emits functions in reverse source order, so they are defined here from the end of the image to its start. Lookups. |
| `ispauselibrary.cpp` | 1 | 16 | `0x8008afd4` | The pause screen's image libraries as the screen tool exported them: for each library its file names and a slot per file for the loaded object (zero until loaded), and PauseLibraryInfo, which lists the libraries; PauseIsLibrary selects it. |
| `ispausegroup.cpp` | 1 | 12 | `0x8008afe4` | The pause screen group as the screen tool exported it: its screen files and PauseScreenInfo; PauseIsScreen selects it. |
| `isShellLibrary.cpp` | 1 | 16 | `0x8008aff0` | The shell's image libraries as the screen tool exported them: for each library its file names and a slot per file for the loaded object (zero until loaded), and ShellLibraryInfo, which lists the libraries; ShellIsLibrary selects it. |
| `isShellGroup.cpp` | 1 | 12 | `0x8008b000` | The shell screen group as the screen tool exported it: its screen files and ShellScreenInfo; ShellIsScreen selects it. |
| `isexportdefs.cpp` | 1 | 16 | `0x8008b00c` | Clears the current screen and library tables. Their types are unknown. The file's globals in the original's section order. |
| `IStudio.cpp` | 9 | 2,296 | `0x8008b01c` | IStudio wrappers over the UI studio: iSirenEventProcessFnc (for each of the four controllers, or only the pause-locked one, turns the sixteen button inputs 121..136 into studio events 0..15 with value 1 and the four analog inputs 137..140 into events 16..19 with their nonzero value), then iSirenShutDown (shuts the … |
| `IStudioFuncs.cpp` | 6 | 960 | `0x8008b914` | iSirenTransformfnc, the interface studio's transform callback: action 1 pushes the matrix stack and builds the transform on the current matrix (translate by the position and by the pivot, rotate about x, y and z by angles in degrees converted through a 24-bit fixed-point fraction of a turn, scale the row, record the … |
| `TibPolygon_process.cpp` (`TibPolygon.cpp`) | 3 | 2,900 | `0x8008bcd4` | TibPolygon.cpp (0x8008bcd4): the polygon plugin of the UI studio. TibPolyDraw (skipped for library 12 while the shell's flag at +0x19a7 is set and +0x199b is not) transforms the four vertices by the current matrix and the screen scale, colours them from the vertex bytes through the UI colour multiplier and additive … |
| `TibText.cpp` | 2 | 2,500 | `0x8008c828` | TibTextDraw and TibTextProcessFnc. TibTextDraw skips drawing while the shell's flag at +0x19a7 is set without the one at +0x199b, colours the library font from the text's colour plus the interface studio's additive colour times its multiplier (alpha halved), sets a unit scale, transforms the text's position through … |
| `GameMessage.cpp` | 1 | 6,144 | `0x8008d1ec` | GameMessage, the shell/front-end message handler called by the interface studio. It switches on the message number and reads its arguments from the parameter array (slot numbers are 1-based there), writing the result to the first output parameter. |
| `matrix_ps.cpp` (`matrix.cpp`) | 29 | 6,908 | `0x8008e9ec` | matrix.cpp: the paired-single helpers (asm functions, which the compiler emits first, in source order), then CMatrix's byte swap, conversions, inverses, transforms, projections, products, scales and the rotations about one axis. Compiled with -inline auto,deferred: the C++ functions are emitted in reverse source order. |
| `matrix_rotate.cpp` (`matrix.cpp`) | 1 | 376 | `0x800904e8` | matrix.cpp, one function (0x800904e8): CMatrix::Rotate builds the rotation about a unit axis and multiplies the matrix by it. The original inlines CMatrix::BuildRot here. |
| `matrix.cpp` | 15 | 1,572 | `0x80090660` | CMatrix's translations, row setters and builders, operator=, InitClass and the static initialisation of s\_TempMat and \_Mat\_Unit. The file is in three units: this one, matrix\_ps.cpp (its start) and matrix\_rotate.cpp (CMatrix::Rotate, between them); research/notes/merge-matrix.md says what keeps them apart. |
| `matstack.cpp` | 15 | 1,064 | `0x80090c84` | CMatrixStack: a stack of matrices allocated as one aligned block, with the current stack and the global stack created at class initialisation. CMatrixStack, CMatrix and CVector3 are named by the mangled symbols; the members are inferred from offsets and are not original. |
| `plane_ctor.cpp` (`plane.cpp`) | 3 | 884 | `0x800910ac` | plane.cpp (0x800910ac): CPlane::GetIntersection (the line parameter of the plane crossing, with a cached-length parallel test and a near-plane fallback), CPlane::Transform (the normal scaled by the distance is transformed as a point, the normal as a vector, and the distance is recomputed as their dot product) and the … |
| `quaternion.cpp` | 9 | 2,628 | `0x80091420` | CQuaternion. The file is compiled with -inline deferred,auto: functions are emitted in reverse source order, so the source runs from the end of the image to its start, and Rotate(v) inlines Rotate(out, v), SetFromMatrix Normalize. |
| `trig.cpp` | 5 | 728 | `0x80091e64` | Angle helpers on 24-bit fixed-point angles (one turn is 0x1000000) and the tables of Taylor coefficients filled in by MathLLAngleInit. |
| `vector.cpp` | 2 | 440 | `0x8009213c` | CVector3::Constrain and CVector2::Rotate (CVector3 is game/CVector3.h; the target's share is built with the original's Scale and Add; CVector2 is a minimal inferred view). |
| `line.cpp` | 3 | 2,400 | `0x800922f4` | CLine3::IsDegenerate: whether the squared length of the direction (computed once and cached with its flag) is below 1e-12 (an entry of the file's .sdata2 pool). CLine3 is named by the mangled symbols. |
| `MathFun.cpp` | 14 | 2,504 | `0x80092c54` | Math helpers: percentages and random numbers on top of the library's random() (31 random bits), fixed-point 64-bit percent tests and a close-to-zero test. |
| `anim_obj.cpp` | 72 | 9,604 | `0x8009361c` | CAnimObject, the animated scene object, the whole file in one unit (it defines \_\_vt\_\_11CAnimObject and the RTTI records of CAnimObject and its bases). The functions are written last to first. |
| `AnimObjFactory.cpp` | 14 | 5,720 | `0x80095ba0` | CAnimObjectFactory, the pool the animated objects (soldiers, players, player weapons) are allocated from. |
| `attachobject.cpp` | 21 | 3,080 | `0x800971f8` | CAttachableObject, with its vtable and the RTTI records of its chain (IDestructible .. CAttachableObject): the weak destructor and object type and the weak copies of CStaticObject's inline script-event trigger, casts, draw-enabled flag and attached light (kept from this file). |
| `collisionvolume.cpp` | 19 | 1,376 | `0x80097e00` | CCollisionVolume, a scene node made of a collision volume (a trigger or blocking volume placed by the level). The whole file, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_16CCollisionVolume; MarkForDestruction is the key function). |
| `hearingvolume.cpp` | 19 | 2,692 | `0x80098360` | CHearingVolume, a scene node that hears bullets passing its owner. The collision id accessors (weak inline copies), the bullet whiz-by sound, HandleBulletCollision (normally: for a projectile bullet, call the handler with the owner, exclude the bullet from the volume and let it pass; with the bullet-shield cheat, a … |
| `hierobject.cpp` | 38 | 13,144 | `0x80098de4` | CHierObject, with its vtable and the RTTI records of its chain (IDestructible .. CHierObject): the weak copies of its inline Init, object type and casts; the bullet-damage ranges; motion playback, the light volume and SwapOut; Draw, the inherited matrix and the bounding volumes; ConstrainVelocity and OnCollision. |
| `jaw_controller.cpp` | 3 | 1,472 | `0x8009c13c` | CJawController's SetMotionType, which stores the jaw type and sets the motion's timing and amplitude values for it (types 1 to 7, others reset to a long idle; some types take a random count), keeping the previous blend target and starting a new one, and Update, which advances the motion by the elapsed ticks (at 59.94 … |
| `player.cpp` | 103 | 45,684 | `0x8009c6fc` | CPlayerObject, the player: movement, crouch/lean, camera shake and field of view, weapons and mounted guns, health and pickups, bullet hits, the death sequence, drawing (HUD overlays, crosshair, sleeve) and multiplayer set-up (InitMultiplayer, the MP weapon sets). The unit is the whole file. |
| `player_weapon_object.cpp` | 26 | 5,236 | `0x800a7970` | CPlayerWeaponObject, the first-person weapon model. Init keeps the player, resets the matrices and flags, creates the weapon of the given type and adds the object to the scene; Shutdown undoes it. |
| `skybox.cpp` | 18 | 3,400 | `0x800a8de4` | CSkyBox's weak visibility and draw-enabled defaults and its vertex constructor; CSkyBox::Draw (the projection matrix kept for the bins; with the configuration's sky-box flag set, screen clearing on and the six face bins disabled; otherwise screen clearing off, the box's matrix is the view matrix without its … |
| `Soldier_object.cpp` | 46 | 19,672 | `0x800a9b2c` | CSoldierObject, a soldier (game/CSoldierObject.h). Init sets the soldier's state, volumes, aim matrix and defaults; CleanUp frees the volumes and weapons and an attached helmet object. |
| `static_obj.cpp` | 50 | 14,828 | `0x800ae804` | CStaticObject, a scene object with a mesh and a transform (game/CStaticObject.h): doors, props and the base of weapons, thrown objects and hierarchical objects. It moves in one of three ways. |
| `staticobjfactory.cpp` | 12 | 8,568 | `0x800b21f0` | The static object templates and the object pools. PatchUpMVDFile byte-swaps a loaded motion data file in place (the header's count, a word at +4 and the relative flag, then each frame's position and rotation). |
| `Tank_object.cpp` | 19 | 2,476 | `0x800b4368` | CTankObject, with the class's vtable and the RTTI records of its chain (IDestructible .. CTankObject): the AI-doodad accessors and the hierarchical-tank cast (inline, emitted weak at the start of the file). |
| `thrown_obj.cpp` | 21 | 6,064 | `0x800b4d14` | CThrownObject, with its vtable and the RTTI records of its chain (IDestructible .. CThrownObject): the weak copies of its inline object type, cast and script-transform defaults; the deleted flag, Destroy, MarkForDestruction, SetVelocity, HandleBulletCollision and the update hooks; Draw and ConstrainVelocity. |
| `world_object.cpp` | 27 | 8,020 | `0x800b64c4` | CWorldObject, the scene node that owns the world's compartments and streams them in. |
| `orient.cpp` | 2 | 300 | `0x800b8418` | Angle interpolation on 24-bit fixed-point orientations (one full turn is 0x1000000). The shorter way round is taken by unwrapping one endpoint. |
| `pumhandler.cpp` | 16 | 9,084 | `0x800b8544` | The pop-up message handler, the user-message table and the subtitle queue. CUserMessageTable::Unload/Load (the record building in the inline CreateUMStructFromFile), the table's destructor and constructor, DisplaySubtitle (splits a text into queued subtitle lines), the weak dwi::list&lt;QueuedSubtitle> … |
| `UserInterface.cpp` | 24 | 19,496 | `0x800ba8c0` | The player's heads-up display, and the mission's landmark and time stamps ("X-Files text"). UserInterface is embedded in every player object. Draw updates it and draws its parts. |
| `popup.cpp` | 28 | 1,348 | `0x800bf4e8` | PopUpMessage from the constructor and destructor, Reset with its default placement, timing and colour, the setters, SetString and the getters, to MoveTop, Scroll (moving the message to its top line and stepping the property; Reset once the display time has run out) and UpdateDisplayTime. |
| `animated_volume.cpp` | 18 | 2,292 | `0x800bfa2c` | CAnimatedVolume, a bounding sphere with up to 24 per-bone boxes of an animated object. |
| `box.cpp` | 36 | 21,052 | `0x800c0320` | CVolBox, an oriented box (half sizes, three axes and a centre) as a collision volume: its tests against the other volumes, planes and lines, the distances of points and lines from it, and its setters. Functions are in the reverse of the image's order (deferred code generation). |
| `capsule.cpp` | 19 | 8,044 | `0x800c555c` | CVolCapsule, a capsule volume (an axis line and a radius). The file is compiled with -inline auto,deferred and RTTI: functions are emitted in reverse source order, so the source runs from the end of the image to its start. The destructor is the class's key function, so the file owns its virtual table and RTTI records. |
| `collision.cpp` | 10 | 2,696 | `0x800c74c8` | CCollision. ClearContacts returns every contact to the file's contact pool and counts them off. Test asks the first node's volume (of the kind the collision selects) to test the second's: in single mode once. |
| `csg_volume.cpp` | 21 | 4,928 | `0x800c7f50` | CCSGVolume, a collision volume made of a hierarchy object's sub-volumes. The whole file, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_10CCSGVolume; the destructor is the key function). |
| `fiber.cpp` | 23 | 5,176 | `0x800c9290` | CVolFiber, with its vtable and the RTTI records of IVolume and CVolFiber: the line's extents and the visibility through a box around them. |
| `sphere.cpp` | 23 | 5,304 | `0x800ca6c8` | CVolSphere, with its vtable and the RTTI records of IVolume and CVolSphere: the extents and the view-frustum test. |
| `world_volume.cpp` | 27 | 4,092 | `0x800cbb80` | CWorldVolume, the collision volume that holds the world's CDB objects in a dwi::list of sub-volumes and tests other volumes against each of them. |
| `bullet.cpp` | 11 | 556 | `0x800ccb7c` | CBullet, the base of every bullet in the scene. The whole file, with the class's virtual table and RTTI record (slot order from \_\_vt\_\_7CBullet; the destructor is the key function). First the weak copies of the class's inline virtuals that the table needs. |
| `bulletfactory.cpp` | 27 | 5,800 | `0x800ccda8` | CBulletFactory::GetBulletWeight (the projectile or thrown property table's first value) and DeleteBulletGUISprites, which deletes each property's GUI sprite unless an earlier property with the same sprite name already owns it, LoadBulletGUISprites, which shares or creates them (dropping projectile sprites whose … |
| `explosion.cpp` | 4 | 4,932 | `0x800ce450` | CExplosion, the visitor that applies an explosion to every scene node in its sphere. The file is compiled with -inline deferred,auto: functions are emitted in reverse source order, so the source runs from the end of the image to its start. |
| `impact_dtor.cpp` (`impact.cpp`) | 3 | 3,660 | `0x800cf794` | impact.cpp: the CImpact visitor. Visit looks at one scene node for the impact's closest target: not the owner, a node with a collision id and a script object; a soldier owner skips a soldier node of its own team (or of team 0). |
| `projectilebullet.cpp` | 30 | 5,752 | `0x800d05e0` | It is compiled with deferred inlining and written last function first (the image order is the reverse), which puts the render bins' RTTI names first in .rodata as in the original. |
| `thrownbullet.cpp` | 37 | 13,008 | `0x800d1c58` | CThrownBullet, with its vtable and the RTTI records of its chain (IDestructible .. CThrownBullet): the weak copies of its inline Init, bounding volumes, collision switch, attached light, damage, cast and velocity; the light-volume forwards and SomebodyCaughtYou. |
| `weapon.cpp` | 24 | 5,840 | `0x800d4f28` | CWeapon, with its vtable and the RTTI records of its chain (IDestructible .. CWeapon): the weak copies of its inline AsWeaponObject, GetPosition and Init; the muzzle-flash status; the infinite-ammunition flag, cooking, the sound type and the bullet speed; FireBullet and Update. |
| `weaponfactory.cpp` | 13 | 4,384 | `0x800d65f8` | CWeaponFactory::LoadWeaponObjects gives each weapon record a mesh, sharing one between records with the same mesh name, allocates the meshes with new[] and loads them from the repository. |
| `publisher.cpp` | 14 | 2,812 | `0x800d7718` | CPublisher, the subject/observer switchboard, with the out-of-line functions of ISubject and IObserver. |
| `scene.cpp` | 53 | 20,880 | `0x800d8214` | CScene, which holds every node of the level (lists of all nodes, static objects, animated objects and lights, the players, world and camera), updates and draws them, and finds their collisions. Changes asked for while the nodes are walked are queued (SModCommand) and run afterwards. |
| `destructor_queue.cpp` | 5 | 516 | `0x800dd3a4` | CDestructorQueue: objects marked for destruction wait a number of Execute calls before their Destroy virtual runs. The queue is a singleton holding an array of (object, delay) entries; IDestructible::MarkForDestruction adds an object with its delay unless it is already queued (then it reports the duplicate). |
| `Pause.cpp` | 13 | 3,468 | `0x800dd5a8` | The pause screen. SetState (pausing and resuming music and ambient sound, the master volume), the objective list (an objective's completion status read and set, an objective added from the objective-text table), PauseShutdown (the controller lock released, the studio's siren shut down), UnpauseGame, bIsGamePaused, … |
| `ShellMenu.cpp` | 137 | 42,248 | `0x800de334` | CShellMenu, the shell (front-end) menu between levels: the settings, cheats, level and medal state it passes to and from the menu screens (the IStudio calls), the saved game and the memory card dialogs, the briefing, credits and gallery movies, the level statistics, and starting, updating, drawing and shutting down … |
| `sound.cpp` | 62 | 17,116 | `0x800e9ba8` | The game's sound: music, streams, one-shot, impact and animation sounds, and loading and updating the AEMS sound banks. |
| `soundtable.cpp` | 9 | 2,336 | `0x800ede84` | CSoundTable: the two GetSoundEvent lookups (a binary search of the animation table by id, and of the key table by three values, retried with a looser key comparison up to three times), Init (loads the event and animation tables named by the level's resource 12, converts their byte order and relocates their record … |
| `MemoryCardGC.cpp` | 32 | 8,948 | `0x800ee7a4` | CMemoryCard, the game's memory card layer over the SDK's CARD library: probing and mounting a slot, the preference file ("MOHFLprefs": load, save, create, delete) and the numbered save games ("MOHFLxNNN": create with the C8 icon and comment header, iterate, open, delete), format, check and free-space queries. |
| `gcSystem.cpp` | 5 | 232 | `0x800f0a98` | GameCube side of the EA system module: critical sections and start-up. The critical section is a 28-byte MUTEX followed by its owner thread and a count; the global semaphore exists while any critical section does. |
| `renderlist.cpp` | 11 | 2,424 | `0x800f0b80` | CRenderList::Finish (each registered bin is finished, the largest amount of the list used so far is kept, and true returned) and FinishBin (a used bin links its tag chain into the list; its children are finished either way; the compiler inlines the recursion several levels deep). |
| `staticmesh.cpp` | 33 | 8,092 | `0x800f14f8` | CStaticMesh, the drawable mesh of the static, hierarchy and animated objects; CStaticAnimMesh, a mesh with one frame per animation step; and the mesh's render bins (CMSHMatBin, the file's materials, and CMshSimpleBin, the two file-level simple bins they are linked under). The unit is the whole file. |
| `debug_prof.cpp` | 21 | 5,636 | `0x800f3494` | The debug profiler: the per-frame profile history, the profiling timers, the debug statistics and their two render bins, and the static initialisation that names the profile bins. |
| `dmrender.cpp` | 16 | 1,024 | `0x800f4a98` | Display-mesh render objects: lighting (the three camera-space light directions and colours and the doubled ambient colour, and scaling its alpha), binding a mesh, cluster and morph objects, matrices, scale and flags, and the part list rebuilt when the geometry state changes. |
| `dmcluster.cpp` | 9 | 2,504 | `0x800f4e98` | The matrices of skinned ("cluster") meshes. The file is compiled with -inline auto,deferred: functions are emitted in reverse source order, so the source runs from the end of the image to its start. |
| `dmesh.cpp` | 22 | 5,464 | `0x800f5860` | CDMesh, the skinned mesh, and the render bins that draw it. The file is compiled with -inline auto,deferred and RTTI: functions are emitted in reverse source order, so the source runs from the end of the image to its start. |
| `dmgeom.cpp` | 3 | 484 | `0x800f6db8` | Dynamic mesh geometry: node states and the part list built from them. |
| `dmmorph.cpp` | 9 | 2,064 | `0x800f6f9c` | Morph targets of deformable meshes. |
| `ConfigGC.cpp` | 19 | 14,656 | `0x800f77ac` | Its initialised data (the axis, digital and analog button name tables, the default, current and visual configuration texts, the button types, the per-button configuration choices, the hotspot positions and the hotbox tables, in the original's order and with its values), then the controller configuration screen's … |
| `avplayer.cpp` | 18 | 4,268 | `0x800fb0ec` | avplayer.cpp's code (0x800fb0ec..0x800fbc1c..0x800fc198): the AV player's chunk callbacks for its decoder. StaticReleaseRCMPChunk returns a chunk's stream data and deletes it; StaticGetRCMPChunk forwards to the streamer's player. |
| `bigswizzler.cpp` | 2 | 1,044 | `0x800fc198` | NEW\_tBigSwizzlerTexture and DELETE\_tBigSwizzler. A "big swizzler" re-maps a texture's tiled layout for indirect texturing. |
| `bigyuvswizzler.cpp` | 3 | 2,216 | `0x800fc5ac` | tBigYUVSwizzler\_DrawSetup, the GX state for drawing a YUV movie frame through two "big swizzler" indirect lookups. |
| `framework.cpp` | 2 | 8 | `0x800fce54` | FRAMEWORK hooks; both are empty in this build. Whether FRAMEWORK is a class or a namespace is not known; the mangled names fit either. |
| `hwvideodisplaylist.cpp` | 11 | 2,712 | `0x80102290` | GCHW\_VD, the hardware video display. RCMP::MOHFL\_VD\_create makes a GCHW\_VD over the screen's render mode, allocated through VIDEO\_DRIVER's class operator new (the RCMP system's allocation hook with an empty name). |
| `rcmp_main.cpp` | 9 | 3,044 | `0x8010370c` | OPTION\_PARSING\_PLAYER::Play shows a movie frame by frame until it ends or a skip is requested, keeping frame-rate statistics that it prints at the end. The software path creates a GCSW display on the front buffer (clearing it once, through the guarded function static FirstTime). |
| `rcmp_mpc_codec.cpp` | 17 | 3,880 | `0x801042f0` | The MPEG codec behind RCMP::MPC\_CODEC\_create. |
| `rcmpbase.cpp` | 14 | 1,004 | `0x80105258` | RCMP (the movie player) base, the whole of rcmpbase.cpp: the global RCMP\_SYSTEM (allocation hooks; its static initialisation registers the weak destructor), the CODEC\_IDATA and CHUNK constructors, and the decoder that feeds stream chunks to the chosen codec (a pending chunk first, otherwise the get callback), forwards … |
| `swvideodisplaylist.cpp` | 9 | 1,748 | `0x801080c8` | GCSW\_VD, the software video display. RCMP::GCSW\_VD\_create allocates a GCSW\_VD through the RCMP system's allocator hook and constructs it inline: decoder, frame, display target and buffer kept, and the picture centred on the target (half the target height, as the target is interlaced). |
| `audioplayer.cpp` | 5 | 652 | `0x8010879c` | RCMP::AUDIO\_PLAYER: the movie player's audio, a tap-mode sound stream fed from a buffer allocated through the RCMP system hook. RCMP, AUDIO\_PLAYER and RCMP\_SYSTEM are named by the mangled symbols; the members and the system hook's parameters (name, size, two zeros and the system's user value) are inferred. |
| `loadelf.cpp` | 2 | 1,008 | `0x80108a28` | LoadElf::Get, the fixed load address of a module (0x80003100), and LoadElf::RunModule, which loads an ELF file from the disc over the running program and jumps to it. The header (one 4 KB read into a 32-byte aligned buffer) must carry the ELF magic. |
| `dvdStatus_base.cpp` (`dvdStatus_base.c`) | 5 | 2,988 | `0x80108e18` | dvdStatus\_base.c (compiled as C++): the disc error screen. DrawMessage sets up one replacing TEV stage, measures the message (the widest of its lines, each character's width scaled by the font size over the cell width plus the spacing), centres it on the frame buffer, moves the line down by the font's leading at the … |
| `animplayer.cpp` | 18 | 4,880 | `0x801099c4` | CAnimatedPlayer, with its vtable and the RTTI records of its chain (IDestructible .. CAnimatedPlayer): the weak copies of its empty UpdateAI and its AsAnimatedPlayerObject casts; CommitUpdate, AttemptUpdate, BeginUpdate, the bounding volumes, the flocking parameters and UpdateAnimation; Draw and HandleBulletCollision. |
| `clsn_table.cpp` | 0 | 0 | `0x801707a0` | The file record clsn\_table.cpp opens the original's .rodata at 0x801707a0 (g\_theCollisionTable) and has no code. |
| `keymap.cpp` | 0 | 0 | `0x80184fe0` | The input tables. The file record keymap.cpp opens the original's .data at 0x80184fe0 (masterEventTable, then g\_config\_keymap) and has no code (link order input.cpp &lt; keymap.cpp &lt; UISActionProcess.c). |
| `gcscratchpad.cpp` | 0 | 0 | `0x801f30e0` | The 16 KB scratch pad and its bounds. The file record gcscratchpad.cpp opens the original's .bss at 0x801f30e0 (g\_scratch\_pad) and its .sdata at 0x8034e2c0 (SPR\_BEGIN, SPR\_END), and has no code. Users take SPR\_BEGIN as a work buffer (AIObject's A\* queue, scene.cpp's active list). |
| `UISError.c` | 0 | 0 | `0x8034ea88` | The UI script runtime's error hook. The file record UISError.c opens the original's .sbss at 0x8034ea88 (RuntimeErrorFnc) and has no code; UIStudio.c clears it. The hook's signature is not known. |
<!-- /sync_docs:game_units -->

### `src/ea/`

<!-- sync_docs:ea_units -->
| File | Functions | Bytes | Address | What it is |
| --- | ---: | ---: | --- | --- |
| `pathxSND.c` | 18 | 4,972 | `0x800e883c` | EA's path (track) player, compiled as C++ ('-lang c++') with '-inline auto', exceptions on (every function has an exception record), lmw/stmw on and read-only strings (PATHX\_createtrack's strings sit in .rodata and .sdata2; no other function has a string), in image order. |
| `gc_idct.cpp` (`gc_idct.asm`) | 2 | 824 | `0x800fce60` | gc\_idct.asm: the paired-single 8x8 inverse DCT used by the MPEG decoder. The original is an assembly file; it is written here as CodeWarrior assembly functions, transcribed from the disassembly. |
| `getbits.cpp` | 7 | 1,888 | `0x800fd198` | MPEG-2 decoder: the bit reader, over a buffer in memory (no refills or file reading). |
| `getblk.cpp` | 4 | 8,196 | `0x800fd8f8` | MPEG-2 decoder: the DCT coefficient decoders, with coefficients scaled for the game's IDCT. |
| `gethdr.cpp` | 6 | 4,180 | `0x800ff8fc` | MPEG-2 decoder: the sequence, picture and slice header parsers. |
| `getpic.cpp` | 5 | 4,300 | `0x80100950` | MPEG-2 decoder: picture decoding and the frame buffers, around the game's MPC\_CODEC\_INTERNAL frame objects. |
| `getvlc.cpp` | 7 | 2,164 | `0x80101a1c` | MPEG-2 decoder: the variable-length code tables and their readers. |
| `idct.cpp` | 1 | 232 | `0x80102d28` | MPEG-2 decoder: the clip table of the fast IDCT (the transform itself is gc\_idct.cpp). |
| `motion.cpp` | 3 | 2,300 | `0x80102e10` | MPEG-2 decoder: motion vector decoding. |
| `rcmp_mpc_codec_chunk_types.cpp` | 1 | 28 | `0x80105218` | Looks a chunk type up in the movie codec's table, whose one entry is 'MPCh'. |
| `rcmp2real.cpp` | 1 | 36 | `0x80105234` | RCMP\_SYSTEM::SetREALDefaults: route RCMP's allocation through the REAL memory manager. |
| `recon.cpp` | 2 | 10,884 | `0x80105644` | MPEG-2 decoder: motion compensation for frame and field pictures. |
| `path.c` | 25 | 21,644 | `0x8010acd4` | EA's music path player, which plays a song's tracks along the nodes of a map file. |
| `filedev.cpp` | 14 | 2,636 | `0x801478a0` | EA's file device (filedev.cpp). initfiledev starts the read thread (8 KB stack, priority 2) with its 32-message queue and killfiledev suspends it. |
| `filesys.cpp` | 31 | 7,136 | `0x801482ec` | EA's file system: default memory callbacks that abort with a message, initialisation (installing the default callbacks when none are set, allocating the device's memory through the callback, or taking caller-supplied memory), the memory overhead for a number of handles and operations, and shutdown. |
| `syncfile.cpp` | 9 | 1,100 | `0x80149ecc` | Synchronous file operations on top of the asynchronous FILESYS layer. Block transfers are split into chunks of at most 0x8000 bytes; the completion callback queues the next chunk, and the caller waits until none is left. The context layout is inferred from the stack offsets; its type and member names are not original. |
| `locatbig.cpp` | 6 | 1,900 | `0x8014a318` | BIG archive headers: format detection (0xC0FB, "BIGF", "BIG\0"), header size, and the optional trailing debug tag (a letter and a three-digit version, then a 32-bit value). |
| `hlafile.cpp` | 12 | 4,324 | `0x8014aa84` | EA's asynchronous file layer: the completion callbacks of the file-system operations (a whole-file load opens, sizes and allocates a buffer when asked, reads in 32 KB steps and closes; a read reads in 32 KB steps; a finished request reports to its callback or is freed when it was cancelled before being released), … |
| `stream.cpp` | 25 | 8,804 | `0x8014bb68` | EA's streaming layer: a ring buffer filled from queued file or memory requests, whose chunks are handed out to taps by type. |
| `hlsfile.cpp` | 10 | 1,384 | `0x8014ddcc` | High-level file services: existence, size and whole-file loads (optionally returning the size), and BIG archive headers, each run as an atomic FILESYS operation. Allocation goes through gFileSysOpts. The request record's members are inferred from offsets and are not original. |
| `fontinit.cpp` | 2 | 132 | `0x8014e334` | FONT\_init/FONT\_restore: create the standard font once and destroy it again at exit. |
| `fontcreate.cpp` | 2 | 120 | `0x8014e3b8` | FONT\_create/FONT\_destroy: forward to the current font driver's hooks. |
| `fontdriver.cpp` | 1 | 8 | `0x8014e430` | FONT\_installdriver: select the font driver. |
| `fontchar.cpp` | 1 | 72 | `0x8014e438` | The built-in font, a whole "FNTG" font file (0x1cf0 bytes, no pointers), read by fontinit.cpp; the original groups it with this file's FONT\_bsearch. |
| `fontdraw.cpp` | 5 | 2,352 | `0x8014e480` | FONT\_switchcase, a file-local helper that gives the other case of an ASCII or Latin-1 letter (0 for any other character), the 8-bit text entry points (FONT\_drawtexta and FONT\_getrecta forward to the templated drawers for unsigned char text, FONT\_drawtexta with no user data), and the weak FONT\_getrectx&lt;unsigned char> … |
| `fontkern.cpp` | 1 | 240 | `0x8014edb0` | FONT\_getkern, the kerning between a character and the next one. A font either stores each character's kerning pairs in its own list (found through the character's kerning index) or keeps one table of pairs keyed by both characters. FONT\_getkern is named by its symbol. |
| `fontnull.cpp` | 1 | 4 | `0x8014eea0` | The null font driver: a draw entry that does nothing. |
| `pad.cpp` | 3 | 84 | `0x8014eea4` | REAL pad interface on the platform layer. gPadStatus holds one 12-byte status record per controller (the size of Dolphin's PADStatus). |
| `ipad.cpp` | 3 | 540 | `0x8014eef8` | REAL pad driver: the sampling callback iPADVBLUpdate reads and clamps each controller's status and copies it into vgPadStatus unless the read failed (error -3); iPAD\_init (once) clears both status arrays, marks every controller as not connected (error -1), installs the callback and sets the sampling rate. |
| `random.cpp` | 1 | 340 | `0x8014f114` | The game's own 192-bit add-with-carry random generator (the same algorithm as the sound library's iSNDrandom in srandom.c). Compiled with GC 1.3 (the original keeps `addi r7,r4,0`, which 1.3.2 folds). Step 1's first carry-in is zero: `c = a + 1; ... |
| `memclass.cpp` | 2 | 592 | `0x8014f268` | REAL memory classes. MEMCLASS\_create lays out a class in a block of memory: the LOW block holds the class record, one free block covers the rest, and an empty HIGH block ends the range. |
| `memunused.cpp` | 1 | 64 | `0x8014f4b8` | MEM\_totalunused: the free bytes left in a memory class (the default class when flags is 0). |
| `memalloc.cpp` | 5 | 836 | `0x8014f4f8` | EA's memalloc.cpp: MEM\_tailsize, the tail size of the memory class selected by the low six flag bits (the MEMCLASS word at +0x30), and the file-local MEM\_allocaligna, the allocator behind MEM\_allocalign/MEM\_alloc/MEM\_allocz. |
| `memfree.cpp` | 1 | 336 | `0x8014f83c` | MEM\_free: frees a block, merging it with free neighbours on both sides, and when the block before it is in use moves the freed block's header down to just after that block's (aligned) data, then returns it to the class's free list. |
| `resize.cpp` | 1 | 360 | `0x8014f98c` | MEM\_resize shrinks or grows a block in place (a size of -1 means as large as possible), absorbing a free block after it, moving the block's tail data to the new end, and splitting off the rest as a free block when it is large enough. |
| `meminit.cpp` | 1 | 136 | `0x8014faf4` | MEM\_init: take the largest block the OS heap can give and make it the default memory class, freeing everything again at exit (MEM\_restore). |
| `meminitadr.cpp` | 1 | 80 | `0x8014fb7c` | MEMCLASS\_create's parameter types are not established; the arguments are passed exactly as the original call passes them. |
| `memrestore.cpp` | 1 | 372 | `0x8014fbcc` | MEM\_restore (registered by MEM\_init as an exit handler): clear duplicate memclass entries, then remove every class from 62 down to 0 and give the OS-heap block behind it back. |
| `memblock.cpp` | 1 | 44 | `0x8014fd40` | MEM\_initblock: write a block header ('BM', flags, size and the neighbour links) and return the block's total length. The name and tail-size arguments are not stored. |
| `memlist.cpp` | 5 | 464 | `0x8014fd6c` | Free list of a REAL memory class: a circular list through the free blocks' list links, kept in address order, with the class's 'BS' sentinel (size 0x7fffffff) as head and tail. |
| `memstd.cpp` | 1 | 8 | `0x8014ff3c` | MEM\_size: the size recorded in an allocation's block header. |
| `bmem.cpp` | 4 | 680 | `0x8014ff44` | Block pools: fixed-size elements carved from pools that are chained to a BPoolMan, with a circular free list. |
| `aramalloc.cpp` | 4 | 1,304 | `0x801501ec` | ARAM allocator (aramalloc.cpp): pool managers, pools and allocations. A pool keeps a free list and a used list of ARAM ranges; range nodes come from a BPoolMan. ARAM\_alloc\_node rounds the request up to the manager's alignment and tries each pool in turn. |
| `initosalloc.cpp` | 4 | 380 | `0x80150704` | Sets up the OS heap for the REAL memory system and routes MSL's \_\_sys\_alloc to it. iGC\_OsMemory is the memory reserved for the OS heap (8 KB). |
| `memcopy.cpp` | 1 | 1,332 | `0x80150880` | MEM\_copy: forward copy using the widest access the relative alignment of source and destination allows (bytes, halfwords or words), after aligning the source. |
| `memfill.cpp` | 1 | 492 | `0x80150db4` | MEM\_fill: store `value` over a block, aligning up to 32 bytes with byte, halfword and word stores, then in 32-byte blocks, then the tail. The value is stored as given (callers pass a replicated pattern). |
| `memmove.cpp` | 1 | 176 | `0x80150fa0` | MEM\_move: copy that allows overlap (backwards when the destination starts inside the source). |
| `memclear.cpp` | 1 | 40 | `0x80151050` | MEM\_clear: zero a block of memory. |
| `abortmsg.cpp` | 2 | 400 | `0x80151078` | REAL abort messages: format the message, then hand it to the abort hook (REAL\_abortmessage) or print it with the recorded file and line and exit (SYSTEM\_abortmessage). |
| `debugger.cpp` | 1 | 4 | `0x80151208` | DEBUG\_break: an empty hook in this build. |
| `printn3.cpp` | 1 | 40 | `0x8015120c` | REAL print output devices: the device table (an empty first slot, then the print console and the debugger) and the output function both devices use, which hands the text to OSReport. |
| `printstr.cpp` | 7 | 1,692 | `0x80151234` | REAL print channels. PRINT\_movechannel, a channel's enable switch. Channel 0 switches all 64 channels and channel 1 every channel marked as grouped; any other channel switches only itself. The function is file-local. The functions are named by the mangled symbols. |
| `exit.cpp` | 4 | 488 | `0x801518d0` | REAL exit handlers: up to 64 functions, run in reverse order of slot on restore or exit. |
| `stricmp.cpp` | 1 | 132 | `0x80151ab8` | EA's case-insensitive string compare: returns the first difference of the lowered characters, or 0 at the end of the first string. The upper-case test macro and the lowering helper are inferred from the code (the test and the value promote the character separately; the second string is read first). |
| `cpudetect.cpp` | 1 | 80 | `0x80151b3c` | CPU\_detect: fills the CPU information record from the bus clock word at 0x800000fc. |
| `inittmr.cpp` | 5 | 524 | `0x80151b8c` | REAL timer set-up: a periodic OS alarm posts a message to the timer thread, which runs the registered timer handlers. |
| `initvblt.cpp` | 1 | 104 | `0x80151d98` | ttDoVTimerMsg: the vertical-blank timer tick; counts and calls up to eight registered subscribers. |
| `timer.cpp` | 2 | 16 | `0x80151e00` | REAL timer queries. |
| `timerthread.cpp` | 4 | 352 | `0x80151e10` | The REAL timer thread: a message loop that runs the timer handlers until it is told to stop. The OS structures are the SDK's (dolphin/os.h). |
| `threads.cpp` | 4 | 360 | `0x80151f70` | REAL thread helpers: record the main thread, the alarm handler that wakes a sleeping thread, THREAD\_yield (yield when the delay is zero ticks, else sleep on a signal until an alarm fires) and THREAD\_iscurrent (compare the current thread with the given one: null means the main thread, -1 the current one). |
| `mutex2.cpp` | 4 | 156 | `0x801520d8` | REAL mutexes on OS mutexes; destroying one poisons its first word. The record's layout is inferred from offsets. OSMutex is the SDK's (dolphin/os.h). |
| `systask.cpp` | 4 | 772 | `0x80152174` | Synchronous system tasks: a table of 16 callbacks that SYNCTASK\_run calls once their tick deadline has passed. The entry layout is inferred from the offsets; its type and member names are not original. |
| `signals.cpp` | 3 | 148 | `0x80152478` | REAL signals on an OS message queue with a single slot. The record's layout is inferred from offsets. |
| `ssysinit.c` | 5 | 3,032 | `0x8015250c` | Sound system options, start-up, shutdown and state query. SNDSYS\_getopts asks the platform for its output capabilities once (function statics), then sets three options, records the options as applied and gives the caller the system record (limits, options and hooks), returning the capabilities result. |
| `ssysserv.c` | 3 | 292 | `0x801530e4` | Sound server clients: callbacks run by SNDSYS\_service. |
| `ssysreal.c` | 4 | 844 | `0x80153208` | Hooks the sound system into the REAL runtime: a system task that services the sound system, an abort-message hook and an exit handler; then SNDSYSI\_100hzserver, the sound system's 100 Hz tick. |
| `sserver.c` | 2 | 104 | `0x80153554` | Sound server critical sections: the sound mutex with a nesting count in sndgs. |
| `sclnt100.c` | 2 | 248 | `0x801535bc` | 100 Hz clients of the sound system: a callback list in sndgs. |
| `susercb.c` | 3 | 424 | `0x801536b4` | User-data clients of the sound system: a callback list in sndgs; and SNDI\_validrendermode, which advances an index over the system's render modes to the next one compatible with a patch's wanted mode flags (the 0x71c and 0xe0 groups, and flag 0x80 only for one-channel headers). The patch header is game/SNDBank.h's. |
| `saems.c` | 47 | 14,380 | `0x8015385c` | The AEMS (audio event module system) runtime, compiled as C++ ('-lang c++', the symbols are mangled), '-inline auto', in image order: the system's install and removal, module bank resolution and removal, events, globals, parameters and triggers; the 100 Hz timer and the module updaters (counter to random). |
| `saemsbnk.c` | 2 | 1,800 | `0x80157088` | EA's AEMS bank player file: SNDAEMSI\_updateplayerbank starts the player's sound from its bank on a rising play input (with play settings from the clamped pitch, volume, position, effect, filter, time and, from bank version 9, dry inputs), stops it on a zero input, and while playing reports the time remaining and the … |
| `saemsstr.c` | 9 | 3,724 | `0x80157790` | EA's AEMS streaming file saemsstr.c: SNDAEMS\_streamrestore removes the stream task and destroys every stream and its status record; SNDAEMSI\_streamgethandle gives a player a free stream, or takes the lowest priority one when the request outranks it; SNDAEMSI\_streamdying detaches a stream's player. |
| `saemsamb.c` | 1 | 584 | `0x8015861c` | EA's AEMS module-bank install (saemsamb.c): SNDAEMSI\_addmodulebank takes the first free slot of sndaems's 16 bank pointers, registers the bank's patch and MIDI sound banks with SNDbankadd (failing with its result), asks the caller's allocator for the final block (smaller when one sound bank reports 7, so only its … |
| `saemsmbf.c` | 3 | 1,108 | `0x80158864` | EA's AEMS asynchronous module-bank loader (saemsmbf.c). SNDAEMSI\_asyncloadmodulebank records the request (file and stream names and offsets, load buffer, allocator), takes the first free bank slot, opens the file and registers SNDAEMSI\_almbservice with the sound server; the service steps through the load. |
| `smemhigh.cpp` | 1 | 36 | `0x80158cb8` | SNDMEM\_gethighwater: the highest share (percent) of sound memory in use. |
| `smemman.c` | 4 | 968 | `0x80158cdc` | EA's sound memory manager (smemman.c): the pool is laid out in caller memory with a table of (offset, size) allocation records at its end, indexed downward (the count kept as a negative number). |
| `slinklst.c` | 7 | 604 | `0x801590a4` | Doubly linked lists with head, tail and count, and (at the end of the file) unsigned 64-bit multiply/divide helpers. |
| `spoutlat.c` | 1 | 60 | `0x80159300` | SNDPROFILE\_outputlatency: the platform's output latency once the sound system is running. |
| `sballoc.c` | 2 | 132 | `0x8015933c` | Bank slots: find a free slot, and look up a patch through a bank's table of self-relative offsets (game/SNDBank.h). |
| `sbadd.c` | 2 | 576 | `0x801593c0` | SNDbankadd: register a bank whose header is in memory, download its sample data to sound memory in 4 KB pieces and resolve its patches; and the user-data callback run for each timbre of a patch. |
| `sbremove.c` | 1 | 360 | `0x80159600` | SNDbankremove: unload a bank (or every bank for -1): stop its voices, run the user-data callbacks for each timbre of each patch, and free its sample memory. The struct names come from the mangled symbols. |
| `sbvalid.c` | 1 | 100 | `0x80159768` | SNDBANKI\_valid: 0 when a bank slot holds a usable bank, -8 for a bad or empty slot, -18 while the bank is still loading. |
| `sbhdrsze.c` | 1 | 28 | `0x801597cc` | SNDbankheadersize: a loaded bank's header size. |
| `sbhdrcpy.c` | 1 | 136 | `0x801597e8` | SNDbankheadercopy: copy a bank's header to new memory and use that copy. |
| `sbpatinf.c` | 1 | 228 | `0x80159870` | SNDBANK\_patchinfo: describe a bank patch's sample format, attributes and data, dropping the per-channel buffers that the header conversion allocates. |
| `sresopat.c` | 1 | 152 | `0x80159954` | SNDBANKI\_asyncresolvepatch: walk a patch's timbres and, for each one whose flags at offset 24 of the parsed header match the mask, resolve its sample asynchronously and run the user-data callback. The struct names come from the mangled symbols; the header is game/SNDBank.h's. |
| `sbasync.c` | 8 | 3,132 | `0x801599ec` | The asynchronous sound-bank loader, sbasync.c: completing and issuing the ring of four file reads, then SNDBANKI\_asyncxferhdr, which copies the completed reads into the bank header (one chunk each, the last one possibly short) until the header is complete. |
| `sbplay.c` | 1 | 176 | `0x8015a628` | SNDBANK\_play: play a patch of a loaded bank. BANKVER5, TAGGEDPATCH and SNDPLAYOPTS are named by the mangled symbols (game/SNDBank.h). |
| `spktplay.c` | 11 | 2,512 | `0x8015a6d8` | The packet player: the memory a player needs (a 100-byte record, 24 bytes per packet and the platform's share), creating a player in caller-supplied memory, starting it (validating the render mode, allocating a voice and setting it up from the format, attributes and options, picking the primary channel), submitting a … |
| `spktctoh.c` | 1 | 148 | `0x8015b0a8` | SNDPKTPLAYI\_voicetopackethandle: the packet player that owns a voice, or -1. |
| `sst.c` | 15 | 4,172 | `0x8015b13c` | Sound streams: stream lookup and teardown, the chunk release callback, the frames callback that advances the current request (finishing it, or after 200 passes, onto the stream's finished list) and carries surplus frames to the next one, and the header parser, which moves to the next request, converts the chunk's … |
| `sstgetrp.c` | 1 | 108 | `0x8015c188` | SNDSTRMI\_getrequestptr: find a queued request by id in its stream's request list (the stream index is the id's low byte). |
| `sstovrhd.c` | 2 | 148 | `0x8015c1f4` | Memory needed by a stream (40 bytes per channel plus 272), its packet player, and (non-tap streams) its file stream. |
| `sststat.c` | 1 | 244 | `0x8015c288` | SNDSTRM\_status: a stream's state, current request and buffered time (ms, from the packet player or, when that is empty, the file stream). |
| `sstrstat.c` | 1 | 308 | `0x8015c37c` | SNDSTRM\_requeststatus: a queued request's state (0 idle, 1 queued, 2 playing, 3 unknown) and its positions in milliseconds. |
| `ssthold.c` | 1 | 104 | `0x8015c4b0` | SNDSTRM\_modifyhold: change a queued stream request's hold value. The request's layout is not known; it is accessed through an inferred offset. |
| `sstqreqi.c` | 1 | 44 | `0x8015c518` | SNDSTRM\_queuerequestid: queue stream data by request id. |
| `sstqmem.c` | 1 | 44 | `0x8015c544` | SNDSTRM\_queuemem: queue stream data that is already in memory. |
| `sstcrtap.c` | 1 | 64 | `0x8015c570` | SNDSTRM\_createtap: create a stream on the caller's file stream (tap mode). |
| `sstvol.c` | 1 | 80 | `0x8015c5b0` | SNDSTRM\_vol: store a stream's volume and apply it to its voice. |
| `sstautov.c` | 1 | 116 | `0x8015c600` | SNDSTRM\_autovol: store a stream's volume and fade it on its voice (the time is given in tenths). |
| `sstgetpv.c` | 1 | 80 | `0x8015c674` | SNDSTRM\_getprogvol: a stream's program volume, from its voice or else the value stored in the stream record. |
| `sst3dpos.c` | 1 | 100 | `0x8015c6c4` | SNDSTRM\_3dpos: store a stream's 3D position (azimuth and elevation) and apply it to its voice. |
| `sstpmult.c` | 1 | 80 | `0x8015c728` | SNDSTRM\_pitchmult: store a stream's pitch multiplier and apply it to its voice. |
| `sstrmdry.cpp` | 1 | 80 | `0x8015c778` | SNDSTRM\_drylevel: store a stream's dry level and apply it to its voice. |
| `sstfxlev.c` | 1 | 96 | `0x8015c7c8` | SNDSTRM\_fxlevel: store a stream's effect level and apply it to its voice. |
| `sstlowp.c` | 1 | 80 | `0x8015c828` | SNDSTRM\_lowpass: store a stream's low-pass setting and apply it to its voice. |
| `ssthighp.c` | 1 | 80 | `0x8015c878` | SNDSTRM\_highpass: store a stream's high-pass setting and apply it to its voice. |
| `ssttmul.c` | 1 | 80 | `0x8015c8c8` | SNDSTRM\_timemult: store a stream's time multiplier and apply it to its voice. |
| `sstsetgl.c` | 1 | 76 | `0x8015c918` | SNDSTRM\_setgreedylevel: pass a stream's greedy level to its file stream. |
| `smasterv.c` | 1 | 160 | `0x8015c964` | SNDmastervol: set the master volume and recompute every playing voice. |
| `seffect.c` | 3 | 568 | `0x8015ca04` | Effect buses: bus records (20 bytes, two per group: the mixer's and the DSP's, in sndgs), their set-up and master send levels. |
| `sautovol.c` | 1 | 180 | `0x8015cc3c` | SNDautovol: fade a sound's volume over `time` updates on every platform voice. |
| `svol.c` | 1 | 196 | `0x8015ccf0` | SNDvol: sets the volume of every channel playing a voice's patch, skipping the work when a channel already has that volume. |
| `sgetpvol.c` | 1 | 76 | `0x8015cdb4` | SNDCTRL\_getprogvol: a voice's program volume (-8 when the handle has no voice). |
| `sctrldry.cpp` | 1 | 140 | `0x8015ce00` | SNDCTRL\_drylevel: set the dry level on every platform voice of a sound; returns the voice index (or the negative error from the lookup). |
| `spitch.c` | 1 | 168 | `0x8015ce8c` | SNDpitchmult: set the pitch multiplier on every platform voice of a sound (stopping early when it is unchanged). |
| `stimemul.c` | 1 | 144 | `0x8015cf34` | SNDCTRL\_timemult: set the time multiplier on every platform voice of a sound. |
| `sfxlevel.c` | 1 | 172 | `0x8015cfc4` | SNDfxlevel: set a sound's send level to an effect bus on every platform voice. |
| `slowpass.c` | 1 | 108 | `0x8015d070` | SNDCTRL\_lowpass: set the low-pass cutoff on every platform voice of a sound; returns the voice index (or the negative error from the lookup). |
| `shipass.c` | 1 | 108 | `0x8015d0dc` | SNDCTRL\_highpass: set the high-pass cutoff on every platform voice of a sound; returns the voice index (or the negative error from the lookup). |
| `sstop.c` | 1 | 92 | `0x8015d148` | SNDstop: stop every platform voice of a sound; returns the voice index (or the negative error from the lookup). |
| `sstopall.c` | 1 | 112 | `0x8015d1a4` | SNDstopall: stop every voice. |
| `sover.c` | 2 | 280 | `0x8015d214` | SNDover: whether a sound handle has finished (no voice plays it). |
| `s3dlow.c` | 1 | 192 | `0x8015d32c` | SND3dpos: set a sound's 3D position on every platform voice (azimuth relative to the voice's base azimuth, distance clamped to 15 bits). |
| `sctlfilt.c` | 1 | 108 | `0x8015d3ec` | SNDCTRL\_filteradd: add a filter on every platform voice of a sound; returns the voice index (or the negative error from the lookup). |
| `splysdef.c` | 1 | 92 | `0x8015d458` | SNDplaysetdef: default play options. |
| `sattrdef.c` | 1 | 124 | `0x8015d4b4` | SND\_attrsetdef: default sound attributes. |
| `salloc.c` | 3 | 2,192 | `0x8015d530` | The voice allocator (salloc.c, whole file). SNDVOICEI\_alloc reserves count voices in [first, last): free voices first (oldest start time), then by stealing voices of a lower priority (oldest first among equals. |
| `scalcfx.c` | 1 | 128 | `0x8015ddc0` | SNDI\_calcfxlevel: a voice's send level to an effect bus (bus level times the voice's two per-bus levels). |
| `slib.c` | 1 | 192 | `0x8015de40` | iSNDcalcvol: a voice's output volume from its sound, program and envelope volumes and the master volume (each out of 127), then through its optional volume oscillator and volume curve. |
| `srrange.c` | 1 | 92 | `0x8015df00` | randrange: a random value in [-range, range), with range clamped to [0, 0x10000]. |
| `scalcpitch.c` (`sclcptch.c`) | 2 | 436 | `0x8015df5c` | sclcptch.c (0x8015df5c): iSNDdetunetolinear converts a detune in cents to a linear pitch factor (4096 at no detune: whole octaves double or halve it, the remaining cents index the sndcents table), and iSNDcalcpitch works out a voice's pitch - when it is not yet known, the detune plus the pitch-bend wheel (through the … |
| `spatkey.c` | 1 | 148 | `0x8015e110` | iSNDpatchkey: step \*key through the platform voices that play the same patch as a voice (or yield the voice itself once when it has no patch). |
| `sgetdata.c` | 1 | 248 | `0x8015e1a4` | SNDI\_getb: read a big-endian signed integer of 1 to 3 bytes (wider values are returned unextended). |
| `sgettag.c` | 1 | 264 | `0x8015e29c` | SNDI\_gettag: read the next tag of a sound header tag stream (252 = padding, 253/254 = markers without data, 255 = end). Small values (up to 4 bytes) are decoded; data points at the tag's payload. |
| `stpparse.c` | 1 | 1,676 | `0x8015e3a4` | SNDI\_parsetimbre (stpparse.c): parses a timbre's tag stream into its patch header. Tags 0..37 and 128..167 keep their last value and data pointer (with the defaults below); tag 20 also appends a (data, length) pair, tags 152..155 set four (data, length) pairs, tag 254 ends the timbre (the result is 1). |
| `stagpat.c` | 2 | 1,776 | `0x8015ea30` | EA's stagpat.c: SNDBANKI\_playtimbre starts one timbre of a patch on the first render mode that has a free voice. |
| `spat2hdr.c` | 1 | 1,048 | `0x8015f120` | SNDI\_patchtohdr (the whole of spat2hdr.c): converts a tagged patch into a sample format, attributes and description. The three records are cleared and given their defaults (24000 Hz, one channel, type 7, render mode 0x200), then the patch's tags are read. |
| `satospkr.c` | 2 | 784 | `0x8015f538` | Azimuth-to-speaker volume tables. SNDI\_precalcaztospkrvol fills sndaztospkr: for each of 256 azimuths (azimuth = i \* 256 in 16-bit turns) it pans between the two speakers whose configured azimuths (sndgs.opts.azimuths[speakers - 1], ascending) bracket it, wrapping between the last and the first speaker. |
| `spantoaz.c` | 1 | 20 | `0x8015f848` | Pan position (0-127) to azimuth, by table. |
| `ssine.c` | 1 | 124 | `0x8015f85c` | Integer sine: a quarter-wave table of 257 entries; bits 8-9 of the angle select the quadrant. |
| `srandom.c` | 2 | 432 | `0x8015f8d8` | The sound library's random generator state: six words seeded by adding a value to each original word (iSNDrandom steps it with add-with-carry). |
| `SNDI_sin.c` | 1 | 124 | `0x8015fa88` | Sine by Taylor series after reducing the argument below 2\*pi. |
| `SNDI_cos.c` | 1 | 124 | `0x8015fb04` | Cosine by Taylor series after reducing the argument below 2\*pi. |
| `SNDI_root1x.c` | 1 | 116 | `0x8015fb80` | sqrt(1 + x) by its binomial series; each term is the previous one times a coefficient and x. |
| `SNDI_findprime.c` | 1 | 152 | `0x8015fbf4` | The first prime at or above a \* b / 1000 (at least 3). Divisors are tried up to an integer square root found by stepping i \* (i - 1). |
| `SNDI_mult16.c` | 1 | 44 | `0x8015fc8c` | SNDI\_findmult16: a prime-based length rounded to a multiple of 16. |
| `sexithndl.c` | 1 | 32 | `0x8015fcb8` | SNDREAL\_exithandler: shuts the sound system down at exit (SNDSYS\_restore). |
| `slinkmix.c` | 1 | 88 | `0x8015fcd8` | Installs the main-CPU mixer entry points. The pointers' types are not established here; they are stored as addresses. |
| `smixer.c` | 14 | 3,984 | `0x8015fd30` | The software mixer. MIX\_create takes the mixer's options, allocates the aligned work and mix buffers and the voice records and gives every output a float-to-integer stage; MIX\_destroy frees them. MIX\_reset installs the plain mixing and decoding routines. MIX\_playinit prepares a voice. |
| `smixfx.c` | 4 | 1,308 | `0x80160cc0` | The mixer effects. SNDMIXI\_fxinit clears the effect state and, for a version 10 header, counts the filters in the module list. SNDMIXI\_modlapifxadd runs the effects for a block. |
| `smixfram.c` | 1 | 80 | `0x801611dc` | MIX\_getframe: ask a mixer channel's source for its current frame (-1 when it has no frame callback). MIX\_getwetbuffer before it belongs to smixfx.c. |
| `smixptch.c` | 1 | 216 | `0x8016122c` | MIX\_setpitch: set a mixer channel's pitch (at most 4.0 in 16.16), creating its resampling stage on first use. |
| `smixtmul.c` | 1 | 64 | `0x80161304` | MIX\_settimemult: set a mixer channel's time-stretch ratio when it has a time-stretch stage. |
| `smixhip.c` | 1 | 220 | `0x80161344` | MIX\_sethighpass: set a mixer channel's high-pass cutoff, creating its FIR stage on first use, or remove the stage for a cutoff of 0. |
| `smixlowp.c` | 1 | 284 | `0x80161420` | MIX\_setlowpass: set a mixer channel's low-pass cutoff (a fraction of the sample rate), creating its RC filter stage on first use, or remove the stage for a cutoff of 1.0 or more. |
| `sfilter.c` | 3 | 404 | `0x8016153c` | Mixer filter chains: insert a stage by priority, remove one, and connect two stages' ports. |
| `sinit16.c` | 1 | 72 | `0x801616d0` | MIXI\_initunpack16: register the 16-bit PCM unpackers (init function and state size) with the mixer. |
| `sinitxa.c` | 1 | 72 | `0x80161718` | MIXI\_initunpackxa: register the XA ADPCM unpackers (init function and state size) with the mixer. |
| `sinitut.c` | 1 | 52 | `0x80161760` | MIXI\_initunpackmt: register the MT unpackers (init function and state size) with the mixer. |
| `supmutf.c` | 3 | 448 | `0x80161794` | Unpacker for MicroTalk (UTALK) compressed audio: decode blocks of 432 samples into a float buffer and copy them out, padding with silence after the end. |
| `supmutpf.c` | 2 | 532 | `0x80161954` | Unpacker for MicroTalk (UTALK) audio streamed through the packet player: fetch packets, decode blocks of 432 samples and copy them out, then return the consumed frames on the next call. |
| `supf.c` | 3 | 316 | `0x80161b68` | Unpacker for 16-bit PCM held in memory. |
| `suplf.c` | 3 | 276 | `0x80161ca4` | Looping unpacker for 16-bit PCM held in memory. |
| `suppf.c` | 2 | 444 | `0x80161db8` | Unpacker for 16-bit PCM streamed through the packet player. |
| `sx87d16.c` | 1 | 392 | `0x80161f74` | decode16x87: convert 16-bit PCM samples to floats. |
| `sdecmut.c` | 5 | 8,436 | `0x801620fc` | EA's speech decoder (sdecmut.c, 0x801620fc): readsamples reads one subframe's excitation into every other sample, either as 54 two-level codes (0, -2 or +2 from one or two bits) or, for the Huffman models, as codes looked up from the next eight bits in the current model's 256-entry index table. |
| `supxaf.cpp` | 4 | 384 | `0x801641f0` | Unpacker for EA-XA compressed audio in memory, decoding through SND::CEAXABLKDecf (four-byte float samples; the tail of a short decode is zero-filled). |
| `supxalf.cpp` | 4 | 724 | `0x80164370` | Looping unpacker for EA-XA compressed audio in memory, decoding through SND::CEAXABLKDecf. |
| `supxapf.cpp` | 3 | 596 | `0x80164644` | Unpacker for EA-XA compressed audio fed by the packet player, decoding through SND::CEAXABLKDecf. |
| `sfft24.c` | 2 | 112 | `0x80164898` | Converts float samples to integers clamped to +/-32767. |
| `sflpf.c` | 3 | 836 | `0x80164908` | The one-pole (RC) low-pass filter. |
| `sfir.c` | 1 | 952 | `0x80164c4c` | FIR coefficient design for the sound filters: a windowed-sinc low-pass, high-pass or band-pass response for the 8-tap symmetric filter. |
| `sfir8.c` | 2 | 244 | `0x80165004` | Eight-tap symmetric FIR filter shared by the sound filters. |
| `sflpffir8.c` | 3 | 356 | `0x801650f8` | The low-pass FIR filter. |
| `sfhpffir8.c` | 3 | 348 | `0x8016525c` | The high-pass FIR filter. |
| `sfbpffir8.c` | 3 | 400 | `0x801653b8` | The band-pass FIR filter. |
| `sfamplf.c` | 3 | 492 | `0x80165548` | The amplifier filter. |
| `sfmixer.c` | 3 | 632 | `0x80165734` | The mixer filter: sums the output of two input filters. |
| `sfreson.c` | 4 | 1,728 | `0x801659ac` | EA's resonance filter (sfreson.c, the whole file): resonx87 runs the two-pole resonator over the samples (output = coefficient2 \* input plus the feedback of the last two outputs, a 1e-20 bias keeping the input out of denormals) when the bandwidth, frequency and rate are usable, and copies the input otherwise. |
| `sfsplit.c` | 3 | 384 | `0x8016606c` | The splitter filter: on alternate calls it pulls from its input and keeps a copy, then replays the copy. |
| `sfsrc.c` | 3 | 152 | `0x801661ec` | The source filter: copies samples from a caller-supplied buffer. |
| `sfecho.c` | 4 | 848 | `0x80166284` | The echo filter: SFILTER\_echo first runs the chained filter (out to in), then processes the block in runs up to the end of the circular delay buffer, four samples at a time. |
| `stretch.c` | 8 | 3,036 | `0x801665d4` | The time-stretch filter. The file-local helpers: crossfade blends two frame buffers into an output with a weight stepping by 1/n (down from 1 for a positive shift, up from 0 for a negative one, after skipping \|shift\| frames). |
| `sfrsf.c` | 3 | 864 | `0x801671b0` | The resampling filter. SFILTER\_rsf runs the filter on a block: at pitch 0x10000 (16.16 fixed point) it passes the source's samples through after the four history samples, otherwise it reads the source samples the pitch needs (after the history, or after zero samples on the first call), resamples them with the state's … |
| `scrsfl.c` | 1 | 1,124 | `0x80167510` | EA's linear-interpolation resampling loop (scrsfl.c, the whole file): rsflc fills count output samples from the input at a 16.16 fixed-point position (whole samples in \*index, the fraction kept in the high half of fraction between calls) advancing by a 16.16 step built from two arguments, interpolating each output … |
| `smixc.c` | 1 | 292 | `0x80167974` | mixc: add a scaled channel into a mix buffer. |
| `smix_restorefx2.c` | 1 | 384 | `0x80167a98` | SNDMIXI\_restorefx2 (0x80167a98): tears down the version-2 mixer effects: each loaded filter (as many as the effect header lists for the last output channel count) is restored through its own callback and freed, then the filter list, the six head entries and the head block are cleared and freed and the effect lists and … |
| `sfxrevc.c` | 5 | 2,728 | `0x80167c18` | EA's reverb set-up file (sfxrevc.c) from 0x80167c18 to its end. SNDMIXI\_initfx sets up a version-2 effect's filters for the chosen output channel count. |
| `sfxrev.c` | 1 | 344 | `0x801686c0` | MIXI\_reverbblock: one comb filter stage of the mixer reverb, with a one-pole low-pass in the feedback path. The 1e-30 offset keeps the filter out of denormals. |
| `coda.cpp` | 2 | 16 | `0x80168818` | Allocation hooks for the sound library's CODA (codec) layer. |
| `eaxadecf.cpp` | 8 | 1,712 | `0x80168828` | Decodexac and SND::CEAXABLKDecf, the EA-XA block decoder to float samples. decodexac decodes a request's 15-byte blocks (a filter/shift byte and 14 bytes of two 4-bit codes) into float samples through the filter coefficients (xafilterf) and the per-shift sample table (xatablef), keeping the last two samples in the … |
| `snddrv.c` | 43 | 15,592 | `0x80168ed8` | EA's GameCube sound driver (compiled as C++). everyother is the file's frame counter. The file is compiled without automatic inlining (-inline on): with -inline auto one unit inlines SNDPLATFORM\_setvol, the pitch and position setters and the stop path into their callers, which the original calls. |
| `saramman.c` | 5 | 1,100 | `0x8016cbc0` | The ARAM sample-memory manager: set-up, pool bounds (in 32-byte units) and teardown, then the allocator: SNDARAM\_alloc takes the first free range (before, between or after the sorted allocated ranges, clipped to the pool) that fits, inserting its record, and returns its byte address (0 when full). |
| `sdspmix.c` | 7 | 1,828 | `0x8016d00c` | The DSP mixer, EA's form of the SDK's mix.c: per-voice mixer channels (64 records of 80 bytes) holding the pan, auxiliary bus levels and volume that are pushed to the AX voice parameter block when the mode flags say so. SetPan and SetAuxBus store a channel's levels and flag them; Init resets every channel. |
| `smemcpy.c` | 1 | 1,332 | `0x8016d730` | EA's SNDI\_memcpy (smemcpy.c, the whole file): copies n bytes choosing the widest access the source/destination distance allows - bytes (four at a time, then the rest) when it is odd, halfwords (four at a time, then singly) when it is 2 modulo 4 and words (four at a time, then singly) when it is a multiple of 4, after … |
| `sdfx.c` | 3 | 732 | `0x8016dc64` | Platform effect handling: select or restore the mixer reverb from bus 0's type, and apply a voice's effect send level either as a DSP aux bus level (hardware voices, flag 0x200) or as the software mixer's wet gain (flag 4). |
| `filesysopts.cpp` | 0 | 0 | `0x80190f38` | The file system options. The file record filesysopts.cpp opens the original's .data at 0x80190f38 (gFileSysOpts) and has no code. The async file buffer allocator hooks start empty. |
| `systemvars.cpp` | 0 | 0 | `0x80193350` | REAL's system globals. The file record systemvars.cpp opens the original's .data at 0x80193350 (the timer and vertical-blank callback slots, src/ea/inittmr.cpp, initvblt.cpp, all empty), its .sdata at 0x8034e658 (REALabortmessage, the abort hook, set to SYSTEM\_abortmessage, src/ea/abortmsg.cpp) and its .sbss at … |
| `memvars.cpp` | 0 | 0 | `0x8033ee20` | REAL's memory class table, one MEMCLASS pointer per class id (the low six bits of an allocation's flags; src/ea/resize.cpp, memclass.cpp). The file record memvars.cpp opens the original's .bss at 0x8033ee20 and has no code. |
| `mbdefault.cpp` | 0 | 0 | `0x8034f3c0` | REAL's default memory block flags. The file record mbdefault.cpp opens the original's .sbss at 0x8034f3c0 (mb\_default) and has no code (link order memvars.cpp &lt; mbdefault.cpp &lt; memblock.cpp). |
<!-- /sync_docs:ea_units -->
