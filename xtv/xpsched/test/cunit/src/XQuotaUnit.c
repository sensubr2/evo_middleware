
#include "CUnit.h"
#include "Automated.h"
#include "xtvser_common.h"
#include "pscser_common.h"
#include "xquotaunit.h"
#include "xquota.h"
#include "XPSchedXUtilDiskConfig.h"
#include "XPSchedRBConfig.h"
#include "XPSchedRecordConfig.h"
#include "XPSchedXCatalogConfig.h"
#include "XPSchedXDevmanConfig.h"
#include "xsetup_tr_iface.h"
#include "xtvfsapi_tr_iface.h"
#include "xinit_int_ci_stubs.h"
#include "ctlg.h"

static XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice = XDEVMAN_ILLEGAL_HANDLE;
static XDEVMAN_LOGICAL_DEVICE_HANDLE hExtDevice = XDEVMAN_ILLEGAL_HANDLE;
XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;
XPROGHANDLE hRBProgram = XPROGHANDLE_ILLEGAL;
XBOOL boolVal = XFALSE;
XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
int hRBRecord = 0;
int hRecord = 0;
int hRB = 0;
int hDummy = 0;

static void XQuotaInitTest(void);

static void XQuotaRunTest(void);

static void XQuotaTermTest(void);

static void XQuotaAPICalls(void);

static void XQuotaStartRBTest(void);

static void XQuotaStartBGRecordingTest(void);

static void XQuotaProgressRecordingsTest(void);

static void XQuotaAddBigGhostTest(void);

static void XQuotaMediumGhostFileTest(void);

static void XQuotaSmallGhostFileTest(void);

static void XQuotaProgressRecordingsWithGhostTest(void);

static void XQuotaStopRecordingsTest(void);

static void XQuotaPowerSaveTest(void);

static void XQuotaPowerOnTest(void);

static int XQUOTA_CommonSuiteInit(void);

static int XQUOTA_CommonSuiteCleanup(void);

static int XQUOTA_ExpDiskSuiteInit(void);

static int XQUOTA_ExpDiskSuiteCleanup(void);

static void XQuotaUnit_PrepareOneDiskTest(void);

static void XQuotaUnit_PrepareTwoDiskTest(void);

static void XQuotaUnit_CleanOneDiskTest(void);

static void XQuotaUnit_StartRecording(XCATHANDLE hCatalog, XPROGHANDLE hExistingProgram,
	XBOOL isRB, XPROGHANDLE* phProgram, int* phRecord, int* phRB);

static void XQuotaUnit_ProgressRecording(XCATHANDLE hCatalog, XPROGHANDLE hProgram,
	int hRecord, int hRB, int nSize);

static void XQuotaUnit_StopRecording(XCATHANDLE hCatalog, XPROGHANDLE hProgram,
	int hRecord, int hRB);

static void XQuotaExpDiskAPITest(void);

static void XQuotaActivateExpDiskTest(void);

static void XQuotaDeactivateExpDiskTest(void);

static void XQuotaActivateExpDiskNoWaitTest(void);

static void XQuotaDeactivateExpDiskUpdateQuotaBeforeUpdateClientsTest(void);

static void XQuotaActivateDisconnectExpDiskNoWaitTest(void);



void XPSCHED_AddXQuotaSuite(XULONG nTestFlags, XBOOL bIncludeErrorScenarios)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	pSuite = CU_add_suite("XQUOTA Common tests", XQUOTA_CommonSuiteInit, XQUOTA_CommonSuiteCleanup); 

    if(nTestFlags & XPSCHED_XQUOTA_COMMON_TESTS)
	{
		CU_add_test(pSuite, "XQUOTA Init, One disk connected", XQuotaInitTest);

		CU_add_test(pSuite, "XQUOTA Run", XQuotaRunTest);

		CU_add_test(pSuite, "XQUOTA API Calls", XQuotaAPICalls);
		
		if(bIncludeErrorScenarios)
		{
			/*include API calls with errors here in XQuotaAPIWithErrorsCalls() */
		}

		CU_add_test(pSuite, "XQUOTA Start RB recording", XQuotaStartRBTest);

		CU_add_test(pSuite, "XQUOTA Start background recording", XQuotaStartBGRecordingTest);

		CU_add_test(pSuite, "XQUOTA Progress recordings", XQuotaProgressRecordingsTest);

		CU_add_test(pSuite, "XQUOTA Add big ghost file, affects both quotas", XQuotaAddBigGhostTest);

		CU_add_test(pSuite, "XQUOTA progress recordings with big ghost file", XQuotaProgressRecordingsWithGhostTest);

		CU_add_test(pSuite, "XQUOTA Stop recordings", XQuotaStopRecordingsTest);

		CU_add_test(pSuite, "XQUOTA Set medium size ghost file, affects only the bigger quota", XQuotaMediumGhostFileTest);

		CU_add_test(pSuite, "XQUOTA Set small ghost file, does not affect quotas", XQuotaSmallGhostFileTest);

		CU_add_test(pSuite, "XQUOTA Disk power OFF", XQuotaPowerSaveTest);

		CU_add_test(pSuite, "XQUOTA Disk power ON", XQuotaPowerOnTest);

		CU_add_test(pSuite, "XQUOTA Terminate", XQuotaTermTest);
	}

	pSuite = CU_add_suite("XQUOTA Expansion Disk tests", XQUOTA_ExpDiskSuiteInit, XQUOTA_ExpDiskSuiteCleanup); 

	if(nTestFlags & XPSCHED_XQUOTA_EXPANSION_DISK_TESTS)
	{
		CU_add_test(pSuite, "XQUOTA Init, Two disks connected", XQuotaInitTest);

		CU_add_test(pSuite, "XQUOTA Run", XQuotaRunTest);

		CU_add_test(pSuite, "XQUOTA API calls", XQuotaExpDiskAPITest);

		CU_add_test(pSuite, "XQUOTA Activate expansion disk", XQuotaActivateExpDiskTest);

		CU_add_test(pSuite, "XQUOTA Deactivate expansion disk", XQuotaDeactivateExpDiskTest);

		CU_add_test(pSuite, "XQUOTA Activate expansion disk, API calls before update takes effect", XQuotaActivateExpDiskNoWaitTest);

		CU_add_test(pSuite, "XQUOTA Deactivate expansion disk, update XQuota, XQuota clients are not updated yet", 
			XQuotaDeactivateExpDiskUpdateQuotaBeforeUpdateClientsTest);

		CU_add_test(pSuite, "XQUOTA Activate/Disconnect expansion disk, do not wait for XQuota update", 
			XQuotaActivateDisconnectExpDiskNoWaitTest);
				
		CU_add_test(pSuite, "XQUOTA Terminate", XQuotaTermTest);
	}

	if(nTestFlags & XPSCHED_XQUOTA_PDL_TESTS)
	{
	}

	if(nTestFlags & XPSCHED_XQUOTA_SIZE_CONFIG_TESTS)
	{

	}

	
}

static void XQuotaInitTest(void)
{
	XPSCHED_TEST_TRY(XQUOTA_Init());
}

static void XQuotaRunTest(void)
{
	XPSCHED_TEST_TRY(XQUOTA_Run());
}

static void XQuotaTermTest(void) 
{
	XPSCHED_TEST_TRY(XQUOTA_Term());
}

static void XQuotaAPICalls(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XBOOL boolVal = XFALSE;
	XDURATION duration = 0;
	XQUOTA_ID quota_id;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hTempDevice = XDEVMAN_ILLEGAL_HANDLE;
	XUSHORT numParts = 0;
	XUSHORT i =0; 
	
	/* for internal disk the XQUOTA_ID and XQUOTA_PART_HANDLE are identical.*/
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(part, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetMaxSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==78056960);
	XPSCHED_TEST_TRY(XQUOTA_GetMaxSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==41943040);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40025040);

	XPSCHED_TEST_TRY(XQUOTA_IsRecordingAllowed (XQUOTA_ID_USER, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);
	XPSCHED_TEST_TRY(XQUOTA_IsRecordingAllowed (XQUOTA_ID_NETWORK, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);

	XPSCHED_TEST_TRY(XQUOTA_GetMaxSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==110876);
	XPSCHED_TEST_TRY(XQUOTA_GetMaxSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==59578);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==100464);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==56853);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==10411);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==2724);

	XPSCHED_TEST_TRY(XQUOTA_IsPresent (XQUOTA_ID_USER, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);
	XPSCHED_TEST_TRY(XQUOTA_IsPresent (XQUOTA_ID_NETWORK, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);

	XPSCHED_TEST_TRY(XQUOTA_IsPresent (part, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);

	XPSCHED_TEST_TRY(XQUOTA_GetPartQuotaID(part, &quota_id));
	XPSCHED_CHECK(quota_id==XQUOTA_ID_USER);
	XPSCHED_TEST_TRY(XQUOTA_GetPartDeviceHandle(part, &hTempDevice));
	XPSCHED_CHECK(hTempDevice==hDevice);

	XPSCHED_TEST_TRY(XQUOTA_GetNumOfParts(XQUOTA_ID_USER, &numParts));
	XPSCHED_CHECK(numParts==1);
	for(i=0; i<numParts; i++)
	{
		XPSCHED_TEST_TRY(XQUOTA_GetPartHandleFromIndex(XQUOTA_ID_USER, i, &part));
	}
	XPSCHED_TEST_TRY(XQUOTA_GetNumOfParts(XQUOTA_ID_NETWORK, &numParts));
	XPSCHED_CHECK(numParts==1);
	for(i=0; i<numParts; i++)
	{
		XPSCHED_TEST_TRY(XQUOTA_GetPartHandleFromIndex(XQUOTA_ID_NETWORK, i, &part));
	}
}

/* error scenarios  should check errors returned by XQuota module
The XQuota specific errors should be introduced first in the module*/
/*static void XQuotaAPIWithErrorsCalls(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XBOOL boolVal = XFALSE;
	XDURATION duration = 0;
	XQUOTA_ID quota_id;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hTempDevice = XDEVMAN_ILLEGAL_HANDLE;
	XUSHORT numParts = 0;
	XUSHORT i =0; 

	status = XQUOTA_GetPartHandle(1234, XQUOTA_ID_USER, &part);
	XPSCHED_CHECK(status == a specific error);
	
	XPSCHED_TEST_TRY(XQUOTA_IsPresent (part, &boolVal));
	XPSCHED_CHECK(boolVal==XFALSE);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, 23, &part));
	XPSCHED_TEST_TRY(XQUOTA_IsPresent (part, &boolVal));
	XPSCHED_CHECK(boolVal==XFALSE);
}
*/

static void XQuotaStartRBTest(void)
{
	XULONG size = 0;
	XDURATION duration = 0;

	CATALOG_GetHandle(&hCatalog);

	XQuotaUnit_StartRecording(hCatalog, XPROGHANDLE_ILLEGAL, XTRUE, &hRBProgram,&hRBRecord,&hRB);
	XQuotaUnit_ProgressRecording(hCatalog, hRBProgram, hRBRecord, hRB, 25000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7355000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	/* increase rb size */
	XQuotaUnit_ProgressRecording(hCatalog, hRBProgram, hRBRecord, hRB, 25000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7380000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70676960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40025040);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==100393);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==56853);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==10482);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==2724);

}

static void XQuotaStartBGRecordingTest(void)
{
	XULONG size = 0;
	XDURATION duration = 0;

	CATALOG_GetHandle(&hCatalog);

	XQuotaUnit_StartRecording(hCatalog, XPROGHANDLE_ILLEGAL, XFALSE, &hProgram,&hRecord,&hDummy);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
	XQuotaUnit_ProgressRecording(hCatalog, hProgram, hRecord, hDummy, 20000);

	/* increase rb size */
	XQuotaUnit_ProgressRecording(hCatalog, hRBProgram, hRBRecord, hRB, 25000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7405000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1938000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70651960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40005040);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==100357);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==56825);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_USER, &duration));
	XPSCHED_CHECK(duration==10518);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID_NETWORK, &duration));
	XPSCHED_CHECK(duration==2752);
}

static void XQuotaProgressRecordingsTest(void)
{
	XULONG size = 0;

	CATALOG_GetHandle(&hCatalog);
	/* increase rb size */
	XQuotaUnit_ProgressRecording(hCatalog, hRBProgram, hRBRecord, hRB, 25000);
	
	XQuotaUnit_ProgressRecording(hCatalog, hProgram, hRecord, hDummy, 20000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7430000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1958000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70626960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==39985040);
}

static void XQuotaAddBigGhostTest(void)
{
	XULONG size = 0;
	XUD_DISK* pDisk = XNULL;

	/*set big ghost file */
	pDisk = XPSchedXUtilDisk_GetConfig("A:");
	pDisk->FreeSize = 30000000;
	XPSchedXUtilDisk_SetConfig(pDisk);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==48056960);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==11943040);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==30000000);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==30000000);

}

static void XQuotaProgressRecordingsWithGhostTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XBOOL boolVal = XFALSE;

	CATALOG_GetHandle(&hCatalog);
	/* increase rb size */
	XQuotaUnit_ProgressRecording(hCatalog, hRBProgram, hRBRecord, hRB, 25000);
	
	XQuotaUnit_ProgressRecording(hCatalog, hProgram, hRecord, hDummy, 20000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==48056960);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==11943040);

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==591360);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==591360);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==30000000);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==30000000);
	XPSCHED_TEST_TRY(XQUOTA_IsRecordingAllowed (XQUOTA_ID_USER, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);
	XPSCHED_TEST_TRY(XQUOTA_IsRecordingAllowed (XQUOTA_ID_NETWORK, &boolVal));
	XPSCHED_CHECK(boolVal==XTRUE);

}

static void XQuotaStopRecordingsTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;

	CATALOG_GetHandle(&hCatalog);

	XQuotaUnit_StopRecording(hCatalog, hRBProgram, hRBRecord, hRB);
	XPSchedRB_ClearTestConfig();

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==591360);

	XQuotaUnit_StopRecording(hCatalog, hProgram, hRecord, hDummy);

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==48056960);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==11943040);

}

static void XQuotaMediumGhostFileTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XUD_DISK* pDisk = XNULL;

	/* set small ghost file */
	pDisk = XPSchedXUtilDisk_GetConfig("A:");
	pDisk->FreeSize = 45000000;
	XPSchedXUtilDisk_SetConfig(pDisk);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==33056960);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1978000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==45000000);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==39965040);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
}

static void XQuotaSmallGhostFileTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XUD_DISK* pDisk = XNULL;

	/* set small ghost file */
	pDisk = XPSchedXUtilDisk_GetConfig("A:");
	pDisk->FreeSize = 101834000;
	XPSchedXUtilDisk_SetConfig(pDisk);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1978000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==39965040);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
	XPSCHED_CHECK(size==295680);
}


static void XQuotaPowerSaveTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hTempDevice = XDEVMAN_ILLEGAL_HANDLE;

	XPSchedXDevman_SetEventConfig(hDevice, XDEVMAN_STATE_TYPE_POWER, E_XDEVMAN_POWER_STATE_SAVE);
	
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1978000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==39965040);

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetPartDeviceHandle(part, &hTempDevice));
	XPSCHED_CHECK(hTempDevice==hDevice);

}

static void XQuotaPowerOnTest(void)
{
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hTempDevice = XDEVMAN_ILLEGAL_HANDLE;

	XPSchedXDevman_SetEventConfig(hDevice, XDEVMAN_STATE_TYPE_POWER, E_XDEVMAN_POWER_STATE_ON);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);
	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1978000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==39965040);

	XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &part));
	XPSCHED_TEST_TRY(XQUOTA_GetPartDeviceHandle(part, &hTempDevice));
	XPSCHED_CHECK(hTempDevice==hDevice);
}
static void XQuotaExpDiskAPITest(void)
{
	XULONG size = 0;

	CATALOG_GetHandle(&hCatalog);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40025040);

}

static void XQuotaActivateExpDiskTest(void)
{
	XULONG size = 0;

	CATALOG_GetHandle(&hCatalog);

	/* activate the second disk and wait until XQUOTA will be updated */
	XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*3);


	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==150726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==120025040);

}

static void XQuotaDeactivateExpDiskTest(void)
{
	XULONG size = 0;

	CATALOG_GetHandle(&hCatalog);

	/* deactivate the second disk and wait until the quota will be updated */
	XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*3);


	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40025040);
}

static void XQuotaActivateExpDiskNoWaitTest(void)
{
	XULONG size = 0;

	CATALOG_GetHandle(&hCatalog);

	/* activate again the second disk, do not wait for update */
	XINIT_XTV_COMMON_IMPL_DelayMessages(2);
	XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==7330000);

	XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==1918000);

	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
	XPSCHED_CHECK(size==70726960);
	XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
	XPSCHED_CHECK(size==40025040);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*3);
}

static void XQuotaDeactivateExpDiskUpdateQuotaBeforeUpdateClientsTest(void)
{
	XSTATUS stat = X_OK;
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XBOOL boolVal = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;

	CATALOG_GetHandle(&hCatalog);

	XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION, phLDevices, &nReturnedDevicesNum);

	if(nReturnedDevicesNum >0)
	{
		/* receive part handle for external disk */
		XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(phLDevices[0], XQUOTA_ID_USER, &part));

		XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(part, &size));
		XPSCHED_CHECK(size==80000000);

		XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
		XPSCHED_CHECK(size==295680);

		/* deactivate the second disk and wait until the quota is updated, but quota client not yet - try to use the invalid part handle */
		XINIT_XTV_COMMON_IMPL_DelayMessages(0);

		XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*3);

		stat = XQUOTA_GetFreeSizeInKB(part, &size);
		XPSCHED_CHECK(stat == XQUOTA_ERR_OBSOLETE_PART);

		stat = XQUOTA_GetUsedSizeInKB(part, &size);
		XPSCHED_CHECK(stat == XQUOTA_ERR_OBSOLETE_PART);

		stat = XQUOTA_GetWarningLimit(part, &size);
		XPSCHED_CHECK(stat == XQUOTA_ERR_OBSOLETE_PART);

		stat = XQUOTA_IsRecordingAllowed (part, &boolVal);
		XPSCHED_CHECK(stat == XQUOTA_ERR_OBSOLETE_PART);
	}
}
static void XQuotaActivateDisconnectExpDiskNoWaitTest(void)
{
	XSTATUS stat = X_OK;
	XULONG size = 0;
	XQUOTA_PART_HANDLE part;
	XBOOL boolVal = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;

	CATALOG_GetHandle(&hCatalog);

	XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, phLDevices, &nReturnedDevicesNum);

	if(nReturnedDevicesNum >0)
	{
		XPSCHED_TEST_TRY(XQUOTA_GetPartHandle(phLDevices[0], XQUOTA_ID_USER, &part));
	
		/* activate external disk and wait until update*/
		XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*3);

		/* disconnect the second disk and do not wait for update in xquota*/ 
		XINIT_XTV_COMMON_IMPL_DelayMessages(3);
		XPSchedXDevman_SetEventConfig(hExtDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		XPSchedXDevman_RemoveDeviceConfig(hExtDevice);		

		XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_USER, &size));
		XPSCHED_CHECK(size==7330000);

		XPSCHED_TEST_TRY(XQUOTA_GetUsedSizeInKB(XQUOTA_ID_NETWORK, &size));
		XPSCHED_CHECK(size==1918000);

		XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &size));
		XPSCHED_CHECK(size==150726960);
		XPSCHED_TEST_TRY(XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &size));
		XPSCHED_CHECK(size==120025040);

		XPSCHED_TEST_TRY(XQUOTA_GetWarningLimit(part, &size));
		XPSCHED_CHECK(size==295680);

		XPSCHED_TEST_TRY(XQUOTA_IsRecordingAllowed (part, &boolVal));
		XPSCHED_CHECK(boolVal==XTRUE);

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
	}
}


static int XQUOTA_CommonSuiteInit(void)
{
	XQuotaUnit_PrepareOneDiskTest();

	return 0; /* SUCCESS */
}
static int XQUOTA_CommonSuiteCleanup(void)
{
	XQuotaUnit_CleanOneDiskTest();

	return 0; /* SUCCESS */
}

static int XQUOTA_ExpDiskSuiteInit(void)
{
	/* check behavior with two connected disks, one of them is not active yet */
	XINIT_XTV_COMMON_IMPL_DelayMessages(0);

	XQuotaUnit_PrepareOneDiskTest();
	
	XQuotaUnit_PrepareTwoDiskTest();

	return 0; /* SUCCESS */
}
static int XQUOTA_ExpDiskSuiteCleanup(void)
{
	XQuotaUnit_CleanOneDiskTest();

	return 0; /* SUCCESS */
}


static void XQuotaUnit_PrepareOneDiskTest(void)
{
	XSETUP_RES_INFO* pSetupInfo = XNULL;
	XUD_DISK disk;
	XTVFS_DRIVE_INFO drive1;
	XDEV_RES_INFO xdev;

	pSetupInfo= XSETUP_RES_GetConfiguration();

	pSetupInfo->m_nDefaultMaxBitrate = (unsigned long)(5.5 * 1024 * 1024);
	pSetupInfo->m_nMinimumRecordingSizeLimit = 7*60;
	pSetupInfo->m_nDefaultAverageBitrate = (unsigned long)(5.5 * 1024 * 1024);
	pSetupInfo->m_nDiskSizeLimit = 7*60;
	

	/* release 40 GB */
	strncpy(drive1.m_pcLetter,"A:\\",4);
	drive1.totalReleasedSpace0 = 0;
	drive1.totalReleasedSpace1 = 10;
	drive1.hiddenSpace0 = 0;
	drive1.hiddenSpace1 = 10;
	TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID(), &drive1, sizeof(drive1));

	xdev.m_eDeviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL;
	xdev.ActivationState = XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE;
	xdev.ExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
	xdev.PowerState = E_XDEVMAN_POWER_STATE_ON;
	strncpy(xdev.m_pcDiskLabel, XDEVMAN_INTERNAL_DISK_LABEL, XTV_DISK_LABEL_LENGTH);
	strncpy(xdev.m_pcDriveLetter, XDEVMAN_INTERNAL_DRIVE_LETTER, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	hDevice = XPschedXDevman_AddDeviceConfig(&xdev);

	strcpy(disk.drvString, "A:");
	disk.DiskSize = 120000000;
	disk.FreeSize=101834000;
	XPSchedXUtilDisk_SetConfig(&disk);

	XPSchedCatalog_SetTestConfig(XPSCHED_TEST_CATALOG_CONFIG_TEST_ONE_DISK);
}

static void XQuotaUnit_PrepareTwoDiskTest(void)
{
	XDEV_RES_INFO xdev;
	XUD_DISK disk;

	xdev.m_eDeviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
	xdev.ActivationState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	xdev.ExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
	xdev.PowerState = E_XDEVMAN_POWER_STATE_ON;
	strncpy(xdev.m_pcDiskLabel, "Dsk_ext.001", XTV_DISK_LABEL_LENGTH);
	strncpy(xdev.m_pcDriveLetter, "B:", XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	hExtDevice = XPschedXDevman_AddDeviceConfig(&xdev);

	strcpy(disk.drvString, "B:");
	disk.DiskSize = 160000000;
	disk.FreeSize=160000000;
	XPSchedXUtilDisk_SetConfig(&disk);
}

static void XQuotaUnit_CleanOneDiskTest(void)
{
	XPSchedCatalog_ClearTestConfig();

	XPSchedXUtilDisk_ClearTestConfig();

	XPSchedXDevman_ClearTestConfig();
	
	TEST_RESOURCE_ClearType(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID());
}

static void XQuotaUnit_StartRecording(XCATHANDLE hCatalog, 
									  XPROGHANDLE hExistingProgram,
									  XBOOL isRB,
									  XPROGHANDLE* phProgram,
									  int* phRecord,
									  int* phRB)
{
	XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;
	XCATALOG_RECORD_RES* pCatRecord = XNULL;
	REC_RES_INFO recInfo;
	RB_RES_INFO rb;

	*phRecord = 0;
	*phRB = 0;
	*phProgram = XPROGHANDLE_ILLEGAL;

	if(hExistingProgram == XPROGHANDLE_ILLEGAL)
	{
		XCATALOG_RECORD_RES xcat_record;
		xcat_record.m_bDeleted = XFALSE;
		xcat_record.m_bRBItem = XFALSE;
		xcat_record.m_nProgramSize=0;
		XPSchedCatalog_AddItem(hCatalog, &xcat_record, &hProgram);
	}
	else
	{
		pCatRecord = XPSchedCatalog_GetItem(hCatalog, hExistingProgram);
		if(pCatRecord != XNULL)
		{
			hProgram = hExistingProgram;
		}
	}

	if(hProgram != XPROGHANDLE_ILLEGAL)
	{
		XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDING);
		XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_RECORDING);
	
		*phRecord = XPSchedRecord_AddTestConfig(hCatalog,hProgram,&recInfo);

		if(isRB)
		{
			pCatRecord = XPSchedCatalog_GetItem(hCatalog, hProgram);
			if(pCatRecord != XNULL)
			{
				/*start RB recording */
				rb.m_nTotalSize = 0;
				strcpy(rb.m_pcDisklabel, "INTERNAL.DSK");
				*phRB = XPSchedRB_AddTestConfig(&rb);
				pCatRecord->m_bRBItem = XTRUE;
				XPSchedCatalog_ChangeItem(hCatalog, hProgram, pCatRecord);
			}
		}

		*phProgram = hProgram;
	}
}

static void XQuotaUnit_ProgressRecording(XCATHANDLE hCatalog, 
										 XPROGHANDLE hProgram,
										 int hRecord,
										 int hRB,
										 int nSize)
{
	RB_RES_INFO* pInfo = XNULL;
	XCATALOG_RECORD_RES* pCatRecord = XNULL;

	if(hRB != 0)
	{
		pInfo = XPSchedRB_GetTestConfig(hRB);
		if(pInfo != XNULL)
		{
			pInfo->m_nTotalSize += nSize;
			XPSchedRB_SetTestConfig(pInfo);
		}
	}
	else
	{
		pCatRecord = XPSchedCatalog_GetItem(hCatalog, hProgram);
		if(pCatRecord != XNULL)
		{
			pCatRecord->m_nProgramSize += nSize;
			XPSchedCatalog_ChangeItem(hCatalog, hProgram, pCatRecord);
		}
	}
}

static void XQuotaUnit_StopRecording(XCATHANDLE hCatalog, 
									 XPROGHANDLE hProgram,
									 int hRecord,
									 int hRB)
{
	XCATALOG_RECORD_RES* pCatRecord = XNULL;

	if(hRB != 0)
	{
		XPSchedRB_RemoveTestConfig(hRB);
	}

	if(hRecord != 0)
	{
		XPSchedRecord_RemoveTestConfig(hRecord);
	}

	if(hProgram != XPROGHANDLE_ILLEGAL)
	{
		if(hRB != 0)
		{
			XCATALOG_CommitDeleteItem(hCatalog,hProgram);
		}
		else
		{
			pCatRecord = XPSchedCatalog_GetItem(hCatalog, hProgram);
			if(pCatRecord != XNULL)
			{
				XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, pCatRecord->m_nProgramSize);
			}
			XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
			XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);
		}
	}
}

