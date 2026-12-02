# Linux Audio Design

This is a Linux-based project aiming at building audio applications for both speech and music and ready for hardware implementations. This project is meant for implementation on Raspberry Pi with accessories including USB audio interface, MCP3008 analog-to-digital converter, and audio input devices.

This project provides `realtime_audio` for real-time USB audio playback, as well as `audio_project` for offline WAV processing, and testing executables including `deepfilter_benchmark` for native DeepFilterNet timing and listening tests and `mcp3008_test` for MCP3008 SPI divider testing.

The main executable for real-time processing, `realtime_audio`, provides gain processing, parametric peaking EQ, compressor, input routing, and DeepFilterNet-based noise suppression, plus having an interactive webpage-based control panel.

The offline executable for offline processing, `audio_project`, provides gain processing and low-pass and high-pass filters, along with wav file reading and writing schemes.

## Raspberry Pi 4 real-time USB audio

Connect the analog output of the input device (phone, e.g.) to the USB interface input, and connect headphones or speakers to the interface output. On Raspberry Pi OS (64-bit recommended), install the build dependencies and compile:

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libasound2-dev alsa-utils
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Run `realtime_audio` from the repository root so those relative paths resolve:

```bash
cd "$HOME/linux_audio_design_pi"
./build/realtime_audio
```

Find the USB interface's ALSA PCM name:

```bash
./build/realtime_audio --list-devices
arecord -l
aplay -l
```

If the interface appears as card `Device`, start a low-latency stereo pass-through at 48 kHz:

```bash
./build/realtime_audio \
  --capture plughw:CARD=Device \
  --playback plughw:CARD=Device \
  --rate 48000 --channels 2 \
  --period 128 --buffer 512 --gain -1.9
```

Use a stable `CARD=` name from `/proc/asound/cards` instead of a numeric card index, which can change after reboot. The seven-band EQ starts flat. Start with the interface's direct-monitor control off, or you will hear both the dry and processed signals.

At 48 kHz, a 128-frame period is about 2.7 ms. If ALSA reports overruns or underruns, try `--period 256 --buffer 1024`. For the lowest latency, disable Wi-Fi/Bluetooth if unused, select the Performance CPU governor, avoid USB hubs, and consider a Raspberry Pi real-time kernel after the basic setup is stable.

Press Ctrl+C to stop. Run `./build/realtime_audio --help` for all options.

### Runtime command control

While audio is streaming, type commands in the same terminal and press Enter:

```text
gain -20
eq 80 3
eq 640 -4
eq 5120 2.5
mix 50
comp -18 4 10 100 3
status
noise 60
dfstats
```

`gain` sets output gain in decibels, matching the browser control; for example, `gain -6` reduces the level by approximately half and `gain 0` is unity gain. `mute` sets the gain level to the lowest possible (-60dB). The `mix` command accepts a wet percentage from 0 (fully dry) to 100 (fully effected). The command controls for gain and mix take effect when hardware controls are not enabled.

The real-time graphic EQ uses seven peaking biquads centered at 80, 160, 320, 640, 1280, 2560, and 5120 Hz. Each band has a fixed Q of 1.4 and an independently adjustable gain from -18 to +18 dB. Use `eqoff` to reset every band to 0 dB. The stereo-linked compressor provides threshold, ratio, attack, release, and makeup-gain controls; its default 1:1 ratio leaves the signal unchanged. 

Type `help` to display all real-time commands, or `quit` to stop the program. Updates take effect on the next audio period without restarting the ALSA stream.

### Recording and WAV playback

Use these commands in the terminal running `realtime_audio` (including a VS Code
SSH terminal on the Pi):

```text
record
stop
files
play record0000.wav
playstop
```

`record` defaults to capturing the processed output after routing, noise
suppression, EQ, compression, dry/wet mix, and output gain. The browser settings
can instead select raw input capture, before input routing or any processing;
the recorded channels then correspond to the physical interface inputs.
`stop` drains the recording buffer and
finalizes a 16-bit PCM WAV at the current stream sample rate and channel count.
The first unused name from `record0000.wav` through `record9999.wav` is selected;
existing recordings are preserved. Files default to the repository's `data/`
directory, whose absolute location is set when CMake configures the Pi build;
the browser settings can select a different directory on the Pi.
Reconfigure/rebuild after moving the project to another location. Normal exit
with `quit` or Ctrl+C also finalizes an active recording.

`files` lists all `.wav` files in the configured directory, including names that do not start with
`record` and uppercase `.WAV` extensions. `play FILENAME` accepts the entire
remaining line as the filename, so spaces need no quotation marks. Playback
defaults to preserving the original file audio, bypasses the effects and output-gain control,
and mixes it with the live processed input. Summed peaks are clipped to the
16-bit output range. Playback ends automatically; `playstop` stops it early.
In the browser the Play triangle becomes an enabled Stop square during playback.
Click it to stop the file while live input continues. Playback stops feeding
new samples at the next audio period; existing device/effects buffering still
determines the final audible latency.
Recording and WAV playback are mutually exclusive in both terminal and browser
controls. Stop the active operation before starting the other.

The browser has a Record/Stop button, WAV selector, and Play/Stop button in a
card directly above Input routing, with the same width. A preset card sits
beside it directly above Compressor, also matching that panel's width. Both
cards share the same row. The compact header reads
“RASPBERRY PI · USB AUDIO · SOUND SHAPING”. The file
list refreshes every five seconds and immediately after recording stops.
Recording disables Play and the selector; playback disables Record and the
selector while keeping Stop playback available.

The cog icon at the top right opens recording/playback settings. Choose input
or output recording, direct playback or playback through effects, and a recording
directory. The circle icon starts recording, changes to a square to stop, and
the triangle icon plays the selected WAV. Buttons have tooltips and accessible
labels.

In effects playback mode, the WAV is mixed with the routed live input before
noise suppression, gate, EQ, compressor, dry/wet mix, and output gain. File
channels bypass input routing, so a stereo file retains both channels unless
noise suppression converts it to mono. Direct mode mixes the WAV after all
processing. Neither mode mutes the live input.

Use **Browse folders…** to navigate directories on the Raspberry Pi, or type
a Pi path. Relative paths resolve from the project folder; missing directories
are created on saving settings. That directory supplies both the WAV selector
and terminal `files`/`play` commands. The Pi process must have permission to
write there. Settings apply to terminal commands as well as browser controls.

Click **Save settings** to apply your choices to future operations. Recording
source, playback mode, and directory are captured when each operation starts:
changing them never switches or moves an active recording or changes an active
playback. The WAV list follows the newly selected directory while active audio
continues using its original file. Cancel or Escape discards unsaved choices.
These settings are shared by all browser clients and reset to output recording,
direct playback, and `data/` when `realtime_audio` restarts.

Playback supports mono/stereo PCM WAVs at 8, 16, 24, or 32 bits, and 32-bit IEEE
float WAVs. Sample rates are converted to the running stream rate using linear
interpolation; mono files are duplicated to stereo and stereo files are averaged
for mono output. Compressed and extensible WAV encodings are rejected with an
error. Playback is decoded into memory before starting, with a 256 MiB decoded
sample limit. Recording uses a four-second memory ring and a disk writer thread;
disk errors, ring overflow, and the RIFF 4 GiB limit are reported instead of
silently dropping samples. Terminal file operations run separately from the
audio loop. A force kill or power loss cannot finalize a WAV header.

### EQ and compressor presets

Click **Save preset**, enter a unique name, and confirm to save the current seven
EQ gains and compressor threshold, ratio, attack, release, and makeup gain.
Pending slider changes are sent before saving. **Select preset** opens a list
of available presets; select a name and click **Load preset** to apply it and
update the browser controls. Presets apply all twelve values together between
audio periods. Output gain, routing, dry/wet, noise suppression, and recording
settings are not part of a preset.

Presets are stored in the project's `data/presets/` directory, even when the
recording directory is changed in Settings. The folder is created on the first
save. Files use a versioned, readable `.preset` format with encoded filenames
so spaces and non-ASCII display names can be restored safely. They persist
across application restarts and are shared by all browser clients. Names can
contain up to 80 UTF-8 bytes, with no slashes or control characters. Saving an
existing name produces an error and preserves the original preset. Invalid or
incomplete preset files are excluded from the picker and rejected on loading.

Run the portable recording/playback tests after building:

```bash
ctest --test-dir build --output-on-failure
```

### MCP3008 hardware control

The MCP3008 controller reads 3.3 V-referenced ADC channels and maps values 0 through 1023 to control variables. output gain from -60 through +12 dB. MCP3008 control is enabled by default: CH0 controls output gain (-60 through +12dB) and CH1 controls dry/wet mix (0% through 100%).

First verify the SPI wiring without starting the audio system:

```bash
./build/mcp3008_test /dev/spidev0.0 0
```

An analog input (CH0, e.g.) connected through equal 10 kOhm resistors to 3.3 V and ground should read approximately 512 (1.65 V). Ground should read approximately 0, and 3.3 V approximately 1023. Never apply 5 V to an MCP3008 input connected to the Pi.

A linear potentiometer can be used for smooth analog input control: connect its outer terminals to 3.3 V and ground and its wiper to CH0. While MCP3008 control is enabled it is the authoritative gain source, so browser or terminal gain changes are replaced by the next changed hardware reading. The range can be customized with `--hardware-gain-min DB` and `--hardware-gain-max DB`; another SPI chip-select can be selected with `--mcp3008-device /dev/spidev0.1`.

Run with `--no-mcp3008` when the ADC or either potentiometer is disconnected. The channel assignments can still be changed with `--mcp3008-channel N` and `--mcp3008-mix-channel N`.

### USB audio interface input routing

A USB audio interface with two physical inputs (Focusrite Scarlett Solo, e.g.) exposes its inputs as the two channels of a stereo capture stream. A mono source connected to input 2 therefore appears only on the right channel unless it is routed to both outputs. The default routing is `input2`, which duplicates capture input 2 to the left and right playback channels before applying gain and filters.

Change routing while streaming with:

```text
route input1
route input2
route stereo
route mix
```

`stereo` preserves the two capture channels independently. `mix` averages both inputs and sends that mono mix to both outputs. The startup equivalent is `--routing MODE`.

### Browser control panel

The `realtime_audio` executable includes a responsive browser interface—no separate web server or JavaScript runtime is required. Start the audio engine normally, then open the following address from a phone or computer on the same network:

```text
http://raspberrypi.local:8080
```

The output-gain and dry/wet displays follow their MCP3008 potentiometers using
the same fast state refresh as the output meter, so hardware changes normally
appear in the browser within about one refresh interval plus ADC smoothing.

The compact top-left section places input routing, output gain, dry/wet, and noise suppression on the left, and a separate single-column compressor card is placed on its right with a live gain-reduction readout at the top-right of this section. Seven graphic-EQ faders sit below, with a vertical output peak meter on the far right. The dry/wet slider blends the routed dry signal with the gate, EQ, and compressor processed signal. Terminal controls continue to work at the same time. Use another port with `--web-port PORT`, or disable the web interface with `--web-port 0`.

The Noise suppression slider is independent of the effects dry/wet slider. Zero value disables the DeepFilterNet-controlled noise suppression. Higher values blend in more DeepFilterNet output. DeepFilterNet is a speech enhancement model, so start around 60–100% for noisy voice and 0–30% for instruments.

If `raspberrypi.local` does not resolve, use the address printed by `hostname -I`, for example `http://192.168.1.50:8080`. The control page is available to devices on the local network and does not include authentication, so use it only on a trusted network.

### Real-time DeepFilterNet integration

The real-time program optionally loads the DeepFilterNet v0.5.6 C API at runtime. When this repository contains the tested DeepFilterNet checkout, the default paths are:

```text
DeepFilterNet/target/aarch64-unknown-linux-gnu/release/libdeepfilter.so
DeepFilterNet/models/DeepFilterNet3_onnx.tar.gz
```

If they are not present there, the program also checks the same paths below
`$HOME/DeepFilterNet` automatically.

If DeepFilterNet lives elsewhere, specify both paths:

```bash
./build/realtime_audio \
  --deepfilter-library "$HOME/DeepFilterNet/target/aarch64-unknown-linux-gnu/release/libdeepfilter.so" \
  --deepfilter-model "$HOME/DeepFilterNet/models/DeepFilterNet3_onnx.tar.gz" \
  --noise-suppression 0
```

The model is mono and processes 480-sample frames. A worker thread and lock-free
sample FIFOs adapt that frame size to ALSA periods without waiting in the audio
thread. Four model frames are reserved for scheduling variation. The dry path is
delayed by the model's 1440-sample STFT/lookahead delay plus this scheduling
reserve before dry/wet suppression mixing. At 48 kHz this is about 70 ms total.
The suppression result is duplicated to both playback channels; enabling it while
using `route stereo` therefore intentionally produces dual mono.

The model stays warm even when suppression is at 0%, allowing click-free 40 ms
control smoothing and immediate use. If the model or library is absent, the audio
program still starts with suppression unavailable. Use these terminal commands:

```text
noise 0
noise 60
dfstats
```

`dfstats` reports inference mean/maximum time, model deadline misses, input FIFO
overruns, processed-output fallback periods, and stale samples discarded during
timeline recovery. An isolated model deadline miss may be absorbed by the
scheduling reserve. A fallback period means processed audio was unavailable and
latency-aligned dry audio was used instead. Sequence tags prevent late processed
samples from being mixed with current dry samples after a long scheduling stall.
Keep the attenuation limit conservative for non-speech material:

```bash
./build/realtime_audio --deepfilter-atten-limit 20
```

The default model-delay value is specific to the tested regular DeepFilterNet3
configuration (`fft_size=960`, `hop_size=480`, `lookahead=2`). Override it only
when using a model with different settings:

```bash
./build/realtime_audio --deepfilter-delay SAMPLES
```

The browser shows a compact live DeepFilter status below the suppression slider.
For monitoring without VS Code, leave the application in `tmux` and query its
HTTP state from an ordinary SSH session:

```bash
sudo apt install -y tmux jq
tmux new -s audio
./build/realtime_audio
# Detach with Ctrl+B, then D.
```

In another SSH connection:

```bash
watch -n 2 'curl -s http://127.0.0.1:8080/api/state | jq {
  mean_ms:.deepFilterMeanMs,
  max_ms:.deepFilterMaximumMs,
  late:.deepFilterDeadlineMisses,
  fallback_periods:.deepFilterOutputUnderruns,
  stale_samples:.deepFilterStaleOutputSamples
}'
```

### DeepFilterNet standalone benchmark

`deepfilter_benchmark` measures the native DeepFilterNet inference runtime without ALSA. DeepFilterNet is loaded at runtime, so the rest of this project still builds and runs when DeepFilterNet is not installed. The benchmark currently uses the project's 48 kHz mono processing plan; stereo WAV input is downmixed to mono.

Build the tested DeepFilterNet v0.5.6 native C API on 64-bit Raspberry Pi OS.
This revision uses `cargo-c` to produce the shared library:

```bash
sudo apt update
sudo apt install -y git build-essential cmake pkg-config clang libssl-dev
rustc --version
cd "$HOME"
git clone https://github.com/Rikorose/DeepFilterNet.git
cd DeepFilterNet
git checkout v0.5.6
cargo update -p time@0.3.28 --precise 0.3.36
cargo install cargo-c --version '=0.10.11+cargo-0.86.0' --locked
cargo cbuild --release -p deep_filter --features capi
```

The tested toolchain is Rust 1.85. If the packaged Rust is older, install Rust
with `rustup`, reopen the terminal (or source `$HOME/.cargo/env`), and repeat
the build. The pinned `cargo-c` version avoids requiring a newer compiler.

This creates
`target/aarch64-unknown-linux-gnu/release/libdeepfilter.so`. Use the regular
`DeepFilterNet3_onnx.tar.gz` model. The tested DeepFilterNet2 archive triggers
unsupported Tract graph operations on this platform.

Build this project after pulling the benchmark changes:

```bash
cd "$HOME/linux_audio_design_pi"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/deepfilter_benchmark --help
```

First run a short functional test using the benchmark's deterministic synthetic tone-and-noise input:

```bash
./build/deepfilter_benchmark \
  --library "$HOME/DeepFilterNet/target/aarch64-unknown-linux-gnu/release/libdeepfilter.so" \
  --model "$HOME/DeepFilterNet/models/DeepFilterNet3_onnx.tar.gz" \
  --warmup 5 --duration 30 \
  --csv deepfilter_short.csv
```

For the meaningful performance test, avoid writing enhanced audio because a long output recording consumes memory and adds copying work. Use a 30-second warm-up followed by ten measured minutes:

```bash
vcgencmd measure_temp
vcgencmd get_throttled

/usr/bin/time -v ./build/deepfilter_benchmark \
  --library "$HOME/DeepFilterNet/target/aarch64-unknown-linux-gnu/release/libdeepfilter.so" \
  --model "$HOME/DeepFilterNet/models/DeepFilterNet3_onnx.tar.gz" \
  --warmup 30 --duration 600 \
  --csv deepfilter_10min.csv

vcgencmd measure_temp
vcgencmd get_throttled
```

The executable returns status `0` for a conservative pass, `2` when the measurements need review, and `1` for a setup/runtime error. A pass requires average RTF below 0.60, 99th-percentile processing below 80% of the model frame deadline, and zero deadline misses. The full report includes model initialization time, mean/median/p95/p99/maximum frame times, RTF, deadline misses, process CPU use, peak resident memory, and Pi temperature when the Linux thermal sensor is available. `vcgencmd get_throttled` should report `0x0`; otherwise fix power or cooling before trusting the result.

For a listening test, prepare a conventional 48 kHz, 16-bit PCM WAV containing voice, instruments, or recorded noise. Keep this run short and write the enhanced mono result:

```bash
./build/deepfilter_benchmark \
  --library "$HOME/DeepFilterNet/target/aarch64-unknown-linux-gnu/release/libdeepfilter.so" \
  --model "$HOME/DeepFilterNet/models/DeepFilterNet3_onnx.tar.gz" \
  --input test_voice_or_guitar.wav \
  --warmup 2 --duration 30 \
  --output deepfilter_enhanced.wav \
  --csv deepfilter_listening.csv
```

Listen specifically for removed instrumental sustain or harmonics, watery artifacts,
damaged pick transients, and changes to voice intelligibility. Repeat the long
performance test at least three times, including once after the Pi has warmed
up. Use it as a baseline before enabling the model in `realtime_audio`;
inference-only success does not prove that USB audio plus the web interface will
remain underrun-free.

### Diagnosing ALSA recovery

The playback stream is prefilled to several periods before it starts and after an underrun recovery. This makes the configured buffer an actual scheduling reserve rather than starting playback with only one period queued.

Enable rate-limited ALSA diagnostics when investigating a problem:

```bash
./build/realtime_audio --diagnostics
```

The startup output shows the period and buffer sizes ALSA actually negotiated; these can differ from the requested values. During streaming, enter `stats` to print capture/playback state, available frames, delay, and recovery counts. Avoid printing on every audio-loop iteration because terminal I/O can itself cause underruns.

### Real-time source layout

The real-time application is divided by responsibility:

- `src/realtime_audio.cpp`: application startup and capture/process/playback loop
- `src/audio_config.cpp`: command-line options and ALSA device discovery
- `src/pcm_device.cpp`: ALSA configuration, status, and xrun recovery
- `src/deepfilter_processor.cpp`: dynamic DeepFilterNet loading, worker, FIFOs, aligned suppression mix, and diagnostics
- `src/realtime_processor.cpp`: routing, gain, gate, seven-band EQ, effects dry/wet mixing, and meters
- `src/command_interface.cpp`: interactive terminal commands
- `src/web_control_server.cpp`: HTTP API and embedded webpage
- `src/deepfilter_benchmark.cpp`: standalone native DeepFilterNet performance and listening benchmark

Each module's public classes and structures are declared in the matching header under `include/`.
