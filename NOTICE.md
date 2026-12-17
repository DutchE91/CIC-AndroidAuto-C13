# NOTICE — CIC-AndroidAuto-C13

This repository and its release zip combine components under different licences. Each keeps its own licence.

## 1. AAPlugin (Android Auto plugin) — PolyForm Noncommercial 1.0.0

Required Notice: Copyright (c) 2026 josemalm32 (https://github.com/josemalm32)

* Source: https://github.com/josemalm32/bmw-cic-androidauto, release 1.1.2, plus the C13 profile and the
  CarPlay-style video route; this repository's changes are in `aa/` (version 1.1.2C13,
  see `aa/CHANGES-vs-upstream-1.1.2.diff` and `aa/history/`).
* Stick files: `AAP/AAPlugin.so`, `AAPlugin.xml`, `AAPlugin.manifest`, `libcicaa.so`, `cicaalive` (built from `aa/`).
* `AAP/aapsplash` and `AAP/dspload` are taken unchanged from the AAPlugin 1.4 package by josemalm32
  (same licence).
* Licence: `LICENSES/PolyForm-Noncommercial-1.0.0.md` (= `aa/LICENSE.md`), notice `aa/NOTICE.md`.
  Free to use, study, modify and share for any noncommercial purpose. Selling it, selling devices or installation
  services that include it, or any other commercial use requires prior written permission from josemalm32.

## 2. mbed TLS 3.6.7 — Apache License 2.0

https://github.com/Mbed-TLS/mbedtls (tag v3.6.7), compiled into `libcicaa.so` with
`aa/patches/mbedtls-3.6.7-x509-utc-offset.patch`. Not included as source here (fetch it, see README).
Licence text: `LICENSES/MBEDTLS-LICENSE.txt`.

## 3. CPL-CIC_Plugin video engine and c64avc decoder — GNU GPL v3.0 (and PolyForm NC for two tools)

* Source: https://github.com/wdijahah/bmw-cic-mmi, commit `91ef794`.
* `AAVIDEO/libcicplay.so`, `AAVIDEO/auxsrc` (source `cpl/`): GPL-3.0.
* `AAVIDEO/h264blob*.bin` (and `AAVIDEO/alt_full4l/`): the c64avc DM642 H.264 decoder (`com/c64avc/`, GPL-3.0),
  built from that commit with the patches in `dsp/full7/` (CAVLC decoding, tall-stream cut, speed-ups, profiling,
  other DSP images), which are under GPL-3.0 as well. The per-image shims come from the public release `bf880fd`
  of the same project.
* `AAVIDEO/cicaalive` (source `cpl/src/dsp/cicaalive/` with the diffs in `video/`) and `AAVIDEO/dspload`
  (source `cpl/src/dsp/dspload/` of release `bf880fd`, unchanged): derived from AAPlugin, PolyForm Noncommercial 1.0.0.
* `AAVIDEO/install.sh` and `installer/`: adapted from the CPL-CIC_Plugin and AAPlugin installers.
* Licence: `LICENSES/GPL-3.0.txt`. The upstream notice, with the components statically linked into
  `libcicplay.so` (mbed TLS, lwIP 2.2.1 BSD-3-Clause, Monocypher 4.0.2 CC0-1.0, FAAD2 2.11.4 GPL-2.0-or-later, …)
  and their licence texts, is copied unchanged in `LICENSES/bmw-cic-mmi-NOTICE.txt`.

## Not included and not covered

* **BMW firmware** (HmiMain, the stock DSP image `dvd_dm642.bin` / `dsp_e9x.bin`, system libraries). The DSP
  images the plugins use are made in the car from the car's own copy; the original in flash is never modified.
* **Android Auto head-unit certificate and key** (`AAHU.CRT`, `AAHU.KEY`) and any Apple MFi certificate or key.

No affiliation with BMW, Google, Apple or Harman. Android Auto is a trademark of Google LLC.
