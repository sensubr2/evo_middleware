#include "xdebug_ng.h"
#include "droid_xtv_interface.h"
#include "xapp.h"
#include "droid_dvrlite.h"

#ifdef XTVSER_FEATURE_SAM
#include "scripts_sam.h"
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
#include "scripts_expansiondisk.h"
#endif

#ifdef XTVSER_FEATURE_PCDB	
#include "scripts_pcdbgsaplugin.h"
#include "scripts_pcdb.h"
#include "scripts_dvrlite.h"
#endif

#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA
#include "scripts_xdiag.h"
#endif

#include "scripts_recordremind.h"
#ifdef XTVSER_CONFIG_QUOTA_DVRLITE 
#include "scripts_saferemoval.h"
#endif
XDEBUG_DEFINE_FILE("droid_xtv_interface.c", XTVDROID)

static XBOOL droidinitialed=XFALSE;//static means private to this file
static XBOOL 			pcdbregistered=XFALSE;
XBOOL       pIs_db_ready = XFALSE;

extern void testinitehdd();
XSTATUS DROID_API_Execute_XTVTestSuite(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(DROID_API_Execute_XTVTestSuite)
	XSTATUS status=X_ERROR;
	XDEBUG_APIENTER_1(0u,"DROID_API_Execute_XTVTestSuite status: 0d%x", testcase_id);
	
	if(testcase_id == Dummy_TestCase)
	{
	status=Dummy_Test();
	return status;
	}

#ifdef XTVSER_CONFIG_QUOTA_DVRLITE 
      printf("\nDVRLITE\n");
   
   status = Initialise_Dvrlite();

     if((testcase_id> Dvrlite_ID_BASE+2)&&(testcase_id <= Dvrlite_ID_END))
     	{
     	  status= TestSuite_SafeRemoval(testcase_id);
     	}
	 return X_OK;
#endif 	
#ifdef XTVSER_FEATURE_PCDB
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT

	 if ((testcase_id >PCDB_Dvrlite_ID_BASE  ) && (testcase_id <= PCDB_Dvrlite_ID_END)) 
	{
	
	status = Initialise_Dvrlite();
	
	if(!pcdbregistered)
		{
	status= PCDB_Test_Plugin_register();
	XERR_GO(status == XSTATUS_OK);
	pcdbregistered=XTRUE;
		}
	status = TestSuite_dvrlite(testcase_id);
	return status;
	
	 }
#endif
#endif

#ifdef XTVSER_FEATURE_BDL
testinitehdd();
if ((testcase_id >BDL_ID_BASE) && (testcase_id <= BDL_ID_END))
		status=TestSuite_BDL_PARSE (testcase_id);
#endif

#ifndef XTVSER_FEATURE_HDD_EXTENDER //For expansion hdd we do the initialisation later
	if(!droidinitialed )
	{
	status=Droid_Init();
	XERR_GO(status == XSTATUS_OK);
	droidinitialed=XTRUE;
	}
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
	testinitehdd();
 	if ((testcase_id >=EXPANSIONDISK_TESTCASE_ID_BASE  ) && (testcase_id <= EXPANSIONDISK_TESTCASE_ID_END   )) 
	status=TestSuite_ExpansionDisk( testcase_id);
#endif

#ifdef XTVSER_FEATURE_PCDB	
	 if ((testcase_id >PCDB_TESTCASE_ID_BASE  ) && (testcase_id <= PCDB_TESTCASE_ID_END)) 
	{
	if(!pcdbregistered)
		{
	status= PCDB_Test_Plugin_register();
	XERR_GO(status == XSTATUS_OK);
	pcdbregistered=XTRUE;
		}
	status= TestSuite_PCDB(testcase_id);	
	}
#endif

#ifdef XTVSER_FEATURE_SAM
	if ((testcase_id >SAM_TESTCASE_ID_BASE) && (testcase_id <= SAM_TESTCASE_ID_END))
	status=TestSuite_Sam( testcase_id);
#endif
#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA
	if ((testcase_id >XDIAG_TESTCASE_ID_BASE) && (testcase_id <= XDIAG_TESTCASE_ID_END))
	status=Testsuit_xdiag( testcase_id);
#endif

#ifdef XTVSER_RECORD_REMIND_COEXISTENCE 
    if ((testcase_id >RECORD_REMIND_TESTCASE_ID_BASE) && (testcase_id <= RECORD_REMIND_TESTCASE_ID_END))
		status=TestSuite_Record_Remind (testcase_id);
	
#endif


	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,"DROID_API_Execute_XTVTestSuite status: 0x%x", status);
	return status;

}


