# CoreS3 AI Diagnostics Findings: Retinal Scan & Speak-Back

Date: 2026-12-23
Hardware: M5Stack CoreS3 (ESP32-S3, 240 MHz, 16 MB QIO Flash, 8 MB Quad PSRAM, GC0308 camera, ES7210 dual-mic, AW88298 speaker)

## Summary & Final Decision

* **Retinal Scan (`CAM`): KEEP using the lightweight YCbCr eye-pair tracker (`~13 FPS`).**
  * Works cleanly on `framework = arduino` with zero extra partitions or neural model files.
  * `espressif/human_face_detect 0.3.0` (`MSRMNP_S8_V1`) + `esp-dl 3.2.4` only ran at `3.7 to 3.8 FPS` (`~230 ms/frame`) even with full ESP32-S3 PIE SIMD and produced persistent left-boundary false positives at `img.x = 0`.
* **Speak-Back (`SR`): DROP from the game.**
  * Offline `esp-sr` MultiNet7 English (`mn7_en`) *does* work in ESP-IDF v5.5 (`11/16 = 69%` hit rate, only `1` confusion across 16 NATO words), but Arduino-ESP32's prebuilt `libmultinet.a` crashes at `multinet7_quantized.c:1264`.
  * Adding Speak-Back would require migrating `firmware/cores3/` from PlatformIO `framework = arduino` to ESP-IDF (or `arduino, espidf`). To keep the main firmware simple and fast to iterate on, Speak-Back is dropped and `esp_sr_16.csv` / `SRDIAG` are removed.

## Diagnostic Programs Used

1. **Arduino-ESP32 `CAMDIAG` (`firmware/cores3/src/hal/cam_diag.h`, `cam_diag.cpp`)**
   * Initializes GC0308 at `320x240` `RGB565` (`fb_count = 3`, `CAMERA_GRAB_WHEN_EMPTY`, PSRAM frame buffers) reusing `M5.In_I2C`.
   * Re-applies `hmirror=1` after the first frame arrives (GC0308 ignores it before streaming starts).
   * Renders into a PSRAM `M5Canvas` sprite with corner targeting brackets, crosshairs, 3s progress arc, and `MIR` / `SWP` / `SCAN` / `EXIT` touch buttons.
   * Speaker volume is lowered to `70` while in `CAMDIAG` and restored on exit.
   * Uses a pure-C++ `80x60` BT.601 YCbCr skin-cluster + bilateral dark-eye-pair detector (`~5.3 ms/frame`, `~13 FPS`, `12.8%` flash).
   * Verified locking on real eye alignment and firing `AUTHORIZED` after 3 seconds.

2. **Arduino-ESP32 `SRDIAG` (removed after testing)**
   * Tested `ESP_SR` with `esp_sr_16.csv` (`model` partition at `0xC10000`, `3968 KB`) and a packed `srmodels.bin` (`mn7_en`, `wn9_hiesp`, `vadnet1_medium`, `3.18 MB`).
   * Strict turn-taking for CoreS3 shared I2S0 (`AW88298` speaker -> 200 ms quiet gap -> `ES7210` mic).

3. **Standalone ESP-IDF v5.5 `firmware/ai_diag/` (removed after testing)**
   * Built with local ESP-IDF v5.5.1 and Component Manager dependencies:
     * `espressif/esp-sr` `2.4.0`
     * `espressif/esp-dl` `3.2.4`
     * `espressif/human_face_detect` `0.3.0`
     * `espressif/esp32-camera` `2.2.0`
   * Ran interactive Serial commands `CAM`, `SWAP`, `SR`, `STOP`, `HELP`.
   * Required `CONFIG_SPIRAM_MODE_QUAD=y` (CoreS3 uses Quad QSPI PSRAM, not Octal), `driver/i2c_master.h` (`driver_ng`, matching `esp32-camera` 2.2.0), and `M5Unified`'s `AXP2101` LDO table (`0x90=0xBF`, `0x92=13`, `0x93=28`, `0x94=28`, `0x95=28`) plus `AW9523` `P1_0` reset pulse to power up GC0308 (`0x21`).

## Key Technical Findings & Root Causes

### Arduino-ESP32 v4.0.0 Prebuilt Library Limitations
* **`libespressif__esp-dl.a` (vision):** Ships headers for `Concat`, `PRelu`, and `int8` 2D/depthwise `Conv`, but strips those kernels out of the prebuilt archive (only `int16` 1x1 `Conv` for audio is present). Loading `msr_s8_v1.espdl` + `mnp_s8_v1.espdl` failed with:
  * `dl::Model: Do not support Concat`
  * `dl::Model: Do not support PRelu`
  * `Conv: no Conv kernel for packed key 0x0200 / 0x020c / 0x0220 / 0x0020 / 0x0028`
* **`libmultinet.a` (`espressif__esp-sr: 2.6.2`):** With a valid `model` partition (`num=3`, `mn7_en`, `wn9_hiesp`, `vadnet1_medium`) and `250 KB` free heap / `8 MB` free PSRAM, `vadnet1_medium` and `wakenet9_v1h24_Hi,ESP` loaded cleanly, but `multinet7_quantized.c:1264` panicked with `LoadProhibited` inside `sprintf(buf, "%s/%s/vocab", NULL, ...)` (taking the filesystem path with a `NULL` base path even with `CONFIG_MODEL_IN_FLASH=1`).

### ESP-IDF v5.5 `HumanFaceDetect` (`MSRMNP_S8_V1`) Benchmark
* Speed: `3.3 to 3.8 FPS` (`224 to 233 ms/frame`) with full PIE SIMD enabled.
* False positives: Pointed at a uniform ceiling (`ctrRGB=(197,161,156)`), the detector returned `4 to 6` detections every frame with `score=0.73 to 1.00`, all pinned to the left tensor edge (`box=[0, y, 52, y+64]`, `eyeL=(0, y+21)`).
* Tested fixes:
  * `RGB565` byte swap (`swap=0` and `swap=1`): same left-edge boxes.
  * `RGB565` -> `RGB888` conversion: same left-edge boxes.
  * Pre-inference crop removing `x < 16` (`304x240`): all fake boxes shifted to `x=16` (`img.x = 0` inside the cropped frame), confirming a left-boundary padding/preprocessing artifact rather than lens vignetting.
* Watchdog note: Needed `vTaskDelay(pdMS_TO_TICKS(10))` between frames to avoid starving `IDLE1`.

### ESP-IDF v5.5 `esp-sr` MultiNet7 (`mn7_en`) Benchmark
* ES7210 mic gain `+27 dB` (`0x1A`) clipped at `32767`; lowering to `+18 dB` (`0x16`) cleaned up peaks.
* Guided 16-word NATO benchmark scorecard:
  * **Total:** `11/16 HIT (69%) | 1 MISS | 4 TIMEOUT`
  * **Hits (11):** `bravo`, `charlie`, `delta`, `hotel`, `papa`, `quebec`, `sierra`, `tango`, `uniform`, `yankee`, `zulu`
  * **Miss (1):** `oscar` -> heard `november`
  * **Timeouts (4):** `foxtrot`, `kilo`, `november`, `whiskey`
* Note: A `tlsf` heap assert (`!block_is_last(block)`) occurred during teardown (`multinet->destroy` / `esp_srmodel_deinit`) after the scorecard printed, not during detection.

## Side-Effect Fix Kept in `firmware/cores3/`
* Removed the DRV2605L auto-calibration buzz on boot in `firmware/cores3/src/hal/cores3_hal.cpp` (keeps the measured `drvLraPeriod = 48` and saves ~1.5s of boot time).
* Cleaned up the unused `drvRead` variable warning.

## Lessons for Future ESP32-S3 AI Experiments
1. Inspect prebuilt `.a` archives (`nm`, `strings`) and `versions.txt` before integrating runtime-loaded model formats.
2. Never call stateful C `*_init()` functions just to probe flash partitions; read raw headers with `esp_partition_read()`.
3. On ESP-IDF v5.5, verify `CONFIG_SPIRAM_MODE_QUAD=y` for CoreS3 and check `build/*.map` for legacy vs `driver_ng` I2C driver conflicts before flashing.
