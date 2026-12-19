# Noctalia nightly manifest

Replay base: `ae3b4aec4ab5cc00ddeae131640d9df5536992b6`.

| Order | Fork branch                            | Commit                                     |
| ----- | -------------------------------------- | ------------------------------------------ |
| 1     | `feat/bar-trigger-size`                | `5803edd7d70f65ddeefda535470adbe539a026ad` |
| 2     | `perf/screenshot-png-encode`           | `386e24d5030ba2ff88610babc3f8e7aaf9f3c4a7` |
| 3     | `perf/translation-only-transforms`     | `194aaff0f95a74a9265c7f200eead559ce8295e9` |
| 4     | `perf/bar-layout-invalidation`         | `1471ae92095d3b1526ea2818dda6da542cc2a1a5` |
| 5     | `feat/screen-corners-compositor-align` | `8f998c855d65d632b798f16979d31ce161756b9e` |
| 6     | `fix/umbriel-launch-handoff`           | `bb2deb5edf50d938ef5f019c3a5dbf81268ac3c3` |

All six members were merged with `--no-ff` in this order. No member conflict or cumulative replay conflict occurred.

`fix/screenshot-annotation-ime` was retired after landing upstream in [#5786](https://github.com/noctalia-dev/noctalia/pull/5786) (`c72e80d26`).

Open upstream PRs: [#5787](https://github.com/noctalia-dev/noctalia/pull/5787) for `perf/screenshot-png-encode`.

See [branch ownership](branch-ownership.md).
