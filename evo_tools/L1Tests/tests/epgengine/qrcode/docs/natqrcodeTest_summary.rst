natqrcodeTest.cpp Test Documentation
=====================================

This document provides detailed documentation for the test cases implemented in ``natqrcodeTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** QR Code Native Interface (EpgEngine)
*   **Source File:** ``natqrcode.c``
*   **Test File:** ``natqrcodeTest.cpp``
*   **Functions Under Test:**
    *   ``NATQRCODE_natRequestQRCode`` - QR code generation request handling
    *   ``NATQRCODE_natAddQRCodeListener`` - Listener registration for QR code callbacks
    *   ``NATQRCODE_natGetNativeCanvasReference`` - Canvas reference retrieval
    *   ``com_nds_core_QRCodeResponse_shutdown`` - Cleanup and shutdown operations

Test Suite Overview
-------------------

The test suite for ``natqrcodeTest.cpp`` focuses on verifying the correct operation of QR code native interface functions that bridge between the Java middleware layer and native QR code generation engine. The tests cover various scenarios including successful request handling, API failure conditions, parameter validation, listener management, canvas operations, shutdown procedures, callback registration, boundary conditions, and resource management. 

**Test Organization by Function (28 Total Tests):**

* ``NATQRCODE_natRequestQRCode``: Tests 1-5, 15-17 (8 tests) - QR code generation request handling with various parameters and boundary conditions
* ``NATQRCODE_natAddQRCodeListener``: Tests 6-7, 18-19, 22-23, 26-27 (8 tests) - Listener registration, callback setup, and persist object management
* ``NATQRCODE_natGetNativeCanvasReference``: Tests 8-9, 21 (3 tests) - Canvas reference retrieval and destruction  
* ``com_nds_core_QRCodeResponse_shutdown``: Tests 10-14, 20, 24-25, 28 (9 tests) - Cleanup and shutdown operations with various request types and listener counts
* **TOTAL: 28 tests organized by function**

**Key Coverage for com_nds_core_QRCodeResponse_shutdown:**

* Test 10: UNDEFINED requestType does NOT call ``NatClearPersistObject`` (uses memset)
* Test 12: requestType > 1 on first shutdown does NOT call ``NatClearPersistObject`` or deregister
* Test 28: UNDEFINED requestType with listener setup still does NOT call ``NatClearPersistObject``

The function ``NATQRCODE_natRequestQRCode`` handles QR code generation requests, ``NATQRCODE_natAddQRCodeListener`` manages callback listener registration, ``NATQRCODE_natGetNativeCanvasReference`` retrieves and manages canvas references, and ``com_nds_core_QRCodeResponse_shutdown`` performs cleanup operations.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 40 45 10
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``NATQRCODE_natRequestQRCode_ValidParametersTestPositive``
     - Verify successful QR code request with valid parameters. Tests the complete success path where valid environment, request type, data array, and length are provided.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. ``ENGAPIRequestQRCode`` is called once with correct parameters and returns ``OK``. Request type is properly stored in global variable.
   * - 2
     - ``NATQRCODE_natRequestQRCode_APIFailureTestNegative``
     - Verify handling of QR code generation API failure. Tests scenario where ``ENGAPIRequestQRCode`` returns ERROR.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_ERROR``. ``ENGAPIRequestQRCode`` is called once and returns ``ERROR``. Error is propagated correctly to caller.
   * - 3
     - ``NATQRCODE_natRequestQRCode_NullEnvTestNegative``
     - Verify handling of NULL environment parameter. Tests error path where env parameter is NULL.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_ERROR``. ``ENGAPIRequestQRCode`` is not called. Function validates parameters before proceeding.
   * - 4
     - ``NATQRCODE_natRequestQRCode_DifferentRequestTypesTestPositive``
     - Verify handling of different QR code request types. Tests with request type 5 to ensure proper type handling.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. ``ENGAPIRequestQRCode`` is called with request type 5. Different request types are handled correctly.
   * - 5
     - ``NATQRCODE_natRequestQRCode_MaxLengthDataTestPositive``
     - Verify handling of maximum size QR code data (length 4096). Tests boundary condition for data length.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. ``ENGAPIRequestQRCode`` is called with length 4096. Large data buffers are handled correctly.
   * - 6
     - ``NATQRCODE_natAddQRCodeListener_ValidListenerTestPositive``
     - Verify successful listener registration. Tests the complete success path for adding a QR code response listener.
     - Listener is registered successfully. ``ENGAPIRegisterQRCodeBMResponseHandler`` is called once with valid callback function pointer. Listener count is incremented.
   * - 7
     - ``NATQRCODE_natAddQRCodeListener_MultipleTypesTestPositive``
     - Verify multiple listener registrations for different request types. Tests that multiple listeners can be registered independently.
     - All listeners are registered successfully. ``ENGAPIRegisterQRCodeBMResponseHandler`` is called multiple times. Each request type maintains its own listener count.
   * - 8
     - ``NATQRCODE_natGetNativeCanvasReference_ValidCanvasTestPositive``
     - Verify successful canvas reference retrieval. Tests scenario where canvas object is valid and destruction succeeds.
     - ``NATQRCODE_natGetNativeCanvasReference`` returns ``OK``. ``APIDavinci_DestroyCanvas`` is called once and returns ``OK``. Canvas reference is properly managed.
   * - 9
     - ``NATQRCODE_natGetNativeCanvasReference_DestroyFailureTestNegative``
     - Verify handling of canvas destruction failure. Tests error path where ``APIDavinci_DestroyCanvas`` returns ERROR.
     - ``NATQRCODE_natGetNativeCanvasReference`` returns ``ERROR``. ``APIDavinci_DestroyCanvas`` is called once and returns ``ERROR``. Error is propagated correctly.
   * - 10
     - ``com_nds_core_QRCodeResponse_shutdown_UndefinedTypeTestPositive``
     - Verify shutdown with undefined request type. Tests cleanup path where request type is ``QR_CODE_REQ_TYPE_UNDEFINED`` (0). Uses memset to clear all listener data instead of individual clear persist object calls.
     - All listener data is cleared via memset. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is called with NULL handler. Global arrays are reset for all request types. ``NatClearPersistObject`` is NOT called for UNDEFINED type.
   * - 11
     - ``com_nds_core_QRCodeResponse_shutdown_SpecificTypeSingleCountTestPositive``
     - Verify shutdown with single listener count. Tests scenario where specific request type has count=1, requiring full deregistration.
     - Listener is deregistered. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is called with NULL handler for the specific type. Listener count is reset to 0.
   * - 12
     - ``com_nds_core_QRCodeResponse_shutdown_SpecificTypeMultipleCountTestPositive``
     - Verify shutdown with multiple listener count. Tests scenario where count>1, requiring only count decrement without deregistration. First shutdown decrements count without calling NatClearPersistObject. Second shutdown when count becomes 1 calls NatClearPersistObject and deregisters.
     - First shutdown: Listener count is decremented. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is NOT called. ``NatClearPersistObject`` is NOT called. Handler remains registered. Second shutdown: ``NatClearPersistObject`` is called, handler is deregistered with NULL.
   * - 13
     - ``com_nds_core_QRCodeResponse_shutdown_MultipleCallsTestNegative``
     - Verify handling of multiple shutdown calls. Tests graceful handling when shutdown is called multiple times for same request type.
     - First call deregisters properly. Subsequent calls handle zero count gracefully without errors. No double-deregistration occurs.
   * - 14
     - ``com_nds_core_QRCodeResponse_shutdown_BoundaryRequestTypeTestPositive``
     - Verify shutdown with maximum request type value. Tests boundary condition with ``MAX_NUM_QR_CODE_TYPES - 1``.
     - Shutdown handles maximum request type correctly. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is called for the max type. Array bounds are respected.
   * - 15
     - ``NATQRCODE_natRequestQRCode_MinLengthDataTestPositive``
     - Verify handling of minimum size QR code data (length=1). Tests boundary condition for minimum data length.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. ``ENGAPIRequestQRCode`` is called with length 1. Minimum length data is handled correctly.
   * - 16
     - ``NATQRCODE_natRequestQRCode_MaxRequestTypeTestPositive``
     - Verify handling of maximum request type value. Tests with ``MAX_NUM_QR_CODE_TYPES - 1``.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. Maximum request type is handled correctly. Array bounds are respected.
   * - 17
     - ``NATQRCODE_natRequestQRCode_MinRequestTypeTestPositive``
     - Verify handling of minimum request type value (0). Tests boundary condition for minimum type.
     - ``NATQRCODE_natRequestQRCode`` returns ``JNI_OK``. Request type 0 is handled correctly. Minimum value is valid.
   * - 18
     - ``NATQRCODE_natAddQRCodeListener_RequestTypeZeroTestPositive``
     - Verify listener registration for request type 0. Tests that type 0 is valid for listener registration.
     - Listener is registered successfully for type 0. ``ENGAPIRegisterQRCodeBMResponseHandler`` is called. Type 0 is treated as valid request type.
   * - 19
     - ``NATQRCODE_natAddQRCodeListener_MaxRequestTypeTestPositive``
     - Verify listener registration for maximum request type. Tests listener registration with ``MAX_NUM_QR_CODE_TYPES - 1``.
     - Listener is registered successfully. Maximum type is handled correctly. Array bounds are respected.
   * - 20
     - ``com_nds_core_QRCodeResponse_shutdown_NoListenerTestNegative``
     - Verify shutdown without prior listener registration. Tests graceful handling when no listeners were registered.
     - Shutdown handles zero count gracefully. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is NOT called. No errors occur.
   * - 21
     - ``NATQRCODE_natGetNativeCanvasReference_MultipleOperationsTestPositive``
     - Verify multiple canvas operations in sequence. Tests that function handles multiple sequential canvas operations correctly.
     - All canvas operations return ``OK``. ``APIDavinci_DestroyCanvas`` is called multiple times successfully. Each operation is independent.
   * - 22
     - ``NATQRCODE_natAddQRCodeListener_CallbackRegistrationTestPositive``
     - Verify callback function pointer registration. Tests that ``NotifyJava_QRCodeBitMapResponse`` callback is registered via ``ENGAPIRegisterQRCodeBMResponseHandler``.
     - Callback function pointer is captured successfully. Non-NULL function pointer is registered. Callback registration mechanism works correctly.
   * - 23
     - ``NATQRCODE_natAddQRCodeListener_CallbackWithRequestTypeTestPositive``
     - Verify callback registered with correct request type parameter. Tests that callback registration includes proper request type.
     - Callback is registered with correct request type. Request type parameter matches the QR code request. Type information is propagated correctly.
   * - 24
     - ``com_nds_core_QRCodeResponse_shutdown_DeregistersCallbackTestPositive``
     - Verify shutdown triggers callback deregistration. Tests that shutdown properly deregisters the callback handler.
     - Callback is deregistered via ``ENGAPIdRegisterQRCodeBMResponseHandler`` with NULL handler. Cleanup is performed correctly. Resources are freed properly.
   * - 25
     - ``com_nds_core_QRCodeResponse_shutdown_CountEqualsOneClearsPersistObjectTestPositive``
     - Verify shutdown with a single registered listener for a specific request type (requestType=1). Tests the ``count == 1`` shutdown path that clears the associated persist object via ``NAT_CLEAR_PERSIST_OBJECT``.
     - ``NatClearPersistObject`` is called once for the request type being shut down. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is called with NULL handler to deregister the callback for that specific request type. Second shutdown with count==0 does not call deregister.
   * - 26
     - ``NATQRCODE_natAddQRCodeListener_ClearsPreviousPersistObjectTestPositive``
     - Verify clearing of previous persist object when adding listener for same request type that already has a pending request. Tests that ``NAT_CLEAR_PERSIST_OBJECT`` is called before registering new listener.
     - ``NatClearPersistObject`` is called once to clear previous persist object. New listener is registered successfully via ``ENGAPIRegisterQRCodeBMResponseHandler``. Listener count is incremented correctly.
   * - 27
     - ``NATQRCODE_natAddQRCodeListener_RequestTypeZeroNoClearOnFirstCallTestPositive``
     - Verify that ``NatClearPersistObject`` is NOT called when adding listener for ``QR_CODE_REQ_TYPE_UNDEFINED`` (requestType=0) on first call. Tests that clear only happens when count > 0.
     - ``NatClearPersistObject`` is NOT called (Times(0)). Listener is registered successfully with request type 0. First listener registration does not trigger persist object cleanup since count was 0.
   * - 28
     - ``com_nds_core_QRCodeResponse_shutdown_UndefinedTypeNoClearPersistTestPositive``
     - Verify shutdown with ``QR_CODE_REQ_TYPE_UNDEFINED`` does not call ``NatClearPersistObject`` even after listener setup. Tests that memset is used for UNDEFINED type, not individual clear persist calls.
     - ``NatClearPersistObject`` is NOT called for UNDEFINED type. ``ENGAPIdRegisterQRCodeBMResponseHandler`` is called with NULL handler. Uses memset for cleanup instead of individual clear persist calls.

Function Behavior Summary
-------------------------

**NATQRCODE_natRequestQRCode Function Flow:**

1. **Parameter Validation:** Checks if env is not NULL and uri_length is not 0 (via JNI macro)
2. **Data Extraction:** Retrieves byte array data using JNI macros
3. **Request Type Storage:** Stores request type in global variable ``f_qrCodeRequestType``
4. **API Invocation:** Calls ``ENGAPIRequestQRCode`` with request type, data, and length
5. **Result Handling:** Returns ``JNI_OK`` on success, ``JNI_ERROR`` on failure
6. **Memory Cleanup:** Releases byte array elements using JNI macro

**NATQRCODE_natAddQRCodeListener Function Flow:**

1. **Class Reference:** Gets object class reference using JNI macro
2. **Previous Object Cleanup:** If there is already a pending request for the same request type (count > 0), clears the previous persist object using ``NAT_CLEAR_PERSIST_OBJECT``
3. **Method Lookup:** Retrieves callback method using JNI macro
4. **Object Persistence:** Sets persistent object reference using JNI macro
5. **Callback Registration:** Registers ``NotifyJava_QRCodeBitMapResponse`` callback via ``ENGAPIRegisterQRCodeBMResponseHandler``
6. **Counter Update:** Increments listener count for the request type

**NATQRCODE_natGetNativeCanvasReference Function Flow:**

1. **Canvas Validation:** Validates canvas object using JNI macros
2. **Canvas Pointer:** Retrieves pointer to native canvas structure
3. **Canvas Destruction:** Calls ``APIDavinci_DestroyCanvas`` to destroy the canvas instance
4. **Canvas Reassignment:** Associates native canvas structure with Java canvas object
5. **Result Return:** Returns OK/ERROR based on destruction result

**com_nds_core_QRCodeResponse_shutdown Function Flow:**

1. **Type Check:** Checks if request type is ``QR_CODE_REQ_TYPE_UNDEFINED``
2. **Global Cleanup:** If undefined, clears all listener data and deregisters all handlers
3. **Count Management:** If specific type with count=1, deregisters handler; if count>1, decrements count
4. **Handler Deregistration:** Calls ``ENGAPIdRegisterQRCodeBMResponseHandler`` with NULL when appropriate
5. **Counter Reset:** Resets listener count when fully deregistered

**Key Test Scenarios Covered:**

* **Success Paths:** Valid parameters, successful API calls, proper return values
* **API Failures:** Handling of errors from ``ENGAPIRequestQRCode`` and ``APIDavinci_DestroyCanvas``
* **Parameter Validation:** NULL environment, invalid parameters
* **Boundary Conditions:** Min/max request types, min/max data lengths
* **Listener Management:** Single/multiple listener registration and deregistration
* **Callback Mechanics:** Function pointer capture, registration, and deregistration
* **Resource Management:** Proper cleanup in all scenarios
* **Edge Cases:** Multiple shutdown calls, shutdown without listeners

**Mock Dependencies:**

* ``ENGAPIRequestQRCode`` - QR code generation API
* ``ENGAPIRegisterQRCodeBMResponseHandler`` - Callback registration API
* ``ENGAPIdRegisterQRCodeBMResponseHandler`` - Callback deregistration API
* ``APIDavinci_DestroyCanvas`` - Canvas destruction API
* ``NatClearPersistObject`` - Clear persisted JNI object reference
* JNI Macros: ``NAT_GET_ARRAY_LEN``, ``NAT_GET_BYTEARRAY_ELEMENTS``, ``NAT_RELEASE_BYTEARRAY_ELEMENTS``, ``NAT_GET_OBJCLASSREF``, ``NAT_GET_METHOD``, ``NAT_SET_PERSIST_OBJECT``, ``NAT_CLEAR_PERSIST_OBJECT``, ``GET_JNI_CANVAS_OBJPTR``, ``IF_JNI_CANVAS_INVALID``, ``GET_DAVINCI_CANVAS_REF``

**Global Variables Tested:**

* ``f_qrCodeRequestType`` - Current QR code request type
* ``f_qrCodeResponseCbObj[]`` - Array of callback objects for each request type
* ``f_qrCodeResponsCbMeth[]`` - Array of callback methods for each request type
* ``f_qrcodeRequest_count[]`` - Array of listener counts for each request type
* ``f_nativeImagecanvas`` - Native canvas reference
* ``gEnv`` - Global JNI environment pointer

**Configuration Constants:**

* ``MAX_NUM_QR_CODE_TYPES`` - Maximum number of QR code types (8)
* ``QR_CODE_REQ_TYPE_UNDEFINED`` - Undefined request type identifier (0)
* ``JNI_OK`` - JNI success return value (0)
* ``JNI_ERROR`` - JNI error return value (-1)
* ``OK`` - Success status
* ``ERROR`` - Error status

**Test Limitations:**

* JNI macro mocking not implemented - tests focus on mockable external APIs
* Full callback invocation requires additional JNI infrastructure
* Canvas macros (``GET_JNI_CANVAS_OBJPTR``, ``IF_JNI_CANVAS_INVALID``, ``GET_DAVINCI_CANVAS_REF``) require JNI environment
* Tests validate function logic and API interactions rather than full JNI integration
