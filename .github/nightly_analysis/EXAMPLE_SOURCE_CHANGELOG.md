# NETWORK Component Changelog

This file is automatically updated by the nightly PR analysis job.

---

## PR #1237: Fix memory leak in network module

**Merged:** 2025-11-14T15:45:00Z

**Purpose:** Fixed memory leak in UMS connection handling when closing connections. The leak was caused by not properly freeing buffer memory in error paths.

**Changed Files in network:**
- `network/UMS/src/ums_connection.c`
- `network/UMS/inc/ums_connection.h`
- `network/UMS/test/test_ums_connection.c`

**Change Type:** Implementation changes

---

## PR #1210: Add IPv6 support to network stack

**Merged:** 2025-11-12T09:20:00Z

**Purpose:** Added support for IPv6 addressing throughout the network stack, including socket creation, binding, and connection handling.

**Changed Files in network:**
- `network/UMS/src/ums_socket.c`
- `network/UMS/inc/ums_socket.h`
- `network/UMS/src/ums_address.c`
- `network/UMS/inc/ums_address.h`

**Change Type:** API and Implementation changes

---
