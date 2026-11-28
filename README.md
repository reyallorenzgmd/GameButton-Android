# Game Button Only — Android build attempt

This is an experimental, visual-only Geode mod prototype inspired by the Game/OBS toggle in OBS Jukebox.

- It does **not** route, capture, or separate audio.
- It has not yet been compiled or tested in Geometry Dash.
- The included GitHub Actions workflow attempts an Android 64-bit build and uploads the resulting `.geode` file as a workflow artifact if compilation succeeds.

## Build from a phone using GitHub Actions

1. Create a new GitHub repository and upload the contents of this folder (keep the `.github/workflows/android.yml` path intact).
2. Open the repository's **Actions** tab.
3. Select **Build Android Geode mod** and run the workflow, or wait for the first push build.
4. If the run succeeds, open that run and download the `GameButton-Android64` artifact.
5. The artifact should contain the `.geode` package. If the build fails, open the run's build log; the source may need fixes before it can be installed.

The Geode build action and Android64 target are documented by the Geode SDK project: https://github.com/geode-sdk/build-geode-mod
