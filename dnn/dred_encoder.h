/* Copyright (c) 2022 Amazon
   Written by Jan Buethe */
/*
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
   OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef DRED_ENCODER_H
#define DRED_ENCODER_H

#include "lpcnet.h"
#include "dred_config.h"
#include "dred_rdovae.h"
#include "entcode.h"
#include "lpcnet_private.h"
#include "dred_rdovae_enc.h"
#include "dred_rdovae_enc_data.h"

#define RESAMPLING_ORDER 8

/* NANOGRAM: DRED on demand (dred_compute_latents). The history is the input of the last blocks of 20 ms at 16 kHz:
   DRED_NUM_REDUNDANCY_FRAMES of them are all the redundancy a packet can carry, the ones before them warm up the
   recurrent state after its reset. */
#ifndef DRED_HISTORY_WARMUP_BLOCKS
#define DRED_HISTORY_WARMUP_BLOCKS 25
#endif
#define DRED_HISTORY_BLOCKS (DRED_NUM_REDUNDANCY_FRAMES + DRED_HISTORY_WARMUP_BLOCKS)
/* How long the latents are still computed after the last packet that wanted DRED: 5 s, in 16 kHz samples. */
#define DRED_ON_DEMAND_HOLD (5*16000)

typedef struct {
    RDOVAEEnc model;
    LPCNetEncState lpcnet_enc_state;
    RDOVAEEncState rdovae_enc;
    int loaded;
    opus_int32 Fs;
    int channels;

#define DREDENC_RESET_START input_buffer
    float input_buffer[2*DRED_DFRAME_SIZE];
    int input_buffer_fill;
    int dred_offset;
    int latent_offset;
    int last_extra_dred_offset;
    float latents_buffer[DRED_MAX_FRAMES * DRED_LATENT_DIM];
    int latents_buffer_fill;
    float state_buffer[DRED_MAX_FRAMES * DRED_STATE_DIM];
    float resample_mem[RESAMPLING_ORDER + 1];
    /* NANOGRAM: DRED on demand. */
    float history[DRED_HISTORY_BLOCKS * DRED_DFRAME_SIZE];
    int history_pos;
    int history_count;
    /* Blocks went into the history without latents since the last ones were computed. */
    int history_pending;
    int hold;
} DREDEnc;

int dred_encoder_load_model(DREDEnc* enc, const void *data, int len);
void dred_encoder_init(DREDEnc* enc, opus_int32 Fs, int channels);
void dred_encoder_reset(DREDEnc* enc);

void dred_deinit_encoder(DREDEnc *enc);

/* NANOGRAM: with on_demand 0 the latents of every block are computed, as upstream. With on_demand 1 they are computed
   only while the packets want DRED (wanted, and DRED_ON_DEMAND_HOLD after); otherwise the input is only kept, and
   the latents are made from it on the first call that wants them again. */
void dred_compute_latents(DREDEnc *enc, const float *pcm, int frame_size, int extra_delay, int on_demand, int wanted, int arch);
void dred_forget_history(DREDEnc *enc);

int dred_encode_silk_frame(DREDEnc *enc, unsigned char *buf, int max_chunks, int max_bytes, int q0, int dQ, int qmax, unsigned char *activity_mem, int arch);

#endif
