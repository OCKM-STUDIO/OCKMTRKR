# OCKM on the handheld: the plan

Status: started 24 November 2026. OCKM TRKR is the first OCKM app to go onto the handheld. The goal is the full OCKM suite running on it.

## Where we are (end of 25 November 2026)

**Done:**
- Knulli Scarab runs on the RG40XXV. The core tests pass, the voice budget is confirmed on the device, and the clicks turned out to be the CPU's clock speed.
- `core/project` reads Mac projects (v8–12) and WAV samples. `ockm-play` plays "My pattern" on the device.
- The fixed player (speaker output `sysdefault:CARD=audiocodec`, quitting by reading the buttons directly, a 10-minute timer) is copied to the device.

**Update, 26 November 2026: solved by a factory reset.** After Simon reset the handheld to Knulli's factory settings, OCKM TRKR Player works from the Ports menu. The cause was probably something left over on the device from testing. The notes below are kept in case it comes back.

**The earlier problem: started from Knulli's Ports menu, the player froze.**
- Its log (`ockmtrkr/log.txt`) shows the audio never starts: the row stays at 0, there are no voices, and the worst buffer is 0%. The main loop then stops after one button press, so it can't be quit. It stayed running, holding the speaker (`/dev/snd/pcmC0D0p`).
- Started from SSH, the same program plays. Without a window, sound is heard (earlier tests). With a window, the bars moved but there was no sound, though the stuck menu copy was still holding the speaker at the time. Starting a window from SSH while the menu is showing made the screen flicker; a reboot cleared it.
- Both `pipewire` and `wireplumber` are running, and an `alsamixer` (process 2765) was also seen running.

**Next:** find out how Knulli launches ports: the environment it passes and how it hands over the screen and sound (look at a working port such as GrainBrick, and Knulli's port launcher). Then make the player fit:
- if the audio hasn't started within a second, try the next output;
- log which threads are waiting where if it stalls;
- never hold the device if it can't play.

Until then, start it from SSH with `--no-window` to hear it:

```
P=/userdata/roms/ports/ockmtrkr; AUDIODEV=sysdefault:CARD=audiocodec $P/ockm-play --no-window --seconds 60 --budget rg40xxv "$P/projects"
```

If a stuck copy is running (`pgrep -l ockm-play`), stop it with `kill <pid>`, or `kill -9 <pid>` if it won't go. Turn on SSH keys next time (`ssh-keygen -t ed25519`, then `ssh-copy-id root@<ip>`).

**Not explained yet:** once, choosing OCKM TRKR Player opened "an old trivia game" that couldn't be quit, and `pkill ockm-play` dropped the SSH session.

**Branches** (local only, not pushed): `core/split` (pull request 1, open), then `handheld/bench`, then `core/voice-budget`, which holds everything since.

**Then:** the button map and screen mock-ups (milestone 5), cutting the engine's 9% fixed cost, possibly more cores, and moving the Mac onto `core/project`.

**Playing a project on the device** (milestone 3):

1. On the Mac: `zsh tools/build-handheld.sh` builds everything in Docker and assembles `build/knulli/`.
2. `python3 tools/bundle-project.py <project.trkr> build/knulli/ockmtrkr/projects` copies a project and its samples (converting non-WAV samples to WAV).
3. `scp -r build/knulli/* root@<handheld-ip>:/userdata/roms/ports/`, then pick **OCKM TRKR Player** in Ports. It plays the first project in `ockmtrkr/projects` alphabetically. Quit with Start + Select, or hold any button for 3 seconds. The log, with every button press, is `ockmtrkr/log.txt`.

**Then:**
- cut the engine's 9% fixed cost;
- consider rendering voices on more than one core;
- carry on with milestone 2 (`core/project`, `core/edit`) and milestone 3 (the headless SDL2 player).

To rebuild the device package: `build/handheld-tests` is built in Docker (image `ockm-linux-check`, with cmake installed in the container at run time, `-mcpu=cortex-a53`, `-static-libstdc++ -static-libgcc`), and the binaries are copied into `build/handheld-tests/ockm-tests/` with `run-tests.sh`. Copy the folder over with `scp -r … root@<handheld-ip>:/userdata/`.

---

This file covers getting the apps onto the device: the device, the operating system, how the apps are shipped, and the order of work. [ARCHITECTURE.md](ARCHITECTURE.md) covers how the TRKR code is split between Mac and handheld.

## The goal

The full OCKM suite on an Anbernic RG40XXV:

1. **OCKM TRKR** first. It's the test case for everything below: the build, the audio, the packaging and the button-driven UI.
2. **The other OCKM apps** next (OCKM BSS, OCKM-03, OCKM Plaits, OCKM GENERATOR), reusing what TRKR proves.

## The device

- **Anbernic RG40XXV:** Allwinner H700, four Cortex-A53 cores, a 640×480 screen, buttons and one analogue stick. No mouse, no typing.
- **It boots from the microSD card in slot TF1.** There's nothing to install on the device itself, so swapping the card changes the whole system.
- **Stock Anbernic system,** checked on 24 November 2026:
  - Ubuntu glibc 2.35, Linux 4.9.170 (aarch64);
  - SDL 2.0.12;
  - plain ALSA, no PipeWire;
  - the speaker and headphones are ALSA card 0, which something already holds open, and HDMI is card 2.
- **Knulli Scarab on the same device,** checked on 24 November 2026:
  - glibc 2.40 (Buildroot), the same Linux 4.9.170 kernel;
  - SDL 2.32.8, plus SDL2_mixer, SDL2_image, SDL2_ttf, SDL2_gfx and SDL2_net;
  - PipeWire is running, with the speaker on ALSA card 0 and HDMI on card 2;
  - 4 cores at up to 1.6 GHz, about 970 MB of memory (770 MB free at the menu);
  - the data partition (`/userdata`) is exFAT, so it has no Unix permissions or symlinks. Launchers are run with `sh`, and nothing may rely on the executable bit or links there.

## The operating system: Knulli

Development targets **Knulli** (release Scarab, 20260511):

- **Image:** `knulli-h700-rg40xx-v-scarab-20260511.img.gz`, from [the Knulli releases](https://github.com/knulli-cfw/knulli-linux/releases).
- **Write it to its own microSD card** with Raspberry Pi Imager or balenaEtcher, and put it in TF1. Leave TF2 empty for the first boot. The first boot takes several minutes.
- **Keep the stock card safe and unchanged.** Putting it back returns the device to exactly how it shipped, for example to sell it.
- **Wi-Fi:** Start, then Network settings. Knulli can't join networks set to the WPA2/WPA3 mixed mode on H700 devices, so use WPA2, or try `WIRELESS_HYBRID_FIX` under System Settings, Services.
- **SSH:** turn it on in System Settings, Services, SSH. The login is `root`, and the password is shown under System settings, Security (`linux` by default). Then connect with `ssh root@knulli`, or use the IP address shown in Network settings.

Why Knulli: the port brief assumes it, it has a proper ports folder, its SDL2 is newer than the stock system's, and GrainBrick already runs on it on this device.

## Shipping: ports, not a system image

- **Knulli can't be sold or bundled.** Its [FAQ](https://knulli.org/faq/knulli/) says it may not be sold, and device makers need the Knulli team's express permission to bundle it. Batocera, which Knulli is built from, [forbids selling pre-installed copies](https://wiki.batocera.org/license) too.
- **So OCKM apps ship as ports:** a zip that people unpack into `/userdata/roms/ports/` on their own Knulli card. It contains the app's folder and a `.sh` launcher. Knulli itself is never distributed, so the apps can be free or paid.
- **What Knulli accepts in ports** (its `_info.txt`, checked 24 November 2026): `.sh` and `.squashfs` files. Only those show up in the menu. A `.squashfs` is a single read-only file system image that keeps Linux permissions and links, which exFAT can't, so it's worth considering for releases. A plain folder plus a `.sh` launcher is simpler while developing.
- **Reference: GrainBrick,** a free granular synth by ETRNLIAM ([GitHub](https://github.com/ETRNLIAM/GrainBrick)), tested on Knulli on the TrimUI Brick and this device. It installs as `grainbrick-beta2/` plus `GrainBrick BETA 2.0.sh` in the ports folder. Follow its layout and PortMaster's conventions after checking them on the device.
- **Selling ready-made devices** would need either Knulli's permission or an OCKM system image built only from openly licensed parts. That's a later decision.
- **Licences:** Braids, Plaits, Rings and stmlib are MIT, so commercial use is fine, provided `THIRD_PARTY_NOTICES.md` ships with every build. This is a reading of the projects' published terms, not legal advice.

## Building for the device

- **Cross-compiled on the Mac,** with `cmake/aarch64-knulli.cmake` and `-mcpu=cortex-a53`. CI already builds and tests the core this way under qemu.
- **glibc:** the current cross toolchain (Debian 12) links glibc 2.36. A binary runs on the same or a newer glibc, so it runs on Knulli's 2.40, but not on the stock system's 2.35. Knulli is the target, so the toolchain can stay.
- **SDL2:** link dynamically against Knulli's own SDL 2.32.8, so audio goes through its PipeWire setup and the device's own video and input drivers. Build against SDL2 headers no newer than 2.32.

## OCKM TRKR: the steps

| # | Step | Status |
|---|---|---|
| 1 | Plan: [ARCHITECTURE.md](ARCHITECTURE.md) | Done, approved 24 November 2026 |
| 2 | Core split: `core/` and `platform/mac/`, CMake, CI | In progress. OCKM-STUDIO/OCKMTRKR pull request 1 is open; `core/project` and `core/edit` are still to do |
| 3 | Headless Linux: SDL2 audio out, the project format, a WAV loader; plays a Mac project | Done 24 November 2026: `core/project` (JSON, `.trkr` and older `.trackermac` projects, v8–12, WAV, sample finder) and `ockm-play`. Plays "My pattern" on the RG40XXV: 5–6 voices, 12–14% of the budget, worst audio buffer 19–29% (once 44%). SDL 2.32.8 chose ALSA audio and the Mali video driver, and recognises the "Anbernic RG40XX-V Controller" |
| 4 | Device benchmark, packaged as a Knulli port, used to set voice limits | Not started |
| 5 | UX design: button map and screen mock-ups, for Simon to review before any UI is built | Approved 26 November 2026 (design canvas). Shoulders chop samples; QWERTY keyboard for names |
| 6 | Handheld UI v1 in `platform/handheld/` (SDL2, 640×480, buttons only) | Started 26 November 2026 on branch `handheld/ui`. Done: the screen framework, the Pattern screen (editing, blocks, play, follow and cue), the Instrument screen with its "what goes here?" menu and sample picker, the Synth editor with built-in presets (Plaits, Braids and, since 26 November, Rings), slices on keys with TUNE, FINE and the K pitch effect (format 14), the Sample editor (chop by tapping R1 as it plays, auto chop into equal parts or by transients, trim, fades, reverse, normalise, slices to pattern; and since 26 November a loop BPM with Sync and Stretch, tempo and pitch independent, rendered in the background with Signalsmith Stretch), B as back, help and menu; instrument levels matched on load; the Mixer (16 tracks and master: level, pan, mute, solo, meters), the Project screen (tempo, swing, master, shared delay), the Song screen (order, lengths, new and copied patterns, play from an entry). Still to come, in order: the naming keyboard, then saving and Export with samples |
| 7 | Later: granular instrument, USB audio input | Not started |

### Sound output on Knulli

Knulli's SDL2 has only the ALSA audio driver; its PipeWire and PulseAudio drivers aren't built in. On the RG40XXV (tested 24 November 2026) ALSA's `default`, `pipewire` and `pulse` outputs open without error but are silent. Only the speaker chip itself is heard: `sysdefault:CARD=audiocodec` or `plughw:0,0`. The launcher sets `AUDIODEV=sysdefault:CARD=audiocodec`. If that output is busy, `ockm-play` falls back to the default output and logs it. Still to check: whether the volume buttons change the player's volume through this output.

### Controller, from the first player log

SDL maps the RG40XXV as a game controller. Raw joystick buttons seen so far: L1 7, R1 8, L2 13 (also the left trigger axis), R2 14 (right trigger axis), the menu/function key 11 (SDL "guide"), and 16 (unnamed, came after the guide key). Button 2 sent no controller name, so one of the face buttons may be missing from SDL's built-in mapping. To be completed when designing the button map (milestone 5).

### On the device next

1. Install Knulli, then connect it to Wi-Fi and turn on SSH (see above). Done 24 November 2026.
2. Run these and paste the output into the session (the first is done; its results are under "The device"):

   ```
   uname -a; ldd --version | head -1; ls /usr/lib/libSDL2* 2>/dev/null; pgrep -l pipewire || echo "no pipewire"; aplay -l
   ls -la /userdata/roms/ports/
   ```

3. A cross-built test package follows: the core tests and a voice benchmark, built for Knulli's glibc. Copy it over with `scp` and run it over SSH. The results set how many voices the handheld can play.

   **Core tests: done 24 November 2026.** All 7 pass on the RG40XXV under Knulli. They're built in Docker (Debian 12, GCC 12, `-mcpu=cortex-a53`, `-static-libstdc++ -static-libgcc`), so they need only glibc 2.36 or newer. The tests ran 15 to 20 times slower than on an Apple Silicon Mac (`core_synth_test`: 13.2 s against 0.82 s). That's a rough guide, not a benchmark.

   **Voice benchmark: first run 24 November 2026** (`voice_bench`, 256-frame buffers, one thread, Knulli's menu still running in the background):

   | | RG40XXV | Apple Silicon Mac |
   |---|---|---|
   | Engine with no voices | 9.1% | 0.4% |
   | Sample voice | about 1.1% each | under 0.1% each |
   | Braids voice | 2.4–3.2% each (heaviest: Struck bell) | about 0.3% each |
   | Plaits voice | 1.7–5.1% each (heaviest: Harmonic oscillator) | about 0.15% each |
   | Rings voice (26 Nov) | 2.8–8.1% each; Modal 6.6% at the handheld's 28 modes (about 9 voices; 12.2% and 4 voices at the full 60); String about 18 | about 0.28% each |
   | Voices under 70% average load | samples 57, Braids 18, Plaits 12 (heaviest models) | 64 of everything |

   At those counts the worst single buffer reached 114–134% of real time, which would click. So the safe limits are lower than the averages suggest, until we know where the spikes come from: the menu running in the background, the CPU's clock changing, or the engine itself. The fixed cost of 9% with no voices is also worth cutting. The engine uses one of the four cores.

   **Second run: the spikes are the clock speed.** With `voice_bench --rt --limits` (pinned to core 3, SCHED_FIFO priority, memory locked), measured over 5 s per row:

   | Speed setting | Engine with no voices | Worst buffer at the limits |
   |---|---|---|
   | `schedutil` (Knulli's default) | 18.4% | 103–120% |
   | `performance` (full speed) | 9.1% | 68–72% |

   At full speed the worst buffer is within 3% of the average, so the engine itself is steady. The spikes come from the processor slowing down when it's lightly loaded and taking time to speed up again. Real-time priority alone doesn't fix it.

   **What the app must do:** while it runs, set the `performance` governor, and put the setting back on exit, in the port's launcher script. Run the audio at real-time priority. Full speed costs some battery and warmth; check how much once the app runs.

   **Voice limits** under 70% average load at full speed: samples 57, Braids 18–19 (heaviest model, Struck bell), Plaits 12 (heaviest model, Harmonic oscillator). Most Plaits models allow 16–24. Mixed sounds fall in between. The UI runs on another core, so it doesn't share this budget.

   **Voice budget confirmed on the device, 24 November 2026.** With the RG40XXV budget on, full speed and real-time mode, asking for 64 notes gives: samples 54 voices (66.3% average, worst buffer 72.1%), Braids heaviest 18 (66.8%, 68.5%), Plaits heaviest 11 (63.7%, 66.1%), Plaits Chiptune 36 (69.3%, 71.1%).

## The rest of the suite

The other OCKM apps (OCKM BSS, OCKM-03, OCKM Plaits) are built on `ockm-app`. Their screen is a web page shown in a full-screen browser on the Pi. The handheld has no such browser, and is driven by buttons rather than touch. Each app would need a native SDL2 front end, and the work in `platform/handheld/` for TRKR (button map, screens, audio, port packaging) should be built so they can reuse it. How exactly is still to be discussed.
