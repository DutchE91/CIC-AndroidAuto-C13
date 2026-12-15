# CIC-AndroidAuto-C13

Wired **Android Auto** for a BMW **CIC HIGH** with CIC software **C13**
(HmiMain `CIC_L6_1009_Release B1009-500-1019C`, DSP image `dvd_dm642.bin` of 2356132 bytes), tested on an E90.

It combines:

* **AAPlugin 1.1.2** by josemalm32 (HMI plugin, Android Auto protocol), with the C13 profile and changes in [`aa/`](aa/)
  ([`aa/CHANGES-vs-upstream-1.1.2.diff`](aa/CHANGES-vs-upstream-1.1.2.diff));
* the **video engine of CPL-CIC_Plugin** (wdijahah/bmw-cic-mmi): `libcicplay.so`, `auxsrc`, `cicaalive`, `dspload`
  and the **c64avc** H.264 decoder for the DM642 DSP, which shows Android Auto's picture on the CIC display;
* three patches to that decoder in [`dsp/`](dsp/): **CAVLC** decoding (what Android phones send), a code-size fix,
  and the **tall stream** cut (the phone sends 1280x720, the DSP decodes and shows only the top 1280x480).

Only Android Auto: everything CarPlay-specific has been left out, and an existing CarPlay plugin is removed during
installation (with a backup on the stick).

> **Status:** the 1280x720 full-width picture (version `1.1.2C13 FULL`) is new and still being tested in the car.
> The previous 800x480 version ran without freezes but filled only the left part of the screen.

[Nederlands](#nederlands) · [English](#english)

---

## Nederlands

### Wat heb je nodig

* BMW met **CIC HIGH** op **C13** (zie hierboven). Andere softwareversies worden niet ondersteund: de plugin
  controleert de HmiMain-code en doet niets als die niet overeenkomt.
* Een FAT32 USB-stick.
* **Je eigen Android Auto head-unit certificaat** (PEM): `AAHU.CRT` en `AAHU.KEY`. Dit zit **niet** in dit project.
  Zonder certificaat weigert de telefoon de verbinding.
* Een Android-telefoon met Android Auto en een goede USB-kabel.
* Codering: in dit project is geen speciale codering vastgelegd. Op de testauto was geen extra codering nodig voor
  zover bekend; meld het als het bij jou anders is.

### Installeren

1. Download `CIC-AndroidAuto-C13-1.1.2C13.zip` van de [Releases](../../releases)-pagina en controleer de SHA256
   (staat bij de release en in [`SHA256SUMS.txt`](SHA256SUMS.txt)).
2. Pak de zip uit **in de root** van de USB-stick: `copie_scr.sh`, `VERSION` en de mappen `AAP/`, `AAVIDEO/`, `AAVSET/`.
3. Zet `AAHU.CRT` en `AAHU.KEY` in de root van de stick.
4. Auto aan, stick erin, **CIC herstarten** (de CIC voert `copie_scr.sh` alleen uit tijdens het opstarten).
5. Er verschijnt een Android Auto installatiescherm met voortgang. De CIC herstart één keer vanzelf als er iets
   geïnstalleerd is.
6. Stick eruit (de auto heeft één USB-poort, die is nodig voor de telefoon). Op de stick staat het verslag
   `INSTALL.TXT` (en `CICINFO.TXT`).
7. **Multimedia → Android Auto → Conectar Android Auto**, telefoon aansluiten.

Wat er gebeurt: de plugin komt in `/mnt/EFS_RO/Hmi/data/ro/Plugins/AAP/`, de AA-bestanden in `/mnt/hbdebug/aap/`,
het videodeel in `/mnt/hbdebug/cpl/` (`cicaalive`, `dspload`, `h264blob.bin`, `libcicplay.so`, `auxsrc`, en het
DSP-image `dvd_dm642_cpl.bin` dat in de auto zelf wordt gemaakt uit het eigen DSP-image). Het originele DSP-image in
flash wordt nooit gewijzigd. Een CarPlay-plugin (`Plugins/CPL`) wordt verwijderd, met een back-up in
`UNINSTALLED/CPL` op de stick.

### Instellingen (map `AAVSET/` op de stick)

| Bestand | Betekenis |
|---|---|
| `logs.on` | logbestanden aan; bij de volgende installatie met de stick worden ze naar `AAVLOGS/` gekopieerd |
| `drive.txt` | `0` = links stuur, `1` = rechts stuur |
| `maxfps.txt` | maximale beeldsnelheid (standaard 30) |
| `procs.on`, `txbatch.on`, `autostart.off` | instellingen van de video-engine; laat ze staan zoals ze zijn |
| `switches.list` | welke extra bestanden uit `AAVSET/` worden overgenomen |

Een instelling die niet op de stick staat wordt in de auto verwijderd (behalve `logs.on` en `drive.txt`).
In de plugin zelf staat een knop **Logs ON/OFF** voor de AA-logs (`AALOGS/` op de stick).

### Verwijderen / terugzetten

* **Android Auto verwijderen:** maak een leeg bestand `UNINSTALL_AA` in de root van de stick en installeer
  opnieuw. `Plugins/AAP` gaat dan van de flash (back-up op de stick); de bestanden op de harde schijf blijven staan
  maar doen niets zonder de plugin.
* **Terug naar een eerdere versie:** installeer de stick van die versie.
* **CarPlay terug:** de verwijderde plugin staat in `UNINSTALLED/CPL` op de stick; installeer een CarPlay-stick
  opnieuw.

### Bekende beperkingen

* Geen microfoon / Google Assistent / spraak.
* Bellen gaat zoals altijd via Bluetooth van de auto; audio kan via Bluetooth (A2DP).
* Ongeveer 0,2–0,5 s vertraging.
* Bij 1280x720 heeft de DSP ~1,7× zoveel werk als bij 800x480: de beeldsnelheid kan lager zijn.
* Alleen C13. Geen NBT / EVO / CIC MID.

### Zelf bouwen

Zie [Building](#building) hieronder (Engels).

---

## English

### Requirements

* BMW **CIC HIGH** on **C13** (see top). Other software versions are not supported: the plugin checks the HmiMain
  code and does nothing if it does not match.
* A FAT32 USB stick, an Android phone with Android Auto and a good USB cable.
* **Your own Android Auto head-unit certificate** (PEM) as `AAHU.CRT` and `AAHU.KEY` in the stick root. **Not part
  of this project.** Without it the phone refuses the connection.
* Coding: none is documented by this project; none was known to be needed on the test car.

### Install

1. Download `CIC-AndroidAuto-C13-1.1.2C13.zip` from [Releases](../../releases) and check its SHA256.
2. Unzip it **into the root** of the stick (`copie_scr.sh`, `VERSION`, `AAP/`, `AAVIDEO/`, `AAVSET/`), add
   `AAHU.CRT` / `AAHU.KEY`.
3. Car on, stick in, **restart the CIC** (it runs `copie_scr.sh` only while booting). A splash shows the progress;
   the CIC reboots once by itself if anything was installed. Report: `INSTALL.TXT` on the stick.
4. Remove the stick, then **Multimedia → Android Auto → Conectar Android Auto** and plug in the phone.

Settings (`AAVSET/`), uninstall (`UNINSTALL_AA` file in the stick root) and known limits: see the Dutch section
above; the tables apply as they are.

### Building

Everything except the AA head-unit certificate can be rebuilt from source. **No BMW firmware is needed or
shipped**: the DSP image the decoder runs in is made in the car from its own copy.

**1. DSP decoder blob (`h264blob.bin`)** — TI C6000 Code Generation Tools **7.4.24**, Python 3, bash:

```bash
git clone https://github.com/wdijahah/bmw-cic-mmi.git && cd bmw-cic-mmi && git checkout 91ef794
git apply --directory=com/c64avc ../CIC-AndroidAuto-C13/dsp/01-cavlc.patch
git apply --directory=com/c64avc ../CIC-AndroidAuto-C13/dsp/02-cabac-inline.diff
git apply --directory=com/c64avc ../CIC-AndroidAuto-C13/dsp/03-tall-stream.patch
cd .. && TI_CGT=/path/to/c6000_7.4.24 CIC-AndroidAuto-C13/dsp/build.sh bmw-cic-mmi
```

Expected: `0x819f30e0..0x81b00200, 1102112 bytes, header v2, fnv 0x07c70fe4`, `.c64avc_hot` 0xb6a0 of 0xb800,
`h264blob.bin` 1102132 bytes, SHA256 `e557c116088076f8f58c892f189c7f0ea48b2a02f15d282435d19b929889e2a5`.

**2. Android Auto plugin (`aa/`)** — QNX 6.3.2 toolchain (`QNX_HOST`, `QNX_TARGET`) and mbed TLS 3.6.7:

```bash
git clone --branch v3.6.7 --recursive https://github.com/Mbed-TLS/mbedtls.git aa/third_party/mbedtls
cd aa && python tools/build.py --out out
```

(`aa/patches/` holds the mbed TLS patch `build.py` applies.) Expected: 0 warnings;
`libcicaa.so` SHA256 `07584019e33431e7de96805a580815c0b05f8f3bc1277a6adce8f235953a4b36`,
`AAPlugin.so` `325ed4e65f48e83adcf19a7847fb1dc74b3d8fc7401cc79d45c82c3a732cc0e8`,
`cicaalive` `8a191b938f1bdb4376a34c35d0fedd6d332672c4eec7a05d69537df88bcae06b`.

**3. Stick** — the video engine binaries (`libcicplay.so`, `auxsrc`, `cicaalive`, `dspload`) come from a
CPL-CIC_Plugin release (wdijahah/bmw-cic-mmi, GPL-3.0 / PolyForm NC); the published zip uses `aapsplash` and
`dspload` from the AAPlugin 1.4 package:

```bash
python tools/make_stick.py --aa aa/out/usb/AAP --aa14 <AAPlugin 1.4>/AAP --video <dir with the 4 video files> \
       --blob bmw-cic-mmi/h264blob.bin --out STICK --zip CIC-AndroidAuto-C13-1.1.2C13.zip
```

`installer/copie_scr.plain.sh` is the readable installer; `make_stick.py` encodes it to `copie_scr.sh`
(`aa/tools/encdec_sh.py`). [`SHA256SUMS.txt`](SHA256SUMS.txt) lists every file of the published stick.

### Repository layout

| Path | What |
|---|---|
| `aa/` | AAPlugin 1.1.2C13 source (PolyForm Noncommercial 1.0.0), upstream README/CHANGELOG/docs |
| `dsp/` | patches to `com/c64avc` of wdijahah/bmw-cic-mmi@91ef794 (GPL-3.0) and the build script |
| `installer/` | stick installer (`copie_scr.plain.sh`), AA video installer (`AAVIDEO/install.sh`), default `AAVSET/` |
| `tools/make_stick.py` | assembles the stick folder and zip |
| `LICENSES/` | licence texts; see [NOTICE.md](NOTICE.md) |

### Credits

* **josemalm32** — AAPlugin (github.com/josemalm32/bmw-cic-androidauto), including the C13 profile work.
* **CPL-CIC_Plugin contributors** (wdijahah/bmw-cic-mmi) — video engine and the c64avc DM642 H.264 decoder.
* mbed TLS, lwIP, Monocypher, FAAD2 — see [NOTICE.md](NOTICE.md).

No affiliation with BMW, Google or Apple. Use at your own risk: you modify your own car's head unit.
Non-commercial use only (see licences).
