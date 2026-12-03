# opus (Nanogram fork) changelog

Branch `nanogram`, the libopus of Nanogram for iOS, macOS and Android. Base: official tag v1.6.1 (22244de5). Newest first.
What differs from upstream: [NANOGRAM-CHANGES.md](NANOGRAM-CHANGES.md).

## 2026-12-03 - records and the BBWENet mode fix

- 724e848c, cherry-pick of upstream 228a0f85 "bbwenet bugfix": with the bandwidth extension on, CELT-only frames after a SILK-only
  wideband frame are decoded again (they kept the stale `OSCE_MODE_SILK_BBWE` mode and were skipped). Only
  `src/opus_decoder.c` inside `#ifdef ENABLE_OSCE_BWE`.
- NANOGRAM-CHANGES.md and this file.

## 2026-12-02 - 677103a4

- Cherry-pick of upstream f1afc422 "Fix celt_sin()" (https://github.com/xiph/opus/issues/507) onto v1.6.1:
  `celt_sin(x)` computed sin(pi^2/4 x). Its only caller is BBWENet in `dnn/osce.c` (the OSCE bandwidth extension);
  every other decode is bit-identical to v1.6.1 (complexity 0, deep PLC at 15% loss, NoLACE).
