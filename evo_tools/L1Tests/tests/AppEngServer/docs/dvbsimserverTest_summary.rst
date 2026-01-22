====================================
dvbsimserverTest.cpp Summary
====================================

Component Under Test
--------------------

* **File Path:** ``engine/AppEngine/appengrpc/server/dvbsimserver.c``
* **Component:** AppEngServer (AppEngine RPC Server)
* **Module:** DVB SIM Server Stub Functions

Test Suite Overview
-------------------

This test suite provides comprehensive unit testing for the 
``ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub`` function from the 
DVB SIM server module. The function acts as an IPC stub that handles 
deserialization of input parameters, calls the underlying DVB SIM API, and 
serializes the results for transmission back to the client.

Purpose
-------

The primary objectives of this test suite are to:

* Verify correct handling of valid input parameters and successful API calls
* Validate proper error handling when the underlying API returns error status
* Test serialization failure scenarios
* Ensure boundary conditions are handled correctly (zero and maximum values)
* Validate edge cases such as allocation failures

Test Cases Summary
------------------

The test suite includes **6 test cases** covering various scenarios:

.. table::
   :widths: 10 40 30 15 15

   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | Test  | Test Case Name                            | Test Scenarios                 | Expected Results | Test Type     |
   | No.   |                                            |                                |                  |               |
   +=======+============================================+================================+==================+===============+
   | 1     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | Valid inputs with successful   | SERIALIZE_OK     | Standard      |
   |       | BarkerTSID_Stub_ValidInputsTestPositive    | API call. Tests normal         | returned, API    | (Positive)    |
   |       |                                            | operation path with valid      | called with      |               |
   |       |                                            | group_id and proper            | correct params,  |               |
   |       |                                            | serialization                  | result           |               |
   |       |                                            |                                | serialized       |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | 2     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | Underlying API returns ERROR.  | SERIALIZE_OK     | Standard      |
   |       | BarkerTSID_Stub_APIReturnsErrorTestNegative| Tests error handling when API  | returned, error  | (Negative)    |
   |       |                                            | fails, ensuring only error     | status           |               |
   |       |                                            | status is serialized           | serialized, no   |               |
   |       |                                            |                                | data serialized  |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | 3     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | Serialization function         | SERIALIZE_       | Standard      |
   |       | BarkerTSID_Stub_SerializationFailsTest     | returns SERIALIZE_FAILURE.     | FAILURE or non-  | (Negative)    |
   |       | Negative                                   | Tests handling of              | OK status        |               |
   |       |                                            | serialization errors           | returned         |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | 4     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | Input group_id is zero.        | SERIALIZE_OK     | Standard      |
   |       | BarkerTSID_Stub_ZeroGroupIdTestPositive    | Tests boundary condition with  | returned, zero   | (Positive)    |
   |       |                                            | minimum value                  | value handled    |               |
   |       |                                            |                                | correctly        |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | 5     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | Input group_id is 0xFFFFFFFF.  | SERIALIZE_OK     | Standard      |
   |       | BarkerTSID_Stub_MaxGroupIdTestPositive     | Tests boundary condition with  | returned, max    | (Positive)    |
   |       |                                            | maximum value                  | value handled    |               |
   |       |                                            |                                | correctly        |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+
   | 6     | ENGAPIDvbSimGetVODServiceGroupIDFromVOD    | IPCUtil_AllocateMessage        | Function         | Standard      |
   |       | BarkerTSID_Stub_AllocationFailsTest        | returns failure. Tests edge    | completes,       | (Negative)    |
   |       | Negative                                   | case when message allocation   | allocation       |               |
   |       |                                            | fails                          | failure handled  |               |
   +-------+--------------------------------------------+--------------------------------+------------------+---------------+

**Total Test Cases: 6**

Test Coverage Summary
---------------------

The test suite provides comprehensive coverage of:

**Positive Scenarios (3 test cases):**

* Normal operation with valid inputs
* Boundary condition: zero group_id
* Boundary condition: maximum group_id (0xFFFFFFFF)

**Negative Scenarios (3 test cases):**

* API error handling
* Serialization failure handling
* Message allocation failure handling

**Key Functions Mocked:**

* ``ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID`` - Core DVB SIM API
* ``IPCUtil_AllocateMessage`` - IPC message allocation
* ``IPCUtil_SerializeUint32`` - Integer serialization
* ``IPCUtil_SerializeData`` - Data serialization
* ``IPCUtil_DeSerializeData`` - Data deserialization
* ``IPCUtil_FreeMessage`` - IPC message cleanup

Test Execution
--------------

**Build Command:**

.. code-block:: bash

   cd evo_tools/L1Tests
   mkdir -p build_appengserver
   cd build_appengserver
   cmake .. -DCOMPONENT=AppEngServer
   make

**Run Command:**

.. code-block:: bash

   cd evo_tools/L1Tests/build_appengserver/tests/AppEngServer
   ./Evo_AppEngServer_Test

**Expected Output:**

.. code-block:: text

   [==========] Running 6 tests from 1 test suite.
   [----------] Global test environment set-up.
   [----------] 6 tests from AppEngServerTest
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ValidInputsTestPositive
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ValidInputsTestPositive (0 ms)
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_APIReturnsErrorTestNegative
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_APIReturnsErrorTestNegative (0 ms)
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_SerializationFailsTestNegative
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_SerializationFailsTestNegative (0 ms)
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ZeroGroupIdTestPositive
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ZeroGroupIdTestPositive (0 ms)
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_MaxGroupIdTestPositive
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_MaxGroupIdTestPositive (0 ms)
   [ RUN      ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_AllocationFailsTestNegative
   [       OK ] AppEngServerTest.ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_AllocationFailsTestNegative (1 ms)
   [----------] 6 tests from AppEngServerTest (1 ms total)

   [----------] Global test environment tear-down
   [==========] 6 tests from 1 test suite ran. (1 ms total)
   [  PASSED  ] 6 tests.

Notes
-----

* All tests utilize Google Test (GTest) and Google Mock (GMock) frameworks
* Tests are isolated and do not depend on external system state
* Mock objects are used to simulate IPC utilities and DVB SIM API behavior
* Tests follow the repository's L1 testing conventions and patterns
* The test fixture ``AppEngServerTest`` extends ``EvoBaseFixture`` for consistency
