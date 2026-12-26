# VOCULATOR

A voice suite for Cubase: voice-over first, singing second. VST3 for Mac (Apple Silicon and Intel) and 64-bit Windows 10 or later, mono or stereo. Free software under the AGPLv3.

Source: https://github.com/kingmike1975-cell/voculator

- **Install on Windows:** see `INSTALL.txt`.
- **Build on a Mac:** `./build_mac.sh` builds and installs to `~/Library/Audio/Plug-Ins/VST3`. Add `--no-install` while Cubase is running. It needs Xcode or its command line tools.
- **Build on Windows:** `build_windows.bat`, with Visual Studio 2022. GitHub also builds and tests it on every push, see `.github/workflows/windows.yml`. The finished plug-in is the `VOCULATOR-windows-x64` download on the run's page.
- **Tests:** `Tests/run_tests.sh` on a Mac builds and runs all of them. `Tests/run_tests.ps1` runs the ones that need no recorded speech on Windows.

The first build downloads JUCE.

**Everything here was checked by measurement. Nothing has been judged by ear yet.**

## The five sections, in signal order

| Section | What is in it |
|---|---|
| Clean | Clipping, mouth clicks, hum, pops, Any noise (RNNoise), Hiss (learned or not), room echo, breaths, sharp S, gate, level rider |
| Tone | EQ with 16 bands, close bass, compressor, density, three bands, exciter, warmth |
| Voice | Autotune, pitch, body size, growl, whisper, three layers, vocoder with one oscillator and an optional second |
| Effects | Eight slots in any order, 45 effects: echoes, filters, spaces, movement, drive, machines (talk box, stutter, tape stop, freeze, grain cloud, dropouts) and placement (near to far, around the head) |
| Finish | Limiter, loudness meter, delivery targets and check |

A new plug-in changes nothing and adds no delay. Each section and each effect has its own switch and mix. Every delay is reported to Cubase and the dry sound waits for it.

**Ask**, the third tab, listens. *My voice* takes ten seconds of someone speaking and reports noise, hum, pops, sharp S, room echo, mouth clicks, mud, harshness and level, each in a plain sentence with a gentle setting. *The mix* looks for areas that stick out. Nothing changes until you press Apply, and Undo takes it back. A microphone that is not bright is never called a fault, and a clean recording gets "Nothing needed".

**Characters** are whole-chain presets, the first tab of the list. Loading one sets Tone, Voice, Effects and Finish. It leaves alone what belongs to the recording, the song or the delivery: Clean, key and scale, A4, engine, loudness target and ceiling. The sound fades out for a moment while it changes. **Music** starts with the same kind of preset made for songs: tuning, leads, harmonies, rap, song styles, tempo echoes, vocoders and the voice as an instrument. They follow the key and scale you chose and the song's tempo. After them come the presets for mixing and mastering. **Studio** holds microphones, field recordings and finished voices.

There are 201 Characters and 142 voices for songs, so each tab lists groups that open and fold with a press. Search looks through every tab. The star at the right of a preset puts it under Favourites, at the top of its tab, in every project.

**Your own presets** go in the Mine tab: press Save, type a name. Each holds every setting, Clean and the learned noise included. They are small files outside the plug-in (`%APPDATA%\Qbot Audio\VOCULATOR\Presets` on Windows, `~/Library/Audio/Presets/Qbot Audio/VOCULATOR` on a Mac), so an update leaves them alone. Help > My presets folder opens the place. **Lock**, beside the section's on switch, keeps that section as you set it whatever preset you load. "(changed)" after a preset's name means that something has moved since it was loaded.

**What a project keeps:** every setting, both A and B, the locks, the learned noise, the preset's name, and the window's size, page and tabs. The Tone lesson works on a cleared EQ, but never saves it: the project keeps your own EQ, and gets it back when the lesson ends.

## Delay

| | |
|---|---|
| Voice, Quality engine | 62 ms, for recorded takes |
| Voice, Live engine | 24.5 ms, for monitoring while you record |
| Voice, Stretch engine | 242 ms, a different method |
| Any noise | about 41 ms |
| All Clean tools together | 206 to 213 ms |
| Talk box | about 21 ms |

## Where things are

| File in `Source/` | Job |
|---|---|
| `Params.h` | Every parameter with its range, default and tooltip. Ids are saved in projects: never change them, only add. |
| `Processor.*` | The plug-in: runs the sections, presets, undo, saving |
| `Blocks.h` | Shared parts: delay line, filters, lining up, fading in and out |
| `Clean.h` | The Clean section |
| `Dsp.h`, `Master.h`, `ToneMore.h` | EQ; compressor, warmth, limiter, meters; the four newer Tone tools |
| `Pitch.h`, `Shift.h`, `Voice.h`, `Vocoder.h`, `Breath.h` | Pitch tracking, pitch and body shifting, the Voice section, the vocoder, the whisper |
| `VoiceCheck.h`, `Ask.h` | What Ask hears: a voice; a mix |
| `FxTypes.h` | The list of effects with their knobs. Numbers and knob order are saved in projects: only add at the end. |
| `Effects.h`, `EffectsMore.h`, `Rack.h` | The effects and the rack that runs them |
| `Characters.h`, `MoreCharacters.h`, `SongVoices.h`, `VoicePresets.h`, `Presets.h` | The presets. Projects remember a preset by name. `PresetKit.h` holds the short words the first three are written in. |
| `CleanPage.cpp`, `Pages.*`, `VoicePage.cpp`, `FxPage.cpp`, `Editor.*`, `Panels.*`, `Look.h` | The window |

The files without `juce` in them (`*.h` for sound) are plain C++ and can be tested alone. 
## Tests

`Tests/run_tests.sh` runs them at 44.1, 48 and 96 kHz and puts the results in `~/Library/Caches/VoculatorBuild/tests`. `Tests/run_tests.sh quick` skips the ones that need JUCE.

| Test | Measures |
|---|---|
| `fx_test` | Each effect: delay times, decay, resonances, pitch, notes, distances, limits, clicks |
| `tone_test` | The four newer Tone tools |
| `voice_test`, `voice_bench` | Pitch tracking, engines, autotune, layers, vocoder; and the three engines against each other |
| `whisper_test` | How close whispered vowels stay to the spoken ones |
| `clean_test` | Each Clean tool on made-up faults and on speech made by the Mac's own voices |
| `click_test` | Clicks underneath words: how many go, and what happens to clean speech, consonants and a creaky voice |
| `voice_check_test` | Ask: clean speech gets nothing, each added fault is named |
| `VoculatorTests audio`, `structure` | The whole plug-in: at rest, delay, presets, clicks, saving, memory requests, processor load, buses |
| `VoculatorTests characters <speech.wav>` | Every Character: settings, loudness on speech, nothing left over, the notes it plays, clicks when changing |
| `VoculatorTests keeping` | Settings survive saving, loading, closing the window, the lesson, locks, presets, A/B and new sample rates |
| `VoculatorTests midi`, `mouse` | The MIDI test note; the window driven by mouse events |
| `VoculatorHostTest <plug-in>` | The built plug-in in a real host: saving 40 times, sample rates, block sizes, buses, 50 windows, 12 copies |
| `VoculatorTests shots <folder>` | Pictures of every page |
| `make_voice` | Not a test: writes made-up speech for machines without a recording |
| `check_presets.cpp`, `pitch_probe.cpp` | Older, stand-alone. The build command is at the top of each. |

The script also runs Steinberg's VST3 validator (SDK 3.8.0) and pluginval at strictness 10 if they are built in `~/Library/Caches/VoculatorBuild/tools`. Neither is part of the plug-in.

**Known weaknesses, kept visible.** The script lists these checks as KNOWN. Any other failure is news.

- Any noise: 23 of 24 pause checks pass, over four recordings and three rates. In the last one, short pauses at 96 kHz with noise 10 dB under the voice, the noise falls 10.6 dB instead of 12. There RNNoise itself scores plain noise 0.6 to 0.9 as speech.
- Hiss without Learn noise takes off 7.5 to 8 dB on two of the voices, where the test wants 8 or more. After Learn it does better.
- All Clean tools together wait 206 to 213 ms, where the test wants under 200. It was 175 before clicks underneath words and the second stage of Any noise. Cubase lines it up.
- Mouth clicks underneath words: 62 to 67 % come at least 6 dB closer to the clean sound (the test wants 70 %), 5.5 to 5.9 dB in all (wants 6). In the highs, 71 to 75 % no longer stick out.
- Processor load with everything on at once: about 17 % of one core on an Apple Silicon Mac, 46 % on GitHub's shared Windows build machine. The limit is 30 % by default. The Windows workflow sets `VOCULATOR_LOAD_LIMIT` to 0.60, because that machine is slower.
- Ask names 53 of 56 added faults. It misses harshness on both women's voices and mud on one of them. Lower limits would come close to calling clean voices faulty.

Other limits: in heavy noise Any noise takes 6 to 15 dB of top from quiet consonants; pops come down by about 8 dB. Every recording in the tests is a Mac voice, not a person: real word endings are softer, so Ask may judge room echo differently.

## Licence

VOCULATOR is under the GNU Affero General Public License, version 3: see `LICENSE`. You may use, change and pass it on. If you pass it on, changed or not, pass on the source under the same terms. It comes without any warranty.

It is built on JUCE 9.0.7 (used under the AGPLv3), Signalsmith Stretch and Linear (MIT) and RNNoise 0.1 (BSD). `THIRD_PARTY.md` has every library and its licence text. RNNoise shares function names with a library inside JUCE, so `ThirdParty/rnnoise/names.h` gives them private ones.

The maker name in the plug-in, "Qbot Audio", its codes and the parameter ids are saved in projects. Changing any of them breaks those projects.

## MIDI

The plug-in has a MIDI output. Only the MIDI test button, under Help, uses it so far: it sends one short A2.
