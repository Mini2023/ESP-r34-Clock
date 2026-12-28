# Ship v1.0.0

- [ ] In **Settings → Actions → General**, enable GitHub Actions and allow GitHub-authored actions. The default token can stay read-only. Policies must allow the release job to request `contents: write` and the Pages job to request `pages: write` and `id-token: write`. No personal token is needed.
- [ ] In **Settings → Pages → Build and deployment**, set **Source** to **GitHub Actions**. Under **Settings → Environments → github-pages**, allow the **tag** pattern `v*` if deployment rules restrict refs.
- [ ] Add the [installer URL](https://mini2023.github.io/ESP-r34-Clock/) and topics `esp32`, `cyd`, `cheap-yellow-display`, `platformio`, `home-assistant`, `pixel-art` in the repository's **About** settings.
- [ ] Review the MIT attribution, third-party notices and [changelog](../CHANGELOG.md). Confirm the repository is public before announcing it.
- [ ] Check a fresh CYD without an SD card and a non-erasing update on a configured board. Confirm QR login, language persistence and saved media.
- [ ] Commit the reviewed firmware and release files to `main`, push, and wait for **CI** to pass. Tag the tested commit from a clean checkout.

```bash
git switch main
git pull --ff-only origin main
git status --short
git tag -a v1.0.0 -m "ESP-r34-Clock v1.0.0"
git push origin refs/tags/v1.0.0
```

- [ ] Check **Release and deploy installer** in Actions. Download all six assets from the [release](https://github.com/Mini2023/ESP-r34-Clock/releases/tag/v1.0.0) into one folder and run `sha256sum -c checksums.sha256`. Test the [live installer](https://mini2023.github.io/ESP-r34-Clock/) in Chrome or Edge. Leave **Erase device** unchecked for updates. The merged image is for fresh installations only.
