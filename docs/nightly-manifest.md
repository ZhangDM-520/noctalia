# Noctalia nightly manifest

This branch is rebuilt from `upstream/main` on each replay. Membership includes every `origin` branch except `main` and `nightly`.

- **Upstream base (`noctalia-dev/noctalia` `main`)**: `75567806512148785942533c525e9a6f11d6ee3b`
- **Replay date**: 2026-12-26

| Order | Fork branch                            | Pinned SHA                                 | Stack base | Upstream PR |
| ----- | -------------------------------------- | ------------------------------------------ | ---------- | ----------- |
| 1     | `feat/bar-trigger-size`                | `931e3a6d9ef259ce8b8ed40c2cf6d4b6850194c9` | —          | —           |
| 2     | `perf/screenshot-png-encode`           | `b70414992767c22c8459c1e04eb5c7112dba5a72` | —          | #5787       |
| 3     | `perf/translation-only-transforms`     | `dafb7d1b7c684c3ea945f045e83e97050ae23150` | —          | —           |
| 4     | `perf/bar-layout-invalidation`         | `795e97e8edb63a934dda7cb0c53887be2bccd96c` | —          | —           |
| 5     | `feat/screen-corners-compositor-align` | `651397f8b288c182190f73f1fdbb4395b68164f8` | —          | —           |
| 6     | `fix/umbriel-launch-handoff`           | `b3ba108e6526fef26ec72e387a96ba10ae6b5fd6` | —          | —           |

## Applied conflict resolutions

None. All 6 members merged cleanly against `75567806512148785942533c525e9a6f11d6ee3b` and cumulatively.

See [branch ownership](branch-ownership.md) for member ownership.
