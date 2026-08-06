HDI_CDI_SHIM_2_0 Component L2 Test Cases
=========================================

.. contents::
   :depth: 2
   :local:

Overview
--------

This document describes the L2 component-level test cases for the **HDI_CDI_SHIM_2_0**
(SHIM 2.0) component.

The HDI_CDI_SHIM_2_0 component implements the Hardware Device Interface (HDI) to Common
Device Interface (CDI) conversion layer.  It is the gateway through which all middleware
driver interactions are routed.  The ``shim_init.c`` module handles component
initialisation (``HDIInit``) and operating mode management (``HDISetOperatingMode``).

Component Under Test
--------------------

- **Location**: ``HAL/HDI_CDI_SHIM_2_0/code/``
- **Source files compiled**: All unconditionally compiled source files from
  ``HAL/HDI_CDI_SHIM_2_0/code/src.mk`` (files not guarded by a ``FEATURE_`` check),
  covering all component subsystems: audio, video, demux, graphics, HDMI, NVRAM, modem,
  power, section filter, CI-CAM, VBI, and the core SHIM init module.

L2 Framework Design
-------------------

All component source files are compiled directly as real code.  External dependencies
are handled as follows:

- **OS functions** (semaphores, queues, task IDs, timers) — provided through
  ``ucos_wrapCommonMock`` in the ``ShimInitMultiMock``.
- **Core 4.0 API functions** (``CORE*``) — provided through ``Core_4_0CommonMock``
  in the ``ShimInitMultiMock``.
- **CDI proxy calls** (``iCDIP_open``, ``iCDIP_ioctl_wait``, ``iCDIP_close``) — resolved
  through minimal ``extern "C"`` stubs in ``HDI_CDI_SHIM_2_0Test.cpp`` that return success
  (``1`` for open, ``0`` for ioctls/close).
- **External symbols** (``xdvbci_*``, ``XI64*``, ``HDSurface_attach``,
  ``CoreDebug``, ``driver_sync_sem``) — resolved through ``extern "C"`` stubs.

The ``HDI_CDI_SHIM_2_0CommonMock`` is intentionally **not** included in the MultiMock —
it mocks this component's own public APIs, which are provided by the compiled source.

**L2 environment behaviour**: CDI device nodes (``/dev/cinch``, ``/dev/audioout``, etc.)
are not available in the L2 test environment.  POSIX ``open()`` calls to these paths
return ``-1``.  Test cases that exercise code paths requiring CDI device opens verify
that the function returns ``NOT_OK``.

Key compile-time decisions:

- ``SHIM_RUNTIME_DEBUG_SUPPORT`` is **not** defined → all ``SYS_DBG``/``VBI_DBG`` debug
  macros expand to empty.
- ``SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT`` is **not** defined → passive standby and
  shutdown power paths are excluded from the compiled code paths under test.
- ``SHIM_CONFIG_POWER_HELPER_SUPPORT`` is **not** defined → ``SHIMPower_ControlOutputs``
  is called directly from ``HDISetOperatingMode``.
- ``HDI_FAKE_NVRAM`` is defined → NVRAM initialisation bypasses the POSIX
  ``open("/dev/nvram")`` call.

The hardcopy stub headers provided in the test directory are:

- ``swconfig.h`` — Platform configuration constants and feature enable flags.
- ``stropts.h`` — STREAMS interface stub (forwards to ``sys/ioctl.h``).

Test Cases
----------

.. list-table::
   :widths: 55 10 35
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - ``HDIInit_NullParamTestNegative``
     - PASS
     - Calls ``HDIInit(NULL)``.  Verifies immediate ``PARAMETER_ERROR`` return before any external sub-system init call, exercising the null-pointer guard.
   * - ``HDIInit_ValidInitTestPositive``
     - PASS
     - Calls ``HDIInit`` with a valid ``self_test_result_p`` pointer.  CDI device opens fail in the L2 environment (no hardware), so sub-init functions return ``NOT_OK`` and ``HDIInit`` returns ``NOT_OK``.  Verifies that ``f_operatingMode`` is still set to ``STANDBY_MODE`` by the internal ``SystemInit`` call.
   * - ``HDISetOperatingMode_NormalModeTestPositive``
     - PASS
     - Calls ``HDISetOperatingMode(NORMAL_MODE)``.  Verifies ``f_operatingMode`` is updated to ``NORMAL_MODE``.  ``SHIMPower_ControlOutputs(NORMAL_MODE)`` fails in the L2 environment because CDI audio/video device opens fail, so ``NOT_OK`` is returned.
   * - ``HDISetOperatingMode_StandbyModeTestPositive``
     - PASS
     - Calls ``HDISetOperatingMode(STANDBY_MODE)``.  Verifies ``f_operatingMode`` is updated to ``STANDBY_MODE`` and ``OK`` is returned.  The STANDBY close-device path does not require device opens (fds are already ``-1``), so ``SHIMPower_ControlOutputs`` succeeds.
   * - ``HDISetOperatingMode_PassiveStandbyModeTestPositive``
     - PASS
     - Calls ``HDISetOperatingMode(PASSIVE_STANDBY_MODE)`` with ``SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT`` undefined.  Verifies ``IsBoxWakupFromPstandbySuspend`` is set to ``TRUE``.  ``SHIMPower_ControlOutputs`` fails in the L2 environment, so ``NOT_OK`` is returned.
   * - ``HDISetOperatingMode_ShutdownModeTestPositive``
     - PASS
     - Calls ``HDISetOperatingMode(SHUTDOWN_MODE)`` with ``SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT`` undefined (bare break — ``f_operatingMode`` not updated).  ``SHIMPower_ControlOutputs`` fails in the L2 environment because CDI device opens fail, so ``NOT_OK`` is returned.
   * - ``HDISetOperatingMode_InvalidModeTestNegative``
     - PASS
     - Calls ``HDISetOperatingMode`` with an unrecognised mode value (99).  Verifies ``PARAMETER_ERROR`` is returned and ``f_operatingMode`` is unchanged.

**Total Test Cases: 7**

Build Configuration
-------------------

Build using the standard L2 commands from ``evo_tools/L2Tests/``:

.. code-block:: bash

   cmake -S . -B build_HDI_CDI_SHIM_2_0 -DCOMPONENT="HDI_CDI_SHIM_2_0"
   cmake --build build_HDI_CDI_SHIM_2_0 -- VERBOSE=1
   ./build_HDI_CDI_SHIM_2_0/tests/HDI_CDI_SHIM_2_0/Evo_HDI_CDI_SHIM_2_0_Test

Key compile-time defines: ``-DSYSTEM_SUPPORTED``, ``-DSYSTEM_ACTIVE``,
``-DDIAG_DEBUG_LEVEL=0``, ``-DIS_LITTLE_ENDIAN``, ``-DCPU_LITTLE_ENDIAN``,
``-DL2_TEST_BUILD``, ``-DHDI_FAKE_NVRAM``.
