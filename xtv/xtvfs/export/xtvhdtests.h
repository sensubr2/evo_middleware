/*****************************************************************************\
    Copyright (c) NDS Limited 2007

    P R O P R I E T A R Y  &  C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

  ===========================================================================
  \PURPOSE: HDD TESTS
    HDD Test definitions and results

    Note:
    This file is formatted to be used with Doxygen.
    Thus, it includes some special symbols that should be ignored when reading this H file.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


#ifndef _XTVHDTESTS_H_
#define _XTVHDTESTS_H_

/** @mainpage XTVFS Disk Health Check Test Guide

      @image html NDSlogo.png
      @author Simon Taib
      @version 1.0.3
      @date 10 September 2007

    @section Document Information & Copyright

        Document Title: XTV: XTVFS Disk Health Check Test Guide   @n
        Document Number: XT-T647     @n
        Issue: 3  @n
        Release date: 10 September 2007  @n
        Owner: Simon Taib  @n
        Writer: Mordechai Brown   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property of NDS Limited.
        The technologies herein may be the subject of patents pending and granted or other similar protection.
        This document must not be used for commercial purposes other than your own internal discussions, nor copied,
         disclosed, reproduced, stored in a retrieval stem, or transmitted in any form or by any means (electronic,
         mechanical, photocopying, recording, or otherwise), or otherwise used, whether in whole or in part except
         in accordance with the prior written agreement of NDS Limited.
        NDS Limited reserves the right to request the return of this document at any time and any copies thereto.
        NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

  @section Introduction

    Modern hard disk drives (HDD) and the HDD drivers obtain and keep information about the health of the HDD,
     its temperature, etc. The drivers are also able to run S.M.A.R.T. tests on the HDD
     (for example DST (disk self-test) and report the results to XTVFS.

    The tests described here are called by the HDD Health Check functions described in the
     <i>XTV File System Low Level Interface,</i> document no. XT-T064.

    The functions that are used to perform the health tests are generic in the sense that all tests use
     a single API, though the specific test number, input parameters, and test results are specified
     separately.
    This document defines the set of constants that define the test numbers and the set of structures
     used for input and output.

    To enable the extension of the set of attributes and tests without changing of intermediate modules,
    IOCTL style is used. That is, a small set of generic functions is defined. The only explicit
    parameters are the drive ID and the test or information query ID. The last ID will define the actual
    structure of the input and output parameters. At the level of the HDD driver, the drive ID is its
    number.

    The set of health attributes and tests may be extended in the future.

    @section TestTypes Request Types

      Two types of requests are supported:
      - Information - information regarding the HDD is returned synchronously @n
          Information is requested using the function XHddLowTestGetInfo, described in XT-T064. @n
          Refer to the @ref INFO section for a list of available requests, and data structures. @n@n
      - Tests - tests take time (sometimes several minutes) to run and may be handled synchronously or asynchronously, as requested @n
          Tests are requested using the function XHddLowTestExecuteOnDisk, described in XT-T064. @n
          Refer to the @ref TESTS section for a list of available tests, and data structures.

      This file contains definitions of HDD health tests, data structures, and so on. They are used
      by functions defined in xtvhd.h and xtvfsapi.h.


  @section Implementation

    @ref TESTS_SUPPORTED, @ref SHORT_TEST, @ref TYPES_INFO_SUPPORTED, and @ref DISK_ID have been implemented by a number of
     HDD driver vendors and there is no intention to change them.
    All of the other requests described in this Guide are NDS's suggested implementations and may be the subject of discussions
     between the driver manufacturer and NDS.

    All the structures that are used as input or output parameters for the two relevant XT-T064 functions
     (XHddLowTestGetInfo and XHddLowTestExecuteOnDisk) have a 'Size' field which acts as an input and output parameter.
    The purpose of this field is to keep the HDD driver and XTVFS synchronized. New fields might be added to one
     of the structures, thus creating a situation where there are old versions of XTVFS and HDD drivers that
     do not use the new fields, and new (updated) versions which use these fields.
     There are four cases for this situation:
      - Both an old XTVFS version and an old HDD driver version are used. There is no synchronization issue in this case.  @n
      - An old XTVFS version and a new HDD driver version are used. Without appropriate protection, this case
          results in a synchronization issue, since XTVFS supplies a smaller struct than the driver expects,
          meaning that the driver fills more than the data required by XTVFS. This might cause memory corruption. @n
      - A new XTVFS version and an old HDD driver version are used. Without appropriate protection, this case
          results in a synchronization issue, since XTVFS supplies a bigger struct than the driver expects,
          meaning that the driver fills less than the data required by XTVFS, and XTVFS uses irrelevant data.      @n
      - Both a new XTVFS version and a new HDD driver version are used. There is no synchronization issue in this case.

    Therefore, XTVFS provides the allocated size of the structure to the HDD Driver.
     It sets the HDD driver's limits for reading and updating the structure's fields.
    The HDD driver must update the 'Size' field according to the sum of the sizes of the fields
     that the HDD driver actually updated. It sets XTVFS limits for reading the structure's fields.

    @note Updating the 'Size' field must be done using the @ref XHDDTEST_END_FIELD_OFFSET macro.
          In addition, this macro must be used for validating that
           all of the structure's fields are within the structure's memory boundries. @n
          For usage information, refer to @ref END_FIELD_OFFSET_macro.

   @subsection SizeField The 'Size' field
      The size field is used as in/out parameter in the input data structure and the output data structure of several tests. 
      See detailed explanation in the section describing @ref PseudoCode.
      - In  - The byte offset from the end of the last field to the start of the structure, set by XTVFS's client.
      - Out - The byte offset from the end of the last field updated by the HDD driver to the start of the structure. 
              Must be less than or equal to the value provided by XTVFS's client.
      
      Due to byte padding in different compliers or compilation switches, instead of using sizeof() for getting the size of
       the structure and its fields (which in some cases does not take into account the additional padding bytes), 
       it is more accurate to use the byte offset from the end of the last field to the start of the structure. 
       The @ref XHDDTEST_END_FIELD_OFFSET macro calculates this offset.
      
  

  @section Terms Terms and Definitions

    The following terms are used in this document.@n

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Term</b></TD>
      <TD ALIGN = "left"> <b>Definition</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DST </TD>
      <TD ALIGN = "left"> Disk Self-Test. Includes a disk scan for bad sectors </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> HDD </TD>
      <TD ALIGN = "left"> Hard disk drive </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> IOCTL </TD>
      <TD ALIGN = "left"> I/O control. A method for using a generic function to run non-standard operations. </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> S.M.A.R.T. or SMART </TD>
      <TD ALIGN = "left"> Self-Monitoring Analysis and Reporting Technology. Monitors HDDs to detect and report on
                          several reliability attributes, in order to anticipate failures. </TD>
    </TR>

*/

/* End of Main Page */


/**
  @defgroup TESTS Health Tests
   @brief Tests are requested using the function XHddLowTestExecuteOnDisk, described in XT-T064.

  @defgroup INFO Health Information
   @brief Information is requested using the function XHddLowTestGetInfo, described in XT-T064.
*/

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XHDDTEST_VERSION                1.0.3
#define XHDDTEST_NOT_DEFINED            0xFFFFFFFF  /*!< @brief Used when the requested information is unavailable @ingroup INFO */
#define XHDDTEST_DISK_NAME_SIZE         40          /*!< @brief Maximum size of buffer containing HDD's name @ingroup DISK_ID */
#define XHDDTEST_SERIAL_NUMBER_SIZE     20          /*!< @brief Maximum size of buffer containing HDD's serial number @ingroup DISK_ID */
#define XHDDTEST_REVISION_SIZE          8           /*!< @brief Maximum size of buffer containing HDD's firmware revision @ingroup DISK_ID */
#define XHDDTEST_NULL_TERMINATION_SIZE  1           /*!< @brief The required size for the NULL termination character for the buffers.
                                                         @note This definition is needed since the DISK_ID-related size definitions
                                                                correspond to the values that are defined in the ATA standard, which means
                                                                that they do not include space for the NULL termination character. @ingroup DISK_ID */


/** @addtogroup General_Information General Information */
/* @{ */

/** @addtogroup END_FIELD_OFFSET_macro XHDDTEST_END_FIELD_OFFSET Macro*/
/* @{ */

/** @brief Macro for retrieving the offset in bytes between the end of the supplied field and the beginning of the structure to which it belongs.
    @param[in] structure - The structure's type (for example: the XHddTest_DiskId_ structure)
    @param[in] field - The name of the field for which to query the offset (for example: the Revision field in the XHddTest_DiskId_ structure)
    @return The offset in bytes between the end of the supplied field and the beginning of the structure to which it belongs. */

#ifdef ENABLE_LP64_SUPPORT
#define XHDDTEST_END_FIELD_OFFSET(structure, field) ((uintptr_t)(&(((structure *)0)->field)) + sizeof(((structure *)0)->field))
#else
#define XHDDTEST_END_FIELD_OFFSET(structure, field) ((int)(&(((structure *)0)->field)) + sizeof(((structure *)0)->field))
#endif

/** @page END_FIELD_OFFSET_macro_description
    @section Macro_Description Description
    In order to avoid problems due to packing and padding of structs without being too platform dependent,
     updating a structure's 'Size' field must be done using the @ref XHDDTEST_END_FIELD_OFFSET Macro. @n
    In addition, before updating or using any of the structure's other fields, this macro should be used
     in order to check that the field is within the structure's memory boundries.


    @section PseudoCode Pseudo code for the way that both XTVFS clients and HDD drivers use and update the structure's 'Size' field

    @subsection ClientSide XTVFS Client Side
    - <i> For a structure used as an @b input parameter: </i>
    <pre>
     Allocate the relevant structure
     Set structure.Size = XHDDTEST_END_FIELD_OFFSET(structure's type, last field's name)
     Call the appropriate XTVFS function
     If the value of structure.Size was updated by the driver to a smaller value, it means that 
       the driver didn't use all the fields. 
    </pre>


    - <i> For a structure used as an @b output parameter: </i>
    <pre>
     Allocate the relevant structure
     Set structure.Size = XHDDTEST_END_FIELD_OFFSET(structure's type, last field's name)
     Call the appropriate XTVFS function
     loop
         For each of the structure's fields:
          if (XHDDTEST_END_FIELD_OFFSET(structure's type, field's name) <= structure.Size) {
              The field was updated by the driver and can be used
          }
          else {
              break;
          }
     end loop
    </pre>

    @subsection DriverSide HDD Driver Side
    - <i> For a structure used as an @b input parameter: </i>
    <pre>
     loop
         For each of the structure's fields:
          if (XHDDTEST_END_FIELD_OFFSET(structure's type, field's name) <= structure.Size) {
              The field contains relevant data, and thus it can be used
          }
          else {
              break;
          }
     end loop
     Set structure.Size = XHDDTEST_END_FIELD_OFFSET(structure's type, the name of the last field which was used)
    </pre>

    - <i> For a structure used as an @b output parameter: </i>
    <pre>
     loop
         For each of the structure's fields:
          if (XHDDTEST_END_FIELD_OFFSET(structure's type, field's name) <= structure.Size) {
              Update the field with relevant data
          }
          else {
              break;
          }
     end loop
     Set structure.Size = XHDDTEST_END_FIELD_OFFSET(structure's type, the name of the last field which was set)
    </pre>


    @note It is highly recommended to change the implementations of both XTVFS clients and HDD drivers 
           whenever the structure is changed (to include all the new fields that were added to the structure and to 
           set its 'Size' field accordingly).

 */
/* @} */    /* End of END_FIELD_OFFSET_macro group */

/* @} */    /* End of General_Information group */



/*****************************************************************************\
TESTS
\*****************************************************************************/

/** @addtogroup TESTS */
/* @{ */

/** @brief Tests list in bit mask format, i.e., one bit corresponds to each test */
typedef enum XHddTest_TestType_ {
    XHDDTEST_TESTS_SUPPORTED            = 0x01, /*!< @brief Get the bit mask of supported tests */
    XHDDTEST_SHORT_TEST                 = 0x02, /*!< @brief Short DST test for STB Health Check, run in
                                                            captive (non-interruptive) mode on the HDD */
    XHDDTEST_SHORT_DST_INTERRUPTIVE     = 0x04, /*!< @brief Short DST test, run in interruptive mode on
                                                            the HDD (i.e., can be stopped at any time) */
    XHDDTEST_EXTENDED_TEST              = 0x08, /*!< @brief Long DST test, run in captive (non-interruptive) mode on the HDD */
    XHDDTEST_SELECTIVE_TEST             = 0x10, /*!< @brief DST test on selected LBA regions, run in
                                                            captive (non-interruptive) mode on the HDD */
    XHDDTEST_LOW_LEVEL_FORMAT           = 0x20, /*!< @brief Write zeros to the defined sectors on the HDD and verify */
    XHDDTEST_EXTENDED_DST_INTERRUPTIVE  = 0x40, /*!< @brief Long DST test, run in interruptive mode on the HDD */
    XHDDTEST_SELECTIVE_DST_INTERRUPTIVE = 0x80  /*!< @brief DST test on selected LBA regions, run in interruptive mode on the HDD */
} XHddTest_TestType;


/*****************************************************************************\
    Definition of the results enumeration, which are common to the tests
\*****************************************************************************/
/** @brief Test results from HDD */
typedef enum XHddTest_TestResultCode_ {
    XHDDTEST_TEST_NO_ERROR          , /*!< @brief Test passed */
    XHDDTEST_TEST_ELECTR_ERROR      , /*!< @brief Test failed due to electrical failure */
    XHDDTEST_TEST_SS_ERROR          , /*!< @brief Test failed due to servo and/or seek failures */
    XHDDTEST_TEST_READ_ERROR        , /*!< @brief Test failed due to read failures */
    XHDDTEST_TEST_WRITE_ERROR       , /*!< @brief Test failed due to write failures */
    XHDDTEST_TEST_FAILED_RUN        , /*!< @brief Test failed to start running */
    XHDDTEST_TEST_FATAL_ERROR       , /*!< @brief Fatal or unknown error prevent test to finish */
    XHDDTEST_TEST_HANDLING_ERROR    , /*!< @brief Test failed, but seems to be handled by HDD */
    XHDDTEST_TEST_NOT_SUPPORTED     , /*!< @brief Test is not supported */
    XHDDTEST_TEST_ABORTED           , /*!< @brief Test is aborted */
    XHDDTEST_TEST_IS_RUNNING        , /*!< @brief Another test was called before and has not finished yet */
    XHDDTEST_TEST_PARAMETERS          /*!< @brief Wrong parameters */
} XHddTest_TestResultCode;

/** @brief Test results interpretation by driver
    @note Currently @ref XHDDTEST_INTERP_MINOR_ERRORS and @ref XHDDTEST_INTERP_MAJOR_ERRORS are not precisely defined.
          This issue is open for discussion between NDS and HDD vendors. */
typedef enum XHddTest_TestResultInterpretation_ {
    XHDDTEST_INTERP_NO_ERROR            , /*!< @brief Test passed */
    XHDDTEST_INTERP_MINOR_ERRORS        , /*!< @brief Minor errors were found */
    XHDDTEST_INTERP_MAJOR_ERRORS        , /*!< @brief Major errors were found */
    XHDDTEST_INTERP_FATAL_ERRORS        , /*!< @brief HDD could not be used */
    XHDDTEST_INTERP_FAILED_RUN          , /*!< @brief Failed to run the test */
    XHDDTEST_INTERP_NOT_SUPPORTED       , /*!< @brief Test result's interpretation is not supported */
    XHDDTEST_INTERP_TEST_NOT_SUPPORTED    /*!< @brief Test is not supported */
} XHddTest_TestResultInterpretation;


/*****************************************************************************\
    XHddTestAbort result code
\*****************************************************************************/
/** @brief Possible results for abort test request */
typedef enum XHddTest_AbortResult_ {
    XHDDTEST_ABORTED,           /*!< @brief Test was aborted successfully */
    XHDDTEST_NOT_ABORTED,       /*!< @brief Test refused to abort */
    XHDDTEST_NO_TEST_RUN,       /*!< @brief Nothing to abort */
    XHDDTEST_ABORT_ERROR,       /*!< @brief Abort failed */
    XHDDTEST_ABORT_IN_PROCESS   /*!< @brief Asynch abort is in process */
} XHddTest_AbortResult;


/*****************************************************************************\
    TESTS_SUPPORTED parameters
\*****************************************************************************/
/**
  @defgroup TESTS_SUPPORTED
   @brief Returns bitmask of tests supported.

   The structure XHddTest_SupportedTests_ stores a bitmask of the tests supported by the HDD driver.
   The enum @ref XHddTest_TestType_ defines the bits of the bitmask.

   To request the list of supported tests, XHddLowTestExecuteOnDisk parameters are set as follows: @n
     - @e test_id = XHDDTEST_TESTS_SUPPORTED @n
     - @e inParams = NULL @n
     - @e result = pointer to XHddTest_SupportedTests_ @n
     - @e callback = NULL (will only be run synchronously)

*/
/* @{ */
/**  @brief Stores a bitmask of the tests supported by the HDD driver */
typedef struct XHddTest_SupportedTests_ {
    XULONG                      Size;          /*!< @brief in/out: Size of this structure. See description of
                                                                    @ref SizeField in the introductory material. */
    XHddTest_TestResultCode     ResultCode;    /*!< @brief Result of this test */
    XULONG                      SupportedTest; /*!< @brief Mask of supported tests */
} XHddTest_SupportedTests;

/* @} */    /* End of TESTS_SUPPORTED group */


/*****************************************************************************\
    SHORT_TEST and SHORT_DST_INTERRUPTIVE parameters
\*****************************************************************************/

/**
  @defgroup SHORT_TEST SHORT_TEST & SHORT_DST_INTERRUPTIVE
   @brief Short DST test.

   The structure XHddTest_ShortTestResult_ stores the result of a short DST test.
   The test may be run in either captive (non-interruptive) mode or interruptive mode, which can be stopped at any time.

   To execute the test, XHddLowTestExecuteOnDisk parameters are set as follows: @n
    - @e test_id = XHDDTEST_SHORT_TEST or XHDDTEST_SHORT_DST_INTERRUPTIVE @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_ShortTestResult_ @n
    - @e callback = NULL if run synchronously, or a callback function address if run asynchronously

  @note The short DST test (either interruptive or non-interruptive) should cover the entire data partition,
         i.e., the first 2 percent of the HDD's size.

*/
/* @{ */

/**  @brief Stores the result of a short DST test */
typedef struct XHddTest_ShortTestResult_ {
    XULONG                   Size;        /*!< @brief in/out: Size of this structure. See description of
                                                                @ref SizeField in the introductory material. */
    XHddTest_TestResultCode  ResultCode;  /*!< @brief Result of this test */
    XHddTest_TestResultInterpretation   Interpretation; /*!< @brief Driver's interpretation of 'ResultCode' */
} XHddTest_ShortTestResult;

/* @} */    /* End of SHORT_TEST group */

/*****************************************************************************\
    EXTENDED_TEST  parameters
\*****************************************************************************/
/**
  @defgroup EXTENDED_TEST EXTENDED_TEST & EXTENDED_DST_INTERRUPTIVE
   @brief Long DST test.

   The structure XHddTest_ExtendedTestResult_ stores the result of a long DST test.
   The test may be run in either captive (non-interruptive) mode or interruptive mode, which can be stopped at any time.


   To execute the test, XHddLowTestExecuteOnDisk parameters are set as follows: @n
    - @e test_id = XHDDTEST_EXTENDED_TEST @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_ExtendedTestResult_ @n
    - @e callback = NULL if run synchronously, or a callback function address if run asynchronously

     @note This is NDS's suggested implementation and may be the subject of discussions between the driver manufacturer and NDS.
*/
/* @{ */

/**  @brief Stores the result of a long DST test */
typedef struct XHddTest_ExtendedTestResult_ {
    XULONG                   Size;  /*!< @brief in/out: Size of this structure. See description of
                                                         @ref SizeField in the introductory material. */
    XHddTest_TestResultCode             ResultCode;     /*!< @brief Result of this test */
    XHddTest_TestResultInterpretation   Interpretation; /*!< @brief Driver's interpretation of 'ResultCode' */
} XHddTest_ExtendedTestResult;

/* @} */    /* End of EXTENDED_TEST group */

/*****************************************************************************\
    SELECTIVE_TEST  parameters
\*****************************************************************************/

/**
  @defgroup SELECTIVE_TEST SELECTIVE_TEST & SELECTIVE_DST_INTERRUPTIVE
   @brief DST test on selected LBA regions

   Regions of LBAs may be defined and DST run on selected regions.
   The structure XHddTest_LbaRegion_ is used by XTVFS to define each region.
   The structure XHddTest_SelectiveTestPar_ provides the regions for the selective DST test.
   The structure XHddTest_SelectiveTestResult_ stores the result of the selective DST test.
   The test may be run in either captive (non-interruptive) mode or interruptive mode, which can be stopped at any time.

   To execute the test, XHddLowTestExecuteOnDisk parameters are set as follows: @n
    - @e test_id = XHDDTEST_SELECTIVE_TEST @n
    - @e inParams = pointer to XHddTest_SelectiveTestPar_ @n
    - @e result = pointer to XHddTest_SelectiveTestResult_ @n
    - @e callback = NULL if run synchronously, or a callback function address if run asynchronously

     @note This is NDS's suggested implementation and may be the subject of discussions between the driver manufacturer and NDS.
*/
/* @{ */

/** @brief LBA region for SELECTIVE_TEST */
typedef struct XHddTest_LbaRegion_ {
    XULONG Start;       /*!< @brief Start sector of region */
    XULONG Size;        /*!< @brief Size of region (in sectors) */
} XHddTest_LbaRegion;


#define XHDDTEST_MAX_NUM_REGIONS  5    /*!< @brief The maximum number of regions allowed per request */

/**  @brief Provides the regions for the selective DST test */
typedef struct XHddTest_SelectiveTestPar_ {
    XULONG             Size;            /*!< @brief in: Size of this structure. See description of
                                                         @ref SizeField in the introductory material. */
    XULONG             SelectionCount;  /*!< @brief Elements count in Selection. Must be <= MAX_NUM_REGIONS */
    XHddTest_LbaRegion Selection[XHDDTEST_MAX_NUM_REGIONS];    /*!< @brief Really it is Selection[SelectionCount]   */
} XHddTest_SelectiveTestPar;

/**  @brief Stores the result of the selective DST test */
typedef struct XHddTest_SelectiveTestResult_ {
    XULONG                   Size;           /*!< @brief in/out: Size of this structure. See description of
                                                                  @ref SizeField in the introductory material. */
    XHddTest_TestResultCode             ResultCode;     /*!< @brief Result of this test */
    XHddTest_TestResultInterpretation   Interpretation; /*!< @brief Driver's interpretation of 'ResultCode' */
} XHddTest_SelectiveTestResult;
/* @} */    /* End of SELECTIVE_TEST group */

/*****************************************************************************\
    XHDDTEST_LOW_LEVEL_FORMAT    parameters
\*****************************************************************************/
/**
  @defgroup LOW_LEVEL_FORMAT
   @brief  Write zeros to the defined sectors on the HDD and verify

   The structure XHddTest_LowLevelFormatTestPar_ specifies the sectors to be formatted.
   The purpose of this test is to fix all bad sectors among the specified sectors of the HDD.
   This is done by writing zeros to all of the specified sectors
    (the assumption is that writing to a bad sector either fixes it or causes it to be remapped).


   To execute the test, XHddLowTestExecuteOnDisk parameters are set as follows: @n
    - @e test_id = XHDDTEST_LOW_LEVEL_FORMAT @n
    - @e inParams = pointer to XHddTest_LowLevelFormatTestPar_ @n
    - @e result = NULL @n
    - @e callback = NULL if run synchronously, or a callback function address if run asynchronously

     @note This is NDS's suggested implementation and may be the subject of discussions between the driver manufacturer and NDS.
*/
/* @{ */

/**  @brief Specifies the sectors to be formatted */
typedef struct XHddTest_LowLevelFormatTestPar_ {
    XULONG Size;        /*!< @brief in: Size of this structure. See description of
                                         @ref SizeField in the introductory material. */
    XULONG Start;       /*!< @brief Start sector for the format */
    XULONG Count;       /*!< @brief Number of sectors to format */
} XHddTest_LowLevelFormatTestPar;
/* @} */    /* End of LOW_LEVEL_FORMAT group */

/* @} */
/* End of TESTS group */


/** @addtogroup INFO */
/* @{ */

/*****************************************************************************\
DISK STATUS INFO
\*****************************************************************************/
/** @brief Information types list in bit mask format, i.e., one bit corresponds to each type */
typedef enum XHddTest_InfoType_ {
    XHDDTEST_TYPES_INFO_SUPPORTED   = 0x1 , /*!< @brief Get the bit mask of supported info types */
    XHDDTEST_SMART_ATTRIBUTES       = 0x2 , /*!< @brief Get the SMART attributes information */
    XHDDTEST_TEMPERATURE            = 0x4 , /*!< @brief Get the current temperature and the min and max temperature limits */
    XHDDTEST_DISK_ID                = 0x8   /*!< @brief Get HDD ID information */
} XHddTest_InfoType;

/*****************************************************************************\
    TYPES_INFO_SUPPORTED    parameters
\*****************************************************************************/

/**
  @defgroup TYPES_INFO_SUPPORTED
   @brief  Returns bitmask of information types supported

   The structure XHddTest_SupportedInfoTypes_ stores a bitmask of the information types supported by the HDD driver.
   The enum @ref XHddTest_InfoType_ defines the bits of the bitmask.


   To request the list of supported tests, XHddLowTestGetInfo parameters are set as follows: @n
    - @e infoType = XHDDTEST_TYPES_INFO_SUPPORTED @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_SupportedInfoTypes_ @n
*/
/* @{ */

/**  @brief Stores a bitmask of the information types supported by the HDD driver */
typedef struct XHddTest_SupportedInfoTypes_ {
    XULONG       Size;           /*!< @brief in/out: Size of this structure. See description of
                                                      @ref SizeField in the introductory material. */
    XULONG       SupportedTest;  /*!< @brief Mask of supported tests */
} XHddTest_SupportedInfoTypes;

/* @} */    /* End of TYPES_INFO_SUPPORTED group */


/*****************************************************************************\
    S.M.A.R.T. ATTRIBUTES  parameters
\*****************************************************************************/

/**
  @defgroup SMART_ATTRIBUTES
   @brief Returns the SMART attributes information

   The structure XHddTest_AttributesResult_ stores the SMART related information and the HDD driver's
        interpretation of the HDD's state.
   The enum @ref XHddTest_SmartAttributes_ defines the SMART attributes used by XTVFS.


   To get the information, XHddLowTestGetInfo parameters are set as follows: @n
    - @e infoType = XHDDTEST_SMART_ATTRIBUTES @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_AttributesResult_ @n

     @note This is NDS's suggested implementation and may be the subject of discussions between the driver manufacturer and NDS.
*/
/* @{ */

/* attributes */
/**  @brief A list of the SMART attributes used by XTVFS */
typedef enum XHddTest_SmartAttributes_ {
    XHDDTEST_TEMPERATURE_ATTR,          /*!< @brief  The HDD's current temperature */
    XHDDTEST_HEALTH,                    /*!< @brief  HDD's health indication returned from SMART (Passed or Failed) */
    XHDDTEST_RELOCATED_SECTOR_COUNT,    /*!< @brief  Number of reallocated (remapped) sectors */
    XHDDTEST_DEVICE_POWER_CYCLE_COUNT,  /*!< @brief  Indicates the number of full power on/off cycles */
    XHDDTEST_RAW_READ_ERROR_RATE,       /*!< @brief  Indicates the rate of hardware read errors that occurred */
    XHDDTEST_THROUGHPUT_PERFORMANCE,    /*!< @brief  Overall (general) throughput performance of the HDD */
    XHDDTEST_SEEK_ERROR_RATE,           /*!< @brief  Rate of seek errors of the magnetic heads */
    XHDDTEST_SEEK_TIME_PERFORMANCE,     /*!< @brief  Average performance of seek operations of the magnetic heads */
    XHDDTEST_POWER_ON_HOURS,            /*!< @brief  Count of hours in power-on state */
    XHDDTEST_SPIN_UP_TIME,              /*!< @brief  Average time of spindle spin up from zero (RPM) to fully operational */
    XHDDTEST_ATTRIBUTES_NUMBER          /*!< @brief  Should be the last in the enum */
} XHddTest_SmartAttributes;

/* attribute values */
/**  @brief Stores a SMART attribute's relevant values
            If the attribute cannot be retrieved from the HDD, then all values of this struct must be zeros. @n
            CurrentValue, ValueThreshold, and MinValue fields hold normalized values.
            The normalized values range from 0 to 255, where 0 is the worst and 255 is the best score.

     @note  Consider the following example of values for the @ref XHDDTEST_RAW_READ_ERROR_RATE SMART
             attribute, taken from a real HDD: @n
                RawValueHigh   = 0          @n
                RawValueLow    = 139545370  @n
                CurrentValue   = 114        @n
                ValueThreshold = 006        @n
                MinValue       = 078        @n

*/
typedef struct XHddTest_SmartValue_ {
    XULONG      RawValueHigh;       /*!< @brief  High 32 bits of raw value (non-normalized value of SMART attribute) */
    XULONG      RawValueLow;        /*!< @brief  Low 32 bits of raw value (non-normalized value of SMART attribute) */
    XULONG      CurrentValue;       /*!< @brief  The HDD's interpretation of the raw value. If not defined,
                                                 equals @ref XHDDTEST_NOT_DEFINED */
    XULONG      ValueThreshold;     /*!< @brief  Sets the lower limit of the "good" range for CurrentValue  */
    XULONG      MinValue;           /*!< @brief  The historically worst value that the attribute has reached */
    XULONG      Reserved[3];        /*!< @brief  For future use */
} XHddTest_SmartValue;

/**  @brief The HDD driver's interpretation of the HDD's state, according to the values of the SMART attributes */
typedef enum XHddTest_SmartAttribInterpretation_ {
    XHDDTEST_SMART_INTERP_EXCELLENT,            /*!< @brief  The HDD is in excellent state (according to the SMART) */
    XHDDTEST_SMART_INTERP_GOOD,                 /*!< @brief  The HDD is in good state (according to the SMART) */
    XHDDTEST_SMART_INTERP_ACCEPTABLE,           /*!< @brief  The HDD is in acceptable state (according to the SMART) */
    XHDDTEST_SMART_INTERP_POOR,                 /*!< @brief  The HDD is in poor state (according to the SMART) */
    XHDDTEST_SMART_INTERP_ERROR,                /*!< @brief  The HDD is in fatal error state (according to the SMART) */
    XHDDTEST_SMART_INTERP_NOT_SUPPORTED         /*!< @brief  Interpretation of the attributes is not supported */
} XHddTest_SmartAttribInterpretation;

/**  @brief Stores the SMART related information and the HDD driver's interpretation of the HDD's state */
typedef struct XHddTest_AttributesResult_ {
    XULONG                              Size;  /*!< @brief  in/out: Size of this structure. See description of
                                                                     @ref SizeField in the introductory material. */
    XHddTest_SmartAttribInterpretation  SmartInterp;        /*!< @brief  HDD driver's interpretation of the HDD's state (according
                                                                                 to the SMART) */
    XULONG                              AttributesCount;    /*!< @brief  in/out: Less or equal to XHDDTEST_ATTRIBUTES_NUMBER */
    XHddTest_SmartValue                 Values[XHDDTEST_ATTRIBUTES_NUMBER]; /*!< @brief  Stores values of all the SMART attributes */
} XHddTest_AttributesResult;

/*  @} */    /* End of SMART_ATTRIBUTES group */

/*****************************************************************************\
    Temperature  parameters
\*****************************************************************************/

/**
  @defgroup TEMPERATURE
   @brief Returns temperature-related information about the HDD

   The structure XHddTest_Temperature_ stores the HDD's temperature information
   (current temperature and the min and max temperature limits).


   To get the information, XHddLowTestGetInfo parameters are set as follows: @n
    - @e infoType = XHDDTEST_TEMPERATURE @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_Temperature_ @n

     @note This is NDS's suggested implementation and may be the subject of discussions between the driver manufacturer and NDS.
*/
/* @{ */

/**  @brief Stores the HDD's temperature information (current temperature and the min and max temperature limits) */
typedef struct XHddTest_Temperature_ {
    XULONG          Size;     /*!< @brief  in/out: Size of this structure. See description of
                                                    @ref SizeField in the introductory material. */
    XLONG           CurrentTemperature;         /*!< @brief Current temperature in Celsius  */
    XLONG           MinTemperatureThreshold;    /*!< @brief Minimum allowed temperature in Celsius (according to the spec) */
    XLONG           MaxTemperatureThreshold;    /*!< @brief Maximum allowed temperature in Celsius (according to the spec) */
} XHddTest_Temperature;

/* @} */    /* End of TEMPERATURE group */

/*****************************************************************************\
    Disk ID  parameters
\*****************************************************************************/
/**
  @defgroup DISK_ID
   @brief Returns the HDD ID information

   The structure XHddTest_DiskId_ stores a specific HDD's ID information.


   To get the information, XHddLowTestGetInfo parameters are set as follows: @n
    - @e infoType = XHDDTEST_DISK_ID @n
    - @e inParams = NULL @n
    - @e result = pointer to XHddTest_DiskId_ @n
*/
/* @{ */

/**  @brief Stores a specific HDD's ID information. */
typedef struct XHddTest_DiskId_ {
    XULONG      Size;    /*!< @brief  in/out: Size of this structure. See description of
                                               @ref SizeField in the introductory material. */
    XULONG      IsKnown; /*!< @brief 1 if the HDD has been qualified for use with this driver, 0 if not,
                                      @ref XHDDTEST_NOT_DEFINED if the information cannot be determined
                              @note Some drivers have a list of HDDs that have been tested with them
                                     and that have been qualified for use with the driver.
                                     The IsKnown field indicates whether the HDD currently connected to the STB
                                     is on this list, or, whether this driver has no list and therefore the
                                     information cannot be determined.*/

    char        DiskName[XHDDTEST_DISK_NAME_SIZE + XHDDTEST_NULL_TERMINATION_SIZE];          /*!< @brief The HDD's name */
    char        SerialNumber[XHDDTEST_SERIAL_NUMBER_SIZE + XHDDTEST_NULL_TERMINATION_SIZE];  /*!< @brief The HDD's serial number */
    char        Revision[XHDDTEST_REVISION_SIZE + XHDDTEST_NULL_TERMINATION_SIZE];           /*!< @brief The HDD's firmware revision */
} XHddTest_DiskId;

/* @} */    /* End of DISK_ID group */

/* @} */
/* End of INFO group */


/*---------------------------------------------------
   changes page
  ---------------------------------------------------*/
   /** @page changes Changes from the Previous Release
        This page details the changes made since the previous release of this guide.

        @section changes_version_3 Changes For Version 3
        Added the @ref General_Information section, containing the @ref END_FIELD_OFFSET_macro. 
        Also added a note about the macro in the @ref Implementation section of the main page.

        @section changes_version_2 Changes For Version 2
        The @ref XHddTest_DiskId_ structure was revised to allow correct debug output when printing
         its DiskName, SerialNumber and Revision fields.
        The @ref XHDDTEST_NULL_TERMINATION_SIZE definition was added to support the structure change.

    */


#endif  /* _XTVHDTESTS_H_ */

