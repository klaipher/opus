# opus (Nanogram fork) changelog

Branch `nanogram`, the libopus of Nanogram for iOS, macOS and Android. Base: official tag v1.6.1 (22244de5). Newest first.
What differs from upstream: [NANOGRAM-CHANGES.md](NANOGRAM-CHANGES.md).

## 2026-12-31 - Arm feature selection in CMake

- Keep intrinsic declarations available when NEON is guaranteed by the target. Only targets requiring dispatch need runtime CPU detection. An unsupported configuration fails during configuration (07e5a2f81).

## 2026-12-28 - DRED on demand (off unless asked for)

Why: with DRED enabled and no packet loss reported, the sender computed DRED features and latents on every frame and put
none of them into a packet.

- New encoder CTL `OPUS_SET_DRED_ON_DEMAND(x)` (request 11900, ours), 0 by default: nothing changes until it is set.
- With 1, while no redundancy is wanted the encoder only keeps the last 77 blocks of 20 ms of input. When redundancy is
  wanted again it resets the feature and RDOVAE encoder states and replays them, so the first packet with a loss figure
  carries DRED with the same reach. It keeps computing for 5 s after the last wanted packet. CBR always computes.
- `dnn/dred_encoder.{c,h}`, `src/opus_encoder.c`, `include/opus_defines.h`. Each encoder grows by about 99 KB whether the
  CTL is set or not.
- Checked on an M-series host: packets equal to the previous commit with the CTL off, and equal on clean and
  constant-loss streams with it on; after a loss onset the DRED coverage and the decoded spectrum match within 0.03 dB.
  opus ctest 6/6. The replay costs one frame several ms of CPU. Not run on a device.

## 2026-12-28 - run-time dot product on Apple arm64

Why: the iOS build targets `apple-a12`, so deep PLC and DRED ran an emulated dot product on every iPhone.

- `CMakeLists.txt`: on an Apple arm64 target whose baseline lacks `__ARM_FEATURE_DOTPROD`, enable RTCD and build
  `dnn/arm/nnet_dotprod.c` with `-march=armv8.2-a+dotprod`.
- `celt/arm/armcpu.c`: the Apple branch presumes NEON also from `OPUS_ARM_PRESUME_NEON_INTR`, else `arch` would stay
  below NEON.
- A12 keeps the same NEON code through the function table. Decoded PCM on the host is equal to an `apple-a12` build of
  the previous commit and to an `apple-a13` build. Not run on a device. macOS (`apple-m1`) and Android are unchanged.

## 2026-12-26 - upstream deep PLC and DRED state resets from xiph main

Six commits of xiph/opus main (2026-12-07 .. 2026-12-15, in no release tag), cherry-picked with `-x`, unchanged. They
matter for calls: lost packets are concealed by deep PLC and DRED there.

- 43d0cbc8 <- af3c8af9 "Make classical PLC usable again after DRED"
- 1e991694 <- a8e93f5a "Clear deep PLC GRU state after a prediction gap"
- 7c85e069 <- f5247d6f "Reset FARGAN state in fargan_cont() and lpcnet_plc_reset()"
- 69b971a9 <- 7c734c1d "Reset PLC feature encoder state after an analysis gap"
- 95408324 <- 85f943da "Reset deep PLC state before updating from CELT history"
- c8010bfb <- 6f9b8fc0 "Remove unused PLC_SKIP_UPDATES macro"

## 2026-12-06 - upstream DRED, DNN and packet hardening from xiph main

Why: the apps now decode DRED (Deep REDundancy) carried in received call packets, so the DRED parser and decoder, deep
PLC and the packet-extension code run on network input. 36 commits of xiph/opus main (in no release tag on
2026-12-06), cherry-picked with `-x` in upstream order on top of 80d0c3d1. Each is upstream's patch unchanged (same
`git patch-id`). Format: fork commit <- upstream commit "subject".

Upstream 2026-04-22 .. 2026-06-12:
- eb925ce6 <- c6f8d82f "Fix missing va_end() when loading DRED blob"
- b2e9e8b1 <- 2825044c "Extra checks on short period comb filter"
- d5a444f3 <- d92690db "Fix conv layer init"
- af5f03ca <- b3ef6034 "Avoid clipping in DRED resampling"
- 7984c120 <- f8a36de4 "Fix off-by-one in DRED encoder"
- ca257f4f <- 5a8a2be8 "Fix opus_dred_parse() offset handling"
- 94ee91dc <- 9bb5c28c "Always round max_dred_features up"
- 01eb3637 <- 0c2f9921 "Perform error checking on parse_weights()"
- fd99339d <- ca2d60aa "s/free/opus_free/ in osce_load_models()"
- cb7dda43 <- a6c78b2c "Missing RESTORE_STACK in opus_packet_pad_impl()"
- 890688b9 <- e488a1b1 "misc fixes"
- 0b2d843f <- a47aa584 "Avoid reading outside activity_mem"
- 81594759 <- 774cb40f "Handle realloc() failure"
- a39a3805 <- 831277c0 "More checks on activity_mem"
- c88593ff <- 0047a38d "Extension parse fail can just be an invalid packet"
- 1bae8b50 <- 1bf29187 "opus_dred_alloc() clears state just in case"
- 4cb38a59 <- 36cd617b "More blob bullet-proofing"
- af1c1d73 <- 241cd242 "Extra hardening just in case"
- 5ca2ba46 <- fedbfb7e "Use ALLOC() macros for large DRED buffers"
- 6cff5b64 <- 3da9f7a6 "DRED: check processing stage"

Upstream 2026-10-13 .. 2026-12-04:
- ff6f79be <- 4f9a2708 "Bound the DRED latent values decoded from the bitstream"
- 497cf231 <- 28796b57 "Clamp the FARGAN pitch period to the pitch buffer range"
- 44be402d <- 43be5cce "Saturate RES2INT24() in the float build"
- 9bf55e0e <- e6ea66c2 "Use celt_assert()/celt_sig_assert() instead of assert() in the DNN code"
- db8a58f6 <- 0b3a9fd0 "Don't run the OSCE bandwidth extension without loaded models"
- 10929020 <- 431e82cf "Clamp the input of the generic lpcnet_exp2()"
- a90ab413 <- 2fdc185d "Only zero-fill the remaining samples when SILK PLC fails"
- 8e77f03d <- 51bd2e64 "Don't read the uninitialised range decoder in the SILK PLC path"
- 746965c0 <- 677070ed "Reject a frame_size whose duration check would overflow"
- 1f7f6bef <- 6b43d3b7 "Multi-frame encoder buffer based on max_data_bytes"
- 296ba2f6 <- e4f35662 "Finish validating the sparse weight index of a DNN blob"
- 9c519e68 <- bc52f708 "Check the result of parse_weights() in the DRED decoder loader"
- b095dca9 <- 7c798a7a "Return OPUS_BAD_ARG when the decoder fails to load a DNN blob"
- fe7a1133 <- a136e7f0 "Fix sub-packet extension slicing in repacketizer"
- eb0a98f6 <- c9762778 "Respect frame_max after L=0 extension repeat"
- dc8b89d8 <- 176a10eb "Fix length overflows and argument checks in extension generation"

What changes in behaviour (everything else only rejects or bounds malformed input, or fixes error paths):
- d92690db (conv layer init): the RDOVAE encoder and decoder clear all five conv states on their first frame, not only
  the first one. This is the DRED state-init fix. Inside libopus both states are already zeroed before that frame
  (`DRED_rdovae_decode_all()` memsets its decoder state, `dred_encoder_reset()` the encoder's), so by reading the code
  `opus_dred_process()` gives the same features as before. A caller that re-initialises an RDOVAE state without
  clearing it gets different output. Not yet measured with a DRED decode.
- DRED decoder: `opus_dred_parse()` decodes enough chunks to cover the requested duration plus the DRED offset
  (5a8a2be8, rounded up by 9bb5c28c). Before, it was 2 + the duration in 10 ms units rounded down, ignoring the
  offset, so some requests got too few chunks.
  Decoded latent indices are clamped to +/-1024 (4f9a2708; real encoders stay near +/-100). `opus_dred_alloc()` returns
  a zeroed `OpusDRED` (1bf29187). A decode given an `OpusDRED` that was not processed (`opus_dred_process()`) returns
  `OPUS_BAD_ARG` instead of falling back to plain concealment (3da9f7a6).
- DRED encoder: no clipping before upsampling from 8, 12 and 24 kHz input (b3ef6034; 16 and 48 kHz are unchanged), the
  last chunk is no longer skipped
  (f8a36de4), the voice-activity scan stays inside its buffer (a47aa584, 831277c0), and stereo input advances by
  both channels (e488a1b1).
- CELT encoder: low-frequency noise is no longer taken for a very short pitch period (2825044c). The decoder is
  unchanged.
- Encoder API: `opus_encode()` returns `OPUS_BAD_ARG` for a `frame_size` above the sampling rate (677070ed). Before, a
  value that overflowed the duration check got through and overflowed the stack. Multi-frame packets size their work
  buffer from the packet cap (6b43d3b7): CBR at `OPUS_BITRATE_MAX` is no longer padded to the caller's buffer, and
  120 ms VBR at the maximum rate is one byte per frame smaller.
- Repacketizer: a packet whose extensions fail to parse gives `OPUS_INVALID_PACKET` (0047a38d; it was
  `OPUS_INTERNAL_ERROR`). `opus_repacketizer_out_range()` keeps the extensions of a multi-frame packet that starts
  before `begin` and drops those outside `[begin, end)` (a136e7f0).
- DNN weights: the blob loaders (`OPUS_SET_DNN_BLOB`) exist only with `USE_WEIGHTS_FILE`. Our builds compile the weights
  in, but the stricter layer checks (36cd617b, e4f35662) also run when the compiled-in models are initialised. The model
  archive is the same as upstream main's (autogen.sh a5177ec6...), where they pass.
- Deep PLC feature analysis (`dnn/burg.c`, `dnn/freq.c`): the plain `assert()`s that were live in builds without
  `NDEBUG` became `celt_assert()` (parameter checks) and `celt_sig_assert()` (numeric checks, only with
  `ENABLE_ASSERTIONS`), so signal values can no longer abort a production build (e6ea66c2).

Left out: commits that do not harden code our builds compile, or that change how audio sounds. These are the fixed-point
fixes, QEXT, custom modes, the AVX2-only 212d66c2, the PLC and DTX reworks, and the encoder fixes a3f0ec02, bafd40dc,
0145a624 and the OSCE BWE reset a186a194. Also left out: the demos and the dead-code removal c2043238, and the
2026-12-04 extension refactor (a2ee630b, 7eda1aaa, b278e0b1, 8b38d585, c9db67d6). No commit on main changes the model
weights or their archive hash.

Checked: this branch's own CMake tests on macOS arm64 with ASan, UBSan and `OPUS_ASSERTIONS` (CMake defaults, so no
DNN): test_opus_decode, test_opus_padding, test_opus_api, test_opus_encode (with the new frame_size and multi-frame
regressions) and test_opus_extensions all pass, with no sanitizer reports.

## 2026-12-03 - records and the BBWENet mode fix

- 724e848c, cherry-pick of upstream 228a0f85 "bbwenet bugfix": with the bandwidth extension on, CELT-only frames after a SILK-only
  wideband frame are decoded again (they kept the stale `OSCE_MODE_SILK_BBWE` mode and were skipped). Only
  `src/opus_decoder.c` inside `#ifdef ENABLE_OSCE_BWE`.
- NANOGRAM-CHANGES.md and this file.

## 2026-12-02 - 677103a4

- Cherry-pick of upstream f1afc422 "Fix celt_sin()" (https://github.com/xiph/opus/issues/507) onto v1.6.1:
  `celt_sin(x)` computed sin(pi^2/4 x). Its only caller is BBWENet in `dnn/osce.c` (the OSCE bandwidth extension);
  every other decode is bit-identical to v1.6.1 (complexity 0, deep PLC at 15% loss, NoLACE).
