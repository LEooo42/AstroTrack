# AstroTrack firmware

- `controller/controller.ino` is the current ESP32 touchscreen prototype.
- `prototypes/AstroTrackTFT/AstroTrackTFT.ino` is the earlier display and touch prototype. Keep its three Arduino tabs together.
- `camera/camera.ino` is the camera controller scaffold.

Both touchscreen sketches require the ESP32 Arduino core and the local TFT-BAGO copy of the TFT9341Touch library attributed to Avi Hayun. The controller sketch includes that copy from `controller/src/third_party/`. The prototype sketch needs it installed as an Arduino library. On case-sensitive filesystems, make the installed copy's source include match the header's filename. To enable Wi-Fi and NTP, fill in the blank Wi-Fi settings in your local copy of `controller/src/system/config.h`.

The differential pan-tilt code in the original working folder is an external mechanical reference. Its source and license are available in the [upstream differential-pan-tilt repository](https://github.com/eyalabraham/differential-pan-tilt).
