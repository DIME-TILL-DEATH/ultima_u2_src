#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/../.."
src=$PWD/ultima_u2/src
app=$src/application
test=$PWD/tests/usb
fat=$PWD/SDK_embedded/libs/fatfs/source
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
flags=(-I. -I"$test/mock" -I"$fat" -I"$src/include" -I"$src/libusb" -I"$app" -DCFG_TUSB_OS=OPT_OS_NONE -g -fsanitize=address,undefined -no-pie -fno-sanitize-recover=all)
cc "${flags[@]}" "$test/test_descriptors.c" "$app/usb/descriptors.c" -o descriptors
./descriptors
g++ -std=c++17 "${flags[@]}" "$test/link.cc" -o link
./link
g++ -std=c++17 "${flags[@]}" "$test/callbacks.cc" "$app/usb/usb_audio.cc" "$app/usb/serial.cc" -o callbacks
./callbacks
sed '/#include "FreeRTOS.h"/d;/#include "semphr.h"/d;s/^#define FF_FS_REENTRANT.*/#define FF_FS_REENTRANT 0/;s/^   void\* malloc(size_t size) ;/#include <stdlib.h>/;/^   void  free(void/d' "$src/include/ffconf.h" >ffconf.h
cc "${flags[@]}" -c "$fat"/{ff,ffunicode,diskio}.c
g++ -std=c++17 "${flags[@]}" "$test/storage.cc" "$app/fs_browser.cc" "$app/libqflash/storage_qspi.cc" "$app/usb/usb_storage.cc" *.o -o storage
./storage
