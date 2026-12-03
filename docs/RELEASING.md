# Releasing OpenCraft

`.github/workflows/release.yml` builds a draft GitHub release when a tag starting with `v` is pushed. It does not publish that draft.

## Cut a release

1. Wait until CI on the commit you want is green.
2. Tag that commit. The tag has to start with `v`.

```sh
git tag v0.1.0
git push origin v0.1.0
```

3. Wait for the Release workflow to finish.
4. Open the draft release for that tag.
5. Check the archives and `SHA256SUMS`, then publish the draft.

Publishing is a manual step. The workflow leaves the release as a draft so it can be reviewed first.

The workflow's `contents: write` permission is set only on the job that creates the draft. If that job fails with a permissions error, the repository's Actions setting is still "read repository contents". That setting is a ceiling: the workflow cannot raise it. Change it to read and write for the `GITHUB_TOKEN` before the next tag.

## Artifacts

Archives are named `opencraft-<tag>-<os>-<arch>.tar.gz` on Linux and macOS, and `.zip` on Windows.

| Archive | Platform |
| --- | --- |
| `opencraft-<tag>-linux-x64.tar.gz` | Linux x64 |
| `opencraft-<tag>-linux-arm64.tar.gz` | Linux arm64 |
| `opencraft-<tag>-macos-arm64.tar.gz` | Apple Silicon |
| `opencraft-<tag>-macos-x64.tar.gz` | Intel Mac |
| `opencraft-<tag>-windows-x64.zip` | Windows x64, when that build succeeds |
| `opencraft-<tag>-windows-arm64.zip` | Windows arm64, when that build succeeds |
| `SHA256SUMS` | SHA256 of every archive attached to the release |

Each archive contains:

- `mcc` (or `mcc.exe`), the client
- `opencraft-server` (or `opencraft-server.exe`)
- `resources/`, the files the client loads

Start the client from the extracted directory. It looks for `resources/` in the working directory.

```sh
./mcc
```

The server does not load `resources/`:

```sh
./opencraft-server --port 25570 --world world
```

Linux and macOS binaries link the system zlib and SQLite libraries. The client also links the platform graphics libraries (X11 and OpenGL on Linux, Cocoa and OpenGL on macOS). Those libraries are not inside the archive.

Windows jobs stay in the workflow with `continue-on-error`. The client, server, and shared wire code use POSIX sockets, pthreads, and `unistd.h`, so those builds fail and their archives are absent until that code is ported.

## What CI does not prove

GitHub-hosted runners do not provide NVIDIA, AMD, or Intel GPUs. CI shows that the project compiles and that the headless tests pass (`tick_test`, `session_test`, and `save_format_test`). It does not show how the game behaves on a particular graphics driver.

The Linux x64 job also runs `.agents/test.sh` under Xvfb with a software renderer. That script passes about two times in three because the second Enter on the title screen is sometimes dropped. CI retries it up to three times. A software-renderer screenshot is not coverage of a GPU vendor.
