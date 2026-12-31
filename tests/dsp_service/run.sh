#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
app=../../ultima_u2/src/application
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Isolate local firmware includes from the board SDK.
mkdir "$tmp/processing"
cp "$app"/{module.h,preset_io.h,tasks/dsp_service_task.{h,cc}} "$tmp/"
cp "$app"/processing/{abstractstage.h,audio_process.h,param_descriptor.h,compressorstage.h,envelope.h,amp_imp.{h,cc},flangerstage.{h,cc},powerampstage.{h,cc}} "$tmp/processing/"
mkdir "$tmp/vdt"
touch "$tmp/vdt/vdt.h"
cp "$app"/{preset.h,module.cc,configs/cabsim_config.{h,cc}} "$tmp/"
cp "$app"/processing/{abstractstage.cc,compressorstage.cc,firstorderfilters.h,phaserstage.{h,cc},gatestage.{h,cc},metronome.{h,cc}} "$tmp/processing/"
mkdir -p "$tmp/tasks" "$tmp/configs"
touch "$tmp"/{init.h,format.h,arm_math.h,gui.h,distor.h}
cp "$app"/{u2_system.h,u2_system.cc,parameters.cc,preset_v1.h,preset_v1.cc,preset_io.cc,filt.h,footswitch.h,footswitch.cc,preset_bytes.h} "$tmp/"
cp "$app"/processing/{tone_stages,output_stages,volumestage,effects}.{cc,h} "$tmp/processing/"
ln -s ../cabsim_config.h "$tmp/configs/cabsim_config.h"
ln -s ../dsp_service_task.h "$tmp/tasks/dsp_service_task.h"
g++ -std=c++20 -g -no-pie -fsanitize=address,undefined -I. -I"$tmp" -include ../board.h -idirafter "$app" test.cc -o "$tmp/test"
"$tmp/test"
