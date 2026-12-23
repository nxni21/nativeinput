gcc -I"$HOME/.local/share/PengVIn/current/source/crates/pengvin-mod/include" preview.c bridge.S libport.a -lm -ldl -pthread $(pkg-config --libs --cflags cairo) -o preview && ./preview
