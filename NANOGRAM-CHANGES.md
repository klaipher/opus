# How this opus differs from xiph/opus

Upstream: https://gitlab.xiph.org/xiph/opus (mirror https://github.com/xiph/opus). Base: tag v1.6.1 (22244de5). Ours:
branch `nanogram`, the libopus of Nanogram for iOS, macOS and Android (built with OSCE: LACE, NoLACE, the bandwidth
extension and deep PLC; no DRED). History: [CHANGELOG.md](CHANGELOG.md). Last checked against
`git diff v1.6.1..nanogram --stat` on 2026-12-03: `celt/mathops.h`, `src/opus_decoder.c` and these two files.

### celt_sin() computes sin(x)
- What: `celt_sin(x)` is `celt_cos_norm2((2.f/PI) * (x) - 1.0f)`; v1.6.1 has `(0.5f*PI)`, which is sin(pi^2/4 x)
  (https://github.com/xiph/opus/issues/507). Its only caller is `apply_valin_activation()` in `dnn/osce.c`, the
  activation of BBWENet, the OSCE bandwidth extension (`-DENABLE_OSCE_BWE`). Every other decode is unchanged.
- Why: the 8-24 kHz band the bandwidth extension adds to SILK wideband speech. Measured on SILK-only wideband speech
  decoded at 48 kHz: the fork is bit-identical to upstream main f1afc422 and within 3.05e-05 of a build with an exact
  `sin()`; v1.6.1 is 2.5-5.8 dB SNR above 8 kHz.
- Where: `celt/mathops.h`; 677103a4, a cherry-pick of upstream f1afc422 "Fix celt_sin()".
- Upstream: yes, it is upstream's commit (on main, in no release tag on 2026-12-03).
- Sync: drop this fork for the first official tag that contains both f1afc422 and 228a0f85 (see below;
  `git tag --contains <sha>`). Check: `grep -n 'define celt_sin' celt/mathops.h` shows `2.f/PI`; a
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
- Sync: drop with the celt_sin entry (the first official tag that contains both). Check: decode such a switching stream
  at complexity 7 with the extension on; no CELT-only second may be quieter than with the extension off.
