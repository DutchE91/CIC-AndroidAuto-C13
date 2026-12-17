#!/bin/ksh
# Android Auto only installer (AAPlugin 1.4, build AAV1.1.4e, with the DSP video path and the
# CAVLC H.264 blob) for the BMW CIC HIGH. Encoded as /fs/usb0/copie_scr.sh; the CIC runs it only during boot.
#
#  0. One splash for the whole run: AAP/aapsplash (the original Android Auto splash), fed through /tmp/aap_progress.
#  1. Android Auto part (when AAP/ is on the stick): logs -> AALOGS/, HDD files in /mnt/hbdebug/aap,
#     settings, its own DSP image dvd_dm642_aa.bin, plugin Plugins/AAP (+ alt HmiMain copies),
#     removal of the old Plugins/CMD demo. Uses its own helper AAP/dspload.
#  2. AA video part (when AAVIDEO/ is on the stick): AAVIDEO/install.sh. Android Auto's picture runs
#     through /mnt/hbdebug/cpl (cicaalive, dspload, h264blob.bin, DSP image dvd_dm642_cpl.bin, libcicplay.so,
#     auxsrc; that HDD path is fixed in AAPlugin.so and libcicaa.so), so only those and the AAVSET/ switches are
#     installed (logs -> AAVLOGS/<n>/, CICINFO.TXT). Uses its own helper AAVIDEO/dspload.
#     Before that, always: a CarPlay plugin on flash (Plugins/CPL, and /mnt/hbuser/*/ro/Plugins/CPL) is
#     removed (backed up to the stick's UNINSTALLED/CPL first), and the CarPlay-only HDD folders that Android
#     Auto never uses (/mnt/hbdebug/cpl/mfi, icons, state) are deleted. The video parts in /mnt/hbdebug/cpl stay.
#  A failure in one part is logged and does not stop the other.
#  3. Optional uninstall: an empty file UNINSTALL_AA in the stick's root removes Plugins/AAP from flash
#     (backed up to the stick first) instead of installing it.
#  4. Reboots the CIC once, only if something changed (so it never loops).
# Report: INSTALL.TXT on the stick (plus CICINFO.TXT from the AA video part, AASPLASH.TXT from the splash).
PATH=/bin:/usr/bin:/sbin:/usr/sbin:/opt/bin:/mnt/EFS_RO/opt/bin:/mnt/EFS_RO/bin:/proc/boot
export PATH
umask 022
USB=/fs/usb0
LOG="$USB/INSTALL.TXT"
PLUG=/mnt/EFS_RO/Hmi/data/ro/Plugins
[ -d "$USB/AAP" ] || [ -d "$USB/AAVIDEO" ] || exit 0
VER=
[ -f "$USB/VERSION" ] && read VER <"$USB/VERSION"
echo "Android Auto (AA only) installer ${VER:-(no VERSION on the stick)}" >"$LOG" || exit 80
exec >>"$LOG" 2>&1
flush() { /bin/sync 2>/dev/null; sync 2>/dev/null; }
prog() { echo "$*" >/tmp/aap_progress; }
FAILED=
trap 'RC=$?; if [ "$RC" != 0 ]; then prog "ERR ERROR $RC - SEE INSTALL.TXT"; sleep 3; fi; flush' EXIT
date 2>/dev/null
prog "2 STARTING"
if [ -f "$USB/AAP/aapsplash" ]; then
 cp "$USB/AAP/aapsplash" /tmp/aapsplash && chmod 755 /tmp/aapsplash && { LD_LIBRARY_PATH=/usr/lib:/lib:/lib/dll:/proc/boot:$LD_LIBRARY_PATH /tmp/aapsplash </dev/null >/dev/null 2>&1 & echo "SPLASH_STARTED"; }
fi

CHANGED=0
V=
# inst SRC DST MODE: copy only if different, verify, atomic rename. Uses the helper in $V.
inst() {
 if "$V" verify "$2" "$1"; then echo "SAME $2"; return 0; fi
 cp "$1" "$2.new" || { echo "CP_FAIL $2"; return 1; }
 "$V" verify "$2.new" "$1" || { echo "VERIFY_FAIL $2"; rm -f "$2.new"; return 1; }
 chmod "$3" "$2.new"
 mv -f "$2.new" "$2" || { echo "MV_FAIL $2"; return 1; }
 "$V" verify "$2" "$1" || { echo "FINAL_FAIL $2"; return 1; }
 echo "INSTALLED $2"; CHANGED=1
}
# helper SRC DST: copy a dspload to /tmp and check it, then use it as $V
helper() {
 V=
 cp "$1" "$2" && chmod 755 "$2" || { echo "NO_HELPER $1"; return 1; }
 "$2" verify "$2" "$1" || { echo "HELPER_BAD $1"; return 1; }
 V=$2
}
# usbdir DIR...: make each directory level in turn (parents first), never "mkdir" with -p: on the CIC that
# also tries mkdir /fs, which fails with "Function not implemented" instead of "exists", and gives up.
usbdir() {
 for D in "$@"; do [ -d "$D" ] || mkdir "$D" || return 1; done
}
# unplug NAME DIR STEM: remove a plugin from flash (and the alt HmiMain copies), backup to the stick first
unplug() {
 if [ ! -d "$2" ]; then echo "UNINSTALL_$1 nothing on flash"; return 0; fi
 set -- "$1" "$2" "$3" "$2"/*
 if [ ! -e "$4" ]; then
  mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO || { echo "UNINSTALL_$1 empty dir left (flash not writable)"; return 0; }
  rmdir "$2" && echo "UNINSTALL_$1 empty dir removed $2"
  flush; mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO; flush
  return 0
 fi
 set -- "$1" "$2" "$3"
 usbdir "$USB/UNINSTALLED" "$USB/UNINSTALLED/$1" && cp "$2"/* "$USB/UNINSTALLED/$1/" || { echo "UNINSTALL_$1 BACKUP_FAILED_NO_CHANGE"; return 1; }
 flush
 mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO || { echo "UNINSTALL_$1 REMOUNT_RW_FAIL_NO_CHANGE"; return 1; }
 rm -f "$2"/* && rmdir "$2" && echo "UNINSTALLED_$1 $2" || echo "UNINSTALL_$1 REMOVE_FAILED"
 flush; mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO; flush
 for ALT in /mnt/hbuser/*/ro/Plugins/$3; do
  [ -d "$ALT" ] || continue
  rm -f "$ALT"/* && rmdir "$ALT" && echo "UNINSTALLED_$1 $ALT"
 done
 echo "UNINSTALL_$1 done: HDD files are left in place (inert without the plugin)"
 CHANGED=1
}

# =====================================================================================================
# 1. Android Auto (AAPlugin installer 1.4, unchanged apart from return instead of exit and progress steps)
# =====================================================================================================
aa_install() {
 PAY="$USB/AAP"
 DIR=/mnt/hbdebug/aap
 TARGET="$PLUG/AAP"
 LEGACY="$PLUG/CMD"
 [ -d "$PAY" ] || { echo "AA_NO_PAYLOAD"; return 0; }
 echo "==== ANDROID AUTO (AAPlugin 1.4) ===="

 # ---- 1. logs CIC -> stick ----
 prog "5 AA: SAVING LOGS"
 if [ -d "$DIR/logs" ]; then
  usbdir "$USB/AALOGS"
  for F in "$DIR"/logs/*; do
   [ -f "$F" ] || continue
   B=${F##*/}
   cp "$F" "$USB/AALOGS/$B" && rm -f "$F" && echo "LOG_COPIED aap/$B"
  done
 fi

 helper "$PAY/dspload" /tmp/aap_dspload || return 81
 prog "10 AA: CHECKING FILES"

 # ---- 2a. HDD files ----
 [ -d "$DIR" ] || mkdir "$DIR" || { echo NO_HDD_DIR; return 82; }
 prog "15 AA: INSTALLING LIBCICAA"
 inst "$PAY/libcicaa.so" "$DIR/libcicaa.so" 644 || return 82
 prog "20 AA: INSTALLING CICAALIVE"
 inst "$PAY/cicaalive" "$DIR/cicaalive" 755 || return 82
 inst "$PAY/dspload" "$DIR/dspload" 755 || return 82
 if [ -f "$USB/AAHU.CRT" ] && [ -f "$USB/AAHU.KEY" ]; then
  inst "$USB/AAHU.CRT" "$DIR/hu.crt" 600 || return 82
  inst "$USB/AAHU.KEY" "$DIR/hu.key" 600 || return 82
 elif [ ! -f "$DIR/hu.crt" ]; then
  echo "WARNING no AAHU.CRT/AAHU.KEY on the stick and none installed: Android Auto will not connect"
 fi
 # Optional AA settings from the stick root (geom.txt, keymap.txt, vlead_ms.txt, resync.txt, idrfocus.txt,
 # video.txt, driver.txt, gps.txt, any letter case). On the stick -> installed; not on the stick (or first
 # word "default") -> the copy on the CIC is removed and the built-in default applies. Never a reboot.
 for N in geom keymap vlead_ms freshstart resync idrfocus video driver gps; do
  typeset -u U=$N
  F=
  for S in "$USB/$N.txt" "$USB/$N.TXT" "$USB/$U.TXT"; do
   [ -f "$S" ] && { F=$S; break; }
  done
  if [ -z "$F" ]; then
   [ -f "$DIR/$N.txt" ] && { rm -f "$DIR/$N.txt"; echo "SETTING_REMOVED $N.txt (not on stick -> built-in default)"; }
   continue
  fi
  read W < "$F"
  case "$W" in
  default*) rm -f "$DIR/$N.txt"; echo "SETTING_REMOVED $N.txt"; continue;;
  esac
  if "$V" verify "$DIR/$N.txt" "$F"; then echo "SETTING_SAME $N.txt"
  else cp "$F" "$DIR/$N.txt" && echo "SETTING_INSTALLED $N.txt: $W"; fi
 done
 # Audio mode (FULL7): BT Audio is the default and the installer never switches to AA Audio by itself.
 # AA Audio = empty aaaudio.on present (the plugin's "Switch Audio" button toggles the same file, and that
 # choice is kept on every later insert). Once per car (marker audio_bt.default) an aaaudio.on that an older
 # installer created is removed. AAAUDIO.ON / AAAUDIO.OFF (any case) on the stick force the mode.
 # Read at each AA start: never a reboot.
 if [ -f "$USB/AAAUDIO.OFF" ] || [ -f "$USB/aaaudio.off" ]; then
  if [ -f "$DIR/aaaudio.on" ]; then rm -f "$DIR/aaaudio.on"; echo "AUDIO_MODE BT (aaaudio.on removed, AAAUDIO.OFF on stick)"
  else echo "AUDIO_MODE_SAME BT"; fi
 elif [ -f "$USB/AAAUDIO.ON" ] || [ -f "$USB/aaaudio.on" ]; then
  if [ -f "$DIR/aaaudio.on" ]; then echo "AUDIO_MODE_SAME AA"
  else : > "$DIR/aaaudio.on" && echo "AUDIO_MODE AA (aaaudio.on created, AAAUDIO.ON on stick)" || echo "AUDIO_MODE_FAILED"; fi
 elif [ ! -f "$DIR/audio_bt.default" ]; then
  [ -f "$DIR/aaaudio.on" ] && rm -f "$DIR/aaaudio.on"
  : > "$DIR/audio_bt.default"
  echo "AUDIO_MODE BT (FULL7 default, set once; Switch Audio still toggles)"
 elif [ -f "$DIR/aaaudio.on" ]; then
  echo "AUDIO_MODE_SAME AA (chosen with Switch Audio)"
 else
  echo "AUDIO_MODE_SAME BT"
 fi
 for N in geomzoom geomwide; do
  [ -f "$DIR/$N.txt" ] && { rm -f "$DIR/$N.txt"; echo "SETTING_REMOVED $N.txt (geometry is built in)"; }
 done
 # DSP image: always rebuilt from the car's own copy with AA's dspload, installed only if different.
 prog "30 AA: PATCHING DSP"
 DSRC=
 [ -f "$PAY/dsp_e9x.bin" ] && { DSRC="$PAY/dsp_e9x.bin"; echo "DSP_SOURCE E9x image from the stick"; }
 # C13: AA's dspload does not know the C13 image (3458252 bytes); AAV1.1.4e only patched with AAP/dsp_e9x.bin,
 # which is not on this stick. Then the dvd_dm642_aa.bin that is already on the CIC is kept and the plugin is
 # still installed (before: the whole AA part stopped here, rc=83). This AA build (1.1.2C13)
 # does not use this image at all (it uses /mnt/hbdebug/cpl/dvd_dm642_cpl.bin, from the AA video part).
 if "$V" patch /tmp/aap_dsp.bin $DSRC; then
  inst /tmp/aap_dsp.bin "$DIR/dvd_dm642_aa.bin" 644 || { rm -f /tmp/aap_dsp.bin; return 83; }
 elif [ -f "$DIR/dvd_dm642_aa.bin" ]; then
  echo "DSP_PATCH_SKIPPED unknown DSP image, existing dvd_dm642_aa.bin kept"
 else
  echo DSP_PATCH_FAILED_UNKNOWN_DSP_IMAGE; rm -f /tmp/aap_dsp.bin; return 83
 fi
 rm -f /tmp/aap_dsp.bin

 # ---- 2b. plugin on flash ----
 prog "40 AA: INSTALLING PLUGIN"
 PCHG=0
 for S in so xml manifest; do "$V" verify "$TARGET/AAPlugin.$S" "$PAY/AAPlugin.$S" || PCHG=1; done
 LCHG=0
 [ -f "$LEGACY/CicMenuDemo.so" ] && LCHG=1
 if [ "$PCHG" = 1 ] || [ "$LCHG" = 1 ]; then
  if [ "$LCHG" = 1 ]; then
   usbdir "$USB/AALEGACY"
   cp "$LEGACY"/* "$USB/AALEGACY/" || { echo LEGACY_BACKUP_FAILED_NO_CHANGE; return 84; }
   echo "LEGACY_BACKED_UP"
  fi
  flush
  mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO || { echo REMOUNT_RW_FAIL_NO_CHANGE; return 85; }
  OK=1
  if [ "$PCHG" = 1 ]; then
   [ -d "$TARGET" ] || mkdir "$TARGET" || OK=0
   for S in so xml manifest; do
    [ "$OK" = 1 ] || break
    cp "$PAY/AAPlugin.$S" "$TARGET/.AAPlugin.$S.new" && "$V" verify "$TARGET/.AAPlugin.$S.new" "$PAY/AAPlugin.$S" || OK=0
   done
   if [ "$OK" = 1 ]; then
    for S in so xml manifest; do
     chmod 555 "$TARGET/.AAPlugin.$S.new"
     mv -f "$TARGET/.AAPlugin.$S.new" "$TARGET/AAPlugin.$S" && "$V" verify "$TARGET/AAPlugin.$S" "$PAY/AAPlugin.$S" || OK=0
    done
   fi
   rm -f "$TARGET"/.AAPlugin.*.new
  fi
  if [ "$OK" = 1 ] && [ "$LCHG" = 1 ]; then
   rm -f "$LEGACY"/* && rmdir "$LEGACY" && echo "LEGACY_REMOVED" || echo "LEGACY_REMOVE_FAILED"
  fi
  flush; mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO; flush
  if [ "$OK" != 1 ]; then echo "PLUGIN_WRITE_FAILED (old files left in place)"; ls -l "$TARGET"; return 86; fi
  echo PLUGIN_INSTALLED; CHANGED=1
 else
  echo PLUGIN_SAME
 fi
 # ---- 2c. alternative HmiMain from /mnt/hbuser (e.g. F30 Rev 76617, run with -ro=/mnt/hbuser/f30/ro) ----
 for ALT in /mnt/hbuser/*/ro/Plugins; do
  [ -d "$ALT" ] || continue
  [ -d "$ALT/AAP" ] || mkdir "$ALT/AAP" || { echo "ALT_DIR_FAIL $ALT"; continue; }
  for S in xml manifest; do inst "$PAY/AAPlugin.$S" "$ALT/AAP/AAPlugin.$S" 644; done
  ls -l "$ALT/AAP"
 done
 ls -l "$TARGET" "$DIR"
 return 0
}

if [ -f "$USB/UNINSTALL_AA" ]; then
 prog "20 AA: UNINSTALLING"
 echo "==== ANDROID AUTO: UNINSTALL ===="
 unplug AA "$PLUG/AAP" AAP || FAILED="$FAILED AA"
else
 aa_install
 RC=$?
 [ "$RC" = 0 ] || { echo "AA_INSTALL_STOPPED rc=$RC (what was installed before the error stays)"; FAILED="$FAILED AA"; }
fi
rm -f /tmp/aap_dsp.bin
flush

# =====================================================================================================
# 2. AA video (AAVIDEO/install.sh, sourced: it uses $USB $PLUG $V inst flush prog CHANGED)
# =====================================================================================================
# Pure AA: a CarPlay plugin on flash goes (backup to the stick first; nothing changed if the backup fails),
# and so do the HDD folders only CarPlay uses. The MFi key files are deleted, never copied.
prog "45 REMOVING OLD PLUGIN"
echo "==== OLD PLUGIN CLEAN-UP ===="
# FULL7: an EMPTY Plugins/CPL (CarPlay files already gone) is not an error: only the empty directory is
# removed, quietly (no FAILED, no CHANGED, so no reboot). "cp DIR/*" fails on an empty directory.
CPL_EMPTY=0
if [ -d "$PLUG/CPL" ]; then set -- "$PLUG/CPL"/*; [ -e "$1" ] || CPL_EMPTY=1; fi
if [ "$CPL_EMPTY" = 1 ]; then
 if mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO; then
  rmdir "$PLUG/CPL" && echo "CARPLAY_PLUGIN_EMPTY_DIR_REMOVED $PLUG/CPL" || echo "CARPLAY_PLUGIN_EMPTY_DIR_LEFT $PLUG/CPL"
  flush; mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO; flush
 else
  echo "CARPLAY_PLUGIN_EMPTY_DIR_LEFT $PLUG/CPL (flash not writable, harmless)"
 fi
elif [ -d "$PLUG/CPL" ]; then
 if usbdir "$USB/UNINSTALLED" "$USB/UNINSTALLED/CPL" && cp "$PLUG/CPL"/* "$USB/UNINSTALLED/CPL/"; then
  flush
  if mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO; then
   rm -f "$PLUG/CPL"/* && rmdir "$PLUG/CPL" && { echo "CARPLAY_PLUGIN_REMOVED $PLUG/CPL (backup UNINSTALLED/CPL)"; CHANGED=1; } || { echo "CARPLAY_PLUGIN_REMOVE_FAILED"; FAILED="$FAILED PLUGIN_CLEANUP"; }
   flush; mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO; flush
  else
   echo "CARPLAY_PLUGIN_REMOUNT_RW_FAIL_NO_CHANGE"; FAILED="$FAILED PLUGIN_CLEANUP"
  fi
 else
  echo "CARPLAY_PLUGIN_BACKUP_FAILED_NO_CHANGE"; FAILED="$FAILED PLUGIN_CLEANUP"
 fi
else
 echo "CARPLAY_PLUGIN_NONE"
fi
for ALT in /mnt/hbuser/*/ro/Plugins/CPL; do
 [ -d "$ALT" ] || continue
 set -- "$ALT"/*
 if [ -e "$1" ]; then rm -f "$ALT"/* && rmdir "$ALT" && { echo "CARPLAY_PLUGIN_REMOVED $ALT"; CHANGED=1; }
 else rmdir "$ALT" && echo "CARPLAY_PLUGIN_EMPTY_DIR_REMOVED $ALT"; fi
done
for D in /mnt/hbdebug/cpl/mfi /mnt/hbdebug/cpl/icons /mnt/hbdebug/cpl/state; do
 [ -d "$D" ] || continue
 rm -rf "$D" && echo "CARPLAY_ONLY_DIR_REMOVED $D" || echo "CARPLAY_ONLY_DIR_REMOVE_FAILED $D"
done
flush
if [ -f "$USB/AAVIDEO/install.sh" ]; then
 echo "==== AA VIDEO (video parts ${VER}) ===="
 prog "50 AA VIDEO: CHECKING FILES"
 if helper "$USB/AAVIDEO/dspload" /tmp/aav_dspload; then
  AAV_OK=1
  . "$USB/AAVIDEO/install.sh"
  [ "$AAV_OK" = 1 ] || FAILED="$FAILED AA_VIDEO"
 else
  FAILED="$FAILED AA_VIDEO"
 fi
else
 echo "AA_VIDEO_NO_PAYLOAD"
 FAILED="$FAILED AA_VIDEO"
fi
flush

# =====================================================================================================
# 3. One reboot, only when something changed
# =====================================================================================================
[ -n "$FAILED" ] && echo "PARTS_WITH_ERRORS:$FAILED"
if [ "$CHANGED" = 1 ]; then
 echo "INSTALLED_REBOOTING"
 if [ -n "$FAILED" ]; then prog "100 ERRORS:$FAILED - SEE INSTALL.TXT"; sleep 6
 else prog "100 DONE - RESTARTING CIC"; sleep 4; fi
 flush
 R=
 for H in /tmp/aav_dspload /tmp/aap_dspload /mnt/hbdebug/cpl/dspload /mnt/hbdebug/aap/dspload; do
  [ -x "$H" ] && { R=$H; break; }
 done
 [ -n "$R" ] && "$R" sysreboot || echo "NO_REBOOT_HELPER (restart the CIC yourself)"
else
 echo "UP_TO_DATE_NO_REBOOT"
 if [ -n "$FAILED" ]; then prog "ERR FAILED:$FAILED - SEE INSTALL.TXT"
 else prog "100 ALREADY UP TO DATE"; fi
fi
flush
exit 0
