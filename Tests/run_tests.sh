#!/bin/bash
# Builds and runs every test. Results go to ~/Library/Caches/VoculatorBuild/tests, never into the project. Takes a few minutes.
#   Tests/run_tests.sh            everything
#   Tests/run_tests.sh quick      only the tests that need no JUCE
cd "$(dirname "$0")/.." || exit 1
W=~/Library/Caches/VoculatorBuild; O=$W/tests; mkdir -p "$O"; rm -f "$O"/*.txt "$O"/*.log; bad=0
F="-std=c++20 -O3 -ISource -isystem ThirdParty"
A="The old house stood quietly at the edge of town. Nobody had opened that door in seventeen years. She stopped, listened, and stepped inside."
B="The quick brown fox jumps over the lazy dog. She sells sea shells by the sea shore, and Peter picked a peck of pickled peppers. How long would it take to walk all the way home?"
C="We packed the kit at six, walked past the chapel, and stopped for tea. Is that the key? Yes, put it back on the hook. Thick fog sat across the fields until half past ten."
V="speech hurried other moira"        # four recordings, three voices; "other" and "moira" were never used while tuning Any noise
make() { [ -f "$O/$1_$r.wav" ] || say -v "$2" $4 -o "$O/$1_$r.wav" --file-format=WAVE --data-format=LEF32@$r "$3"; }
for r in 44100 48000 96000; do make speech Daniel "$A"; make hurried Daniel "$B"; make other Samantha "$C"; make moira Moira "$C" "-r 210"; done
for t in fx_test tone_test voice_test voice_bench whisper_test clean_test click_test voice_check_test; do
  X=""; case $t in clean_test|click_test|voice_check_test) mkdir -p "$O/rn"; for f in ThirdParty/rnnoise/*.c; do cc -O3 -w -IThirdParty/rnnoise -include ThirdParty/rnnoise/names.h -c "$f" -o "$O/rn/$(basename "$f" .c).o" || exit 1; done; X="$O/rn/*.o";; esac
  c++ $F Tests/$t.cpp $X -o "$O/$t" || { echo "$t does not build"; exit 1; } done
for r in 44100 48000 96000; do
  "$O/fx_test" $r > "$O/fx_$r.txt" & "$O/tone_test" $r > "$O/tone_$r.txt" &
done; wait
for r in 44100 48000 96000; do for v in $V; do "$O/clean_test" $r "$O/${v}_$r.wav" > "$O/clean_${v}_$r.txt" & done; done; wait
for r in 44100 48000 96000; do W4=""; for v in $V; do W4="$W4 $O/${v}_$r.wav"; done; for t in click whisper voice_check; do "$O/${t}_test" $r $W4 > "$O/${t}_$r.txt" & done; done; wait
for r in 44100 48000 96000; do for p in track engines tune layers vocoder; do "$O/voice_test" $r $p > "$O/voice_${p}_$r.txt" & done; done; wait
"$O/voice_bench" 48000 > "$O/voice_bench.txt"
if [ "$1" != quick ]; then
  C=$(command -v cmake || ls $W/cmake-*/CMake.app/Contents/bin/cmake | head -1)
  "$C" -S . -B $W/build-tests -DCMAKE_OSX_ARCHITECTURES=arm64 -DVOCULATOR_TESTS=ON > "$O/build.log" 2>&1 && "$C" --build $W/build-tests --target VoculatorTests VoculatorHostTest -j 8 >> "$O/build.log" 2>&1 || { echo "VoculatorTests does not build, see $O/build.log"; exit 1; }
  T=$W/build-tests/VoculatorTests_artefacts/Release/VoculatorTests; cd "$O" || exit 1
  for m in audio structure midi mouse keeping; do "$T" $m > plugin_$m.txt 2>&1 & done; wait
  for r in 44100 48000 96000; do "$T" characters speech_$r.wav > plugin_characters_$r.txt 2>&1 & done; "$T" shots shots > plugin_shots.txt 2>&1 & wait
fi
if [ "$1" != quick ]; then   # the built plug-in inside a real host, and the two public checkers when they are in the cache
  P=$W/build/Voculator_artefacts/Release/VST3/VOCULATOR.vst3; X=$W/tools
  if [ -d "$P" ]; then
    "$W/build-tests/VoculatorHostTest_artefacts/Release/VoculatorHostTest" "$P" > "$O/host.txt" 2>&1 &
    PV=$X/build-pluginval/pluginval_artefacts/Release/pluginval.app/Contents/MacOS/pluginval; VA=$X/build-sdk/bin/Release/validator
    [ -x "$VA" ] && { "$VA" -e "$P" > "$O/validator.log" 2>&1; } &
    [ -x "$PV" ] && { "$PV" --strictness-level 10 --validate "$P" --sample-rates 44100,48000,96000 --block-sizes 1,64,441,1024 --timeout-ms 200000 > "$O/pluginval.log" 2>&1; } &
    wait; [ -f "$O/validator.log" ] && grep Result "$O/validator.log"; [ -f "$O/pluginval.log" ] && tail -1 "$O/pluginval.log"
  else echo "The plug-in is not built, so the host tests did not run. Build it with ./build_mac.sh --no-install"; fi
fi
# Weaknesses described in README.md: the file, then the exact check. Any other failure is news.
known() { case "$1|$2" in
  "clean_hurried_96000.txt|changing noise 10 dB under speech, RNNoise"*) ;;
  clean_moira_44100.txt"|steady noise 10 dB"*|clean_moira_48000.txt"|steady noise 10 dB"*|clean_other_*"|steady noise "?"0 dB under speech, nothing learned"*) ;;
  click_*"|clicks under words: share caught (6 dB closer"*|click_*"|clicks under words: sample by sample"*) ;;
  plugin_structure.txt"|and all of them together wait less than 200 ms"*) ;;
  voice_check_*"|found: Harsh"*|voice_check_*"|found: Mud"*) ;;
  *) return 1;; esac; }
cd "$O"; for f in *.txt; do n=$(tail -1 "$f"); [ "$n" = "0 problems" ] && { echo "ok    $f"; continue; }; new=0; [ "$(grep -c '^FAIL' "$f")" = 0 ] && new=1
  while read -r line; do c=${line#FAIL }; if known "$f" "$c"; then echo "KNOWN $f: $c"; else echo "LOOK  $f: $c"; new=1; fi; done < <(grep '^FAIL' "$f"); [ $new = 1 ] && { bad=1; echo "LOOK  $f: $n"; }; done; exit $bad
