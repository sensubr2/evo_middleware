MHC_ACM Component L2 Test Cases
=================================

.. contents::
   :depth: 2
   :local:

Overview
--------

This document describes the L2 component-level test cases for the **MHC_ACM** appstore component.

The MHC_ACM component implements the Application Store subsystem for the middleware platform. It manages application catalogs, application information, download management, local data sources, DSMCC data sources, service access layer, and PAIT/XAIT parsing.

Component Under Test
--------------------

- **Location**: ``engine/MHC_ACM/appstore/code/``
- **Source files compiled**:

  - ``appcatalog.c`` — Application catalog management
  - ``appinfo.c`` — Application information management
  - ``manifest.c`` — JSON manifest file handling (CMAF 2.0)
  - ``downloadmanager.c`` — Application download management
  - ``dsmccdatasource.c`` — DSMCC data source handling
  - ``localdatasource.c`` — Local database operations
  - ``serviceaccesslayer.c`` — Service access layer for AppStore
  - ``httpdatasource.c`` — HTTP data source handling
  - ``parsepait.c`` — PAIT XML parsing
  - ``acmpaitdata.c`` — PAIT/XAIT data handling
L2 Framework Design
-------------------

All MHC_ACM appstore source files are compiled directly as real code. External dependencies are provided through the GMock framework:

- **Core_4_0CommonMock** — Mocks all Core API functions (``APIAlloc``, ``APIFree``, ``APIMalloc``, ``APIFFS_*``, ``APIOfs*``, and other ``API*`` functions)
- **core_4_0Client_cfgMock** — Mocks ``CLIENT_GetDcssReprogrammingConfiguration`` used by ``parsepait.c``
- **cmcf_evolutionMock** — Mocks ``SYSTEMUTIL_JSON_*`` functions used by ``manifest.c``

The **MHC_ACMCommonMock** is intentionally **not** included in the MultiMock — it mocks MHC_ACM's own public APIs, which are provided by the compiled source files.

Non-mockable linker dependencies (AppEngine context, application manager, iEngine XML parser, zlib unzip) are resolved via minimal ``extern "C"`` stubs in ``MHC_ACMTest.cpp``.

The hardcopy stub header ``version.h`` provides the ``MHC_ACM_VERSION_STRING`` and related macros required by ``acmver.c``. Note: ``acmver.c`` is excluded from ``src.mk`` because ``GetMhcAcmRcsId`` is already provided by ``core_4_0CommonMock.cpp`` to avoid a multiple-definition conflict.

Per-Source-File Test Suite Structure
--------------------------------------

Following the L2 per-source-file test placement policy (section 1.3.4 of l2-writer-agent.md),
tests are organised into one test file per source file under test:

- ``MHC_ACMTest.cpp`` / ``MHC_ACMTest.h`` — Shared fixture only (MultiMock, SetUp/TearDown); no test cases.
- ``downloadmanagerTest.cpp`` — Tests for ``downloadmanager.c``
- ``appcatalogTest.cpp`` — Tests for ``appcatalog.c``
- ``parsepaitTest.cpp`` — Tests for ``parsepait.c``
- ``acmpaitdataTest.cpp`` — Tests for ``acmpaitdata.c``

Test Cases
----------

downloadmanagerTest.cpp (4 tests)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 45 10 45
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - ``DownloadManager_SetEventHandler_ValidHandlerTestPositive``
     - PASS
     - Registers a valid event-handler function pointer. Verifies ``DownloadManager_SetEventHandler`` returns ``OK`` with no external API calls needed (pure state assignment).
   * - ``DownloadManager_SetEventHandler_NullHandlerTestPositive``
     - PASS
     - Registers a NULL handler. Verifies ``DownloadManager_SetEventHandler`` accepts NULL and returns ``OK``.
   * - ``DownloadManager_SetComponetHandler_ValidHandlerTestPositive``
     - PASS
     - Registers a valid component-notification handler via ``DownloadManager_SetComponetHandler``. Verifies ``OK`` is returned.
   * - ``DownloadManager_SetComponetHandler_NullHandlerTestPositive``
     - PASS
     - Registers a NULL component handler. Verifies ``DownloadManager_SetComponetHandler`` accepts NULL and returns ``OK``.

appcatalogTest.cpp (16 tests)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 45 10 45
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - ``AppCatalog_Create_ZeroSourcesTestNegative``
     - PASS
     - Calls ``AppCatalog_Create`` with ``maxSources=0``. Verifies immediate ``ERROR`` return with ``*catalog`` set to ``NULL``, without any ``APIMalloc`` call.
   * - ``AppCatalog_Create_AllocFailCatalogTestNegative``
     - PASS
     - Calls ``AppCatalog_Create`` with ``maxSources=1`` when the first ``APIMalloc`` (for the catalog struct) returns ``NULL``. Expects exactly one ``APIMalloc`` call. Verifies ``ERROR`` and ``NULL`` catalog.
   * - ``AppCatalog_Create_AllocFailSourcesTestNegative``
     - PASS
     - Calls ``AppCatalog_Create`` with ``maxSources=1`` when the first ``APIMalloc`` succeeds and the second (for the sources array) returns ``NULL``. Expects two ``APIMalloc`` calls and one ``APIFree`` call. Verifies ``ERROR`` and ``NULL`` catalog.
   * - ``AppCatalog_Create_ValidTestPositive``
     - PASS
     - Calls ``AppCatalog_Create`` with ``maxSources=1`` when both ``APIMalloc`` calls succeed. Expects two ``APIMalloc`` calls. Verifies ``OK`` return and non-NULL catalog pointer.
   * - ``AppCatalog_Destroy_NullCatalogTestNegative``
     - PASS
     - Calls ``AppCatalog_Destroy(NULL)``. Verifies immediate ``ERROR`` return with no memory operations.
   * - ``AppCatalog_SetEventHandler_ValidHandlerTestPositive``
     - PASS
     - Registers a valid event-handler via ``AppCatalog_SetEventHandler``. Verifies ``OK`` return with no external API calls (pure state assignment).
   * - ``AppCatalog_GetPaitTransponderNames_NullBufferTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitTransponderNames`` with a NULL ``entry_point_names`` buffer. Verifies immediate ``ERROR`` return with no API calls (PR #1702).
   * - ``AppCatalog_GetPaitTransponderNames_ZeroSizeTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitTransponderNames`` with ``entry_point_size=0``. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``AppCatalog_GetPaitTransponderNames_NullCountPtrTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitTransponderNames`` with a NULL ``entrypoint_count`` pointer. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``AppCatalog_GetPaitTransponderNames_ZeroCountTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitTransponderNames`` with ``*entrypoint_count=0``. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``AppCatalog_GetPaitTransponderNames_LoadFailTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitTransponderNames`` with valid parameters when ``APIFFS_Open`` returns ``FFS_ERR_FILE_NOT_FOUND``, causing ``ReadStoredPaitXmlData`` and then ``LoadPaitAppNode`` to fail. Verifies ``ERROR`` return (PR #1702).
   * - ``AppCatalog_GetPaitDefaultTuningData_NullBufferTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitDefaultTuningData`` with a NULL ``default_entry_point``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``AppCatalog_GetPaitDefaultTuningData_ZeroCountTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitDefaultTuningData`` with ``entrypoint_count=0``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``AppCatalog_GetPaitDefaultTuningData_LoadFailTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitDefaultTuningData`` with valid parameters when ``APIFFS_Open`` fails. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``AppCatalog_GetPaitDefaultEntryPointIndex_NullParamTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitDefaultEntryPointIndex(NULL)``. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``AppCatalog_GetPaitDefaultEntryPointIndex_LoadFailTestNegative``
     - PASS
     - Calls ``AppCatalog_GetPaitDefaultEntryPointIndex`` with a valid pointer when ``APIFFS_Open`` fails. Verifies ``ERROR`` return (PR #1702).

parsepaitTest.cpp (5 tests)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 45 10 45
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - ``GetStoredPAITVersion_NullVersionTestNegative``
     - PASS
     - Calls ``GetStoredPAITVersion(NULL)``. Verifies immediate ``ERROR`` return before any API call, exercising the null-pointer guard.
   * - ``GetStoredPAITVersion_AllocFailTestNegative``
     - PASS
     - Calls ``GetStoredPAITVersion`` when ``APIMalloc`` for the filename buffer returns ``NULL``. Expects exactly one ``APIMalloc`` call. Verifies ``ERROR`` return.
   * - ``GetStoredPAITVersion_FileOpenFailTestNegative``
     - PASS
     - Calls ``GetStoredPAITVersion`` when ``APIMalloc`` for the filename succeeds but ``APIFFS_Open`` returns ``FFS_ERR_FILE_NOT_FOUND``. Expects one ``APIMalloc``, one ``APIFFS_Open``, and one ``APIFree`` call. Verifies ``ERROR`` return.
   * - ``GetStoredPAITVersion_SuccessTestPositive``
     - PASS
     - Full success path: mocks ``APIMalloc`` x2, ``APIFFS_Open``, ``APIFFS_GetFileInfo`` (sets ``file_size=10``), ``APIFFS_Read`` (sets ``length=10``), ``APIFFS_Close``, and ``APIFree`` x2, with iengine XML stubs configured to return ``"PAIT"`` version ``"5"``. Verifies ``OK`` return and ``version == 5``.
   * - ``ProcessPAITXMLVersion_ValidVersionTestPositive``
     - PASS
     - Calls ``ProcessPAITXMLVersion`` with the iengine XML stubs configured for success (``g_ixmlStubs.parseSucceed = true``, ``nodeName = "PAIT"``, ``verNodeValue = "7"``). Verifies ``OK`` return and ``version == 7``.

acmpaitdataTest.cpp (8 tests)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 45 10 45
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - ``MhcAcmApiPaitGetDefaultTuningData_NullBufferTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultTuningData`` with a NULL ``default_entry_point``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultTuningData_ZeroCountTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultTuningData`` with ``entrypoint_count=0``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultTuningData_LoadFailTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultTuningData`` with valid parameters when ``APIFFS_Open`` fails. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_NullBufferTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with a NULL ``entry_point_names``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_ZeroCountTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with ``entrypoint_count=0``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_AllocFailTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with valid parameters when ``APIMalloc`` for the internal ``ep_buffer`` returns NULL. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return without reaching ``AppCatalog_GetPaitTransponderNames`` (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointIndex_NullParamTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointIndex(NULL)``. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointIndex_LoadFailTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointIndex`` with a valid pointer when ``APIFFS_Open`` fails. Verifies ``ERROR`` return (PR #1702).

**Total Test Cases: 33** (downloadmanager: 4, appcatalog: 16, parsepait: 5, acmpaitdata: 8)

Build Configuration
-------------------

Build using the standard L2 commands from ``evo_tools/L2Tests/``:

.. code-block:: bash

   cmake -S . -B build_MHC_ACM -DCOMPONENT="MHC_ACM"
   cmake --build build_MHC_ACM -- VERBOSE=1
   ./build_MHC_ACM/tests/MHC_ACM/Evo_MHC_ACM_Test

Key compile-time defines: ``-DFEATURE_APPSTORE``, ``-DMW_PROCESS``, ``-DFEATURE_CMAF``, ``-DFEATURE_CMAF_2_0``, ``-DFEATURE_APPSTORE_HTTPDOWNLOAD``, ``-DAPI=40``.
