========================================================================
Girgit - Dynamic Update (DU) Targeting System
========================================================================

:Author: Code Designer Agent
:Date: 2026-04-09
:Version: 1.0
:Status: Completed
:Module: girgit.c
:Component: AppEngine

.. _index:

Index
=====

1. `Overview`_ - Feature overview and key design decisions
2. `Component Architecture`_ - System components and their relationships
3. `Data Flow`_ - DU targeting operational flow
4. `API Reference`_ - Public API functions
5. `Implementation Details`_ - Files, modules, and key structures
6. `Threads Involved`_ - Thread execution context and safety
7. `Memory Details`_ - Memory allocation and management

----

.. _Overview:

Overview
========

The Girgit module provides Dynamic Update (DU) targeting functionality for the AppEngine component of the evo_middleware system. It manages the reception, validation, storage, and application of dynamic updates delivered via EMM (Entitlement Management Messages) from the broadcast stream.

**Key Features:**

- **DU Configuration Management**: Handles loading and removal of dynamic updates through EMM messages
- **Version Control**: Tracks current and new configuration versions to prevent duplicate processing
- **Tuner Management**: Provides APIs to check tuner availability for DU downloads
- **Service Locator Resolution**: Resolves DU service locations using BAT (Bouquet Association Table) or NIT (Network Information Table) linkage
- **NVRAM Persistence**: Stores DU configuration and diagnostics in non-volatile memory
- **Transient DU Support**: Optional support for transient (non-persistent) DU targeting

**Business Value:**

- Enables over-the-air updates to set-top boxes without user intervention
- Supports targeted updates based on Girgit project ID and version matching
- Provides robust version management to prevent redundant processing
- Allows flexible tuning modes (BAT, NIT, Service Reference, URI Reference)

**Feature Compilation Flags:**

- ``FEATURE_GIRGIT_1_0``: Enables Girgit 1.0 functionality
- ``FEATURE_DU_TARGETING``: Enables DU targeting features
- ``FEATURE_TRANSIENT_DU_TARGETING``: Enables transient (RAM-only) DU configuration

----

.. _Component Architecture:

Component Architecture
======================

The Girgit module integrates with multiple middleware components to provide comprehensive DU targeting functionality:

.. code-block:: text

    +----------------------------------------------------------+
    |                    External Systems                      |
    |  (Broadcast Stream - EMM Messages / SI Tables)           |
    +---------------------------+------------------------------+
                                |
                                | EMM Data
                                v
    +----------------------------------------------------------+
    |                    Data2IRD Handler                      |
    |              (Notifies application layer)                |
    +---------------------------+------------------------------+
                                ^
                                | Notify DU Event
                                |
    +---------------------------+------------------------------+
    |              Girgit Module (girgit.c)                    |
    |                                                          |
    |  +-----------------+  +-----------------+                |
    |  | DU Config Mgmt  |  | Tuner Mgmt      |                |
    |  | - Version Track |  | - Availability  |                |
    |  | - EMM Parse     |  | - Slot Check    |                |
    |  +-----------------+  +-----------------+                |
    |                                                          |
    |  +-----------------+  +-----------------+                |
    |  | Service Locator |  | GID Validation  |                |
    |  | - BAT/NIT Link  |  | - Proj ID/Ver   |                |
    |  +-----------------+  +-----------------+                |
    +---------------------------+------------------------------+
                                |
                                | Storage Operations
                                v
    +----------------------------------------------------------+
    |                    Storage Layer                         |
    |  (NVRAM - DU Config & Diagnostics Persistence)           |
    +----------------------------------------------------------+
                                |
                                v
    +----------------------------------------------------------+
    |          SI/PSI Processing Components                    |
    |  - VIDEOGUARD (Bouquet ID)                               |
    |  - APIGetReplacementServiceBATLinkage                    |
    |  - APIGetNITLinkageDescriptor                            |
    +----------------------------------------------------------+

**Component Responsibilities:**

1. **Girgit Module**:
   - Parses and validates incoming EMM messages
   - Manages DU configuration versioning
   - Coordinates with storage layer for persistence
   - Provides tuner availability checking
   - Resolves service locators from linkage IDs

2. **Storage Layer (NVRAM)**:
   - Persists DU configuration (NVRAM_DU_CFG)
   - Stores DU diagnostics information
   - Provides read/write operations for DU data

3. **Data2IRD Handler**:
   - Notifies application layer when DU updates are available
   - Triggers application-level DU processing

4. **SI/PSI Components**:
   - Provides BAT/NIT table access for service resolution
   - Supplies network and bouquet IDs

----

.. _Data Flow:

Data Flow
=========

**Phase 1: DU EMM Reception and Processing**

.. code-block:: text

    Broadcast Stream
         |
         | EMM Message (DU Config)
         v
    +------------------------------------+
    | Girgit_HandleDUCfgMessage()        |
    | - Extract EMM payload              |
    | - Call GetValidEMMFromPayload()    |
    +------------------------------------+
         |
         | Parse & Validate
         v
    +------------------------------------+
    | GetValidEMMFromPayload()           |
    | - Extract action_type              |
    | - Extract girgit_proj_id/ver       |
    | - Validate GID match               |
    | - Parse tuning parameters          |
    +------------------------------------+
         |
         | GID Match? Yes
         v
    +------------------------------------+
    | Version Comparison Logic           |
    | - Compare EMM cfg_ver with         |
    |   f_new_cfg_ver (NVRAM)            |
    | - Determine if update needed       |
    +------------------------------------+
         |
         | Update Required? Yes
         v
    +------------------------------------+
    | STORAGE_PutDUCfg()                 |
    | - Persist DU config to NVRAM       |
    +------------------------------------+
         |
         | Notify Application
         v
    +------------------------------------+
    | NotifyData2IRDHandler(DATA2IRD_DU) |
    | - Trigger app-level DU processing  |
    +------------------------------------+

**Phase 2: DU Configuration Retrieval**

.. code-block:: text

    Application Layer
         |
         | Get DU Config
         v
    +------------------------------------+
    | ENGAPIGirgitGetDuControl()         |
    | - Call STORAGE_GetDUCfg()          |
    +------------------------------------+
         |
         | Read from NVRAM
         v
    +------------------------------------+
    | STORAGE_GetDUCfg()                 |
    | - Return NVRAM_DU_CFG structure    |
    +------------------------------------+
         |
         | DU Config Data
         v
    Application Layer
    (Process DU - load resources,
     apply updates, etc.)

**Phase 3: DU Configuration Version Update**

.. code-block:: text

    Application Layer
    (After successful DU load)
         |
         | Update Current Version
         v
    +------------------------------------+
    | ENGAPIGirgitUpdateCurrCfgVer()     |
    | - Get DU config from NVRAM         |
    | - Set curr_cfg_ver = new_cfg_ver   |
    | - Update diagnostics               |
    | - Persist to NVRAM                 |
    +------------------------------------+
         |
         | Confirmation
         v
    Application Layer
    (DU version synchronized)

**Phase 4: Tuner Availability Check**

.. code-block:: text

    Application Layer
    (Before DU download)
         |
         | Check Tuner
         v
    +------------------------------------+
    | ENGAPIGirgitIsTunerAvailable()     |
    | - Call ENGAPIXtvEimIsTunerAvailable|
    +------------------------------------+
         |
         | Tuner Status
         v
    Application Layer
    (Proceed or wait for tuner)

**Phase 5: Service Locator Resolution**

.. code-block:: text

    Application Layer
         |
         | Get DU Service Locator
         v
    +------------------------------------+
    | ENGAPIGirgitGetDUServiceLocator()  |
    | - Check tuning_mode                |
    +------------------------------------+
         |
         +---> TUNING_MODE_BAT
         |        |
         |        v
         |   +----------------------------------+
         |   | VIDEOGUARD_GetBouquetID()        |
         |   | APIGetReplacementServiceBATLinkage|
         |   +----------------------------------+
         |
         +---> TUNING_MODE_NIT
                  |
                  v
             +----------------------------------+
             | ENGAPIStorageGetNetworkId()      |
             | APIGetNITLinkageDescriptor()     |
             +----------------------------------+
         |
         | Service Reference
         v
    Application Layer
    (Use service locator for tuning)

**DU Action Types:**

1. **GIRGIT_ACTION_LOAD_DU**: Load new dynamic update
   - EMM cfg_ver must be greater than NVRAM new_cfg_ver
   - Triggers notification to application
   - Updates NVRAM with new configuration

2. **GIRGIT_ACTION_REMOVE_DU**: Remove existing dynamic update
   - EMM cfg_ver must match NVRAM new_cfg_ver
   - Only processes if current action is LOAD_DU
   - Resets configuration version if DU is loaded
   - Triggers notification if DU was active

----

.. _API Reference:

API Reference
=============

Public APIs (Defined in girgit.h)
---------------------------------

**DU Configuration Management APIs** (``FEATURE_DU_TARGETING``)

1. **ENGAPIGirgitGetDuControl**

   :Signature: ``STATUS ENGAPIGirgitGetDuControl(_out_ NVRAM_DU_CFG *nv_du_cfg)``
   :Description: Retrieves the current DU configuration from NVRAM
   :Parameters:
      - ``nv_du_cfg`` (out): Pointer to NVRAM_DU_CFG structure to receive DU configuration
   :Returns:
      - ``OK``: DU configuration read successfully
      - ``ERROR``: Failed to read from NVRAM
   :Notes: For transient DU, overwrites ``curr_cfg_ver`` from in-memory cache

2. **ENGAPIGirgitUpdateCurrCfgVer**

   :Signature: ``STATUS ENGAPIGirgitUpdateCurrCfgVer(void)``
   :Description: Updates the current configuration version in NVRAM after successful DU load
   :Parameters: None
   :Returns:
      - ``OK``: Configuration version updated successfully
      - ``ERROR``: Failed to update NVRAM
   :Notes:
      - Sets ``curr_cfg_ver = new_cfg_ver``
      - Updates DU diagnostics with current configuration
      - Called by application after successfully loading DU

3. **ENGAPIGirgitResetCurrCfgVer**

   :Signature: ``STATUS ENGAPIGirgitResetCurrCfgVer(void)``
   :Description: Resets the DU configuration version and diagnostics in NVRAM
   :Parameters: None
   :Returns:
      - ``OK``: Configuration reset successfully
      - ``ERROR``: Failed to reset NVRAM
   :Notes:
      - For transient DU: Sets ``curr_cfg_ver = INVALID_DU_VERSION``
      - For persistent DU: Sets ``curr_cfg_ver = 0``
      - Clears DU diagnostics

4. **ENGAPIGirgitSetGID**

   :Signature: ``void ENGAPIGirgitSetGID(_in_ ULONG girgit_proj_id, _in_ ULONG girgit_proj_ver)``
   :Description: Sets the Girgit project ID and version for EMM validation
   :Parameters:
      - ``girgit_proj_id`` (in): Girgit project identifier
      - ``girgit_proj_ver`` (in): Girgit project version
   :Returns: None
   :Notes: Must be called during initialization before processing EMMs

5. **ENGAPIGirgitSetDuStatus**

   :Signature: ``STATUS ENGAPIGirgitSetDuStatus(_in_ DU_STATUS du_status)``
   :Description: Sets the current DU status
   :Parameters:
      - ``du_status`` (in): DU status enumeration (DU_LOADED, DU_PERSISTED, DU_REMOVED, DU_LOAD_FAILED)
   :Returns:
      - ``OK``: Status set successfully
      - ``ERROR``: Failed to update status
   :Notes:
      - ``DU_REMOVED``: Updates NVRAM with GIRGIT_ACTION_REMOVE_DU if not already set
      - Other statuses reserved for future use

**Tuner Management APIs**

6. **ENGAPIGirgitIsTunerAvailable**

   :Signature: ``STATUS ENGAPIGirgitIsTunerAvailable(_in_ LONG seconds, _out_ BOOLEAN *is_tuner_available)``
   :Description: Checks if a tuner is available for the specified duration
   :Parameters:
      - ``seconds`` (in): Required tuner availability duration
      - ``is_tuner_available`` (out): Pointer to receive availability status
   :Returns:
      - ``OK``: Tuner status obtained successfully
      - ``ERROR``: Failed to check tuner status
   :Notes: Delegates to ``ENGAPIXtvEimIsTunerAvailable()``

7. **ENGAPIGirgitGetNextAvailableTunerSlot**

   :Signature: ``STATUS ENGAPIGirgitGetNextAvailableTunerSlot(_in_ LONG seconds, _out_ ULONG *ansi_time)``
   :Description: Returns the next available time slot when a tuner becomes free
   :Parameters:
      - ``seconds`` (in): Estimated duration for DU download
      - ``ansi_time`` (out): Pointer to receive ANSI time when tuner becomes available
   :Returns:
      - ``OK``: Next slot time obtained successfully
      - ``ERROR``: Failed to obtain slot information
   :Notes: Returns the earliest end time of events blocking tuners

**Service Locator Resolution API**

8. **ENGAPIGirgitGetDUServiceLocator**

   :Signature: ``STATUS ENGAPIGirgitGetDUServiceLocator(_in_ ULONG tuning_mode, _in_ ULONG linkage_id, _out_ LOCATOR *serv_loc)``
   :Description: Resolves service locator based on tuning mode and linkage ID
   :Parameters:
      - ``tuning_mode`` (in): Tuning mode (TUNING_MODE_BAT or TUNING_MODE_NIT)
      - ``linkage_id`` (in): Linkage identifier from EMM
      - ``serv_loc`` (out): Pointer to receive LOCATOR structure
   :Returns:
      - ``OK``: Service locator resolved successfully
      - ``ERROR``: Failed to resolve locator
   :Notes:
      - ``TUNING_MODE_BAT``: Uses BAT linkage descriptor
      - ``TUNING_MODE_NIT``: Uses NIT linkage descriptor
      - Returns service reference (original_network_id, transport_stream_id, service_id)

Internal/Private Functions
--------------------------

9. **Girgit_HandleDUCfgMessage**

   :Signature: ``STATUS Girgit_HandleDUCfgMessage(_in_ void *data)``
   :Description: Processes incoming DU configuration EMM messages
   :Parameters:
      - ``data`` (in): Pointer to EMM payload
   :Returns:
      - ``OK``: EMM processed successfully
      - ``ERROR``: Failed to process EMM
   :Notes:
      - Validates Girgit ID match
      - Performs version comparison
      - Updates NVRAM if configuration changed
      - Notifies application via Data2IRD handler

10. **GetValidEMMFromPayload**

    :Signature: ``static BOOLEAN GetValidEMMFromPayload(_in_ UBYTE *payload, _out_ DU_EMM *emm_data)``
    :Description: Parses and validates EMM payload
    :Parameters:
       - ``payload`` (in): Raw EMM byte array
       - ``emm_data`` (out): Parsed DU_EMM structure
    :Returns:
       - ``TRUE``: EMM is valid and GID matches
       - ``FALSE``: Invalid EMM or GID mismatch
    :Notes:
       - Extracts action type, configuration version, tuning parameters
       - Validates Girgit project ID and version
       - Supports multiple tuning modes (BAT, NIT, Service Ref, URI Ref)

11. **GetLongFromByteArray**

    :Signature: ``static void GetLongFromByteArray(_in_ UBYTE *data, _out_ ULONG *value)``
    :Description: Converts 4-byte array to ULONG (Little-Endian)
    :Parameters:
       - ``data`` (in): Pointer to 4-byte array
       - ``value`` (out): Pointer to receive ULONG value
    :Notes: Always reverses byte order (EMM is Little-Endian)

12. **GetShortFromByteArray**

    :Signature: ``static void GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value)``
    :Description: Converts 2-byte array to USHORT (Little-Endian)
    :Parameters:
       - ``data`` (in): Pointer to 2-byte array
       - ``value`` (out): Pointer to receive USHORT value
    :Notes: Always reverses byte order (EMM is Little-Endian)

----

.. _Implementation Details:

Implementation Details
======================

Files Changed
-------------

- ``engine/AppEngine/code/girgit.c`` — Core implementation of DU targeting functionality
- ``engine/AppEngine/include/girgit.h`` — Public API definitions and enumerations

Key Data Structures
-------------------

**DU_EMM** (Internal Structure)

.. code-block:: c

    typedef struct _DU_EMM
    {
        UBYTE action_type;      // EMM action type
        UBYTE payload_length;   // Length of EMM payload
        DU_CFG cfg;             // DU configuration data
    } DU_EMM;

**NVRAM_DU_CFG** (Storage Structure - Defined elsewhere)

Contains:
- ``curr_cfg_ver``: Current applied configuration version
- ``new_cfg_ver``: New configuration version from EMM
- ``cfg``: DU_CFG structure with configuration details

**DU_CFG** (Configuration Structure - Defined elsewhere)

Contains:
- ``girgit_action``: Action type (LOAD_DU, REMOVE_DU, etc.)
- ``cfg_ver``: Configuration version number
- ``update_mode``: Update mode
- ``girgit_proj_id``: Girgit project identifier
- ``girgit_proj_ver``: Girgit project version
- ``start_date``: DU validity start date (ANSI time)
- ``end_date``: DU validity end date (ANSI time)
- ``tuning_mode``: Tuning mode enumeration
- ``tuning_params``: Union containing:
  - ``linkage_id``: For BAT/NIT modes
  - ``ser_ref``: Service reference (onid, tsid, sid)
  - ``URI``: URI reference for HTTP-based DU

Enumerations
------------

**GIRGIT_ACTION**

- ``GIRGIT_ACTION_LOAD_DU``: Load dynamic update
- ``GIRGIT_ACTION_REMOVE_DU``: Remove dynamic update
- ``GIRGIT_ACTION_LOAD_THEMES``: Load themes (reserved)
- ``GIRGIT_ACTION_REMOVE_THEMES``: Remove themes (reserved)

**DU_TUNING_MODE**

- ``TUNING_MODE_BAT``: Use BAT linkage descriptor
- ``TUNING_MODE_NIT``: Use NIT linkage descriptor
- ``TUNING_MODE_SERVICE_REF``: Direct service reference
- ``TUNING_MODE_URI_REF``: URI reference for HTTP

**DU_STATUS**

- ``DU_LOADED``: DU loaded successfully
- ``DU_PERSISTED``: DU persisted to storage
- ``DU_REMOVED``: DU removed
- ``DU_LOAD_FAILED``: DU load failed

Static Variables
----------------

- ``f_curr_cfg_ver``: Cached current configuration version (ULONG)
- ``f_girgit_proj_id``: Cached Girgit project ID (ULONG)
- ``f_girgit_proj_ver``: Cached Girgit project version (ULONG)
- ``f_girgit_action``: Cached Girgit action (UBYTE)
- ``f_new_cfg_ver``: Cached new configuration version (ULONG)

For transient DU:
- ``g_du_diag``: Global DU diagnostics structure (NVRAM_DU_DIAGNOSTICS)

Module Dependencies
-------------------

**System Headers:**

- ``time.h``, ``string.h``

**Middleware Headers:**

- ``apitype.h``, ``device.h``
- ``apirtc.h``, ``xtvtypes.h``
- ``apisienq.h``, ``apicagen.h``, ``apicaprv.h``
- ``apisvm.h``, ``apimodem.h``, ``apigui.h``
- ``apicontext.h``, ``appmgr.h``, ``apiinit.h``
- ``apiofs.h``, ``apiprov.h``, ``api_ffs.h``
- ``locator.h``

**Storage/NVRAM:**

- ``memcfg.h``, ``psclite_nvram.h``
- ``storage_api.h``, ``client_cfg.h``

**AppEngine:**

- ``appbase.h``, ``transportstream.h``
- ``istorage.h``, ``data2ird.h``
- ``girgit.h``, ``dvbsim.h``, ``dvbeim.h``
- ``purchase.h``, ``xtvsim.h``, ``xtveim.h``
- ``xtvcontrol.h``, ``parental.h``
- ``videoguard.h``, ``favourites.h``
- ``onsim.h``, ``applog.h``

Design Rationale
----------------

**Version Management Strategy:**

The module uses a two-version system (``curr_cfg_ver`` and ``new_cfg_ver``) to:
- Track which DU configuration is currently applied (``curr_cfg_ver``)
- Track which DU configuration is stored in NVRAM (``new_cfg_ver``)
- Prevent processing duplicate EMMs
- Allow application to control when configuration becomes active

**Girgit ID Validation:**

EMMs are only processed if the Girgit project ID and version match the base configuration. This ensures:
- Only relevant updates are applied to specific device groups
- Prevents accidental processing of EMMs for other device variants
- Provides targeted update capability

**Transient vs. Persistent DU:**

The module supports two DU modes:
- **Persistent**: DU configuration stored in NVRAM, survives reboot
- **Transient**: DU configuration in RAM only, cleared on reboot
- Controlled via ``FEATURE_TRANSIENT_DU_TARGETING`` flag

**Little-Endian EMM Processing:**

EMM messages are always in Little-Endian format. The module always reverses byte order when parsing multi-byte values, regardless of system architecture. This ensures consistent behavior across Big-Endian and Little-Endian platforms.

----

.. _Threads Involved:

Threads Involved
================

Main Thread
-----------

**Context:**

The Girgit module operates within the AppEngine main thread context. All public APIs are called from the AppEngine event loop.

**Execution Flow:**

1. EMM messages arrive via the data carousel/broadcast stream
2. Data2IRD layer invokes ``Girgit_HandleDUCfgMessage()``
3. Girgit module processes EMM synchronously
4. NVRAM operations (read/write) are performed in the calling thread
5. Notification to application via ``NotifyData2IRDHandler()``

**Key Operations:**

- EMM parsing and validation
- Version comparison logic
- NVRAM read/write operations
- Service locator resolution
- Tuner availability checks

Thread Safety
-------------

**Synchronization Considerations:**

1. **Static Variable Access:**
   - Static variables (``f_curr_cfg_ver``, ``f_new_cfg_ver``, etc.) are cached at first EMM reception
   - No explicit locking mechanism for static variables
   - **Assumption**: EMM processing is serialized by caller (Data2IRD layer)
   - **Risk**: Concurrent access from multiple threads could cause race conditions

2. **NVRAM Access:**
   - Storage API provides atomic read/write operations
   - NVRAM layer handles internal synchronization
   - No additional locking required in Girgit module

3. **Transient DU Global Variable:**
   - ``g_du_diag`` is a global variable accessed without locking
   - **Assumption**: Single-threaded access during DU processing

**Thread Safety Recommendations:**

- Module should be called from a single thread (AppEngine main thread)
- If multi-threaded access is required in the future:
  - Add mutex protection for static variable access
  - Protect ``g_du_diag`` global variable access
  - Ensure atomic version comparison and update operations

**Blocking Operations:**

- NVRAM read/write operations may block briefly
- SI/PSI table lookups (BAT/NIT) may block on cache miss
- No long-duration blocking operations

----

.. _Memory Details:

Memory Details
==============

Memory Allocation
-----------------

**Stack Allocation:**

All data structures in the Girgit module use stack allocation:

- ``NVRAM_DU_CFG nv_du_cfg``: ~100-200 bytes (varies by configuration)
- ``DU_EMM emm_data``: ~100-150 bytes
- ``SERVICE_REF serv_ref``: 6 bytes (3 x USHORT)
- Local variables: Minimal stack usage

**No Dynamic Allocation:**

The module does not use ``malloc()`` or dynamic memory allocation. All memory is:
- Stack-allocated local variables
- Static global variables
- NVRAM-backed persistent storage

**Static Variable Sizes:**

- ``f_curr_cfg_ver``: 4 bytes (ULONG)
- ``f_girgit_proj_id``: 4 bytes (ULONG)
- ``f_girgit_proj_ver``: 4 bytes (ULONG)
- ``f_girgit_action``: 1 byte (UBYTE)
- ``f_new_cfg_ver``: 4 bytes (ULONG)
- ``g_du_diag`` (transient mode): Size of NVRAM_DU_DIAGNOSTICS structure

**Total Static Memory**: ~20 bytes + size of ``g_du_diag`` (if transient DU enabled)

Memory Management
-----------------

**NVRAM Persistence:**

DU configuration is persisted in NVRAM:
- ``NVRAM_DU_CFG``: Main DU configuration
- ``NVRAM_DU_DIAGNOSTICS``: Diagnostic information

NVRAM storage is managed by the Storage API:
- ``STORAGE_GetDUCfg()``: Reads from NVRAM
- ``STORAGE_PutDUCfg()``: Writes to NVRAM
- ``STORAGE_GetDUDiagnostics()``: Reads diagnostics
- ``STORAGE_PutDUDiagnostics()``: Writes diagnostics

**Memory Lifecycle:**

1. **Initialization:**
   - Static variables initialized to 0
   - First EMM reception triggers cache population from NVRAM

2. **Runtime:**
   - Local stack variables created/destroyed per function call
   - NVRAM updates persist across power cycles (persistent mode)
   - Static cache variables remain valid until reboot

3. **Cleanup:**
   - No explicit cleanup required (stack-allocated memory)
   - NVRAM data persists after module termination

**Memory Safety:**

- No memory leaks possible (no dynamic allocation)
- Stack overflow risk minimal (small local variables)
- NVRAM wear concerns: EMM writes are infrequent (only on configuration change)

**Buffer Overflow Prevention:**

- ``memcpy()`` operations use known structure sizes
- URI reference parsing uses ``uriLen`` to prevent buffer overflow
- Byte array parsing uses fixed offsets based on EMM structure

----

.. _Change History:

Change History
==============

.. list-table::
   :header-rows: 1
   :widths: 10 15 75

   * - Version
     - Date
     - Changes
   * - 1.0
     - 2026-04-09
     - Initial design documentation for girgit.c - Dynamic Update (DU) targeting system. Documented component architecture, data flow, API reference, implementation details, thread safety, and memory management.
