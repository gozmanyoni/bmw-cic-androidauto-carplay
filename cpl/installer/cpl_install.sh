# CPPlugin (CarPlay) installer, sourced by the stick's copie_scr.sh. It shares that script's shell: $USB, $PLUG,
# $V (dspload, for byte compares and the DSP image), inst (copy if different, verify, atomic rename), flush and
# CHANGED (1 when anything was installed; copie_scr.sh then reboots once). An error stops the rest of this part
# (CPL_INSTALL_STOPPED, CPL_FAILED=1). prog "<pct> <text>" reports each step (copie_scr.sh's: the install menu's bar).
#
#   HDD   /mnt/hbdebug/cpl         : auxsrc, libcicplay.so, CPPlugin.xml, phone.png (phone_own.png: the user's, from CPLSET/phone.png), mfi/certificate.p7b + identity.pk8 (from the stick's MFI/)
#   HDD   /mnt/hbdebug/cpl/icons   : OEM exit icon PNGs + optional label.txt (from the stick's ICONS/, if present)
#   HDD   /mnt/hbdebug/cpl         : cicaalive, dspload, h264blob.bin and dvd_dm642_cpl.bin (cpl_dsp below)
#   flash Plugins/CPL              : CPPlugin.so .manifest
#   alt   /mnt/hbuser/*/ro/Plugins/CPL (if present): CPPlugin.manifest
#   logs  /mnt/hbdebug/cpl/logs/*  -> stick CPLOGS/<n>/ (then deleted from the CIC), with sloginfo and a
#         copy of /mnt/hbdebug/core (cpl_logs below)
#   HDD   /mnt/hbdebug/cpl/<switch> : the files of $USB/CPLSET/ named in CPL_SWITCHES (below), as the stick says:
#         one that is not on the stick is removed. Files not in the list (switch files no code reads any more) are
#         never touched. When the CIC's persistency directory has no 00170001.swt (SVS FSC marker), nosvs.on is
#         the installer's, whatever the stick has: it holds the path of the first file in that directory, which
#         auxsrc nosvs points the speech check at (empty when there is none: auxsrc's own default).
#         What the user chooses in the car (CPL_MENU) is only taken from the stick at the first install.
# The AirPlay/lockdown state in /mnt/hbdebug/cpl/state is never touched.

# What the user chooses on the CIC's Settings pages: the stick's are only the choice a first install begins with, and
# after that the car's own stay, whatever the stick has. settings.txt: src/common/cpl_settings_text.h.
CPL_MENU="settings.txt logs.on autostart.off"
# One file each before settings.txt: never touched, CarPlay takes them over into settings.txt itself. (The CPLSET of an
# older stick, its switches.list too, may still have them.)
CPL_MENU_OLD="maxfps.txt drive.txt charge.txt offdelay.txt popups.on name.txt"
# Switch files the stick sets. buttons.txt (button remappings) is only ever set from the stick, never removed.
CPL_SET_ONLY="buttons.txt"
# field50.on: the measurement mode (cpl_paths.h CPL_FIELD50_ON), in the list so that a stick without it takes it off.
# tvofree.on: an experiment with the measuring DSP blob (cpl_paths.h CPL_TVOFREE_ON), likewise.
# l1scale.on, res.txt: experiments, the stretch and the size offered to the phone (cpl_paths.h CPL_L1SCALE_ON,
# CPL_RES_TXT), likewise: without them the full-size picture as ever.
# usbfast.off: a stopped USB controller is not got going within the session (cpl_paths.h CPL_USBFAST_OFF), likewise.
# usbsmall.off: USB IN transfers of 16384 bytes as before, not 2048 (cpl_paths.h CPL_USBSMALL_OFF), likewise.
# usbpci.off: the USB controller's PCI settings are the CIC's in every session (cpl_paths.h CPL_USBPCI_OFF), likewise.
# usbpci.txt: "stock" or "test", the same for every session instead of in turns (cpl_paths.h CPL_USBPCI_TXT).
CPL_SWITCHES="nosvs.on field50.on tvofree.on l1scale.on res.txt usbfast.off usbsmall.off usbpci.off usbpci.txt"
[ -f "$USB/CPLSET/switches.list" ] && CPL_SWITCHES="$CPL_SWITCHES $(cat "$USB/CPLSET/switches.list")"

# Before libcicplay.so goes in, which marks that this is no first install any more.
cpl_first_settings() {
    if [ -f "$CDIR/libcicplay.so" ]; then
        echo "SETTINGS_KEPT (the car's own)"
        return 0
    fi
    for N in $CPL_MENU; do
        [ -f "$USB/CPLSET/$N" ] && [ ! -f "$CDIR/$N" ] || continue
        inst "$USB/CPLSET/$N" "$CDIR/$N" 644 && echo "SETTING_FIRST $N" || echo "SWITCH_FAILED $N"
    done
}

# The icon of the Phones page. The user's own, CPLSET/phone.png, is a file of its own on the CIC (phone_own.png), used
# instead of CPL/phone.png: it stays when a later stick has none. CPLSET/phone.default takes it away again. Here only what
# is clearly no icon is refused, and the one on the CIC kept; libcicplay checks the picture itself before using it.
cpl_own_icon() {
    SRC="$USB/CPLSET/phone.png"
    OWN="$CDIR/phone_own.png"
    if [ -f "$USB/CPLSET/phone.default" ]; then
        [ ! -f "$SRC" ] || echo "PHONE_ICON_IGNORED (phone.default is on the stick too)"
        [ -f "$OWN" ] || return 0
        rm -f "$OWN" && echo "PHONE_ICON_DEFAULT (own icon removed)" && CHANGED=1
        return 0
    fi
    if [ ! -f "$SRC" ]; then
        [ ! -f "$OWN" ] || echo "PHONE_ICON_KEPT (the user's own)"
        return 0
    fi
    HEAD=
    read -r HEAD <"$SRC" || :
    set -- $(ls -l "$SRC" 2>/dev/null)
    case "$HEAD" in
    ?PNG* | ??PNG*) [ "${5:-0}" -lt 32768 ] && {
        inst "$SRC" "$OWN" 644 && echo "PHONE_ICON_SET" || echo "PHONE_ICON_FAILED"
        return 0
    } ;;
    esac
    echo "PHONE_ICON_BAD (CPLSET/phone.png is not a PNG under 32 KB: not installed)"
}

cpl_switches() {
    AUTO_NOSVS=0
    PDIR=
    if [ -d /mnt/persistency ]; then
        PDIR=/mnt/persistency
    elif [ -d /mnt/HBpersistence ]; then
        PDIR=/mnt/HBpersistence
    fi
    if [ -n "$PDIR" ]; then
        if [ -f "$PDIR/00170001.swt" ]; then
            echo "SVS_FSC_PRESENT $PDIR/00170001.swt"
        else
            echo "SVS_FSC_MISSING (no $PDIR/00170001.swt)"
            AUTO_NOSVS=1
        fi
    else
        echo "SVS_FSC_DIR_MISSING"
    fi
    for N in $CPL_SET_ONLY; do
        [ -f "$USB/CPLSET/$N" ] || continue
        inst "$USB/CPLSET/$N" "$CDIR/$N" 644 && echo "SWITCH_SET $N"
    done
    for N in $CPL_SWITCHES; do
        case "$N" in */* | .* | -*)
            echo "SWITCH_REFUSED $N"
            continue
            ;;
        esac
        case " $CPL_MENU $CPL_MENU_OLD " in *" $N "*) continue ;; esac
        if [ "$N" = nosvs.on ] && [ "$AUTO_NOSVS" = 1 ]; then
            continue
        elif [ -f "$USB/CPLSET/$N" ]; then
            inst "$USB/CPLSET/$N" "$CDIR/$N" 644 || echo "SWITCH_FAILED $N"
            echo "SWITCH_SET $N"
        elif [ -f "$CDIR/$N" ]; then
            rm -f "$CDIR/$N" && echo "SWITCH_REMOVED $N (not on stick)"
        fi
    done
    if [ "$AUTO_NOSVS" = 1 ]; then
        # the first file in the directory (auxsrc takes a path of up to 63 bytes)
        SVS_FILE=
        for F in "$PDIR"/*; do
            if [ -f "$F" ] && [ ${#F} -le 63 ]; then
                SVS_FILE=$F
                break
            fi
        done
        [ -n "$SVS_FILE" ] || echo "SVS_FSC_NO_FILE (no file in $PDIR for nosvs.on)"
        OLD=
        [ -f "$CDIR/nosvs.on" ] && { read -r OLD <"$CDIR/nosvs.on" || :; }
        if [ -f "$CDIR/nosvs.on" ] && [ "$OLD" = "$SVS_FILE" ]; then
            echo "SWITCH_KEEP nosvs.on $SVS_FILE (no 00170001.swt)"
        elif echo "$SVS_FILE" >"$CDIR/nosvs.on" && chmod 644 "$CDIR/nosvs.on"; then
            echo "SWITCH_AUTO nosvs.on $SVS_FILE (no 00170001.swt)"
            CHANGED=1
        else
            echo "SWITCH_FAILED nosvs.on (auto, no 00170001.swt)"
        fi
    fi
}

# CarPlay's DSP pieces, in $CDIR. The blob first: dspload patch puts $CDIR/h264blob.bin into the image, so a
# changed blob gives a new image (and the one reboot). The stick decides: CPL/h264blob*.bin checked, then
# installed; not on the stick (or bad) -> the CIC's copy is removed. One blob per DSP image: 2363004 (C1A)
# is linked elsewhere and is a file of its own (h264blob.bin is for 2356132-20100420, C13), as are 2362340 (CIC
# 1023C's DSP 4.01), 2362232 (CIC 1023B's DSP 3.92) and 2026684 (CIC 0947B's DSP of Sep 4 2009). A blob dspload refuses
# for this image (rc 6) is removed and the image built without it (no CarPlay picture).
# The image is always rebuilt from the car's own copy and installed only if different.
cpl_dsp() {
    inst "$CPAY/cicaalive" "$CDIR/cicaalive" 755 || return 1
    inst "$CPAY/dspload" "$CDIR/dspload" 755 || return 1
    BLOB="$CDIR/h264blob.bin"
    SB="$CPAY/h264blob.bin"
    "$V" image 2363004 && SB="$CPAY/h264blob_2363004.bin"
    "$V" image 2362340 && SB="$CPAY/h264blob_2362340.bin"
    "$V" image 2362232 && SB="$CPAY/h264blob_2362232.bin"
    "$V" image 2026684 && SB="$CPAY/h264blob_2026684.bin"
    echo "DSP_BLOB_FILE $SB"
    if [ -f "$SB" ]; then
        if "$V" blob "$SB"; then
            inst "$SB" "$BLOB" 644 || rm -f "$BLOB"
        else
            echo "DSP_BLOB_BAD_ON_STICK (not installed)"
            rm -f "$BLOB"
        fi
    elif [ -f "$BLOB" ]; then
        rm -f "$BLOB" && echo "DSP_BLOB_REMOVED (not on the stick)"
    fi
    "$V" patch /tmp/cpl_dsp.bin
    RC=$?
    if [ "$RC" = 6 ]; then
        echo "DSP_BLOB_REJECTED (see the lines above): removed, image built without it"
        rm -f "$BLOB"
        "$V" patch /tmp/cpl_dsp.bin
        RC=$?
    fi
    [ "$RC" = 0 ] || {
        echo "DSP_PATCH_FAILED_UNKNOWN_DSP_IMAGE rc=$RC"
        rm -f /tmp/cpl_dsp.bin
        return 1
    }
    inst /tmp/cpl_dsp.bin "$CDIR/dvd_dm642_cpl.bin" 644 || {
        rm -f /tmp/cpl_dsp.bin
        return 1
    }
    rm -f /tmp/cpl_dsp.bin
}

# OEM exit icons (optional, from the stick's ICONS/: *.png + optional label.txt).
# Without ICONS/ on the stick the CIC's installed icons are left untouched; when ICONS/ is
# present on the stick its PNGs replace the CIC's copy (stale PNGs removed) and label.txt
# is installed if present (or removed if absent).
cpl_icons() {
    IDIR="$USB/ICONS"
    [ -d "$IDIR" ] || return 0
    for F in "$CDIR/icons"/*.png "$CDIR/icons"/*.PNG; do
        [ -f "$F" ] || continue
        N=${F##*/}
        if [ ! -f "$IDIR/$N" ]; then
            rm -f "$F" && echo "ICON_REMOVED $N"
        fi
    done
    for F in "$IDIR"/*.png "$IDIR"/*.PNG; do
        [ -f "$F" ] || continue
        N=${F##*/}
        case "$N" in .* | */*) continue ;; esac
        inst "$F" "$CDIR/icons/$N" 644 && echo "ICON_SET $N" || echo "ICON_FAILED $N"
    done
    if [ -f "$IDIR/label.txt" ]; then
        inst "$IDIR/label.txt" "$CDIR/icons/label.txt" 644 && echo "ICON_LABEL_SET" || echo "ICON_LABEL_FAILED"
    elif [ -f "$CDIR/icons/label.txt" ]; then
        rm -f "$CDIR/icons/label.txt" && echo "ICON_LABEL_REMOVED"
    fi
}

cpl_install() {
    CPAY="$USB/CPL"
    CDIR=/mnt/hbdebug/cpl
    CTARGET="$PLUG/CPL"
    [ -d "$CPAY" ] || {
        echo "CPL_NO_PAYLOAD"
        return 0
    }

    prog "5 SAVING LOGS"
    if [ -n "$CPL_SKIP_LOGS" ]; then
        echo "LOGS_SKIPPED (the install menu copied them)"
    else
        cpl_logs
    fi
    cpl_devg

    # One level at a time: the CIC's mkdir -p walks up to /mnt, which fails there.
    for D in "$CDIR" "$CDIR/mfi" "$CDIR/icons" "$CDIR/fw"; do
        [ -d "$D" ] || mkdir "$D" || {
            echo "CPL_NO_HDD_DIR $D"
            return 1
        }
    done
    prog "15 PATCHING DSP"
    cpl_dsp || return 1
    prog "50 COPYING FILES"
    cpl_first_settings
    inst "$CPAY/libcicplay.so" "$CDIR/libcicplay.so" 644 || return 1
    inst "$CPAY/CPPlugin.xml" "$CDIR/CPPlugin.xml" 644 || return 1
    inst "$CPAY/auxsrc" "$CDIR/auxsrc" 755 || return 1
    # The icon of the Phones page: without it the rows have only their text.
    [ ! -f "$CPAY/phone.png" ] || inst "$CPAY/phone.png" "$CDIR/phone.png" 644 || echo "PHONE_ICON_FAILED"
    # The MFi identity, from the stick's MFI/: certificate.p7b and identity.pk8 (the key, PKCS#8 DER).
    MFI="$USB/MFI"
    if [ -f "$MFI/certificate.p7b" ] && [ -f "$MFI/identity.pk8" ]; then
        # umask 077: the private key is never world-readable, not even as the .new copy before chmod.
        OLDMASK=$(umask)
        umask 077
        inst "$MFI/certificate.p7b" "$CDIR/mfi/certificate.p7b" 600 || { umask "$OLDMASK"; return 1; }
        inst "$MFI/identity.pk8" "$CDIR/mfi/identity.pk8" 600 || { umask "$OLDMASK"; return 1; }
        umask "$OLDMASK"
    elif [ ! -f "$CDIR/mfi/identity.pk8" ]; then
        echo "WARNING no MFI/ on the stick and none installed: CarPlay will not connect"
    fi

    if [ -d "$CPAY/fw" ]; then
        for F in "$CPAY"/fw/*.bin; do
            [ -f "$F" ] || continue
            inst "$F" "$CDIR/fw/${F##*/}" 644 || return 1
        done
    fi
    prog "70 SETTINGS"
    cpl_icons
    cpl_own_icon
    cpl_switches
    prog "80 INSTALLING PLUGIN"
    CCHG=0
    for S in so manifest; do "$V" verify "$CTARGET/CPPlugin.$S" "$CPAY/CPPlugin.$S" || CCHG=1; done
    [ -f "$CTARGET/CPPlugin.xml" ] && CCHG=1
    if [ "$CCHG" = 1 ]; then
        flush
        mount -uw /mnt/EFS_RO || mount -u -w /dev/fs0p3 /mnt/EFS_RO || {
            echo CPL_REMOUNT_RW_FAIL_NO_CHANGE
            return 1
        }
        COK=1
        CGONE=
        # One level at a time: the CIC's mkdir -p walks up to /mnt, which fails there.
        [ -d "$PLUG" ] || mkdir "$PLUG" || COK=0
        [ "$COK" = 1 ] && { [ -d "$CTARGET" ] || mkdir "$CTARGET" || COK=0; }
        rm -f "$CTARGET"/.CPPlugin.*.new
        if [ -f "$CTARGET/CPPlugin.xml" ]; then
            rm -f "$CTARGET/CPPlugin.xml" && echo "CPL_FLASH_XML_REMOVED"
        fi
        for S in so manifest; do
            [ "$COK" = 1 ] || break
            "$V" verify "$CTARGET/CPPlugin.$S" "$CPAY/CPPlugin.$S" && continue
            if cp "$CPAY/CPPlugin.$S" "$CTARGET/.CPPlugin.$S.new" && "$V" verify "$CTARGET/.CPPlugin.$S.new" "$CPAY/CPPlugin.$S"; then
                chmod 555 "$CTARGET/.CPPlugin.$S.new"
                mv -f "$CTARGET/.CPPlugin.$S.new" "$CTARGET/CPPlugin.$S" && "$V" verify "$CTARGET/CPPlugin.$S" "$CPAY/CPPlugin.$S" || COK=0
            else
                # Tight /mnt/EFS_RO NOR flash: remove the old file first so we do not need 2x live space at once,
                # unless df shows that even then the new one would not fit (no df figure: try anyway).
                rm -f "$CTARGET/.CPPlugin.$S.new"
                if [ -f "$CTARGET/CPPlugin.$S" ]; then
                    cpl_free_kb "$CTARGET"
                    cpl_size_kb "$CTARGET/CPPlugin.$S"
                    OLDKB=$SZKB
                    cpl_size_kb "$CPAY/CPPlugin.$S"
                    if [ -n "$FREEKB" ] && [ -n "$OLDKB" ] && [ -n "$SZKB" ] && [ $((FREEKB + OLDKB)) -lt "$SZKB" ]; then
                        echo "CPL_PLUGIN_NO_SPACE CPPlugin.$S (needs $SZKB KB, $FREEKB KB free + $OLDKB KB of the old file; old file kept)"
                        COK=0
                    else
                        echo "CPL_PLUGIN_LOW_SPACE_FALLBACK CPPlugin.$S"
                        rm -f "$CTARGET/CPPlugin.$S"
                        CGONE=1
                        flush
                        cp "$CPAY/CPPlugin.$S" "$CTARGET/CPPlugin.$S" && chmod 555 "$CTARGET/CPPlugin.$S" && "$V" verify "$CTARGET/CPPlugin.$S" "$CPAY/CPPlugin.$S" || COK=0
                    fi
                else
                    COK=0
                fi
            fi
        done
        rm -f "$CTARGET"/.CPPlugin.*.new
        flush
        mount -ur /mnt/EFS_RO || mount -u -r /dev/fs0p3 /mnt/EFS_RO
        flush
        if [ "$COK" != 1 ]; then
            if [ -n "$CGONE" ]; then
                echo "CPL_PLUGIN_WRITE_FAILED (plugin removed, reinstall needed)"
            else
                echo "CPL_PLUGIN_WRITE_FAILED (old files left in place)"
            fi
            ls -l "$CTARGET"
            return 1
        fi
        echo CPL_PLUGIN_INSTALLED
        CHANGED=1
    else
        echo CPL_PLUGIN_SAME
    fi

    for ALT in /mnt/hbuser/*/ro/Plugins; do
        [ -d "$ALT" ] || continue
        [ -d "$ALT/CPL" ] || mkdir "$ALT/CPL" || {
            echo "CPL_ALT_DIR_FAIL $ALT"
            continue
        }
        rm -f "$ALT/CPL/CPPlugin.xml"
        inst "$CPAY/CPPlugin.manifest" "$ALT/CPL/CPPlugin.manifest" 644
    done
    ls -l "$CTARGET" "$CDIR"
    return 0
}

# FREEKB: free KB on the file system holding $1, from df -k (the number just before the "nn%" column); empty when
# df's output is not understood.
cpl_free_kb() {
    FREEKB=
    P=
    for W in $(df -k "$1" 2>/dev/null); do
        case "$W" in
        *%) case "$P" in '' | *[!0-9]*) ;; *) FREEKB=$P ;; esac ;;
        esac
        P=$W
    done
}

# SZKB: size of the file $1 in KB, rounded up (from ls -l); empty when unknown.
cpl_size_kb() {
    SZKB=
    set -- $(ls -l "$1" 2>/dev/null)
    case "$5" in '' | *[!0-9]*) return 0 ;; esac
    SZKB=$((($5 + 1023) / 1024))
}

# Logs of the CarPlay that ran since the last install, each collection in its own folder CPLOGS/<n>/, the first
# free of 1..30. In it: the system log first (it keeps only the last minutes), a copy of BMW's crash dumps
# and reset logs (/mnt/hbdebug/core, left on the car), then the CarPlay logs, moved (deleted from the car).
# No arithmetic (the CIC has no expr): n from a fixed list.
cpl_logs() {
    [ -d "$USB/CPLOGS" ] || mkdir "$USB/CPLOGS" || {
        echo "CPL_LOGS_NO_DIR CPLOGS (logs left on the car)"
        return 0
    }
    L=
    for N in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30; do
        [ -d "$USB/CPLOGS/$N" ] && continue
        L="$USB/CPLOGS/$N"
        break
    done
    if [ -z "$L" ] || ! mkdir "$L"; then
        echo "CPL_LOGS_NO_DIR (CPLOGS holds 30 folders: copy it off the stick and delete it; logs left on the car)"
        return 0
    fi
    echo "LOGS -> CPLOGS/${L##*/}"
    sloginfo >"$L/slog.txt" 2>&1 && echo "LOG_SLOG" || echo "LOG_SLOG_FAILED"
    if [ -d /mnt/hbdebug/core ] && mkdir "$L/core"; then
        ls -l /mnt/hbdebug/core >"$L/core/ls.txt" 2>&1
        for F in /mnt/hbdebug/core/*; do
            [ -f "$F" ] || continue
            cp "$F" "$L/core/" && echo "LOG_CORE_COPIED ${F##*/}" || echo "LOG_CORE_COPY_FAILED ${F##*/}"
        done
    fi
    for F in "$CDIR"/logs/*; do
        [ -f "$F" ] || continue
        B=${F##*/}
        cp "$F" "$L/$B" && rm -f "$F" && echo "LOG_COPIED cpl/$B" || echo "LOG_COPY_FAILED cpl/$B"
    done
    flush
}

# With l1scale.on on the stick only: BMW's Carmine driver, once, to look up how it starts the capture (README). BMW's
# file: for the stick's owner, not to be published. Read only on the car; a failure changes nothing else.
cpl_devg() {
    G=/lib/dll/devg-carmine.so
    [ -f "$USB/CPLSET/l1scale.on" ] && [ -f "$G" ] && [ ! -f "$USB/CPLOGS/devg-carmine.so" ] || return 0
    [ -d "$USB/CPLOGS" ] || mkdir "$USB/CPLOGS" || return 0
    if cp "$G" "$USB/CPLOGS/devg.new" && "$V" verify "$USB/CPLOGS/devg.new" "$G" &&
        mv -f "$USB/CPLOGS/devg.new" "$USB/CPLOGS/devg-carmine.so"; then
        echo "DEVG_COPIED"
    else
        rm -f "$USB/CPLOGS/devg.new"
        echo "DEVG_COPY_FAILED"
    fi
    flush
    return 0
}

# What the head unit has room for (free flash and HDD, RAM, CPU, running
# processes, network and USB drivers): read-only commands, output to the
# stick's CICINFO.TXT only. A command missing on this CIC just logs an error.
cpl_info() {
    I="$USB/CICINFO.TXT"
    {
        echo "== uname"
        uname -a
        echo "== df"
        df -k
        echo "== pidin info"
        pidin info
        echo "== pidin mem (HmiMain)"
        pidin -p HmiMain mem
        echo "== pidin"
        pidin -f nab
        echo "== ifconfig"
        ifconfig -a | while IFS= read -r L || [ -n "$L" ]; do
            case "$L" in
            *"address: "*) echo "${L%%address: *}address: -" ;;
            *) echo "$L" ;;
            esac
        done
        echo "== /proc/boot"
        ls -l /proc/boot
        for D in /lib/dll /usr/lib/dll /mnt/EFS_RO/lib/dll /mnt/EFS_RO/usr/lib/dll; do
            [ -d "$D" ] && {
                echo "== $D"
                ls -l "$D"
            }
        done
        echo "== plugins"
        ls -lR "$PLUG"
        echo "== hbdebug"
        ls -l /mnt/hbdebug /mnt/hbdebug/aap /mnt/hbdebug/cpl
        echo "== eeprom"
        ls -l /dev/eeprom/Coding /dev/eeprom/Coding/Cod_Master /dev/eeprom/Coding/Cod_Backup /dev/eeprom/Logistic_L6
    } >"$I" 2>&1
    echo "CICINFO_WRITTEN"
}

cpl_install || {
    echo "CPL_INSTALL_STOPPED (what was installed before the error stays; CarPlay may not work)"
    CPL_FAILED=1
}
prog "95 READING CIC INFO"
cpl_info
flush
