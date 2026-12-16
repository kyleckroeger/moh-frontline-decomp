#ifndef GAME_MPEG2DEC_H
#define GAME_MPEG2DEC_H

/* Adapted from mpeg2dec.h, global.h and getvlc.h of the MPEG Software Simulation Group's mpeg2decode reference decoder (see
   docs/Licensing.md); its notice follows. */

/* Copyright (C) 1996, MPEG Software Simulation Group. All Rights Reserved. */

/*
 * Disclaimer of Warranty
 *
 * These software programs are available to the user without any license fee or
 * royalty on an "as is" basis.  The MPEG Software Simulation Group disclaims
 * any and all warranties, whether express, implied, or statuary, including any
 * implied warranties or merchantability or of fitness for a particular
 * purpose.  In no event shall the copyright-holder be liable for any
 * incidental, punitive, or consequential damages of any kind whatsoever
 * arising from the use of these programs.
 *
 * This disclaimer of warranty extends to the user of these programs and user's
 * customers, employees, agents, transferees, successors, and assigns.
 *
 * The MPEG Software Simulation Group does not represent or warrant that the
 * programs furnished hereunder are free of infringement of any third-party
 * patents.
 *
 * Commercial implementations of MPEG-1 and MPEG-2 video, including shareware,
 * are subject to royalty fees to patent holders.  Many of these patents are
 * general enough such that they are unavoidable regardless of implementation
 * design.
 *
 */

/* The game's layer data: the reference's members from the bit buffer on, without those for reading files (the offsets are verified by
   the code). */
struct layer_data {
  unsigned char *Rdptr;
  unsigned int Bfr;
  int Incnt;
  int Bitcnt;
  int intra_quantizer_matrix[64];
  int non_intra_quantizer_matrix[64];
  int chroma_intra_quantizer_matrix[64];
  int chroma_non_intra_quantizer_matrix[64];
  int load_intra_quantizer_matrix;
  int load_non_intra_quantizer_matrix;
  int load_chroma_intra_quantizer_matrix;
  int load_chroma_non_intra_quantizer_matrix;
  int MPEG2_Flag;
  int scalable_mode;
  int q_scale_type;
  int alternate_scan;
  int pict_scal;
  int priority_breakpoint;
  int quantizer_scale;
  int intra_slice;
  unsigned char unknown440[8];
  short block[12][64];
};

/* the base layer, and the one being decoded (always the base layer in the game) */
extern struct layer_data MPDbase;
extern struct layer_data *MPDld;

/* a DCT coefficient's variable-length code */
typedef struct {
  char run, level, len;
} DCTtab;

#endif
