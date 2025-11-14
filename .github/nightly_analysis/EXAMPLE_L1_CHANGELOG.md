# L1 Tests Changelog

This file is automatically updated by the nightly PR analysis job.

---

## PR #1235: Add unit tests for EPG engine

**Merged:** 2025-11-14T14:30:00Z

**Description:** Added comprehensive unit tests for the EPG engine module including parser and manager components. Tests cover normal operation, edge cases, and error handling scenarios.

**Changed Files:**
- `evo_tools/L1Tests/tests/epgengine/test_epg_parser.cpp`
- `evo_tools/L1Tests/tests/epgengine/test_epg_manager.cpp`
- `evo_tools/L1Tests/tests/epgengine/CMakeLists.txt`
- `evo_tools/L1Tests/tests/epgengine/mocks/mock_epg_database.h`
- `evo_tools/L1Tests/tests/epgengine/fixtures/epg_test_data.xml`

---

## PR #1220: Fix flaky test in core module

**Merged:** 2025-11-13T10:15:00Z

**Description:** Fixed timing-related flaky test in core module by adding proper synchronization and increasing timeout values.

**Changed Files:**
- `evo_tools/L1Tests/tests/core_4_0/test_thread_manager.cpp`

---
