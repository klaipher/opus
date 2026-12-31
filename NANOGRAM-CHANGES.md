# How this opus differs from xiph/opus

Upstream: https://gitlab.xiph.org/xiph/opus (mirror https://github.com/xiph/opus). Base: tag v1.6.1 (22244de5). Ours:
branch `nanogram`, the libopus of Nanogram for iOS, macOS and Android. It is built with OSCE (LACE, NoLACE, the
bandwidth extension), deep PLC and, since 2026-12-05, DRED, all with their weights compiled in. History:
[CHANGELOG.md](CHANGELOG.md). Last checked against `git diff v1.6.1..nanogram --stat` on 2026-12-06: `celt/arch.h`,
`celt/celt_decoder.c`, `celt/mathops.h`, `celt/pitch.c`, `dnn/` (burg, dred_decoder, dred_encoder, dred_rdovae_dec,
dred_rdovae_enc, fargan, freq, lossgen, lpcnet_plc, osce, osce_features, parse_lpcnet_weights, pitchdnn, vec.h),
`silk/dec_API.c`, `src/` (extensions, opus_decoder, opus_encoder, opus_private.h, repacketizer), two test files
(`tests/opus_encode_regressions.c`, `tests/test_opus_extensions.c`) and these two files. Every difference is an
upstream commit from main, cherry-picked unchanged. Six more since 2026-12-26 (deep PLC and DRED state resets).
One change of our own since 2026-12-28 (`CMakeLists.txt`, `celt/arm/armcpu.c`): run-time dot product on Apple.
A second one the same day: DRED computed on demand (`dnn/dred_encoder.*`, `src/opus_encoder.c`, `include/opus_defines.h`).

### DRED computed on demand (ours, not upstream)
- What: `OPUS_SET_DRED_ON_DEMAND` (request 11900, default 0). While set and no DRED bits are planned, the DRED encoder
  stores input blocks instead of computing features and latents, and replays them when bits are planned again.
- Why: sender CPU on clean links.
- Where: `dnn/dred_encoder.c`, `dnn/dred_encoder.h`, `src/opus_encoder.c`, `include/opus_defines.h`. Set by klaipher/webrtc
  (`WebRtcOpus_SetDredOnDemand`); the smoke test is in klaipher/nanogram (`third-party/opus/tests`).
- Upstream: no.
- Sync: keep the request number out of upstream's range (check `include/opus_defines.h` after a merge) and re-apply the
  deferral around `dred_compute_latents()`.

### Run-time dot product for the DNN kernels on Apple arm64 (ours, not upstream)
- What: when an Apple arm64 target has no dot product in its baseline (iOS `apple-a12`), CMake enables run-time CPU
  detection, builds `dnn/arm/nnet_dotprod.c` alone with `-march=armv8.2-a+dotprod` and defines
  `OPUS_ARM_MAY_HAVE_DOTPROD`; `opus_select_arch()` asks sysctl `hw.optional.arm.FEAT_DotProd`. The Apple branch of
  `armcpu.c` also accepts `OPUS_ARM_PRESUME_NEON_INTR` (the name CMake defines). A baseline that has the dot product
  (macOS `apple-m1`, the arm64 simulator) builds as before; Android and every other system are untouched.
- Why: deep PLC, DRED and OSCE ran an emulated dot product on every iPhone. Measured on an M-series host: about 29%
  fewer instructions in those paths.
- Where: `CMakeLists.txt` (`OPUS_APPLE_DOTPROD_RTCD`), `celt/arm/armcpu.c`.
- Upstream: no (upstream's CMake has no dot product sources at all, so its Android CMake build has the same gap).
- Sync: keep until upstream's CMake dispatches on Apple. Check: nanogram-deps `opus/host-verify.sh` (builds for
  `apple-a12`: `sdot` only in `*_dotprod` objects, `opus_select_arch()` is 4, PCM equal to an `apple-a13` build). Never
  raise the baseline to `apple-a13`: A12 iPads run the app.

### celt_sin() computes sin(x)
- What: `celt_sin(x)` is `celt_cos_norm2((2.f/PI) * (x) - 1.0f)`; v1.6.1 has `(0.5f*PI)`, which is sin(pi^2/4 x)
  (https://github.com/xiph/opus/issues/507). Its only caller is `apply_valin_activation()` in `dnn/osce.c`, the
  activation of BBWENet, the OSCE bandwidth extension (`-DENABLE_OSCE_BWE`). Every other decode is unchanged.
- Why: the 8-24 kHz band the bandwidth extension adds to SILK wideband speech. Measured on SILK-only wideband speech
  decoded at 48 kHz: the fork is bit-identical to upstream main f1afc422 and within 3.05e-05 of a build with an exact
  `sin()`; v1.6.1 is 2.5-5.8 dB SNR above 8 kHz.
- Where: `celt/mathops.h`; 677103a4, a cherry-pick of upstream f1afc422 "Fix celt_sin()".
- Upstream: yes, it is upstream's commit (on main, in no release tag on 2026-12-03).
- Sync: drop this fork for the first official tag that contains f1afc422, 228a0f85 and the hardening commits below
  (`git tag --contains <sha>`). Check: `grep -n 'define celt_sin' celt/mathops.h` shows `2.f/PI`; a
  probe of celt_sin against sin over [-14, 4] (the range BBWENet feeds it) stays under 1e-5 (v1.6.1: 1.99).

### CELT-only frames after SILK wideband are decoded with the bandwidth extension on
- What: when the bandwidth extension is on (`OPUS_SET_OSCE_BWE(1)`, decoder complexity 4 or more, 48 kHz), a CELT-only
  frame sets `osce_extended_mode` to `OSCE_MODE_CELT_ONLY`. In v1.6.1 it kept `OSCE_MODE_SILK_BBWE` from a preceding
  SILK-only wideband frame, skipped its CELT decode and desynchronised the range decoder, so CELT-only stretches after
  SILK wideband played as near silence (a stream alternating 1 s SILK-only wideband and 1 s CELT-only: RMS 0.000-0.033 in
  the CELT seconds, 0.13-0.18 with the fix, as with the extension off).
- Why: a voice message that switches from SILK wideband to CELT-only (another encoder, music) plays fully when the
  listener's "Enhance voice messages" is on.
- Where: `src/opus_decoder.c` (`opus_decode_frame`, inside `#ifdef ENABLE_OSCE_BWE`); 724e848c, a cherry-pick of
  upstream 228a0f85 "bbwenet bugfix".
- Upstream: yes, it is upstream's commit (on main, in no release tag on 2026-12-03).
- Sync: drop with the celt_sin entry (the first official tag that contains every carried commit). Check: decode such
  a switching stream at complexity 7 with the extension on; no CELT-only second may be quieter than with the extension
  off.

### DRED, DNN and packet hardening from upstream main
- What: 36 commits from xiph/opus main, from 2026-04-22 to 2026-12-04, cherry-picked unchanged in upstream order
  (eb925ce6..dc8b89d8; the list with subjects is in CHANGELOG.md, 2026-12-06). They cover:
  - DRED parsing and decoding of received packets: offset and chunk count (5a8a2be8, 9bb5c28c), bounded latents
    (4f9a2708), processing-stage check (3da9f7a6, 241cd242) and a zeroed `opus_dred_alloc()` (1bf29187).
  - The RDOVAE conv state init (d92690db, d5a444f3 here). Inside libopus both RDOVAE states are zeroed before their
    first frame, so by reading the code the DRED decoder's output does not change. Not yet measured with a DRED decode.
  - The DRED encoder (b3ef6034, f8a36de4, a47aa584, 831277c0, e488a1b1).
  - FARGAN and deep PLC: clamped pitch period (28796b57), no live `assert()` (e6ea66c2), a clamped generic
    `lpcnet_exp2()` (431e82cf) and stack-allocated buffers (fedbfb7e).
  - SILK PLC error paths in `opus_decode_frame()` (2fdc185d, 51bd2e64).
  - DNN weight parsing and layer checks (c6f8d82f, 0c2f9921, 774cb40f, 36cd617b, e4f35662, bc52f708, 7c798a7a,
    ca2d60aa).
  - The packet extension parser, generator and repacketizer (a6c78b2c, 0047a38d, a136e7f0, c9762778, 176a10eb).
  - Encoder API bounds (677070ed, 6b43d3b7), RES2INT24() saturation (43be5cce), the OSCE bandwidth extension without
    models (0b3a9fd0) and the CELT short-period pitch check (2825044c).
- Why: the apps decode DRED from call packets, so this code runs on network input. Upstream has these fixes on main but
  in no release yet.
- Where: the files in the header above, except `celt/mathops.h` (the celt_sin entry).
- Upstream: yes, every one is upstream's commit (on main, in no release tag on 2026-12-06).
- Behaviour that changes: listed in CHANGELOG.md (2026-12-06). In short, DRED decodes enough chunks for the requested
  duration and the DRED encoder output changes. The CELT encoder's pitch pre-filter skips very short periods on noise.
  Malformed input and API misuse get error codes instead of undefined behaviour. Multi-frame CBR at
  `OPUS_BITRATE_MAX` is no longer padded to the caller's buffer.
- Sync: drop the fork for the first official tag that contains all of these and f1afc422 and 228a0f85
  (`git tag --contains <sha>` for each). Check: `git cherry -v <tag> nanogram` marks no code commit with a `+` (only
  the records commits).

## Baseline Arm intrinsics (2026-12-31, 07e5a2f81)

CMakeLists.txt keeps the NEON declarations for both direct and runtime-dispatched kernels. The Apple dot-product probe still selects dispatch on older devices. When syncing with xiph, check both the baseline and runtime targets and keep this upstreamable fix until both paths are covered.
