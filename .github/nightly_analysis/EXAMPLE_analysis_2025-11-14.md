# Nightly PR Analysis Summary

**Analysis Period:** 2025-11-13 08:00 PM IST to 2025-11-14 08:00 PM IST

**Total PRs Merged:** 3

---

## Summary by Category

- **Workflow Updates:** 1 PRs
- **L1 Test Changes:** 1 PRs
- **L3 Test Changes:** 0 PRs
- **Documentation:** 1 PRs
- **Source Code Changes:** 2 PRs

---

## Detailed Breakdown

### Workflow Updates

#### PR #1234: Add conditional workflow execution for PR checks

**Merged by:** @developer1

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/1234

**Files Changed:** 2

<details>
<summary>View changed files</summary>

- `.github/workflows/pull_request_workflow.yml`
- `.github/CONDITIONAL_WORKFLOW_EXECUTION.md`

</details>

---

### L1 Test Changes

#### PR #1235: Add unit tests for EPG engine

**Merged by:** @developer2

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/1235

**Files Changed:** 5

<details>
<summary>View changed files</summary>

- `evo_tools/L1Tests/tests/epgengine/test_epg_parser.cpp`
- `evo_tools/L1Tests/tests/epgengine/test_epg_manager.cpp`
- `evo_tools/L1Tests/tests/epgengine/CMakeLists.txt`
- `evo_tools/L1Tests/tests/epgengine/mocks/mock_epg_database.h`
- `evo_tools/L1Tests/tests/epgengine/fixtures/epg_test_data.xml`

</details>

---

### Documentation Changes

#### PR #1236: Update README with build instructions

**Merged by:** @developer3

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/1236

**Files Changed:** 2

<details>
<summary>View changed files</summary>

- `README.md`
- `.github/BUILD_INSTRUCTIONS.md`

</details>

---

### Source Code Changes

#### PR #1237: Fix memory leak in network module

**Merged by:** @developer1

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/1237

**Files Changed:** 3

<details>
<summary>View changed files</summary>

- `network/UMS/src/ums_connection.c`
- `network/UMS/inc/ums_connection.h`
- `network/UMS/test/test_ums_connection.c`

</details>

---

#### PR #1238: Add support for new video codec in player

**Merged by:** @developer4

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/1238

**Files Changed:** 8

<details>
<summary>View changed files</summary>

- `player/AVCU/src/avcu_decoder.c`
- `player/AVCU/src/avcu_codec_manager.c`
- `player/AVCU/inc/avcu_codec_types.h`
- `player/AVCU/inc/avcu_decoder.h`
- `player/AVCU/src/codecs/hevc_decoder.c`
- `player/AVCU/src/codecs/hevc_decoder.h`
- `player/AVCU/test/test_codec_manager.c`
- `player/AVCU/docs/SUPPORTED_CODECS.md`

</details>

---
