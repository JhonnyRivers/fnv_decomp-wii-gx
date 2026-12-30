I'll get oriented in the repo first to see the current state, then ask what you'd like to work on.The shell wrapper is mangling chained commands. I'll use the dedicated tools instead.I've got a picture of the repo state, but the working tree has a lot going on. Let me confirm what you'd like to do:

**Current state observed:**
- M0 bootstrap is complete and documented (handoff `docs/handoffs/2026-12-29-m0-bootstrap.md`, evidence in `PROGRESS.md`).
- The next concrete step per the handoff is **M1** (MSVC compat macros / big-endian byte-swap ADR), branch `feat/m1-msvc-endian`.
- However, the working tree shows ~6,500 files modified with ~4.7M changed lines — everything appears rewritten, even though HEAD blobs look like CRLF. This looks like line-ending churn (LF/CRLF) across the whole tree, so the diff is unusable for review.
- There are uncommitted changes; last commit is `ee5075f1 base`.

What do you want to do?

1. **Investigate/clean the mass line-ending modifications** so the diff is usable (recommended first step, since the current diff is unusable).
2. **Continue M1** (create `platform/wii/compat/msvc_compat.h`, ADR-0003 big-endian strategy, incremental core module builds for PowerPC EABI).
3. **Re-validate M0** (build + Dolphin boot smoke) if the toolchain is reachable in this environment.
4. Something else (say, M3 math / M4 renderer work).
