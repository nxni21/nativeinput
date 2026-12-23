#!/bin/bash
set -eu
cd "$(dirname "$0")"
inc="$HOME/.local/share/PengVIn/current/source/crates/pengvin-mod/include"
out=../../jf-touch
mkdir -p "$out"
rustc +stable --edition 2024 -O --crate-type staticlib -C panic=abort -C relocation-model=pic lib.rs -o libport.a
flags=($(pkg-config --cflags --libs cairo) -I"$inc" bridge.S libport.a -Wl,--exclude-libs,ALL,-z,defs -lm -ldl -pthread)
gcc verify.c "${flags[@]}" -o verify
gcc -Wall -Werror -fPIC -shared -O2 input.c "${flags[@]}" -o "$out/libjf.so"
gcc -I"$inc" test.c -ldl -o test
gcc -I"$inc" test_panel.c "${flags[@]}" -o panel
tmp=$(mktemp -d)
mkdir -p "$tmp/.config/PengVIn/native-input"
cp ../keys.txt "$tmp/.config/PengVIn/native-input/jf-touch.txt"
HOME="$tmp" ./test "$out/libjf.so"
HOME="$tmp" ./panel
cmp ../keys.txt "$tmp/.config/PengVIn/native-input/jf-touch.txt"
rustc +stable --edition 2024 --test lib.rs -o tests
./tests
if [[ $# -gt 0 ]]; then ./verify "$1"; fi
