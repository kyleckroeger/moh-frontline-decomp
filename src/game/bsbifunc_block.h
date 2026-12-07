// The head of bsbifunc.cpp's constant block (...rodata.0, 0x8016e820).
//
// The tail of bsbifunc.cpp (bsbifunc.cpp, the one unit that includes this) reaches
// its strings as block base + immediate offset (+448..+1016), behind a table and
// strings placed by earlier functions of the file, some of them stripped by the
// original linker or in the file's other units. This header copies those items
// from the original block, in order, as unreferenced constants: a layout device,
// not recovered source (no logic; the strings of functions this unit compiles are
// not repeated here). Strings rather than a function using them: a function that
// uses them, compiled before the built-ins, swaps BSInitBIFuncs' .rodata and .bss
// base registers. See docs/Dolphin.md, pool_references, and docs/Remaining.md
// (Source forms).
#ifndef BSBIFUNC_BLOCK_H
#define BSBIFUNC_BLOCK_H

struct BsbifuncBlockRecord {
    int v[10];
};

namespace dwi {
static const unsigned long dwi_prime_list[27] = {53u,97u,193u,389u,769u,1543u,3079u,6151u,12289u,24593u,49157u,98317u,196613u,393241u,786433u,1572869u,3145739u,6291469u,12582917u,25165843u,50331653u,100663319u,201326611u,402653189u,805306457u,1610612741u,3221225473u};
}

static const BsbifuncBlockRecord s_record = {{7, 3, 0, 0x1000, 0, 0, 0x9c4, 0, 0, 0x7fff}};

static const char s_blockString0[] = "-------------- Duplicate Creation:  Ignoring for total enemy count\n";
static const char s_blockString1[] = "%s%s's %s";
static const char s_blockString2[] = "Prop %d has already been attached or destroyed. Check with Designers for possible duplicate ID.\n";
static const char s_blockString3[] = "******WAYPOINTINFO_TARGET_ANGLE_TO_COVER *****\n";
static const char s_blockString4[] = "CoverInvAngle: %f, CoverToTargAngle: %f, AngleDiff: %f\n";
static const char s_blockString5[] = "\nbreak point!";

#endif
