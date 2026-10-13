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

appcatalogTest.cpp (20 tests)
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
   * - ``AppCatalog_Destroy_ValidCatalogTestPositive``
     - PASS
     - Creates an idle catalog successfully, then destroys it. Verifies ``OK`` and one ``APIFree`` each for its source array and catalog structure.
   * - ``AppCatalog_GetPaitTransponderNames_ValidDataTestPositive``
     - PASS
     - Loads a matching application with four independent universal transponders and complete property sets. Requests four names with ``entry_point_size=EPGE_NV_MAX_SATELLITE_NAME`` and a buffer of four slots. Verifies ``OK``, returned count four, and ``TestSat``, ``EastSat``, ``WestSat``, and ``NorthSat`` at their fixed-width offsets.
   * - ``AppCatalog_GetPaitDefaultTuningData_ValidDataTestPositive``
     - PASS
     - Loads a matching application with four independent universal transponders and distinct complete tuning properties. Requests four records and verifies success and seven literal fields independently for each record: frequency, symbol rate, modulation, FEC inner, orbital position, west/east flag, and polarisation.
   * - ``AppCatalog_GetPaitDefaultEntryPointIndex_ValidIndexTestPositive``
     - PASS
     - Loads a matching application with four independent universal transponders and ``default_index="0"``. Verifies ``OK`` and returned index zero.

parsepaitTest.cpp (26 tests)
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
   * - ``ReadStoredPaitXmlData_NullXmlDataTestNegative``
     - PASS
     - Calls ``ReadStoredPaitXmlData`` with a NULL XML output pointer. Verifies ``ERROR``, preserves the other output parameter, and makes no external API calls.
   * - ``ReadStoredPaitXmlData_NullXmlLengthTestNegative``
     - PASS
     - Calls ``ReadStoredPaitXmlData`` with a NULL length output pointer. Verifies ``ERROR``, preserves the XML pointer, and makes no external API calls.
   * - ``ReadStoredPaitXmlData_OpenFailTestNegative``
     - PASS
     - Simulates ``APIFFS_Open`` returning ``FFS_ERR_FILE_NOT_FOUND``. Verifies ``ERROR`` and both valid output parameters are reset.
   * - ``ReadStoredPaitXmlData_FileInfoFailTestNegative``
     - PASS
     - Simulates ``APIFFS_GetFileInfo`` returning an I/O error. Verifies the file is closed and ``ERROR`` is returned with empty outputs.
   * - ``ReadStoredPaitXmlData_EmptyFileTestNegative``
     - PASS
     - Reports a zero-byte file. Verifies the file is closed without allocating or reading, and the outputs remain empty.
   * - ``ReadStoredPaitXmlData_AllocFailTestNegative``
     - PASS
     - Simulates allocation failure for the file buffer. Verifies the file is closed, no read is attempted, and ``ERROR`` is returned.
   * - ``ReadStoredPaitXmlData_ReadFailTestNegative``
     - PASS
     - Simulates a read I/O error. Verifies the file is closed, the allocated buffer is freed, and the outputs remain empty.
   * - ``ReadStoredPaitXmlData_ShortReadTestNegative``
     - PASS
     - Simulates a successful but incomplete read. Verifies the file is closed, the allocated buffer is freed, and ``ERROR`` is returned.
   * - ``ReadStoredPaitXmlData_SuccessTestPositive``
     - PASS
     - Reads a complete PAIT XML payload. Verifies the returned pointer, exact byte count and payload, zeroed termination space, and that ownership of the buffer remains with the caller.
   * - ``ProcessApplicationList_EmptyApplicationsTestPositive``
     - PASS
     - Parses a valid empty ``applications`` element with a count of zero. Verifies a successful, empty ``AppInfoList`` is returned and destroyed.
   * - ``ProcessApplicationList_ListAllocationFailTestNegative``
     - PASS
     - Simulates failure to allocate the component's application list. Verifies ``ERROR`` and a NULL output list before XML or client dependencies are accessed.
   * - ``ProcessApplicationDesc_ValidAttributesTestPositive``
     - PASS
     - Parses application type, provider ID, application ID, version, and genre attributes. Verifies converted values and cloned strings.
   * - ``ProcessApplicationDesc_MissingAttributesTestNegative``
     - PASS
     - Exercises a descriptor with no attributes. The parser has no failure return path and treats missing values as empty; verifies the zeroed fields and NULL optional strings.
   * - ``ExtractTransponderTuningData_CompleteEntryTestPositive``
     - PASS
     - Parses four independent transponders, each containing all required tuning properties and a distinct name. Requests four entries and verifies decimal/hex conversion into all seven expected tuning fields for each output structure.
   * - ``ExtractTransponderTuningData_MissingPropertyTestNegative``
     - PASS
     - Omits a required tuning property. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA`` and that partially parsed output is cleared.
   * - ``ExtractTransponderDefaultIndex_ValidAttributeTestPositive``
     - PASS
     - Reads ``default_index="2"`` and verifies ``OK`` with the output index set to 2.
   * - ``ExtractTransponderDefaultIndex_MissingAttributeTestNegative``
     - PASS
     - Omits ``default_index``. Verifies ``ERROR`` and confirms the caller's output value remains unchanged.
   * - ``ExtractTransponderNames_CompleteEntryTestPositive``
     - PASS
     - Parses four independent transponders, each containing all eight required properties. Requests four names with 32-byte slots and verifies ``OK``, an extracted count of four, and ``LivingRoom``, ``EastSat``, ``WestSat``, and ``NorthSat`` in their respective slots.
   * - ``ExtractTransponderNames_MissingPropertyTestNegative``
     - PASS
     - Provides a transponder name but omits required tuning properties. Verifies ``ERROR`` and no reported extracted entries.
   * - ``ProcessXMLData_ValidEmptyDocumentTestPositive``
     - PASS
     - Parses a PAIT document containing an empty applications list. Verifies successful document-to-list integration and list cleanup.
   * - ``ProcessXMLData_ParseFailTestNegative``
     - PASS
     - Simulates an XML parser failure. Verifies ``ERROR``, resets the output list to NULL, and frees the document handle.

acmpaitdataTest.cpp (11 tests)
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
   * - ``MhcAcmApiPaitGetDefaultTuningData_ValidDataTestPositive``
     - PASS
     - Loads a PAIT XML document containing four complete universal-LNB transponder entries, each with eight properties. Requests four entry points and independently verifies success and all seven tuning fields for each caller structure.
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_NullBufferTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with a NULL ``entry_point_names``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_ZeroCountTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with ``entrypoint_count=0``. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_AllocFailTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointName`` with valid parameters when ``APIMalloc`` for the internal ``ep_buffer`` returns NULL. Verifies ``PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER`` return without reaching ``AppCatalog_GetPaitTransponderNames`` (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointName_ValidDataTestPositive``
     - PASS
     - Loads a PAIT XML document containing four complete transponder entries. Requests four names and verifies success and the literal names ``TestSat``, ``EastSat``, ``WestSat``, and ``NorthSat`` in separate ``EPGE_NV_MAX_SATELLITE_NAME`` slots.
   * - ``MhcAcmApiPaitGetDefaultEntryPointIndex_NullParamTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointIndex(NULL)``. Verifies immediate ``ERROR`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointIndex_LoadFailTestNegative``
     - PASS
     - Calls ``MhcAcmApiPaitGetDefaultEntryPointIndex`` with a valid pointer when ``APIFFS_Open`` fails. Verifies ``ERROR`` return (PR #1702).
   * - ``MhcAcmApiPaitGetDefaultEntryPointIndex_ValidIndexTestPositive``
     - PASS
     - Loads a PAIT XML document containing four transponders with ``default_index="0"``. Verifies success and the parsed index is returned.

**Total Test Cases: 61** (downloadmanager: 4, appcatalog: 20, parsepait: 26, acmpaitdata: 11)

Build Configuration
-------------------

Build using the standard L2 commands from ``evo_tools/L2Tests/``:

.. code-block:: bash

   cmake -S . -B build_MHC_ACM -DCOMPONENT="MHC_ACM"
   cmake --build build_MHC_ACM -- VERBOSE=1
   ./build_MHC_ACM/tests/MHC_ACM/Evo_MHC_ACM_Test

Key compile-time defines: ``-DFEATURE_APPSTORE``, ``-DMW_PROCESS``, ``-DFEATURE_CMAF``, ``-DFEATURE_CMAF_2_0``, ``-DFEATURE_APPSTORE_HTTPDOWNLOAD``, ``-DAPI=40``.
