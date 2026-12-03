# AstroTrack firmware

- `controller/controller.ino` is the current ESP32 touchscreen prototype.
- `prototypes/AstroTrackTFT/AstroTrackTFT.ino` is the earlier display and touch prototype. Keep its three Arduino tabs together.
- `camera/camera.ino` is the camera controller scaffold.

Both touchscreen sketches require the ESP32 Arduino core and the local TFT-BAGO copy of the TFT9341Touch library attributed to Avi Hayun. The controller sketch includes that copy from `controller/src/third_party/`. The prototype sketch needs it installed as an Arduino library. On case-sensitive filesystems, make the installed copy's source include match the header's filename. To enable Wi-Fi and NTP, fill in the blank Wi-Fi settings in your local copy of `controller/src/system/config.h`.

The controller also includes [Astronomy Engine](https://github.com/cosinekitty/astronomy) v2.1.19 by Don Cross (MIT license), unmodified, in `controller/src/third_party/astronomy/`. The library cannot read the ESP32 clock by itself, so its built-in clock function is turned off with `-DASTRONOMY_ENGINE_NO_CURRENT_TIME`, and the firmware passes it the NTP time instead. PlatformIO gets this flag from `platformio.ini` at the repository root. The Arduino IDE gets it from `controller/build_opt.h`, which must stay next to `controller.ino`.

To build with PlatformIO, open the repository root in VS Code and use the `controller` environment. Its settings match the Arduino IDE setup: ESP32 Dev Module and Arduino core 2.0.17.

To check the library on the device, open INFO, then TEST. The page compares the library with five published reference values from USNO, NASA and JPL Horizons, and shows PASS or FAIL for each. It also shows a live sky table for the site set in `config.h`, which needs Wi-Fi for the time. The serial monitor (115200 baud) logs each calculated value, the reference value and the difference.

The differential pan-tilt code in the original working folder is an external mechanical reference. Its source and license are available in the [upstream differential-pan-tilt repository](https://github.com/eyalabraham/differential-pan-tilt).
