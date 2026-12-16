// rcmp_mpc_codec.cpp, the whole file: the MPEG codec behind RCMP::MPC_CODEC_create.
//
// RCMP::MPC_CODEC_create makes the codec (allocated through the RCMP system's
// allocator with an empty name; the constructor empties both frame lists and
// sets the stopped flag at +0x1c), then the weak RCMP::CODEC destructor.
// The empty Error hook and MPC_CODEC_INTERNAL's frame pool: ReleaseFrame (a
// frame whose reference count drops to zero is unlinked and returned to the
// free list) and CreateB and CreateIorP (the first free frame, if any, moved
// to the used list with a reference count of 0 for a B frame or 1 for an I or
// P frame) and GetFrame (takes the decoder's next chunk, noting the end of the
// stream, skips to the wanted frame, decodes it and releases the chunk) and
// SkipChunks (more than two frames ahead: reads to the next sequence start,
// decodes and releases that frame and skips B chunks; otherwise skips the B
// chunks among the frames in between) and DecodeChunk (at the end of the
// stream, releases the old reference frame and hands out the last one;
// otherwise decodes the chunk - first any held one - and hands out the
// current frame, or the previous one when the stream ran out) and
// LowLevelDecodeChunk (points the MPEG decoder at the chunk and reads its
// headers; for a sequence start it sets up the MPEG-1 defaults and picture
// sizes as the reference decoder's Initialize_Sequence does and adds the
// decoder's frame count plus two new frames, each with a cleared 16-byte
// picture header of the coded size, to the free list; then decodes the
// picture and, for a sequence start, defaults the frame rate to 30 and
// scales it by 0.8 for progressive frames of an interlaced sequence).
// The weak empty RCON::TDLNODE<MPC_FRAME> and RCMP::FRAME destructors, the
// frame's class delete through the RCMP system's free hook, the stream frame
// rate (the decoder's double MPDframe_rate) and the current frame number,
// then Init (allocates the decoder's clip table, fills it and the 8x8
// transpose table, checks the chunk starts with a sequence header 00 00 01
// b3, and resets the decoder flags, bit-stream pointer, IDCT and frame
// pointers; 0 on a bad header, else 2) and the destructor (deletes the used
// and free frames, frees the clip table and clears two decoder globals; the
// lists' and CODEC's destructors are inline, so the file holds
// __vt__18MPC_CODEC_INTERNAL and the weak __vt__Q24RCMP5CODEC).
//
// The classes, templates, functions and globals are named by the mangled
// symbols; the members, the hook slots and their signatures, the chunk,
// frame-header and bit-stream views, the list and node helpers, the inline
// constructors, NextChunk/ChunkType/UseFrame/Create and the result types are
// inferred. The file is compiled with deferred inlining and RTTI (its virtual
// tables come out in that order), so the functions are written in reverse
// image order. Inline functions of the original (weak symbols) are defined
// __declspec(weak).
#include "game/MPC_CODEC_INTERNAL.h"
#include "game/mpeg2dec.h"
#include <stddef.h>

void Initialize_Buffer(unsigned char*);
void Get_Hdr();
void Initialize_Fast_IDCT();

extern double MPDframe_rate;
extern int MPDframe_pred_frame_dct;
extern int MPDhorizontal_size;
extern int MPDmatrix_coefficients;
extern int MPDpicture_structure;
extern int MPDprogressive_frame;
extern int MPDprogressive_sequence;
extern int MPDvertical_size;
extern int MPDmb_width;
extern int MPDmb_height;
extern int MPDcoded_picture_width;
extern int MPDcoded_picture_height;
extern int MPDchroma_width;
extern int MPDchroma_height;
extern unsigned char* MPDclip;
extern unsigned char MPDtranspose_table[64];
extern int MPDverbose_flag;
extern int MPDtrace_flag;
extern int MPDquiet_flag;
extern unsigned char* MPDbackward_reference_frame[3];

// The MPEG decoder's globals (the reference decoder's global.h), defined here in the original's
// .data, .sbss and .bss order.
unsigned char MPDscan[2][64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
    0, 8, 16, 24, 1, 9, 2, 10, 17, 25, 32, 40, 48, 56, 57, 49,
    41, 33, 26, 18, 3, 11, 4, 12, 19, 27, 34, 42, 50, 58, 35, 43,
    51, 59, 20, 28, 5, 13, 6, 14, 21, 29, 36, 44, 52, 60, 37, 45,
    53, 61, 22, 30, 7, 15, 23, 31, 38, 46, 54, 62, 39, 47, 55, 63,
};
unsigned char MPDdefault_intra_quantizer_matrix[64] = {
    8, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83,
};
unsigned char MPDnon_linear_quantizer_scale[32] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22,
    24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 72, 80, 88, 96, 104, 112,
};
int MPDquiet_flag;
int MPDtrace_flag;
int MPDfault_flag;
int MPDverbose_flag;
unsigned char* MPDclip;
int MPDcoded_picture_width;
int MPDcoded_picture_height;
int MPDchroma_width;
int MPDchroma_height;
int MPDsecond_field;
int MPDprofile;
int MPDlevel;
int MPDhorizontal_size;
int MPDvertical_size;
int MPDmb_width;
int MPDmb_height;
double MPDbit_rate;
double MPDframe_rate;
int MPDaspect_ratio_information;
int MPDframe_rate_code;
int MPDbit_rate_value;
int MPDvbv_buffer_size;
int MPDconstrained_parameters_flag;
int MPDprofile_and_level_indication;
int MPDprogressive_sequence;
int MPDchroma_format;
int MPDlow_delay;
int MPDframe_rate_extension_n;
int MPDframe_rate_extension_d;
int MPDvideo_format;
int MPDcolor_description;
int MPDcolor_primaries;
int MPDtransfer_characteristics;
int MPDmatrix_coefficients;
int MPDdisplay_horizontal_size;
int MPDdisplay_vertical_size;
int MPDtemporal_reference;
int MPDpicture_coding_type;
int MPDvbv_delay;
int MPDfull_pel_forward_vector;
int MPDforward_f_code;
int MPDfull_pel_backward_vector;
int MPDbackward_f_code;
int MPDintra_dc_precision;
int MPDpicture_structure;
int MPDtop_field_first;
int MPDframe_pred_frame_dct;
int MPDconcealment_motion_vectors;
int MPDintra_vlc_format;
int MPDrepeat_first_field;
int MPDchroma_420_type;
int MPDprogressive_frame;
int MPDcomposite_display_flag;
int MPDv_axis;
int MPDfield_sequence;
int MPDsub_carrier;
int MPDburst_amplitude;
int MPDsub_carrier_phase;
int MPDlayer_id;
int MPDlower_layer_prediction_horizontal_size;
int MPDlower_layer_prediction_vertical_size;
int MPDhorizontal_subsampling_factor_m;
int MPDhorizontal_subsampling_factor_n;
int MPDvertical_subsampling_factor_m;
int MPDvertical_subsampling_factor_n;
int MPDlower_layer_temporal_reference;
int MPDlower_layer_horizontal_offset;
int MPDlower_layer_vertical_offset;
int MPDspatial_temporal_weight_code_table_index;
int MPDlower_layer_progressive_frame;
int MPDlower_layer_deinterlaced_field_select;
int MPDcopyright_flag;
int MPDcopyright_identifier;
int MPDoriginal_or_copy;
int MPDcopyright_number_1;
int MPDcopyright_number_2;
int MPDcopyright_number_3;
int MPDdrop_flag;
int MPDhour;
int MPDminute;
int MPDsec;
int MPDframe;
int MPDclosed_gop;
int MPDbroken_link;
layer_data* MPDld;
int MPDtrue_framenum;
unsigned char MPDtranspose_table[64];
unsigned char* MPDbackward_reference_frame[3];
unsigned char* MPDforward_reference_frame[3];
unsigned char* MPDcurrent_frame[3];
int MPDf_code[2][2];
int MPDframe_center_horizontal_offset[3];
int MPDframe_center_vertical_offset[3];
layer_data MPDbase __attribute__((aligned(8))); // 8-aligned in the original (the real record holds doubles)

/* ---- definitions ---- */
MPC_CODEC_INTERNAL::~MPC_CODEC_INTERNAL() {
    m_used.DeleteAll();
    m_free.DeleteAll();
    MPDclip -= 384;
    if (MPDclip) {
        RCMP::rcmp_sys.m_free(MPDclip);
        MPDclip = 0;
    }
    MPDbase.MPEG2_Flag = 0;
    MPDbackward_reference_frame[0] = 0;
}

int MPC_CODEC_INTERNAL::Init(RCMP::DECODER* decoder, RCMP::CHUNK* chunk) {
    unsigned char* data = (unsigned char*)chunk->m_data;
    unsigned char start[4] = {0x00, 0x00, 0x01, 0xb3};
    MPDclip = (unsigned char*)RCMP::rcmp_sys.m_alloc("MPDclip", 1024, 0, 0, RCMP::rcmp_sys.m_allocFlags);
    MPDclip += 384;
    int i;
    for (i = -384; i < 640; i++)
        MPDclip[i] = (i < 0) ? 0 : ((i > 255) ? 255 : i);
    for (i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++)
            MPDtranspose_table[i * 8 + j] = i * 8 + j;
    }
    for (i = 0; i < 4; i++) {
        if (start[i] != data[i])
            return 0;
    }
    m_endState = 0;
    m_decoder = decoder;
    MPDverbose_flag = 0;
    MPDtrace_flag = 0;
    MPDquiet_flag = 0;
    MPDld = &MPDbase;
    Initialize_Fast_IDCT();
    m_forward = 0;
    m_backward = 0;
    m_current = 0;
    m_output = 0;
    m_chunksRead = 0;
    return 2;
}

unsigned int MPC_CODEC_INTERNAL::GetCurrentFrameNumber() {
    return m_chunksRead;
}

float MPC_CODEC_INTERNAL::GetFrameRate() {
    return MPDframe_rate;
}

__declspec(weak) void MPC_FRAME::operator delete(void* p) {
    RCMP::rcmp_sys.m_free(p);
}

__declspec(weak) RCMP::FRAME::~FRAME() {
}

template class RCON::TDLNODE<MPC_FRAME>;

void MPC_CODEC_INTERNAL::LowLevelDecodeChunk(RCMP::CHUNK* chunk) {
    unsigned char* data;
    unsigned int count;
    unsigned int i;

    data = (unsigned char*)chunk->m_data;
    MPDld = &MPDbase;
    Initialize_Buffer(data);
    Get_Hdr();
    if (m_starting) {
        if (!MPDbase.MPEG2_Flag) {
            MPDprogressive_sequence = 1;
            MPDprogressive_frame = 1;
            MPDpicture_structure = 3;
            MPDframe_pred_frame_dct = 1;
            MPDmatrix_coefficients = 5;
        }
        MPDmb_width = (MPDhorizontal_size + 15) / 16;
        MPDmb_height = (MPDbase.MPEG2_Flag && !MPDprogressive_sequence) ? 2 * ((MPDvertical_size + 31) / 32)
                                                                        : (MPDvertical_size + 15) / 16;
        MPDcoded_picture_width = 16 * MPDmb_width;
        MPDcoded_picture_height = 16 * MPDmb_height;
        MPDchroma_width = MPDcoded_picture_width >> 1;
        MPDchroma_height = MPDcoded_picture_height >> 1;
        count = m_decoder->m_idata.m_extraFrames + 2;
        for (i = 0; i < count; i++) {
            MPC_FRAME* frame = MPC_FRAME::Create(MPDcoded_picture_width, MPDcoded_picture_height);
            m_free.AddHead(frame);
        }
    }
    Decode_Picture(this, m_chunksRead);
    if (m_starting) {
        if (0.0 == MPDframe_rate)
            MPDframe_rate = 30.0;
        if (!MPDprogressive_sequence && MPDprogressive_frame == 1)
            MPDframe_rate *= 0.8f;
    }
}

RCMP::FRAME* MPC_CODEC_INTERNAL::DecodeChunk(RCMP::CHUNK** chunk) {
    if (m_endState == 1 || m_endState == 2) {
        if (m_forward && m_forward->m_refs > 0)
            ReleaseFrame(m_forward);
        m_output = m_forward = m_backward;
        m_backward = 0;
        m_current = 0;
        if (m_output)
            UseFrame(m_output);
        return m_output;
    }
    if (m_starting) {
        LowLevelDecodeChunk(*chunk);
        NextChunk(chunk);
        m_starting = 0;
    }
    if (!*chunk) {
        UseFrame(m_current);
        return m_current;
    }
    LowLevelDecodeChunk(*chunk);
    UseFrame(m_output);
    return m_output;
}

void MPC_CODEC_INTERNAL::SkipChunks(RCMP::CHUNK** chunk, unsigned int frame) {
    if (m_starting == 0 && m_endState == 0) {
        int count = frame - m_chunksRead;
        if (count > 2) {
            do {
                NextChunk(chunk);
            } while (ChunkType(*chunk) != 1);
            RCMP::FRAME* decoded = DecodeChunk(chunk);
            if (decoded)
                ReleaseFrame(decoded);
            while (ChunkType(*chunk) == 3)
                NextChunk(chunk);
        } else if (count > 0) {
            for (int i = 0; i < count; i++) {
                if (ChunkType(*chunk) == 3)
                    NextChunk(chunk);
            }
        }
    }
}

RCMP::FRAME* MPC_CODEC_INTERNAL::GetFrame(unsigned int frame) {
    RCMP::CHUNK* chunk = 0;
    chunk = m_decoder->GetChunk();
    m_chunksRead++;
    if (!chunk) {
        if (m_endState == 0)
            m_endState = 1;
        else
            m_endState = 2;
    }
    SkipChunks(&chunk, frame);
    RCMP::FRAME* result = DecodeChunk(&chunk);
    if (chunk)
        m_decoder->ReleaseChunk(chunk);
    return result;
}

MPC_FRAME* MPC_CODEC_INTERNAL::CreateIorP() {
    if (m_free.First() != m_free.End()) {
        MPC_FRAME* frame = m_free.RemoveHead();
        m_used.AddTail(frame);
        frame->m_refs = 1;
        return frame;
    }
    return 0;
}

MPC_FRAME* MPC_CODEC_INTERNAL::CreateB() {
    if (m_free.First() != m_free.End()) {
        MPC_FRAME* frame = m_free.RemoveHead();
        m_used.AddTail(frame);
        frame->m_refs = 0;
        return frame;
    }
    return 0;
}

void MPC_CODEC_INTERNAL::ReleaseFrame(RCMP::FRAME* f) {
    MPC_FRAME* frame = (MPC_FRAME*)f;
    frame->m_refs--;
    if (frame->m_refs > 0)
        return;
    frame->Unlink();
    m_free.AddTail(frame);
}

void Error(char*) {
}

RCMP::CODEC* RCMP::MPC_CODEC_create() {
    return new MPC_CODEC_INTERNAL;
}
