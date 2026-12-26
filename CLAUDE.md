# Notes for Claude

## PocketKit updates always ship in Crate

Whenever PocketKit is updated, update the Crate app too, so the new PocketKit can be downloaded from inside Crate (Preferences > Plugins). Each time:

1. Raise PocketKit's version in pocketkit/CMakeLists.txt.
2. Raise Crate's version in package.json, and MARKETING_VERSION in ios/Crate.xcodeproj/project.pbxproj to match. Check the latest release first, in case the number is taken.
3. Push to main, which builds and publishes the release.
4. Check that the published Mac download contains the new PocketKit.

Crate installs PocketKit on Macs only. The Android app has the whole plug-in built in from the same source (`android/pocketkit`), so it follows by itself; run its ShellTest after changing PocketKit's window. The Pocket Kit screen in app/crate.html is separate code, so plugin changes don't reach it by themselves.
