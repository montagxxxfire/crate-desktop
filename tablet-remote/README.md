# Tablet Remote

An Android app that lets an iPhone (or anything with a modern browser) see, hear and control the
tablet over the same Wi-Fi. The phone needs no app: it scans a QR code and the tablet opens in Safari.
It is separate from Crate and shares no code with it.

* `ShareService` runs from Start to Stop. `WebServer` (port 8765) hands out the page in
  `assets/index.html` and swaps WebRTC details; video, sound and touches then go straight between
  the two devices, encrypted, with no outside server.
* The 12-letter code is only in the QR code (after the `#`, which browsers never send) and on the
  tablet's screen. Each side proves it has the code with an HMAC over the connection details.
* `ControlService` is an accessibility service, the only way Android lets an app tap and type in
  others. It does live drags, long presses and pinches, Back, Home, Recents, and typing.
* `Screen` copies the display, `Sound` what is playing (Android 10 or later; the microphone is never opened).

Build: `./gradlew assembleRelease` gives `app/build/outputs/apk/release/app-release.apk` (ARM).
The debug build is for x86_64 emulators.
