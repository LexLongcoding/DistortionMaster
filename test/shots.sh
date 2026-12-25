#!/bin/sh
# Pictures of the panel in every state: test/shots.sh output-folder [width]. Needs xvfb, and a finished "make".
cd "$(dirname "$0")/.." && mkdir -p "$1" && W=${2:-580}
g++ -std=gnu++17 -O2 -w -DDGL_OPENGL -DHAVE_OPENGL -DDGL_USE_FILE_BROWSER -Idpf/dgl -Idpf/distrho -o /tmp/shots-bin test/shots.cpp dpf/build/libdgl-opengl.a -lGL -lX11 -lXext -lXrandr -lXcursor -ldl -lpthread || exit 1
xvfb-run -a -s "-screen 0 1920x1400x24" /tmp/shots-bin "$1" "$W"
