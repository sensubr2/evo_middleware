#include "asm_test_common.h"
#include "asm_test_suites.h"
#include "fusionsafec.h"

#ifdef SAFEC_SAFECLIB
DECLARE_SAFEC_HANDLERS
#endif

static void ConfigureOutput(void);
static void asmTest_addAllSuites(void);


int main (void) {
	int noOfTestFail = 0;

#ifdef SAFEC_SAFECLIB
    INIT_SAFEC_HANDLERS
#endif

	if (CU_initialize_registry() != CUE_SUCCESS) return -1;

	printf("Adding all Suites");
	asmTest_addAllSuites();



	/* Run all tests using the automated interface */
	ConfigureOutput();
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d ASM TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();
	return noOfTestFail;
}
/*===========================================================================*/
static void ConfigureOutput(void)
{
	CU_set_output_filename("/NDS/asm_process_tests");
	printf("Setting output for general platform");

	/*#ifdef PLATFORM_5100
	XStorePartitionInfo x_partition_info;
	XStoreMountPoint x_mount_point;

	mkdir("/mnt/plugfs",0777);
	x_partition_info.device.name = "";
	x_partition_info.device.length = 0;
	x_partition_info.type = XSTORE_FS_MHPLUGFS;
	memset(x_mount_point,0,_POSIX_PATH_MAX);
	strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));
	if (xstore_mount_partition(x_mount_point,&x_partition_info,0,NULL) < 0) {
	printf("xstore_mount_partition failed\n");
	return;
	}
	CU_set_output_filename("/mnt/plugfs/MyTests");
	printf("Setting output for 5100 platform");
	#else
	CU_set_output_filename("/NDS/vrm_server_tests");
	printf("Setting output for general platform");
	#endif*/
}
/*===========================================================================*/
static void asmTest_addAllSuites(void)
{
	/* register tests suites */

	/* init asm test process*/
	ASM_TEST_addSuite_0("asm init test ", 1, 0);

	/*ASM_TEST_addSuite_2("Invalid parameter errors ", 1, 30);*/

	/* test all init sequence of asm - level after level*/
	ASM_TEST_addSuite_0("asm init->prepare->active->pvr->standby->shutdown ", 6, 1,2,3,4,5,6);
	/* test init, prepare, active, lowpowr(invalid) , pvr, lowpower, prepare(invalid), shutdown*/
	ASM_TEST_addSuite_0("asm init->prepare->active->lowpowr(fail)->pvr->lowpower->prepare(fail)->shutdown ", 8, 1, 2, 3, 21, 4, 20, 8, 6);
	/* test init, prepare, active , pvr*/
	ASM_TEST_addSuite_0("asm init->prepare->active->pvr->version string ", 5, 1,2,3,4,19);

	/*test device man API*/
	ASM_TEST_addSuite_1("asm device man api ", ALL_SUITE_TESTS);
    /*test ASM Session API Init/Terminate*/
    ASM_TEST_addSuite_2("[2.0] session api Init/Terminate", 2, 0, 1);

    /*test ASM Session API Init with default values/Terminate*/
    ASM_TEST_addSuite_2("[2.1] session api Init with default values/Terminate", 2, 27, 1);

    /*test ASM Live Session */
    ASM_TEST_addSuite_2("[2.2] live session ", 6, 0, 2, 3, 28, 23, 1);

    /*test ASM Record Session */
    ASM_TEST_addSuite_2("[2.3] record session ", 6, 0, 5, 6, 7, 23, 1);

    /*test ASM Playback Session */
    ASM_TEST_addSuite_2("[2.4] playback session ", 6, 0, 13, 14, 29, 23, 1);

    /*test ASM Live and Record not shared sessions */
    ASM_TEST_addSuite_2("[2.5] live and record NOT shared sessions ", 11, 0, 2, 3, 8, 9, 11, 10, 23, 4, 24, 1);

    /*test ASM Live and Record shared sessions */
    ASM_TEST_addSuite_2("[2.6] live and record ARE shared sessions ", 11, 0, 2, 3, 5, 6, 12, 4, 23, 7, 24, 1);

    /*test ASM Playback and Record not shared sessions */
    ASM_TEST_addSuite_2("[2.7] Playback and record NOT shared sessions ", 11, 0, 13, 14, 8, 9, 16, 10, 23, 15, 24, 1);

    /*test ASM Playback Session with invalid params*/
    ASM_TEST_addSuite_2("[2.8] playback session with invalid params", 6, 0, 17, 18, 19, 23, 1);

    /*test ASM Live, Record and Playback Sessions with missing data in PBags*/
    ASM_TEST_addSuite_2("[2.9] Live, Record and Playback Sessions with missing data in PBags", 11, 0, 20, 21, 22, 4, 23, 7, 24, 15, 25, 1);

    ASM_TEST_addSuite_3("[3] full live and record session sequence ", ALL_SUITE_TESTS);

    ASM_TEST_addSuite_4("Suite 4: Live sequences ", ALL_SUITE_TESTS);

    ASM_TEST_addSuite_0("[4] shutdown normal case", 2, 5,6);

    /* suite4 STAR functionality */
    ASM_TEST_addSuite_5("[4Star] Set STAR asmlib config file ", 1, 41);
    ASM_TEST_addSuite_0("[4Star] init->prepare->active->pvr [STAR]", 4,  1,2,3,4);
    ASM_TEST_addSuite_4Star("[4Star] STAR Suite 4 sequence ", ALL_SUITE_TESTS);
    ASM_TEST_addSuite_0("[4Star] shutdown [STAR]", 2, 5,6);
    /* end of STAR functionality */

    ASM_TEST_addSuite_5("[4Star] Restore original asmlib config file ", 1, 42);

    ASM_TEST_addSuite_0("[4Star] After cfg restoration init->prepare->active->pvr", 4,  1,2,3,4);

    ASM_TEST_addSuite_6("Suite 6: Playback sequences ", ALL_SUITE_TESTS);
    ASM_TEST_addSuite_7("Suite 7: Record sequences ", ALL_SUITE_TESTS);

    ASM_TEST_addSuite_8("Suite 8: RB playback sequences ", ALL_SUITE_TESTS);

    ASM_TEST_addSuite_9("Suite 9: append sequences ", ALL_SUITE_TESTS);

    ASM_TEST_addSuite_10("Suite 10: RB exceptions ", ALL_SUITE_TESTS);

    /* go to active again and shutdown */
    ASM_TEST_addSuite_0("[0.0] pvr->active ", 1, 3);
    ASM_TEST_addSuite_0("[0.0]asm active->shutdown ", 1, 6);

    ASM_TEST_addSuite_5("[5.0.0] disable subscription ", 1, 2);
    ASM_TEST_addSuite_0("[5.0.1] init->prepare->active->pvr 1", 4, 1,2,3,4);
    ASM_TEST_addSuite_5("[5.0.2] boot and create a session ", 2, 0, 4);
    ASM_TEST_addSuite_5("[5.0.3] check no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.0.4] attach MC connection and run", 2,  37, 38);
    ASM_TEST_addSuite_5("[5.0.5] check no SFM signaling after run", 1, 32);
    ASM_TEST_addSuite_5("[5.0.6] deviceman stop and run ", 2, 39,38);
    ASM_TEST_addSuite_5("[5.0.7] check no SFM signaling after stop-run", 1, 32);
    ASM_TEST_addSuite_5("[5.0.8] enable subscription ", 1, 3);
    ASM_TEST_addSuite_5("[5.0.9] check no SFM signaling after enable", 1, 32);
    ASM_TEST_addSuite_5("[5.0.10] deviceman close ", 1, 40);
    ASM_TEST_addSuite_5("[5.0.11] close session", 2, 5,1);
    ASM_TEST_addSuite_0("[5.0.12] shutdown ", 2, 5, 6);


    /* check STAR functionality */
    ASM_TEST_addSuite_5("[5.1.0] Set STAR asmlib config file ", 1, 41);
    ASM_TEST_addSuite_0("[5.1.2] init->prepare->active->pvr [STAR]", 4,  1,2,3,4);
    ASM_TEST_addSuite_5("[5.1.3] boot and create new session ", 2,  0,4);
    ASM_TEST_addSuite_5("[5.1.4] create transition on the session", 4,  33,14,18,22);
    ASM_TEST_addSuite_5("[5.1.5] disable subscription [STAR] ", 2, 2,8);
    ASM_TEST_addSuite_5("[5.1.6] check for no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.1.7] enable subscription [STAR] ", 2, 3,8);
    ASM_TEST_addSuite_5("[5.1.8] check session enabled, create second transition", 4,  33,15,19,34);
    ASM_TEST_addSuite_5("[5.1.9] close the session", 1, 5);

    ASM_TEST_addSuite_5("[5.1.10] open new session and attach to MC connection", 2,  4, 37);
    ASM_TEST_addSuite_5("[5.1.11] suspend the session ", 1, 35);
    ASM_TEST_addSuite_5("[5.1.12] check for no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.1.13] disable subscription [STAR] ", 2, 2,8);
    ASM_TEST_addSuite_5("[5.1.14] enable subscription [STAR] ", 2, 3,8);
    ASM_TEST_addSuite_5("[5.1.15] check for no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.1.16] resume session", 1,  36);
    ASM_TEST_addSuite_5("[5.1.17] check session enabled, create transition ", 4, 33,14,18,22);

    ASM_TEST_addSuite_5("[5.1.18] stop MC connection attached to session", 1,  39);
    ASM_TEST_addSuite_5("[5.1.19] check for no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.1.20] disable subscription [STAR] ", 2, 2,8);
    ASM_TEST_addSuite_5("[5.1.21] enable subscription [STAR] ", 2, 3,8);
    ASM_TEST_addSuite_5("[5.1.22] check for no SFM signaling ", 1, 32);
    ASM_TEST_addSuite_5("[5.1.23] start MC connection attached to session", 1, 38);
    ASM_TEST_addSuite_5("[5.1.24] check enabled, create second transition on the session", 4,  33,15,19,34);

    ASM_TEST_addSuite_5("[5.0.25] deviceman close ", 1, 40);
    ASM_TEST_addSuite_5("[5.1.26] close the session and terminate", 2, 5, 1);
    ASM_TEST_addSuite_0("[5.1.27] shutdown [STAR]", 2, 5,6);

    ASM_TEST_addSuite_5("[5.1.28] Restore original asmlib config file ", 1, 42);
    /* end of STAR specific functionality */

    ASM_TEST_addSuite_5("Asm set smart card is removed ", 1, 6);
    ASM_TEST_addSuite_0("asm init->prepare->active->pvr 2", 4, 1,2,3,4);
    ASM_TEST_addSuite_5("Asm create a session, SC insert, destroy session", 6, 0, 4, 7, 8, 5, 1);
    ASM_TEST_addSuite_0("asm shutdown 2", 2, 5, 6);

    ASM_TEST_addSuite_5("Asm set smart card is not paired ", 1, 10);
    ASM_TEST_addSuite_0("asm init->prepare->active->pvr 3", 4, 1,2,3,4);
    ASM_TEST_addSuite_5("Asm create session, SFM detects signal, but it is not handled, SC removed in the middle",
        6, 0, 4, 14, 13, 12, 6);
    ASM_TEST_addSuite_5("continue 1, Signal 2 and check func, SC inserted", 5, 15, 13, 12, 7, 8);
    ASM_TEST_addSuite_5("continue 2, Signal 3 and check func, SC paired", 5, 16, 13, 12, 11, 9);
    ASM_TEST_addSuite_5("continue 2, Signal 4 and check spot now processed, destroy session", 5, 17, 21, 22, 5, 1);
    ASM_TEST_addSuite_5("Asm create session and check normal functionality", 7, 0, 4, 14, 18, 22, 5, 1);

    ASM_TEST_addSuite_5("Asm create session and check spots", 5, 0, 4, 14, 18, 22);
    ASM_TEST_addSuite_5("continue 1, Disable Subscription, check spots", 3, 2, 8, 22);
    ASM_TEST_addSuite_5("continue 2, New signalling, check spots, destroy session", 5, 15, 13, 22, 5, 1);
    ASM_TEST_addSuite_5("Asm create session and check disabled functionality", 3, 0, 4, 12);
    ASM_TEST_addSuite_5("Signalling and check disbled functionality, destroy session", 5, 14, 13, 12, 5, 1);

    ASM_TEST_addSuite_5("Asm create session and check disabled functionality 2", 5, 0, 4, 14, 13, 12);
    ASM_TEST_addSuite_5("enable subscription, check existing session func", 3, 3, 8, 12);
    ASM_TEST_addSuite_5("signalling, check spots, destroy session", 5, 15, 19, 22, 5, 1);
    ASM_TEST_addSuite_5("Asm create a new session and check normal enabled functionality", 
        7, 0, 4, 14, 18, 22, 5, 1);
    ASM_TEST_addSuite_0("asm shutdown 3", 2, 5, 6);

    ASM_TEST_addSuite_5("Start VGC error cases, Set VGC Init Fail", 1, 23);
    /* test init, prepare, active , shutdonw*/
    ASM_TEST_addSuite_0("asm init->prepare->active with VGC Init fail->shutdown", 4, 1,2,3,6);

    ASM_TEST_addSuite_5("Set SubscriberInfo_CreateObject Fail", 1, 24);

    ASM_TEST_addSuite_0("asm init->prepare->active with SubscriberInfo_CreateObject fail->shutdown", 4, 1,2,3,6);

    ASM_TEST_addSuite_5("Set SubscriberConfig_CreateObject Fail", 1, 25);

    ASM_TEST_addSuite_0("asm init->prepare->active with SubscriberConfig_CreateObject fail->shutdown", 4, 1,2,3,6);

    ASM_TEST_addSuite_5("Set SubscriberConfig_SetClientNotify Fail", 1, 26);

    ASM_TEST_addSuite_0("asm init->prepare->active with SubscriberConfig_SetClientNotify fail->shutdown", 4, 1,2,3,6);

    ASM_TEST_addSuite_5("Set SubscriberInfo_SetClientNotify Fail", 1, 27);

    ASM_TEST_addSuite_0("asm init->prepare->active->pvr 4", 4, 1,2,3,4);

    ASM_TEST_addSuite_5("Asm create session and check unknown state (set client fails), destroy session", 7, 0, 4, 14, 13, 12, 5 , 1);

    ASM_TEST_addSuite_0("asm shutdown 4", 2, 5, 6);

    ASM_TEST_addSuite_5("Set SubscriberConfig_GetNumberOfRegionBlocks Fail", 1, 28);

    ASM_TEST_addSuite_0("asm init->prepare->active->pvr 5", 4, 1,2,3,4);

    ASM_TEST_addSuite_5("Asm create session and check unknown state (GetNumberOfRegionBlocks fails)", 5, 0, 4, 14, 13, 12);

    ASM_TEST_addSuite_5("Set SubscriberConfig_GetRegionBit Fail, send notificationm signalling, check spots (GetRegionBit fails)", 5, 29, 8, 15, 13, 12);

    ASM_TEST_addSuite_5("Destroy session,Insert working card, create new session, check it works", 9, 5, 1, 7, 8, 0, 4, 14, 18, 22);

    ASM_TEST_addSuite_5("Destroy session,Set termination error case", 3, 5, 1, 30);

    ASM_TEST_addSuite_0("asm shutdown with VGC termination errors", 1, 6);

    ASM_TEST_addSuite_5("End error cases, set working VGC enviroment", 2, 31, 7);

    /* test init, prepare, active , shutdonw*/
    ASM_TEST_addSuite_0("asm init->prepare->active->shutdown ", 4, 1,2,3,6);

    /* test init, prepare, active, standby, shutdown , */
    ASM_TEST_addSuite_0("asm init->prepare->active->standby->shutdown ", 5, 1,2,3,5,6);

    /* test init, with missing mempool parameters in config file */
    ASM_TEST_addSuite_0("asm init with error config file->prepare->active->standby->shutdown",5, 13,2,3,5,6);

    /* test init, error with PVR request , */
    ASM_TEST_addSuite_0("asm init->error with PVR request ", 5, 1,10, 2,3,6);

    /* test init, several errors: standby, active, prepare(no error), shutdown, init , PVR, standby(no error), active(no error), prepare, shutdown(no error) */
    ASM_TEST_addSuite_0("asm init->several error sysinit states ", 11, 1,11,9,2,12,7,10,5,3,8,6);

    /* test init, several errors illegal parameters */
    ASM_TEST_addSuite_0("asm init->error params in sysinit states ", 2, 16, 17);

    /* test init, prepare, active , pvr*/
    /*ASM_TEST_addSuite_0("asm init->prepare->active->pvr 99", 4, 1,2,3,4);

    ASM_TEST_addSuite_2("asm Create Max+1 sessions, terminate Sessions API with existsing sessions", 3, 0, 26, 1);*/

 	/* Clear everything after error cases */
/* 	ASM_TEST_addSuite_0("asm shutdown 99", 2, 5,18); */
 	/* term asm test process */

 	ASM_TEST_addSuite_0("asm terminate test ", 1, 15);

	return;
}
/*===========================================================================*/

