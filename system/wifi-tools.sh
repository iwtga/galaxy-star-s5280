# Runs inside the build container: static libnl, then wpa_supplicant for WPA2-PSK.
set -e; T=arm-linux-gnueabi; F="-Os -march=armv7-a -mthumb -ffunction-sections -fdata-sections"
[ -f /w/nl/lib/libnl-genl-3.a ] || { mkdir -p /w/nlb; cd /w/nlb; /w/libnl-3.2.25/configure -q --host=$T --prefix=/w/nl --disable-shared --enable-static --disable-cli --disable-pthreads CFLAGS="$F" >c.log 2>&1 || { tail -5 c.log; exit 1; }; make -j6 >m.log 2>&1 && make install >>m.log 2>&1 || { grep -iE 'error' m.log | head; exit 1; }; }
cd /w/wpa_supplicant-2.11/wpa_supplicant
cat > .config <<C
CONFIG_DRIVER_NL80211=y
CONFIG_LIBNL32=y
CONFIG_CTRL_IFACE=y
CONFIG_BACKEND=file
CONFIG_TLS=internal
CONFIG_INTERNAL_LIBTOMMATH=y
CONFIG_NO_RANDOM_POOL=y
CFLAGS += -DNLA_S8=NLA_U8 "-Dnla_get_s8=(int8_t)nla_get_u8" $F -I/w/nl/include/libnl3
LIBS += -L/w/nl/lib
LDFLAGS += -static -Wl,--gc-sections
LIBS += -lm -lpthread
C
make -j6 CC=$T-gcc PKG_CONFIG=false wpa_supplicant wpa_cli wpa_passphrase >/w/wpa.log 2>&1 || { grep -E 'rror|undefined' /w/wpa.log | head -20; exit 1; }
mkdir -p /w/wifi-bin; for b in wpa_supplicant wpa_cli wpa_passphrase; do $T-strip -o /w/wifi-bin/$b $b; done
