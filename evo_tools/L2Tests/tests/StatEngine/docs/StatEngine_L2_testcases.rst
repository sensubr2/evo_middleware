StatEngine Component L2 Test Cases
===================================

Component Overview
------------------

:Component:        StatEngine
:Source Directory: ``engine/StatEngine/``
:Test Directory:   ``evo_tools/L2Tests/tests/StatEngine/``
:Mock Directory:   ``evo_tools/L2Mocks/core_4_0/``, ``evo_tools/L2Mocks/ucos_wrap/``

The StatEngine (Statistics Engine) component tracks viewing patterns,
channel-change history, and standby events. It provides a client
registration API (SEINIT), a database layer (SEDBM), a query layer
(SEQUERY), and a configuration API (SECONFIG). All source files are
compiled as real code in the L2 test build.

L2 Framework
------------

**Compiled source files (src.mk):**

- ``secore.c``      — task creation and event dispatch
- ``sepersistentstore.c`` — persistent-store abstraction (NVRAM / FFS)
- ``sehpquery.c``   — HP-layer query helpers (malloc/free bridges)
- ``senvramservices.c`` — NVRAM read/write services
- ``seffsservices.c`` — FFS read/write services
- ``setimer.c``     — timer management
- ``sefeeder.c``    — event feeder API
- ``seinit.c``      — client registration and notification
- ``sedbm.c``       — channel-change database
- ``sequery.c``     — query API
- ``seconfig.c``    — configuration API
- ``seutil.c``      — utility helpers
- ``feed.c``        — feed handler

**External dependencies mocked via GMock:**

- ``Core_4_0CommonMock`` — ``APIRequestNVRAM``, ``APIReadNVRAM``,
  ``APIWriteNVRAM``, ``APIFFS_Open``, ``APIFFS_Close``, ``APIFFS_Read``,
  ``APIFFS_Write``, ``APISetTimerCallback``, ``APIClearTimerCallback``,
  ``APIMalloc``, ``APIFree``, ``APIGetNVRAMSize``, ``OSQEasyPost``,
  ``OSGetTaskID``
- ``ucos_wrapCommonMock`` — ``OSAddTask``, ``OSSemCreate``, ``OSSemPend``,
  ``OSSemPost``, ``OSTimeGet``, ``OSQCreate``, ``OSQPend``,
  ``OSSyncResponse``, ``OSFreeMsgBuffer``, ``task_sync_sem``

Test Cases Summary
------------------

.. list-table::
   :widths: 35 10 55
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - SEINIT_AddClient_NullClientParamsTestNegative
     - PASS
     - NULL ``client_params`` is rejected before any list access;
       returns ``SESTATUS_ERROR``.
   * - SEINIT_AddClient_NullHandleTestNegative
     - PASS
     - NULL ``handle`` is rejected before any list access;
       returns ``SESTATUS_ERROR``.
   * - SEINIT_AddClient_ValidParamsTestPositive
     - PASS
     - Valid ``client_params`` and ``handle`` successfully register the
       client in the first free slot; returns ``SESTATUS_OK``.
   * - SEINIT_RemoveClient_ValidHandleTestPositive
     - PASS
     - A handle obtained from ``SEINIT_AddClient`` is accepted;
       the slot is cleared and ``SESTATUS_OK`` is returned.
   * - SEINIT_RemoveClient_InvalidHandleTestNegative
     - PASS
     - A handle whose index equals ``SE_MAX_NUM_CLIENT`` (out of range)
       is rejected; returns ``SESTATUS_ERROR``.
   * - SEINIT_NotifyClient_ZeroEventTestNegative
     - PASS
     - Event value 0 is an invalid sentinel; returns ``SESTATUS_ERROR``
       without iterating the client list.
   * - SEINIT_NotifyClient_ValidEventNoCallbacksTestPositive
     - PASS
     - A non-zero event with an empty client list (no registered
       callbacks) completes the iteration and returns ``SESTATUS_OK``.

**Total test cases: 7**

Build and Run
-------------

.. code-block:: bash

   cd evo_tools/L2Tests
   cmake -S . -B build_StatEngine -DCOMPONENT="StatEngine"
   cmake --build build_StatEngine -- VERBOSE=1
   ./build_StatEngine/tests/StatEngine/Evo_StatEngine_Test
