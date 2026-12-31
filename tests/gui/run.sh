#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
app=$(realpath ../../ultima_u2/src/application)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -r ../board.h ../memory_disk.h *.h run.cc processing tasks "$tmp/"
cd "$tmp"
mkdir configs
touch format.h
cp "$app"/{u2_system.cc,preset_v1.cc,preset_v1.h} .
cp "$app"/tasks/dsp_service_task.{h,cc} tasks/
cp "$app"/processing/volumestage.cc processing/
cp "$app"/{gui.cc,gui.h,footswitch.h,module.cc,module.h,preset.h,preset_io.h,u2_system.h} .
cp "$app"/processing/{audio_process.h,param_descriptor.h} processing/
cp "$app"/configs/cabsim_config.*[ch] configs/
for name in flanger phaser poweramp gate compressor; do
 sed -n '/^class .*Stage/ {s/:.*//;p;};/enum Parameters/,/};/p' "$app"/processing/${name}stage.h |sed '1a{ public:' >processing/${name}stage.h
 sed -i '1i#pragma once' processing/${name}stage.h
 echo '};' >> processing/${name}stage.h
done
sed -i 's/Stage *$/Stage : public AbstractStage/' processing/{poweramp,flanger,phaser,gate,compressor}stage.h
echo "extern CompressorStage compr;" >> processing/compressorstage.h
cp "$app"/{parameters.cc,preset_io.cc} .; cp "$app"/processing/tone_stages.h processing/
cp "$app"/preset_bytes.h .; cp "$app"/processing/{effects,output_stages,volumestage}.h processing/
cp "$app"/footswitch.cc .
g++ -std=c++20 -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I. -I"$app" -include board.h run.cc -o run
./run
