..
   Copyright (c) Synamedia Limited 2026
   P R O P R I E T A R Y & C O N F I D E N T I A L

.. _epgengine_l2_testcases:

epgengine Component L2 Test Cases
===================================

Overview
--------

This document describes the L2 component-level test framework and test cases for the
**epgengine** component in the EVO platform.

The epgengine component provides JNI (Java Native Interface) bridge code for multiple
native subsystems. The current L2 framework compiles the following mandatory source files:

- ``engine/epgengine/Native/code/com/nds/epg/hdmicec/nathdmicec.c`` — HDMI CEC JNI
  bridge (4 functions)
- ``engine/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c`` — VideoGuard
  JNI bridge (8 functions under direct test)
- ``engine/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c`` — EPG
  diagnostics JNI bridge; now includes dedicated Channel Segmentation diagnostics
  coverage (``NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo``, gated by
  ``FEATURE_CHANNEL_SEGMENTATION``, tested in ``epgengineDiagnosticsTest.cpp``)
- ``engine/epgengine/Native/code/com/nds/epg/si/natsi.c`` — SI manager JNI bridge;
  now includes dedicated Channel Segmentation promo-text coverage
  (``NATSI_natGetPromoTextInfo``, gated by ``FEATURE_CHANNEL_SEGMENTATION``, added
  by PR #1854, tested in ``epgenginePromoTextTest.cpp``)
- ``engine/epgengine/Native/code/epgengver.c`` — EPG engine version accessors (2
  functions)

Framework Design
----------------

The L2 framework compiles the epgengine source files as real code. It uses GMock for the
external AppEngine, NATLOCATOR, and Java* helper APIs and keeps only a small set of
minimal C helper stubs for allocation/string utility symbols that are outside the
compiled source subset:

**MultiMock composition:**

- ``epgengineMultiMock`` inherits ``AppEngineCommonMock``,
  ``epgengineCommonMock``, ``Core_4_0CommonMock``, and ``epgengineSiMock``
- ``AppEngineCommonMock`` provides mock implementations for:

  - *HDMI CEC APIs* called by ``nathdmicec.c``: ``ENGAPIHdmiCecIsEnabled``,
    ``ENGAPIHdmiCecEnable``, ``ENGAPIHdmiCecIsOneTouchPlayEnabled``,
    ``ENGAPIHdmiCecOneTouchPlayEnable``
  - *VideoGuard APIs* called by ``natvideoguard.c``:
    ``ENGAPIVideoguardIsCardActivated``, ``ENGAPIVideoguardGetCardStatus``,
    ``ENGAPIVideoguardGetBouquetID``, ``ENGAPIVideoguardSetBouquetID``,
    ``ENGAPIVideoguardGetCurrencyID``, ``ENGAPIVideoguardIsXtvSupported``,
    ``ENGAPIVideoguardGetTPFTASubscriptionStatus``
  - *Shared API*: ``ENGAPIContextGetPrimaryContextID``
  - *Channel Segmentation API* called by ``natdiagnostics.c``
    (``FEATURE_CHANNEL_SEGMENTATION``): ``ENGAPICSGetDiagnosticsInfo``

- ``epgengineCommonMock`` provides mock implementations for:

  - *NATLOCATOR APIs* called by ``natvideoguard.c``:
    ``NATLOCATOR_DeSerialiseLocatorArray``,
    ``NATLOCATOR_DeSerialiseLocatorToEngineLocator``,
    ``NATLOCATOR_SerialiseLocatorFromEngineLocator``
  - *Java/C helper APIs* used by the same JNI bridge:
    ``JavaByteArrayFromCDataArray``, ``JavaByteArrayToCUBYTEArray``,
    ``JavaIntArrayFromCShortArray``, ``JavaStringFromCByteArray``,
    ``JavaStringFromCDataArray``, ``JavaStringToCUBYTEArray``

- ``epgengineSiMock`` provides mock implementations for 83 external
  DvbSim/DvbEim/OnSim/Favourites/ServiceQuery/EITSchScanStore/System/XTVEIM/
  ChannelSegmentation APIs and MChai VM runtime helpers ``natsi.c`` calls
  directly, including the Channel Segmentation promo-text dependency
  ``ENGAPICSGetCampaignPromoTextInfo`` (``FEATURE_CHANNEL_SEGMENTATION``,
  PR #1854). See ``evo_tools/L2Mocks/epgengine/epgengineSiMock.h``'s header
  comment for the full exclusion rationale (symbols already resolved via
  ``epgengineCommonMock``/``Core_4_0CommonMock``/compiled ``natutil.c``).

**Hardcopy stub headers** (checked into test directory, no JVM runtime required):

- ``nat.h`` — NAT macro stubs: ``NATEXPORT``, ``NATCALL``, ``_in_``, ``_out_``
- ``jni.h`` — JNI scalar type stubs: ``jint``, ``jclass``, ``jboolean``, ``JNI_TRUE``,
  ``JNI_FALSE``, ``JNI_OK``, ``JNI_ERROR``. For ``natsi.c`` specifically (the only
  compiled source that also includes ``natdata_mchai.h``, whose vm_defs.h-based
  jint/jlong/jobject/... typedefs would otherwise conflict with this header's own
  plain-C fallback typedefs), ``jni.h`` conditionally falls through to the real
  production ``jni.h`` instead (see ``-DMCHAI_REAL_JNI_H`` in CMakeLists.txt's
  per-file ``COMPILE_FLAGS`` for ``natsi.c``)
- ``natvideoguard_stub.h`` — videoguard JNI dependency/type stubs used via
  source-specific ``-include`` for ``natvideoguard.c``
- ``natdiagnostics_stub.h`` — diagnostics JNI dependency/type stubs (variadic
  ``NAT_SET_LONG_HI``/``NAT_SET_LONG_LO``, ``SCAN_TYPE_SERVICE``,
  ``SCAN_TYPE_EIT``, ``CS_DIAGNOSTICS_INFO``, etc.) used via source-specific
  ``-include`` for ``natdiagnostics.c``
- ``version.h`` — EPG engine version constants for ``epgengver.c``

**Minimal helper C stubs** (kept in ``epgengineTest.cpp`` for non-mockable utility
symbols):

- ``APIMalloc``, ``APIFree``, ``APIStrLen``
- ``allocateJavaStringFromDVBString``, ``allocateJavaStringFromUTF8ByteArray``
- ``convertJavaUnicodeToDVB``, ``determineDVBCharset``
- ``ConvertJavaStringToUTF8ByteArray``, ``CollapseJavaStringToANSI``
- ``allocate_primarray``, ``NatGetObjClass``, ``NatGetMethodID``
- ``NatSetPersistObject``, ``NatClearPersistObject``,
  ``NatCallVoidMethodNParams``

**Key build flags** (``defines.mk``):

- ``-DFEATURE_HDMI_CEC_SUPPORT`` — enables the nathdmicec.c function bodies
- ``-DFEATURE_CHANNEL_SEGMENTATION`` — enables natdiagnostics.c's Channel
  Segmentation diagnostics accessor (matches L1Tests/tests/epgengine and the
  AppEngine/L3 droid builds)
- ``-DNATEXPORT=extern`` — JNI export qualifier (no JVM export annotation needed)
- ``-DNATCALL=`` — empty JNI calling convention (Linux/x86)
- ``-DAPI=40`` — selects XTV API version 4.0

Test Cases
----------

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - NATHDMICEC_nativeIsEnabled_APIReturnsOKEnabled_TestPositive
     - PASS
     - ENGAPIHdmiCecIsEnabled returns OK with cec_enable=TRUE. Verifies the JNI
       bridge returns JNI_TRUE (1).
   * - NATHDMICEC_nativeIsEnabled_APIReturnsOKDisabled_TestPositive
     - PASS
     - ENGAPIHdmiCecIsEnabled returns OK with cec_enable=FALSE. Verifies the JNI
       bridge returns JNI_FALSE (0).
   * - NATHDMICEC_nativeIsEnabled_APIFailure_TestNegative
     - PASS
     - ENGAPIHdmiCecIsEnabled returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1) without modifying cec_enable.
   * - NATHDMICEC_nativeSetEnabled_EnableSuccess_TestPositive
     - PASS
     - ENGAPIHdmiCecEnable returns OK. Verifies the JNI bridge returns JNI_OK (0)
       when enabling CEC.
   * - NATHDMICEC_nativeSetEnabled_DisableFailure_TestNegative
     - PASS
     - ENGAPIHdmiCecEnable returns ERROR. Verifies the JNI bridge returns JNI_ERROR
       (-1) when disabling CEC fails.
   * - NATHDMICEC_nativeIsOneTouchPlayEnabled_EnabledState_TestPositive
     - PASS
     - ENGAPIHdmiCecIsOneTouchPlayEnabled returns OK with one_touch_play=TRUE.
       Verifies the JNI bridge returns JNI_TRUE (1).
   * - NATHDMICEC_nativeIsOneTouchPlayEnabled_APIFailure_TestNegative
     - PASS
     - ENGAPIHdmiCecIsOneTouchPlayEnabled returns ERROR. Verifies the JNI bridge
       returns JNI_ERROR (-1).
   * - NATHDMICEC_nativeSetOneTouchPlayEnabled_EnableSuccess_TestPositive
     - PASS
     - ENGAPIHdmiCecOneTouchPlayEnable returns OK. Verifies the JNI bridge returns
       JNI_OK (0) when enabling One-Touch Play.
   * - NATHDMICEC_nativeSetOneTouchPlayEnabled_DisableFailure_TestNegative
     - PASS
     - ENGAPIHdmiCecOneTouchPlayEnable returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1) when disabling One-Touch Play fails.
   * - GetMHCoreEPGEngVersion_ReturnsNonNullString_TestPositive
     - PASS
     - Calls GetMHCoreEPGEngVersion() and verifies the returned pointer is non-NULL,
       confirming the version string is accessible.
   * - GetMHCoreEPGEngineRcsId_ReturnsNonNullString_TestPositive
     - PASS
     - Calls GetMHCoreEPGEngineRcsId() and verifies the returned pointer is non-NULL,
       confirming the RCSID string is accessible.
   * - NATVIDEOGUARD_natIsCardActivated_CardActivated_TestPositive
     - PASS
     - ENGAPIVideoguardIsCardActivated returns TRUE. Verifies the JNI bridge returns
       JNI_OK (0).
   * - NATVIDEOGUARD_natIsCardActivated_CardNotActivated_TestNegative
     - PASS
     - ENGAPIVideoguardIsCardActivated returns FALSE. Verifies the JNI bridge returns
       JNI_ERROR (-1).
   * - NATVIDEOGUARD_natGetSmartCardStatus_GetStatusSuccess_TestPositive
     - PASS
     - ENGAPIVideoguardGetCardStatus returns OK and sets card_status to 5. Verifies
       the JNI bridge returns 5.
   * - NATVIDEOGUARD_natGetSmartCardStatus_GetStatusFailure_TestNegative
     - PASS
     - ENGAPIVideoguardGetCardStatus returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1).
   * - NATVIDEOGUARD_natGetBouquetID_GetSuccess_TestPositive
     - PASS
     - ENGAPIVideoguardGetBouquetID returns OK and sets BouquetID to 42. Verifies
       the JNI bridge returns 42.
   * - NATVIDEOGUARD_natGetBouquetID_GetFailure_TestNegative
     - PASS
     - ENGAPIVideoguardGetBouquetID returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1).
   * - NATVIDEOGUARD_natSetBouquetID_SetSuccess_TestPositive
     - PASS
     - ENGAPIVideoguardSetBouquetID called with 100 returns OK. Verifies the JNI
       bridge returns JNI_OK (0).
   * - NATVIDEOGUARD_natSetBouquetID_SetFailure_TestNegative
     - PASS
     - ENGAPIVideoguardSetBouquetID returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1).
   * - NATVIDEOGUARD_natGetCurrencyID_GetSuccess_TestPositive
     - PASS
     - ENGAPIVideoguardGetCurrencyID returns OK and sets CurrencyID to 7. Verifies
       the JNI bridge returns 7.
   * - NATVIDEOGUARD_natGetCurrencyID_GetFailure_TestNegative
     - PASS
     - ENGAPIVideoguardGetCurrencyID returns ERROR. Verifies the JNI bridge returns
       JNI_ERROR (-1).
   * - NATVIDEOGUARD_natIsXtvSupported_Supported_TestPositive
     - PASS
     - ENGAPIVideoguardIsXtvSupported returns TRUE. Verifies the JNI bridge returns
       a nonzero jboolean.
   * - NATVIDEOGUARD_natIsXtvSupported_NotSupported_TestNegative
     - PASS
     - ENGAPIVideoguardIsXtvSupported returns FALSE. Verifies the JNI bridge returns
       0 (jboolean false).
   * - NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled_Enabled_TestPositive
     - PASS
     - ENGAPIVideoguardGetTPFTASubscriptionStatus returns TRUE. Verifies the JNI
       bridge returns a nonzero jboolean.
   * - NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled_NotEnabled_TestNegative
     - PASS
     - ENGAPIVideoguardGetTPFTASubscriptionStatus returns FALSE. Verifies the JNI
       bridge returns 0.
   * - NATVIDEOGUARD_natGetCurrentCAStatus_NullEnv_TestNegative
     - PASS
     - env is NULL. The guard condition fails before any ENGAPI call; the JNI bridge
       must return JNI_ERROR (-1) immediately.
   * - NATVIDEOGUARD_natGetCurrentCAStatus_ContextIDFailure_TestNegative
     - PASS
     - ENGAPIContextGetPrimaryContextID returns ERROR. Verifies the JNI bridge
       returns JNI_ERROR (-1).
   * - NATVIDEOGUARD_natGetCurrentCAStatus_ContextIDSuccess_TestPositive
     - PASS
     - ENGAPIContextGetPrimaryContextID returns OK. Verifies the JNI bridge proceeds
       through the CA-status path and returns JNI_OK (0).
   * - NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullEnv_TestNegative
     - PASS
     - env is NULL (FEATURE_CHANNEL_SEGMENTATION). The guard condition fails before
       ENGAPICSGetDiagnosticsInfo is called; the JNI bridge must return JNI_ERROR (-1).
   * - NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullOutputObject_TestNegative
     - PASS
     - jChannelSegmentationDiagnostics is 0 (FEATURE_CHANNEL_SEGMENTATION). The guard
       condition fails before ENGAPICSGetDiagnosticsInfo is called; the JNI bridge
       must return JNI_ERROR (-1).
   * - NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_GetDiagnosticsInfoFails_TestNegative
     - PASS
     - ENGAPICSGetDiagnosticsInfo returns ERROR. Verifies the JNI bridge propagates
       the failure and returns JNI_ERROR (-1).
   * - NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_Success_TestPositive
     - PASS
     - ENGAPICSGetDiagnosticsInfo returns OK with populated CS_DIAGNOSTICS_INFO data.
       Verifies the serialisation path completes and the JNI bridge returns JNI_OK (0).
   * - NATSI_natGetPromoTextInfo_NullEnv_TestNegative
     - PASS
     - env is NULL (FEATURE_CHANNEL_SEGMENTATION). The guard condition fails before
       ENGAPICSGetCampaignPromoTextInfo is called; the JNI bridge must return
       JNI_ERROR (-1).
   * - NATSI_natGetPromoTextInfo_NullOutputObject_TestNegative
     - PASS
     - jObjPromoTextInfoImpl is 0 (FEATURE_CHANNEL_SEGMENTATION). The guard condition
       fails before ENGAPICSGetCampaignPromoTextInfo is called; the JNI bridge must
       return JNI_ERROR (-1).
   * - NATSI_natGetPromoTextInfo_GetCampaignPromoTextInfoFails_TestNegative
     - PASS
     - ENGAPICSGetCampaignPromoTextInfo returns ERROR. Verifies the JNI bridge
       propagates the failure and returns JNI_ERROR (-1).
   * - NATSI_natGetPromoTextInfo_NullPromoText_TestNegative
     - PASS
     - ENGAPICSGetCampaignPromoTextInfo returns OK with a NULL text pointer. Verifies
       the JNI bridge treats this as an error and returns JNI_ERROR (-1).
   * - NATSI_natGetPromoTextInfo_ZeroLength_TestNegative
     - PASS
     - ENGAPICSGetCampaignPromoTextInfo returns OK with length == 0. Verifies the JNI
       bridge treats this as an error and returns JNI_ERROR (-1).
   * - NATSI_natGetPromoTextInfo_LengthTooBig_TestNegative
     - PASS
     - ENGAPICSGetCampaignPromoTextInfo returns OK with length >= MAX_MALLOC_SIZE
       (0xFFFF). Verifies the JNI bridge treats this as an error and returns
       JNI_ERROR (-1).

**Total epgengine Component Test Cases: 48**

**All 48 tests PASS.**

.. note::
   The table above lists the 38 HDMI CEC / version / VideoGuard / Channel
   Segmentation diagnostics / promo-text test cases. It does **not** yet
   include the 10 pre-existing ``MOSTVIEWED_natGetChannelList`` /
   ``MOSTVIEWED_natGetMostViewedInfo`` test cases (added for
   ``mostvieweduserdata.c`` in an earlier revision) -- a documentation gap
   that predates this change. The actual ``Evo_epgengine_Test`` executable
   compiles and runs 48 test cases in total, all of which PASS.

.. note::
   NATSI_natGetPromoTextInfo's JNI_OK success path, and any of its branches
   reached only after the first NAT_GET_OBJREF call, are **not** covered by
   this L2 suite. ``allocateJavaStringFromUTF8ByteArray`` is a hard-coded stub
   in ``epgengineTest.cpp`` that always returns ``(jstring)0`` (not a GMock
   method), and ``NAT_GET_OBJREF`` dereferences ``env`` as a real MChai
   ``Globals*`` VM-runtime pointer with a live ``object_table`` -- neither is
   safe or possible to exercise with the fake ``env``/``jobject`` handles used
   elsewhere in this L2 suite. See ``epgenginePromoTextTest.cpp``'s file
   header comment for the full rationale.

Build and Run
-------------

Build using the L2.yml commands from ``evo_tools/L2Tests/``:

.. code-block:: bash

   cmake -S . -B build_epgengine -DCOMPONENT="epgengine"
   cmake --build build_epgengine -- VERBOSE=1

Run the tests:

.. code-block:: bash

   ./build_epgengine/tests/epgengine/Evo_epgengine_Test

External Dependencies Mocked
-----------------------------

``AppEngineCommonMock`` provides GMock implementations for all AppEngine API
functions called by the compiled epgengine source files:

*HDMI CEC APIs (used by nathdmicec.c):*

- ``ENGAPIHdmiCecIsEnabled(BOOLEAN *cec_enable)``
- ``ENGAPIHdmiCecEnable(BOOLEAN cec_enable)``
- ``ENGAPIHdmiCecIsOneTouchPlayEnabled(BOOLEAN *one_touch_play_enable)``
- ``ENGAPIHdmiCecOneTouchPlayEnable(BOOLEAN one_touch_play_enable)``

*VideoGuard APIs (used by natvideoguard.c):*

- ``ENGAPIVideoguardIsCardActivated(void)``
- ``ENGAPIVideoguardGetCardStatus(UBYTE *card_status)``
- ``ENGAPIVideoguardGetBouquetID(USHORT *BouquetID)``
- ``ENGAPIVideoguardSetBouquetID(USHORT BouquetID)``
- ``ENGAPIVideoguardGetCurrencyID(USHORT *CurrencyID)``
- ``ENGAPIVideoguardIsXtvSupported(void)``
- ``ENGAPIVideoguardGetTPFTASubscriptionStatus(void)``

*Shared API:*

- ``ENGAPIContextGetPrimaryContextID(CONTEXT_ID *context_id)``

*Channel Segmentation API (used by natdiagnostics.c, FEATURE_CHANNEL_SEGMENTATION):*

- ``ENGAPICSGetDiagnosticsInfo(CS_DIAGNOSTICS_INFO *diagnostics)``

``epgengineCommonMock`` provides GMock implementations for the NATLOCATOR and
Java* helper APIs referenced by ``natvideoguard.c``:

- ``NATLOCATOR_DeSerialiseLocatorArray(NatEnv *env, jobjectArray jObjectArray, LOCATOR *loc_array, USHORT nb_loc)``
- ``NATLOCATOR_DeSerialiseLocatorToEngineLocator(NatEnv *env, jobject jObjLocator, LOCATOR *loc)``
- ``NATLOCATOR_SerialiseLocatorFromEngineLocator(NatEnv *env, jobject jObjLocator, LOCATOR *loc)``
- ``JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)``
- ``JavaByteArrayToCUBYTEArray(NatEnv *env, jbyteArray javaByteArray, UBYTE *cPtr, USHORT max_len)``
- ``JavaIntArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len)``
- ``JavaStringFromCByteArray(NatEnv *env, UBYTE *in_array)``
- ``JavaStringFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)``
- ``JavaStringToCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)``

Additional non-mockable allocation/string/JNI persistence helper symbols are
resolved by the small C stubs in ``epgengineTest.cpp``.
