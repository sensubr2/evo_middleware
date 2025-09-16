/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================

	File: xtvfssmarttest.c
	Module: XTVFS testing
	Date:	30 Aug 2009
	Author:	Szak
	Description: helper routines used in the test DSTexecutionTest.c
	
  \Implementation details: XTVFS level of HD health check pipe
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifndef __KERNEL__
#include <assert.h>
#include <string.h>

/*#endif  __KERNEL__ */

/* project include files */
#include "xtvtypes.h"
#include "xtvfs.h"
#include "xtvhd.h"
#include "xtvdisk.h" 
#include "xtvhdtests.h"
#include "SMARTSupport.h"

#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfssmarttest.c",XFS)

/* temporary definitions !!!!! */
char pc_byte2upper(char c);
/* end of temporary definitions !!!!! */

/*****************************************************************************\
  \NOTES: 
       1. This code was writen when we used to refer to disks by name e.g. "A:", "B:".
	      In multiple disks these names refer to partitions and not to disks.
		  Since we didn't want to change API we left these names in API knowing they mean physical
		  partition and we convert the partition tp the relevant disk that should be checked.
          
	   2. This file assumes that there's only one physical partition on every disk.
          Thus, we can convert physical partition name to disk number in the old fashion way.
		  Name -> ppart number ->disk number( ppart number == disk number)
		  In the future, a different definition may be defined and this will have to be changed.
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XTVFS_TestCallback s_Callback[MAX_NUM_PHYS_PARTS];
static XTVFS_TestAbortCallback s_AbortCallback[MAX_NUM_PHYS_PARTS];
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
#ifdef DEBUG
static void printTestResults(char *callerName, char *ppart_id, int test_id, void *pInParams, void *pOutParams);
static void printInfoResults(char *callerName, char *ppart_id, int infoType, void *pInParams, void *pOutParams);
static void printSmartAttributesResults(XHddTest_AttributesResult *smartAttribRes);
#endif

/*****************************************************************************\
 callback function called by XHddLowTestExecuteOnDisk on test end or abort 
\*****************************************************************************/
static void XtvfsSmartCallback(		
		int		ppartno,		/* in, ppart number */
		int		test_id,		/* in, test ID, XHddTest_TestType */
		void	*pOutParams		/*  pointer received from XHddLowTestExecuteOnDisk, filled with results */
		)
{
	char PpartPath[4] ; 

	XDEBUG_DEFINE_FUNC(XtvfsSmartCallback);
	
	strncpy(PpartPath, GET_PPART_LETTER ((&mem_phy_parts_structures[ppartno])), 3);
	PpartPath[3] = '\0';

#ifdef DEBUG
	XDBG_Printf(" \nXTVFS:: XtvfsSmartCallback: ppartno = %d, test_id = %d, pOutParams = %p\n", 
				ppartno, test_id, pOutParams);
	/* Print test's result for Short DST tests */
    printTestResults("XtvfsSmartCallback", PpartPath, test_id, 0, pOutParams);
#endif

	assert(s_Callback[ppartno]);
	if(s_Callback[ppartno]){
		s_Callback[ppartno](PpartPath, test_id, pOutParams);
		s_Callback[ppartno] = NULL;
	}

}
/*****************************************************************************\
 callback function called by XHddLowTestAbortAsynch on asynch abort 
\*****************************************************************************/
static void XtvfsAbortCallback(		
		int		ppartno,		/* in, physical partition number */
		int		test_id,		/* in, test ID, XHddTest_TestType */
		int  	*pAbortResult	/*  pointer received from XHddLowTestAbortAsynch, filled with abort result */
		)
{
	char PpartPath[4] ; 

	XDEBUG_DEFINE_FUNC(XtvfsAbortCallback);
	
	strncpy(PpartPath, GET_PPART_LETTER ((&mem_phy_parts_structures[ppartno])), 3);
	PpartPath[3] = '\0';

	XDEBUG_LOW_REPORT_5(0u, "ppartno = %d, PpartPath=%s, test_id = %d, pAbortResult = %p, *pAbortResult = %d", 
				ppartno, PpartPath, test_id, pAbortResult, *pAbortResult);

	XERR_AB(s_AbortCallback[ppartno]);
		s_AbortCallback[ppartno](PpartPath, test_id, pAbortResult);
		s_AbortCallback[ppartno] = NULL;
XDEBUG_EXIT_POINT
	return;
}

/*****************************************************************************\
	executes test
	if callback == 0 or test == XHDDTEST_TESTS_SUPPORTED, function is syncronous
	else checks parameters 
		if something wrong - return XTVFS_ERROR
		else function is asyncronous, returns immediately XTVFS_SUCCEED and calls callback on test end or abort 
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestExecuteOnDisk (
		char				*ppart_id,		/* in, The name of  partition(e.g. "A:") on the disk that should be checked */
		int					test,			/* test to be run, XHddTest_TestType */
		void				*pInParams,		/* depends on test */
		void				*pOutParams,		/* depends on test */
		XTVFS_TestCallback	callback		/* function to be called on test end */
		)
{
	XTVFSSTATUS			 status = XTVFS_ERROR ; 
	XSTATUS              xstatus;
	XHddLowTestCallback  pcallback = 0;
	int					 ppartno = 0;
	int 				 diskno= 0;

	XDEBUG_DEFINE_FUNC(XTVFS_TestExecuteOnDisk); 
	XDEBUG_APIENTER_5(0u, "ppart_id=%s,test=%d,pInParams=%p,pOutParams=%p,callback=%p",ppart_id,test,pInParams,pOutParams,callback); 

	ppartno = FindLetterInPpartMap(ppart_id[0]);
	if (ppartno >= MAX_NUM_PHYS_PARTS) {
		XDEBUG_ERROR_1(0u,"   ppartno (= %d) out of range !!!!!", ppartno);
		return XTVFS_ERROR;
		}
	diskno = PPARTNO_TO_DISKNO(ppartno);
	
	if(callback){
		pcallback = XtvfsSmartCallback;
	}
#ifdef XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH
	xstatus = XHddLowTestExecuteOnDiskPassThrough(ppartno, test, pInParams, pOutParams, pcallback);
#else
	xstatus = XHddLowTestExecuteOnDisk(diskno, test,	pInParams, pOutParams, pcallback);
#endif
	XERR_CHECK_RAISE(XSTATUS_OK == xstatus, status, XTVFS_ERROR); 
	
    s_Callback[ppartno] = callback;
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;
}

/*****************************************************************************\
Aborts test. 
Return XTVFS_SUCCEED if *result = XHDDTEST_ABORTED or *result =  XHDDTEST_NOT_ABORTED
Return XTVFS_ERROR if *result = XHDDTEST_NO_TEST_RUN or *result =  XHDDTEST_ABORT_ERROR
XTVFS_SUCCEED should be returned before callback call.
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestAbort(
		char					*ppart_id,	/* in, The name of  partition(e.g. "A:") on the disk that should be checked */
		int						*result		/* out, result code, XHddTest_AbortResult */
		)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XSTATUS xstat;
	int		ppartno = 0;
	int 	diskno= 0;
	
	XDEBUG_DEFINE_FUNC(XTVFS_TestAbort); 
	XDEBUG_APIENTER_2(0u,"ppart_id=%s,result=%p",ppart_id,result); 

	ppartno = FindLetterInPpartMap(ppart_id[0]);
	diskno = PPARTNO_TO_DISKNO(ppartno);

#ifdef XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH
	xstat = XHddLowTestAbortPassThrough(ppartno, result);	
#else
	xstat = XHddLowTestAbort(diskno, result);	
#endif
	XERR_CHECK_RAISE(XSTATUS_OK == xstat,status,XTVFS_ERROR); 

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*result=%d",status,*result); 
	return status ; 
}

/*****************************************************************************\
Asynchronous abort of a test. 
Return XTVFS_SUCCEED if:
1. Going to abort the test (i.e. abortResult = XHDDTEST_ABORT_IN_PROCESS). After the abort has finished,
    the callback of the abort will be called, following by the callback of the test (if required)
2. If aborting the test is very short in time (i.e. less than 10mSec), the abort will be synchronic, 
    return abortResult = XHDDTEST_ABORTED, no call to the callback of the abort. The callback of the test will be called (if required)
Return XTVFS_ERROR if there is a problem to abort the test, return the reason in abortResult, no call to the callback of the abort, but 
 call the callback of the test when it finishes. 
\*****************************************************************************/
XTVFSSTATUS XTVFS_TestAbortAsynch(
		char*					ppart_id,	/* in, The name of  partition(e.g. "A:") on the disk that should be checked */
		int						test_id,	/* in, test ID, XHddTest_TestType */
		int						*pAbortResult,/* in, pointer received from XTVFS_TestAbortAsynch, filled with the abort result 
								                 (i.e. one of the values of XHddTest_AbortResult) */
		XTVFS_TestAbortCallback callback    /* function to be called on abort end */
		)
{
	XTVFSSTATUS					status = XTVFS_ERROR; 
	XSTATUS						xstat;
	XHddLowTestAbortCallback	pcallback;
	int		ppartno = 0;
	int 	diskno= 0;

	XDEBUG_DEFINE_FUNC(XTVFS_TestAbortAsynch); 
	XDEBUG_APIENTER_4(0u,"ppart_id=%s,test_id=%d,pAbortResult=%p,callback=%p",ppart_id,test_id,pAbortResult,callback);

	ppartno = FindLetterInPpartMap(ppart_id[0]);
	if (ppartno >= MAX_NUM_PHYS_PARTS) {
		XDEBUG_ERROR_1(0u,"   ppartno (= %d) out of range !!!!!", ppartno);
		return XTVFS_ERROR;
	}
	diskno = PPARTNO_TO_DISKNO(ppartno);

	XERR_CHECK_RAISE( NULL != callback, status, XTVFS_ERROR); 

	s_AbortCallback[ppartno] = callback;
	pcallback = XtvfsAbortCallback;

#ifdef XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH
	xstat = XHddLowTestAbortAsynchPassThrough (ppartno, test_id, pAbortResult, pcallback);
#else
	xstat = XHddLowTestAbortAsynch (diskno, test_id, pAbortResult, pcallback);
#endif
	XERR_CHECK_RAISE(XSTATUS_OK == xstat,status, XTVFS_ERROR ); 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*pAbortResult=%d",status,*pAbortResult); 
	return status ; 
}

/*****************************************************************************\
  gets info of type infoType, synchronous
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestGetInfo (
		char				*ppart_id,		/* in, The name of  partition(e.g. "A:") on the disk that should be inquired */
		int					infoType,		/* what info to get,XHddTest_InfoType */
		void				*pInParams,		/* depends on test */
		void				*pOutParams		/* depends on test */
		)
{
	XTVFSSTATUS status = XTVFS_ERROR ; 
	XSTATUS xstat;
	int		ppartno = 0;
	int 	diskno= 0;

	XDEBUG_DEFINE_FUNC(XTVFS_TestGetInfo); 
	XDEBUG_APIENTER_4(0u,"ppart_id=%s,infoType=%d,pInParams=%p,pOutParams=%p",ppart_id,infoType,pInParams,pOutParams);

	ppartno = FindLetterInPpartMap(ppart_id[0]);
	diskno = PPARTNO_TO_DISKNO(ppartno);

	xstat = XHddLowTestGetInfo(diskno, infoType, pInParams, pOutParams);	
	XERR_CHECK_RAISE(XSTATUS_OK == xstat, status, XTVFS_ERROR); 

	if ( XHDDTEST_DISK_ID == infoType )	{   
		/* The ATA standard doesn't contain space for the NULL termination character in the DISK_ID related fields, so we'll add it manually. */
		XHddTest_DiskId * p_DiskId = (XHddTest_DiskId *) pOutParams;
		p_DiskId->DiskName[XHDDTEST_DISK_NAME_SIZE] = '\0';
		p_DiskId->SerialNumber[XHDDTEST_SERIAL_NUMBER_SIZE] = '\0';
		p_DiskId->Revision[XHDDTEST_REVISION_SIZE] = '\0';
	}

#ifdef DEBUG
	printInfoResults("XTVFS_TestGetInfo", ppart_id, infoType, pInParams, pOutParams);
#endif

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status ; 
}


#ifdef DEBUG
/*---------------------------------------------------------------------------*/
static void printTestResults(char *callerName, char *ppart_id, int test_id, void *pInParams, void *pOutParams) 
/*!<
  \Description: Print the results of the tests to the log
   \Parameters:  
      \- callerName : in, the calling function name - to be printed as part of the debug print
	  \- ppart_id   : in, ppart id on the checked disk
	  \- test_id    : in, the test number
	  \- pInParams   : in, pointer to the input parameters of the test. Can be 0 if not available.
	  \- pOutParams  : in, pointer to the output parameters of the test. Can be 0 if not available.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(printTestResults) /* automatically added */ 
	int ppartno = 0;
	int diskno = 0;

	ppartno = FindLetterInPpartMap(ppart_id[0]);
	diskno = PPARTNO_TO_DISKNO(ppartno);

	switch (test_id) {

	case XHDDTEST_TESTS_SUPPORTED:
		{
			XHddTest_SupportedTests *presult;

			/* Print general info on the test */
			XDBG_Printf("XTVFS:: printTestResults:: %s Tests Supported test (test_id = %d),diskno = %d, ppart_id = %s, \n",
				callerName, test_id,diskno, ppart_id);
			/* Print pInParams */
			if (pInParams) {
				XDEBUG_ERROR_1(0u,"   pInParams doesn't required for this test (=%p) !!!!!",pInParams);
			}
			else {
				XDBG_Printf ("   pInParams doesn't required for this test\n"); 
			}
			/* Print pOutParams */
			if (pOutParams) {
				presult = (XHddTest_SupportedTests *)pOutParams;
				XDBG_Printf ("   pOutParams: structure size = %u, ResultCode = %d, SupportedTest = 0x%x \n", 
					presult->Size, presult->ResultCode, presult->SupportedTest );
			}
			else {
				XDEBUG_ERROR_1(0u,"   cannot print pOutParams (pOutParams = %p) !!!!!", pOutParams); 
			}
			break;
		}

	case XHDDTEST_SHORT_TEST:
	case XHDDTEST_SHORT_DST_INTERRUPTIVE:
		{

			XHddTest_ShortTestResult *presult;

			/* Print general info on the test */
			XDBG_Printf("XTVFS:: printTestResults:: %s Short DST test (test_id = %d), diskno = %d,ppart_id = %s, \n",
				callerName, test_id, diskno,ppart_id);
			/* Print pInParams */
			if (pInParams) {
				XDEBUG_ERROR_1(0u,"   pInParams doesn't required for this test (=%p) !!!!!",pInParams);
			}
			else {
				XDBG_Printf ("   pInParams doesn't required for this test\n"); 
			}
			/* Print pOutParams */
			if (pOutParams) {
				presult = (XHddTest_ShortTestResult *)pOutParams;
				XDBG_Printf ("   pOutParams: structure size = %u, ResultCode = %d, Interpretation = %d\n", 
					presult->Size, presult->ResultCode, presult->Interpretation );
			}
			else {
				XDEBUG_ERROR_1(0u,"   cannot print pOutParams (pOutParams =%p) !!!!!", pOutParams); 
			}
			break;
		}

	default:
		XDEBUG_WARNING_2(0u,"XTVFS:: printTestResults:: %s - print test result is not supported for this test, test_id = %d !!!",
			callerName, test_id);
	}
}
/*---------------------------------------------------------------------------*/
static void printInfoResults(char *callerName, char *ppart_id, int infoType, void *pInParams, void *pOutParams)
/*!<
  \Description: Print the results of the tests to the log
   \Parameters:  
      \- callerName : in, the calling function name - to be printed as part of the debug print
	  \- ppart_id   : in, ppart id on the checked disk.
	  \- infoType   : in, information type number 
	  \- pInParams   : in, pointer to the input parameters of the test. Can be 0 if not available.
	  \- pOutParams  : in, pointer to the output parameters of the test. Can be 0 if not available.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(printInfoResults) /* automatically added */ 
	switch (infoType) {
		case XHDDTEST_TYPES_INFO_SUPPORTED:
        {
            XHddTest_SupportedInfoTypes *presult;

            /* Print general info on the Info Request */
            XDBG_Printf("XTVFS: printInfoResults: %s Supported Info Types Info request (infoType = %d), "
                "ppart_id = %s, \n", callerName, infoType, ppart_id);
            /* Print pInParams */
            if (pInParams) {
                XDEBUG_ERROR_1(0u,"   pInParams (=%p) isn't required for this Info request !!!!!", pInParams);
            }
            else {
                XDBG_Printf("   pInParams isn't required for this Info request\n"); 
            }
            /* Print pOutParams */
            if (pOutParams) {
                presult = (XHddTest_SupportedInfoTypes *) pOutParams;
                XDBG_Printf("   pOutParams: structure size = %u, SupportedTest = 0x%x \n", 
                    presult->Size, presult->SupportedTest );
            }
            else {
                XDEBUG_ERROR_0(0u,"   Cannot print pOutParams, since a NULL pointer was supplied !!!!!"); 
            }
            break;
        }

        case XHDDTEST_SMART_ATTRIBUTES:
        {
            /* Print general info on the Info Request */
            XDBG_Printf("XTVFS: printInfoResults: %s Smart Attributes Info request (infoType = %d), "
                "ppart_id = %s, \n", callerName, infoType, ppart_id);
            /* Print pInParams */
            if (pInParams) {
                XDEBUG_ERROR_1(0u,"   pInParams (=%p) isn't required for this Info request !!!!!", pInParams);
            }
            else {
                XDBG_Printf("   pInParams isn't required for this Info request\n"); 
            }
            /* Print pOutParams */
            if (pOutParams) {
                XDBG_Printf("   pOutParams: Parameter is valid: \n");
                printSmartAttributesResults((XHddTest_AttributesResult *) pOutParams);
            }
            else {
                XDEBUG_ERROR_0(0u,"   Cannot print pOutParams, since a NULL pointer was supplied !!!!!"); 
            }
            break;
        }

        case XHDDTEST_TEMPERATURE:
        {
            XHddTest_Temperature *presult;

            /* Print general info on the Info Request */
            XDBG_Printf("XTVFS: printInfoResults: %s Temperature Info request (infoType = %d), "
                "ppart_id = %s, \n", callerName, infoType, ppart_id);
            /* Print pInParams */
            if (pInParams) {
                XDEBUG_ERROR_1(0u,"   pInParams (=%p) isn't required for this Info request !!!!!", pInParams);
            }
            else {
                XDBG_Printf("   pInParams isn't required for this Info request\n"); 
            }
            /* Print pOutParams */
            if (pOutParams) {
                presult = (XHddTest_Temperature *) pOutParams;
                XDBG_Printf("   pOutParams: structure size = %u, CurrentTemperature = %d, "
                            "MinTemperatureThreshold = %d, MaxTemperatureThreshold = %d \n", 
                            presult->Size, presult->CurrentTemperature,
                            presult->MinTemperatureThreshold, presult->MaxTemperatureThreshold);
            }
            else {
                XDEBUG_ERROR_0(0u,"   Cannot print pOutParams, since a NULL pointer was supplied !!!!!"); 
            }
            break;
        }

        case XHDDTEST_DISK_ID:
        {
            XHddTest_DiskId *presult;

            /* Print general info on the Info Request */
            XDBG_Printf("XTVFS: printInfoResults: %s DISK ID Info request (infoType = %d), "
                "ppart_id = %s, \n", callerName, infoType, ppart_id);
            /* Print pInParams */
            if (pInParams) {
                XDEBUG_ERROR_1(0u,"   pInParams (=%p) isn't required for this Info request !!!!!", pInParams);
            }
            else {
                XDBG_Printf("   pInParams isn't required for this Info request\n"); 
            }
            /* Print pOutParams */
            if (pOutParams) {
                presult = (XHddTest_DiskId *) pOutParams;
                XDBG_Printf("   pOutParams: structure size = %u, IsKnown = %d, "
                            "DiskName = %s, SerialNumber = %s, Revision = %s \n", 
                            presult->Size, presult->IsKnown,
                            presult->DiskName, presult->SerialNumber, presult->Revision);
            }
            else {
                XDEBUG_ERROR_0(0u,"   Cannot print pOutParams, since a NULL pointer was supplied !!!!!"); 
            }
            break;
        }

	default:
            XDBG_Printf("XTVFS: printInfoResults: %s - print info result is not supported "
                        "for this infoType, infoType = %d !!!!!\n", callerName, infoType);
	}

}

static void printSmartAttributesResults(XHddTest_AttributesResult *smartAttribRes)
{
	XDEBUG_DEFINE_FUNC(printSmartAttributesResults) /* automatically added */ 
    unsigned long i;

    if ( !smartAttribRes ) {
        XDEBUG_ERROR_0(0u,"   XTVFS: printSmartAttributesResults: supplied parameter (smartAttribRes) is NULL !!!!!");
        return;
    }

    XDBG_Printf("\n=================================================================================\n");
    XDBG_Printf("   XTVFS: printSmartAttributesResults: These are the SMART Attributes Results:\n");
    XDBG_Printf("     Structure size = %u, SmartInterp = %d \n",
                smartAttribRes->Size, smartAttribRes->SmartInterp);
    if ( smartAttribRes->AttributesCount > XHDDTEST_ATTRIBUTES_NUMBER ){
        XDEBUG_ERROR_2(0u,"   AttributesCount = %lu > XHDDTEST_ATTRIBUTES_NUMBER (=%d) !!!!! ",
                    smartAttribRes->AttributesCount, XHDDTEST_ATTRIBUTES_NUMBER);
        smartAttribRes->AttributesCount = XHDDTEST_ATTRIBUTES_NUMBER;
    }
    
    for (i=0; i < smartAttribRes->AttributesCount; i++){
        XDBG_Printf("   SmartAttribute %d: RawValueHigh = %u, RawValueLow = %u, "
                    "CurrentValue = %d, ValueThreshold = %d, MinValue = %d \n",
					i,
                    smartAttribRes->Values[i].RawValueHigh,
                    smartAttribRes->Values[i].RawValueLow,
                    smartAttribRes->Values[i].CurrentValue,
                    smartAttribRes->Values[i].ValueThreshold,
                    smartAttribRes->Values[i].MinValue);
    }
    XDBG_Printf("=================================================================================\n");
 }
#endif /* #ifdef DEBUG */
#endif /*__KERNEL__*/

void init_smarttest(void)
{
#ifndef __KERNEL__
	int i=0;
	for (i=0; i < MAX_NUM_PHYS_PARTS; i++){
		s_Callback[i] = NULL;
		s_AbortCallback[i] = NULL; 
	}
#endif /* __KERNEL__ */
}
