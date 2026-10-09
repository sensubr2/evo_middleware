MHC_ACM parsepait L1 Test Summary
=================================

This summary describes the L1 unit tests in ``parsepaitTest.cpp`` for the
PAIT XML parsing subsystem in ``engine/MHC_ACM/appstore/code/parsepait.c``.
The suite uses Google Test and Google Mock with the ``EvoBaseFixture`` pattern.
External FFS, IXML, SafeC, memory-allocation, local-datasource, storage, and
application-information dependencies are mocked through
``MHC_ACM_parsepaitMock``.

Functions Covered
-----------------

* ``PAIT_updatePaitVersionCheckStatus()`` and ``PAIT_checkVersion()``:
  verify version-check state and null-input handling.
* ``PAIT_getNumberOfAppsInPAIT()``: verify the initial app count.
* ``ReadStoredPaitXmlData()``: cover output validation, FFS failures, memory
  allocation failure, zero-length files, and a successful read.
* ``PAIT_getActiveEpgAppID()``: cover missing PAIT XML and filename allocation
  failure.
* ``PAIT_storePAITXml()``: cover directory-creation failure, the non-fatal
  already-exists case, and successful persistence of the XML payload.
* ``FindTranspondersNode()``, ``FindFirstTranspondersNode()``, and
  ``FindApplicationNode()``: cover null inputs and missing child nodes.
* ``ExtractTransponderNames()``: cover invalid inputs, an empty node list, and
  successful extraction of a transponder name.
* ``ExtractTransponderDefaultIndex()``: cover invalid inputs, missing
  attributes, and successful extraction of the default index.
* ``ExtractTransponderTuningData()``: cover invalid inputs, an empty node list,
  and successful parsing of tuning data.

Test Case Table
---------------

.. list-table::
   :header-rows: 1
   :widths: 5 55 35 10

   * - No.
     - Test Case ID
     - Coverage
     - Type
   * - 1
     - ``PAIT_updatePaitVersionCheckStatus_Equal_CheckVersionReturnsTrue_TestPositive``
     - Equal version status makes ``PAIT_checkVersion()`` return TRUE.
     - Positive
   * - 2
     - ``PAIT_updatePaitVersionCheckStatus_NotEqual_CheckVersionReturnsFalse_TestPositive``
     - Not-equal version status makes ``PAIT_checkVersion()`` return FALSE.
     - Positive
   * - 3
     - ``PAIT_checkVersion_NullDataPointer_ReturnsFalse_TestNegative``
     - A null PAIT data pointer returns FALSE.
     - Negative
   * - 4
     - ``PAIT_getNumberOfAppsInPAIT_ReturnsDefaultZero_TestPositive``
     - The app count is initially zero.
     - Positive
   * - 5
     - ``ReadStoredPaitXmlData_NullXmlDataPointer_ReturnsError_TestNegative``
     - A null XML data output pointer returns ERROR.
     - Negative
   * - 6
     - ``ReadStoredPaitXmlData_NullXmlLengthPointer_ReturnsError_TestNegative``
     - A null XML length output pointer returns ERROR.
     - Negative
   * - 7
     - ``ReadStoredPaitXmlData_FileNotFound_ReturnsError_TestNegative``
     - Missing PAIT XML file returns ERROR.
     - Negative
   * - 8
     - ``ReadStoredPaitXmlData_MallocFails_ReturnsError_TestNegative``
     - Allocation failure after opening the file returns ERROR.
     - Negative
   * - 9
     - ``ReadStoredPaitXmlData_ZeroFileSize_ReturnsError_TestNegative``
     - A zero-length PAIT XML file returns ERROR.
     - Negative
   * - 10
     - ``ReadStoredPaitXmlData_AllFfsSucceeds_ReturnsOk_TestPositive``
     - Successful FFS operations read and return the file contents.
     - Positive
   * - 11
     - ``PAIT_getActiveEpgAppID_FileNotFound_ReturnsError_TestNegative``
     - Missing PAIT XML file returns ERROR when the active app ID is unset.
     - Negative
   * - 12
     - ``PAIT_getActiveEpgAppID_MallocForFilenameFails_ReturnsError_TestNegative``
     - Filename buffer allocation failure returns ERROR.
     - Negative
   * - 13
     - ``PAIT_storePAITXml_CreateDirectoryFails_NoWrite_TestNegative``
     - Directory creation failure prevents writing PAIT XML.
     - Negative
   * - 14
     - ``PAIT_storePAITXml_DirectoryAlreadyExists_AttemptsMalloc_TestPositive``
     - An existing directory is non-fatal and processing continues.
     - Positive
   * - 15
     - ``PAIT_storePAITXml_StorageSucceeds_WritesXmlAndClosesFile_TestPositive``
     - Successful storage writes the supplied XML payload and length, then closes the file.
     - Positive
   * - 16
     - ``FindTranspondersNode_NullNodePointer_ReturnsNull_TestNegative``
     - A null node pointer returns NULL.
     - Negative
   * - 17
     - ``FindTranspondersNode_NullTargetType_ReturnsNull_TestNegative``
     - A null target type returns NULL.
     - Negative
   * - 18
     - ``FindTranspondersNode_NoChildren_ReturnsNull_TestNegative``
     - A node without children returns NULL.
     - Negative
   * - 19
     - ``FindFirstTranspondersNode_NullNodePointer_ReturnsNull_TestNegative``
     - A null node pointer returns NULL.
     - Negative
   * - 20
     - ``FindFirstTranspondersNode_NoTranspondersNode_ReturnsNull_TestNegative``
     - No matching transponders child returns NULL.
     - Negative
   * - 21
     - ``FindApplicationNode_NullApplicationsNode_ReturnsNull_TestNegative``
     - A null applications node returns NULL.
     - Negative
   * - 22
     - ``FindApplicationNode_NoChildNodes_ReturnsNull_TestNegative``
     - No matching application child returns NULL.
     - Negative
   * - 23
     - ``ExtractTransponderNames_NullTranspondersNode_ReturnsError_TestNegative``
     - A null transponders node returns ERROR.
     - Negative
   * - 24
     - ``ExtractTransponderNames_NullNamesBuf_ReturnsError_TestNegative``
     - A null entry-point names buffer returns ERROR.
     - Negative
   * - 25
     - ``ExtractTransponderNames_ZeroEntryPointSize_ReturnsError_TestNegative``
     - A zero entry-point size returns ERROR.
     - Negative
   * - 26
     - ``ExtractTransponderNames_ZeroCapacity_ReturnsError_TestNegative``
     - A zero output capacity returns ERROR.
     - Negative
   * - 27
     - ``ExtractTransponderNames_NullOutCount_ReturnsError_TestNegative``
     - A null output count pointer returns ERROR.
     - Negative
   * - 28
     - ``ExtractTransponderNames_EmptyNodeList_ReturnsError_TestNegative``
     - An empty transponders child list returns ERROR.
     - Negative
   * - 29
     - ``ExtractTransponderDefaultIndex_NullNode_ReturnsError_TestNegative``
     - A null transponders node returns ERROR.
     - Negative
   * - 30
     - ``ExtractTransponderDefaultIndex_NullOutputPointer_ReturnsError_TestNegative``
     - A null default-index output pointer returns ERROR.
     - Negative
   * - 31
     - ``ExtractTransponderDefaultIndex_NoAttributes_ReturnsError_TestNegative``
     - A node without an attribute map returns ERROR.
     - Negative
   * - 32
     - ``ExtractTransponderDefaultIndex_AttributeNotFound_ReturnsError_TestNegative``
     - A missing ``default_index`` attribute returns ERROR.
     - Negative
   * - 33
     - ``ExtractTransponderDefaultIndex_AttributeFound_ReturnsOk_TestPositive``
     - A numeric ``default_index`` attribute is parsed and returned.
     - Positive
   * - 34
     - ``ExtractTransponderTuningData_NullTranspondersNode_ReturnsError_TestNegative``
     - A null transponders node returns the error parse status.
     - Negative
   * - 35
     - ``ExtractTransponderTuningData_NullEntryPoint_ReturnsError_TestNegative``
     - A null output array returns the error parse status.
     - Negative
   * - 36
     - ``ExtractTransponderTuningData_ZeroCapacity_ReturnsError_TestNegative``
     - A zero output capacity returns the error parse status.
     - Negative
   * - 37
     - ``ExtractTransponderTuningData_EmptyNodeList_ReturnsCountMismatch_TestNegative``
     - An empty child list returns the entry-point count mismatch status.
     - Negative
   * - 38
     - ``ExtractTransponderNames_SingleTransponderAllProps_ReturnsOk_TestPositive``
     - A complete transponder node yields its name and count.
     - Positive
   * - 39
     - ``ExtractTransponderTuningData_SingleTransponderAllFields_ReturnsSuccess_TestPositive``
     - A complete transponder node yields parsed tuning data.
     - Positive

**Total MHC_ACM parsepait Component Test Cases: 39** (9 positive, 30 negative)

How to Run
----------

.. code-block:: bash

   cd evo_tools/L1Tests/tests/MHC_ACM
   mkdir build && cd build
   cmake ..
   make
   ./Evo_MHC_ACM_Test
