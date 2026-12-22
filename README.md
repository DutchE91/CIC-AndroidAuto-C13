# CIC-AndroidAuto-C13

Wired **Android Auto** for a BMW **CIC HIGH** with CIC software **C13**
(HmiMain `CIC_L6_1009_Release B1009-500-1019C`, DSP image `dvd_dm642.bin` of 2356132 bytes), tested on an E90.

Current version: **`AA 1.1.2C13 FULL7`**, tested in the car (a 35-minute drive at night,
about 28 fps). Download it from [Releases](../../releases) (`v1.1.2C13-FULL7`).

New: the source of **FULL11g**, in [`aa/contrib/cic-full11`](aa/contrib/cic-full11/README.md). FULL11g has **not been tested in a car yet**.
FULL11f, the version before it, works in the author's car. There is no download of either here; the tested release is FULL7 (source: tag `full7`).

[Nederlands](#nederlands) · [English](#english)

---

## Nederlands

### Wat werkt

* Android Auto over de USB-kabel, **schermvullend 1280x720** op het CIC-scherm (de DSP toont de bovenste
  1280x480).
* Een eigen **CAVLC H.264-decoder** op de DM642-DSP. Android-telefoons sturen CAVLC, en de standaarddecoder
  van de CIC kan dat niet. Gemiddeld ongeveer 28 beelden per seconde, met kortstondige dalingen naar 21–25 fps
  bij een bewegende kaart.
* Het menu (Verbinden, Verbreken, Zoom, Audio wisselen, Logs) volgt de **taal van de CIC**. Alle 23
  CIC-taalcodes worden herkend, met 19 vertalingen.
* Geluid via **Bluetooth** (A2DP), zoals bij een gewone telefoon. Bellen gaat zoals altijd via de
  Bluetooth van de auto.
* Bediening met de iDrive-knop en de knoppen op het stuur.

### Versies

| Versie | Wat is er nieuw |
|---|---|
| FULL3 | Beeld via de CarPlay-videoroute (libcicplay), CAVLC-decoder, 1280x720, ongeveer 28 fps; nog ongeveer 2 s vertraging |
| FULL4 | Vertraging opgelost (`cicaalive` wacht op de DSP), snellere decoder (P3a), decoders voor andere DSP-images |
| FULL4L | Menuteksten in de taal van de CIC |
| FULL5/6 | Tussenversies om te testen (menu, voertuigdata); niet vrijgegeven |
| **FULL7** | **Getest.** 19 talen en alle CIC-taalcodes, snellere decoder (P3b), de foutmelding van de uninstaller bij het insteken is verholpen |

De oude pre-release `v1.1.2C13` werkt niet (de CIC weigert het beeld van 1280x720). Gebruik FULL7.

### Wat heb je nodig

* BMW met **CIC HIGH** op **C13** (`B1009-500-1019C`, zie boven). De plugin controleert de HmiMain-code en
  doet niets als die niet overeenkomt. **1023B, 1023C en 0947B worden niet ondersteund:** voor die versies
  heeft de plugin geen HmiMain-profiel.
* DSP-images: decoders voor 2356132 (C13, getest), 2363004, 2362340, 2362232 en 2026684 staan op de stick.
  Alleen 2356132 is getest.
* Een FAT32 USB-stick.
* **Je eigen Android Auto head-unit certificaat** (PEM): `AAHU.CRT` en `AAHU.KEY`. Dit zit **niet** in dit
  project. Zonder certificaat weigert de telefoon de verbinding.
* **`AAP/dsp_e9x.bin`** (het E9x DSP-image, 2363004 bytes, zit in het AAPlugin 1.4-pakket van josemalm32).
  Dit is BMW-firmware en staat daarom **niet** in de release. Het installatiescript maakt er het eigen DSP-image
  van AA van. Zonder dit bestand stopt het AA-deel van de installatie
  (`DSP_PATCH_FAILED_UNKNOWN_DSP_IMAGE`), tenzij een eerdere AA-installatie `dvd_dm642_aa.bin` al op de CIC
  heeft gezet.
* Een Android-telefoon met Android Auto en een goede USB-kabel.

### Installeren

1. Download `CIC-AndroidAuto-C13-FULL7.zip` van [Releases](../../releases) en controleer de SHA256 (staat bij
   de release en in [`SHA256SUMS.txt`](SHA256SUMS.txt)).
2. Pak de zip uit **in de root** van de USB-stick: `copie_scr.sh`, `VERSION` en de mappen `AAP/`, `AAVIDEO/`,
   `AAVSET/` (en `LICENSES/`).
3. Zet `AAHU.CRT` en `AAHU.KEY` in de root van de stick, en `dsp_e9x.bin` in `AAP/`.
4. Auto aan, stick erin, **CIC herstarten** (de CIC voert `copie_scr.sh` alleen tijdens het opstarten uit).
5. Er verschijnt een installatiescherm met de voortgang. De CIC herstart één keer vanzelf als er iets is
   geïnstalleerd.
6. Haal de stick eruit: de auto heeft één USB-poort, en die is nodig voor de telefoon. Het verslag staat in
   `INSTALL.TXT` op de stick.
7. **Multimedia → Android Auto → Verbinden** en sluit de telefoon aan.

### Instellingen (map `AAVSET/` op de stick)

| Bestand | Betekenis |
|---|---|
| `logs.on` | logbestanden aan; bij de volgende installatie met de stick worden ze naar `AAVLOGS/` gekopieerd |
| `drive.txt` | `0` = links stuur, `1` = rechts stuur |
| `maxfps.txt` | maximale beeldsnelheid (standaard 30) |
| `oldblob.on` | gebruik de oudere FULL4L-decoder uit `AAVIDEO/alt_full4l/` |
| `procs.on`, `txbatch.on`, `autostart.off` | instellingen van de video-engine; laat ze staan zoals ze zijn |
| `switches.list` | welke extra bestanden uit `AAVSET/` worden overgenomen |

In de plugin staat een knop **Logs** voor de AA-logs (`AALOGS/` op de stick).

### Verwijderen / terugzetten

* **Android Auto verwijderen:** maak een leeg bestand `UNINSTALL_AA` in de root van de stick en installeer
  opnieuw. `Plugins/AAP` gaat dan van de flash (met een back-up op de stick).
* **Terug naar een eerdere versie:** installeer de stick van die versie.
* Een CarPlay-plugin (`Plugins/CPL`) wordt bij de installatie verwijderd. De back-up staat in
  `UNINSTALLED/CPL` op de stick.

### Bekende beperkingen

* Geen microfoon of Google Assistent via de auto.
* Ongeveer 0,2–0,5 s vertraging. Bij drukke, bewegende kaartbeelden kan de beeldsnelheid even zakken.
* In de eerste minuten kan AA een keer in één scherm blijven hangen. Eén keer op **Terug** drukken helpt.
* Alleen C13. Geen NBT / EVO / CIC MID.

### Zelf bouwen

Zie [Building](#building) hieronder (Engels).

---

## English

### What works

* Android Auto over the USB cable, **full-width 1280x720** on the CIC display (the DSP shows the top 1280x480).
* A **CAVLC H.264 decoder** of our own on the DM642 DSP (Android phones send CAVLC; the CIC's stock decoder cannot
  decode it). About 28 fps on average, with short dips to 21–25 fps on a moving map.
* The menu (Connect, Disconnect, Zoom, Switch Audio, Logging) follows the **CIC language**: all 23 CIC language
  codes are recognised, with 19 translations.
* Audio over **Bluetooth** (A2DP), as with any phone; calls go through the car's Bluetooth as always.
* iDrive controller and steering-wheel buttons.

### Versions

| Version | What is new |
|---|---|
| FULL3 | Picture through the CarPlay video route (libcicplay), CAVLC decoder, 1280x720, about 28 fps; still about 2 s of lag |
| FULL4 | Lag fixed (`cicaalive` waits for the DSP), faster decoder (P3a), decoders for other DSP images |
| FULL4L | Menu texts in the CIC language |
| FULL5/6 | Test builds (menu, vehicle data), not released |
| **FULL7** | **Tested.** 19 languages and all CIC language codes, faster decoder (P3b), no more uninstaller error message on insert |

The old pre-release `v1.1.2C13` does not work (the CIC refuses the 1280x720 picture). Use FULL7.

### Requirements

* BMW **CIC HIGH** on **C13** (`B1009-500-1019C`). The plugin checks the HmiMain code and does nothing if it does
  not match. **1023B, 1023C and 0947B are not supported:** the plugin has no HmiMain profile for them.
* DSP images: decoders for 2356132 (C13, tested), 2363004, 2362340, 2362232 and 2026684 are on the stick; only
  2356132 has been tested.
* A FAT32 USB stick, an Android phone with Android Auto and a good USB cable.
* **Your own Android Auto head-unit certificate** (PEM) as `AAHU.CRT` and `AAHU.KEY` in the stick root. **Not part
  of this project.** Without it the phone refuses the connection.
* **`AAP/dsp_e9x.bin`** (the E9x DSP image, 2363004 bytes, part of the AAPlugin 1.4 package by josemalm32). It is
  BMW firmware, so it is **not** in the release. The installer builds AA's own DSP image from it. Without it the
  AA part of the installation stops (`DSP_PATCH_FAILED_UNKNOWN_DSP_IMAGE`), unless an earlier AA install already
  put `dvd_dm642_aa.bin` on the CIC.

### Install

1. Download `CIC-AndroidAuto-C13-FULL7.zip` from [Releases](../../releases) and check its SHA256.
2. Unzip it **into the root** of the stick (`copie_scr.sh`, `VERSION`, `AAP/`, `AAVIDEO/`, `AAVSET/`, `LICENSES/`).
3. Add `AAHU.CRT` / `AAHU.KEY` to the stick root and `dsp_e9x.bin` to `AAP/`.
4. Car on, stick in, **restart the CIC** (it runs `copie_scr.sh` only while booting). A splash shows the progress;
   the CIC reboots once by itself if anything was installed. Report: `INSTALL.TXT` on the stick.
5. Remove the stick, then **Multimedia → Android Auto → Connect** and plug in the phone.

Settings (`AAVSET/`), uninstall (`UNINSTALL_AA` file in the stick root) and known limits: see the Dutch section
above; the tables apply as they are.

### Building

Built with the QNX 6.3.2 SH4 toolchain (0 warnings) and TI C6000 CGT 7.4.24.

**1. Android Auto plugin and libcicaa (`aa/`)**: QNX 6.3.2 (`QNX_HOST`, `QNX_TARGET`) and mbed TLS 3.6.7:

```bash
git clone --branch v3.6.7 --recursive https://github.com/Mbed-TLS/mbedtls.git aa/third_party/mbedtls
cd aa && python tools/build.py --out out
```

* `libcicaa.so` rebuilds **byte-identical** to FULL7:
  `23765dc1416b8f877351625d60efbc9df4a5172f68d748cdf200eae241849aaf`.
* `AAPlugin.so`: **this source is a reconstruction.** The exact FULL7 plugin source is on another computer. This
  tree is the FULL4L source plus the FULL7 language table and texts, which were read back from the FULL7 binary
  and are identical to it. It differs from the FULL7 binary (`4163f58f…`, the one in the release) only by the
  unused day/night log hook, which is left out. It builds `AAPlugin.so`
  `0c4a2c34…` ([`aa/history/`](aa/history/) has the diff against FULL4L and the script that writes `aap_i18n.h`).
* `AAP/aapsplash` rebuilds byte-identical (`af063716…`). `AAP/dspload` and `AAP/cicaalive` on the stick are
  taken unchanged from the earlier sticks (AAPlugin 1.4 package; AA's own video route, not used by FULL7).

**2. DSP decoder (`h264blob*.bin`)**: patch series in [`dsp/full7/`](dsp/full7/) on
`com/c64avc` of wdijahah/bmw-cic-mmi@91ef794:

| Patch | What |
|---|---|
| `04-v5-cavlc-tall-hot.patch` | CAVLC decoding, tall-stream cut (decode 1280x720, show the top 1280x480), hot-section layout (P2) |
| `05-p3a.patch` | P3a: more CAVLC/CABAC functions in the fast on-chip memory |
| `06-prof.patch` | timing log in `cicaalive.log` (parse/recon/dbk/row) |
| `07-other-dsp-images.patch` | shims for the other DSP images (from the public release `bf880fd`) |
| `08-p3b.patch` | P3b: faster CAVLC parsing (register bit reader, packed 2-load VLC lookup, fewer clears for skipped MBs); drops the stale `_cav_vlc` line from `blob_c64avc.cmd` |

```bash
cd bmw-cic-mmi/com/c64avc
for p in 04 05 06 07 08; do git apply ../../../CIC-AndroidAuto-C13/dsp/full7/$p-*.patch; done
TI_CGT=/path/to/c6000_7.4.24 IMAGE=2356132 python ../../../CIC-AndroidAuto-C13/dsp/full7/dsp_build.py . ../build \
       -DC64AVC_CAVLC_HOT --ldef C64AVC_CAVLC_HOT
python ../../../CIC-AndroidAuto-C13/dsp/full7/package.py ../build/dsp-c64avc h264blob.bin
```

Patches 04-07 alone give the FULL4L decoder (`AAVIDEO/alt_full4l/`, C13 `eb146638…`). With 08 you get the FULL7
decoder. `08-p3b.original-format-patch.txt` is the P3b patch as it was written, against v5 + prof; `08-p3b.patch`
is the same change rebased on 04-07.

The C13 rebuild is not byte-identical to the FULL7 blob `facdf8f5…`. It differs only in the size of the profiled
function `dec_decode_slice_data_cavlc` (0x60 bytes larger here: hot section 0x9940 instead of 0x98e0; `.c64avc_l2const`
0xa14 as in FULL7). `c64avc_parse_mb_cavlc`, `cav_residual` and `cav_block` match the FULL7 blob 99.7–100 %, at an
offset of 0x60. The decoder that ships in the release is the car-tested FULL7 blob.

**3. Video engine (`AAVIDEO/`)**: `libcicplay.so` and `auxsrc` are unchanged from CPL-CIC_Plugin
(wdijahah/bmw-cic-mmi@91ef794). `cicaalive` is `cpl/src/dsp/cicaalive/` with the two diffs in
[`video/`](video/): announce a tall stream as 480 rows, and the DSP gate that removed the lag. `dspload` is
`cpl/src/dsp/dspload/` of release `bf880fd` (it knows all five DSP images).

**4. Stick**: `installer/copie_scr.plain.sh` is the readable installer (`aa/tools/encdec_sh.py` encodes it to
`copie_scr.sh`), and `installer/AAVIDEO/install.sh` installs the video part. The release zip is made from the
car-tested FULL7 stick with `python tools/make_release_full7.py <stick folder> <zip>`. That script leaves out
BMW firmware, keys, certificates and logs, and adds `LICENSES/`. [`SHA256SUMS.txt`](SHA256SUMS.txt) lists every
file of the release zip. `tools/make_stick.py` and `dsp/old-1.1.2C13/` are for the old 1.1.2C13 layout.

### Repository layout

| Path | What |
|---|---|
| `aa/` | AAPlugin 1.1.2C13 source as in FULL7 (PolyForm Noncommercial 1.0.0), upstream README/CHANGELOG/docs |
| `aa/history/` | diffs between versions (plugin FULL7 vs FULL4L, libcicaa full2 vs cpl4), language-table tools |
| `dsp/full7/` | decoder patches for `com/c64avc` of wdijahah/bmw-cic-mmi@91ef794 (GPL-3.0) and the build script |
| `video/` | `cicaalive` diffs (GPL-3.0 / PolyForm NC, see NOTICE) |
| `installer/` | stick installer (`copie_scr.plain.sh`), video installer (`AAVIDEO/install.sh`), default `AAVSET/` |
| `tools/` | release zip tool (`make_release_full7.py`), old stick tool |
| `LICENSES/` | licence texts; see [NOTICE.md](NOTICE.md) |

### Credits

* **josemalm32**: AAPlugin (github.com/josemalm32/bmw-cic-androidauto), including the C13 profile work.
* **CPL-CIC_Plugin contributors** (wdijahah/bmw-cic-mmi): video engine and the c64avc DM642 H.264 decoder.
* mbed TLS, lwIP, Monocypher, FAAD2: see [NOTICE.md](NOTICE.md).

No affiliation with BMW, Google or Apple. Use at your own risk: you modify your own car's head unit.
Non-commercial use only (see licences).
