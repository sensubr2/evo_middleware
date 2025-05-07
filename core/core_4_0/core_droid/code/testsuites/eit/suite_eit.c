/****************************Copyright (c) 2010  : NDS*************************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*******************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : EIT testcases
*  File Name           : suite_eit.c
*  Author              : Manjunath B
*  Originated          : 12/09/2011
*
*  Description         : Gets the testcase id and calls the corresponding
*                        testcase.
*
******************************************************************************/
/* ANSI includes */
/* none */

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coredbg.h"
#include "testsuite.h"
#include "eit_testcase.h"


/* MACRO DECLARATIONS */
/* none */

/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_EitAcquisition(ULONG testcase_id);

static STATUS Test_EitGridWindow(ULONG testcase_id);


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : TestSuite_Eit()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding function
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_Eit(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "TestSuite_Eit",
    "==============================<<<<<TESTCASE-ENTRY>>>>>TC-ID=[%d]===============================",
    testcase_id));

    if((testcase_id >= EIT_TESTCASE_001) &&
       (testcase_id <= EIT_TESTCASE_100))
    {
        /* EIT acquisition testcases to trigger if the testcase-id range is
           between 21601-21700 */
        status = Test_EitAcquisition(testcase_id);
    }
    else
    if((testcase_id >= EIT_TESTCASE_101) &&
       (testcase_id <= EIT_TESTCASE_200))
    {
        /* EIT GridWindow testcases to trigger if the testcase-id range is
           between 21701-21800 */
        status = Test_EitGridWindow(testcase_id);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "TestSuite_Eit", "<<<<<INVALID TESTCASE ID>>>>> testcase_id=[%d]",
        testcase_id));
    }

    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "TestSuite_Eit",
    "==============================<<<<<TESTCASE-EXIT>>>>>>STATUS=[%d]=================================",
    status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : TestSuite_EitAcquisition()
*
*  Description     : This function gets the testcase id and calls EIT-Acquisition
*                    testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EitAcquisition(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EitAcquisition", "ENTRY, TC-ID=[%d]", testcase_id));

    if((testcase_id >= EIT_TESTCASE_001) &&
       (testcase_id <= EIT_TESTCASE_034))
    {
        /* To get the array indx values from the passed testcase id */
        indx = (testcase_id % EIT_TESTCASE_001);
    }


    switch(testcase_id)
    {
        /***********************************************************************
        *                EITSC acquisition Testcases
        ***********************************************************************/
        case EIT_TESTCASE_001:
        case EIT_TESTCASE_002:
        case EIT_TESTCASE_003:
        case EIT_TESTCASE_004:
        case EIT_TESTCASE_005:
        case EIT_TESTCASE_006:
        case EIT_TESTCASE_007:
        {
            /* Testcase to  aquire EIT(PF/SC) data for various services */
            status = EIT_001_AcqForVariousServices(indx);
        }
        break;

        case EIT_TESTCASE_008:
        {
            /* Testcase to  aquire EIT(PF/SC) data for ThirdParty services */
            status = EIT_008_AcqForThirdPartyService(indx);
        }
        break;

        case EIT_TESTCASE_009:
        case EIT_TESTCASE_010:
        {
            /* Testcase to enable eit(PF/SC) data for the same service multiple
               times */
            status = EIT_009_AcqForServiceAlreadyEnabled(indx);
        }
        break;

        case EIT_TESTCASE_011:
        case EIT_TESTCASE_012:
        {
            /* Testcase to enable eit(PF/SC) data for the Actual & Other TS
               service in STANDBY mode */
            status = EIT_011_AcqInStandByMode(indx);
        }
        break;

        case EIT_TESTCASE_013:
        {
            /* Testcase to disable EIT(PF/SC) for the service where EIT doesn't
               acquired */
            status = EIT_013_AcqDisableForNonAquiredService(indx);
        }
        break;

        case EIT_TESTCASE_014:
        {
            /* Testcase to acquire EIT(PF/SC) for the service which is not there
               in the BAT */
            status = EIT_014_AcqForInvalidServiceId(indx);
        }
        break;

        case EIT_TESTCASE_015:
        {
            /* Testcase to enable EIT(PF/SC) for invalid TS & Network id */
            status = EIT_015_AcqForInvalidTSAndNetworkId(indx);

        }
        break;

        case EIT_TESTCASE_016:
        {
            /* Testcase to enable EIT(PF/SC) by passing invalid service
               reference */
            status = EIT_016_AcqAndDisableForInvalidServiceRef(indx);

        }
        break;

        case EIT_TESTCASE_017:
        {
            /* Testcase to acquite the EIT(PF/SC) for all the services present
               in the BAT */
            status = EIT_017_AcqForAllServicesInBat(indx);
        }
        break;

        /***********************************************************************
        *                EITPF acquisition Testcases
        ***********************************************************************/
        case EIT_TESTCASE_018:
        case EIT_TESTCASE_019:
        case EIT_TESTCASE_020:
        case EIT_TESTCASE_021:
        case EIT_TESTCASE_022:
        case EIT_TESTCASE_023:
        case EIT_TESTCASE_024:
        {
            /* Testcase to  aquire EIT(PF/SC) data for various services */
            status = EIT_001_AcqForVariousServices(indx);
        }
        break;

        case EIT_TESTCASE_025:
        {
            /* Testcase to  aquire EIT(PF/SC) data for ThirdParty services */
            status = EIT_008_AcqForThirdPartyService(indx);
        }
        break;

        case EIT_TESTCASE_026:
        case EIT_TESTCASE_027:
        {
            /* Testcase to enable eit(PF/SC) data for the same service multiple
               times */
            status = EIT_009_AcqForServiceAlreadyEnabled(indx);
        }
        break;

        case EIT_TESTCASE_028:
        case EIT_TESTCASE_029:
        {
            /* Testcase to enable eit(PF/SC) data for the Actual & Other TS
               service in STANDBY mode */
            status = EIT_011_AcqInStandByMode(indx);
        }
        break;

        case EIT_TESTCASE_030:
        {
            /* Testcase to disable EIT(PF/SC) for the service where EIT(PF/SC)
               doesn't acquired */
            status = EIT_013_AcqDisableForNonAquiredService(indx);
        }
        break;

        case EIT_TESTCASE_031:
        {
            /* Testcase to acquire EIT(PF/SC) for the service which is not there
               in the BAT */
            status = EIT_014_AcqForInvalidServiceId(indx);
        }
        break;

        case EIT_TESTCASE_032:
        {
            /* Testcase to enable EIT(PF/SC) for invalid TS & Network id */
            status = EIT_015_AcqForInvalidTSAndNetworkId(indx);

        }
        break;

        case EIT_TESTCASE_033:
        {
            /* Testcase to enable EIT(PF/SC) by passing invalid service
               reference */
            status = EIT_016_AcqAndDisableForInvalidServiceRef(indx);

        }
        break;

        case EIT_TESTCASE_034:
        {
            /* Testcase to acquite the EIT(PF/SC) for all the services present
               in the BAT */
            status = EIT_017_AcqForAllServicesInBat(indx);
        }
        break;

        /***********************************************************************
        *                EIT acquisition common(EITSC/EITPF) Testcases
        ***********************************************************************/

        case EIT_TESTCASE_035:
        case EIT_TESTCASE_036:
        case EIT_TESTCASE_037:
        {
            /* Testcase to enable EIT by passing invalid parameters */
            status = EIT_035_AcqForInvalidParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_038:
        case EIT_TESTCASE_039:
        case EIT_TESTCASE_040:
        case EIT_TESTCASE_041:
        {
            /* Testcase to disable EIT by passing invalid parameters */
            status = EIT_038_AcqDisableForInvalidParams(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_EitAcquisition",
            "<<<<<INVALID TESTCASE ID>>>>> testcase_id=[%d]", testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EitAcquisition", "EXIT, STATUS=[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : TestSuite_EitGridWindow()
*
*  Description     : This function gets the testcase id and calls the EIT
*                    GridWindow testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EitGridWindow(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EitGridWindow", "ENTRY, TC-ID=[%d]", testcase_id));

    if((testcase_id >= EIT_TESTCASE_101) &&
       (testcase_id <= EIT_TESTCASE_115))
    {
        /* To get the array indx values from the passed testcase id */
        indx = (testcase_id % EIT_TESTCASE_101);
    }
    else if((testcase_id >= EIT_TESTCASE_130) &&
            (testcase_id <= EIT_TESTCASE_133))
    {
        /* To get the array indx values from the passed testcase id */
        indx = (testcase_id % EIT_TESTCASE_130);
    }

    switch(testcase_id)
    {
        /***********************************************************************
        *                EITSC GRID WINDOW TESTCASES
        ***********************************************************************/
        case EIT_TESTCASE_101:
        case EIT_TESTCASE_102:
        case EIT_TESTCASE_103:
        case EIT_TESTCASE_104:
        case EIT_TESTCASE_105:
        case EIT_TESTCASE_106:
        case EIT_TESTCASE_107:
        case EIT_TESTCASE_108:
        case EIT_TESTCASE_109:
        case EIT_TESTCASE_110:
        case EIT_TESTCASE_111:
        case EIT_TESTCASE_112:
        case EIT_TESTCASE_113:
        case EIT_TESTCASE_114:
        {
            /* Testacse to test the EITSC basic sanity scenarios */
            status = EIT_101_GWSanityScenarios(indx);
        }
        break;

        case EIT_TESTCASE_115:
        {
            /* Testacse to get the events for third party service */
            status = EIT_115_GWGetEventsForThirdPartyService();
        }
        break;

        case EIT_TESTCASE_116:
        {
            /* Testcase to get and compare the grid events for all
               the services present in the BAT */
            status = EIT_116_GWGetEventsForMultipleServices();
        }
        break;

        case EIT_TESTCASE_117:
        {
            /* Testcase to get and compare the grid events in STANDBY mode */
            status = EIT_117_GWGetEventsInStandByMode();
        }
        break;

        case EIT_TESTCASE_118:
        {
            /* Testcase to get the events by changing the SI language */
            status = EIT_118_GWGetEventsByChangeSILang();
        }
        break;

        case EIT_TESTCASE_119:
        {
            /* Testcase to get events after disable the EITSC data to the
               service */
            status = EIT_119_GWGetEventsAfterDisableAndEnableEITSC();
        }
        break;

        case EIT_TESTCASE_120:
        {
            /* Testcase to check events for a single service by sending
               multiple service_ref */
            status = EIT_120_GWGetEventForSingleServiceByPassingMultipleRef();
        }
        break;

        case EIT_TESTCASE_121:
        {
            /* Testcase to get events title for the required length */
            status = EIT_121_GWGetEventsForRequiredLength();
        }
        break;

        case EIT_TESTCASE_122:
        {
            /* Testcase to get & compare the present and future events */
            status = EIT_122_GWGetAndComparePresentAndFutureEvents();
        }
        break;

        case EIT_TESTCASE_123:
        {
            /* Testcase for try to get the events after 7 days */
            status = EIT_123_GWGetFutureEvents();
        }
        break;

        case EIT_TESTCASE_124:
        case EIT_TESTCASE_125:
        {
            /* Testcase for try to get past events */
            status = EIT_124_GWGetPastEvents(testcase_id);
        }
        break;

        case EIT_TESTCASE_126:
        case EIT_TESTCASE_127:
        {
            /* Testcase to get the event from past to current time */
            status = EIT_126_GWGetEvAroundCurrentTimeAndDate(testcase_id);
        }
        break;

        case EIT_TESTCASE_128:
        {
            /* Testcase for try to get the more events than requested */
            status = EIT_128_GWGetEventsBeyondMaximumNoOfEvents();
        }
        break;

        case EIT_TESTCASE_129:
        {
            /* Testcase to request the no_of_events more than the
               window-duration */
            status = EIT_129_GWGetEventsMoreThanWindowDuration();
        }
        break;

        case EIT_TESTCASE_130:
        case EIT_TESTCASE_131:
        case EIT_TESTCASE_132:
        case EIT_TESTCASE_133:
        {
            /* Testcase to request for events to the various invalid
               grid_req & gris_resp values */
            status = EIT_130_GWNegativeScenarios(indx);
        }
        break;

        case EIT_TESTCASE_134:
        case EIT_TESTCASE_135:
        {
            /* Testcase to get events for the invalid service_ref */
            status = EIT_134_GWGetEventsForInvalidServiceRef(testcase_id);
        }
        break;

        case EIT_TESTCASE_136:
        case EIT_TESTCASE_137:
        case EIT_TESTCASE_138:
        case EIT_TESTCASE_139:
        case EIT_TESTCASE_140:
        case EIT_TESTCASE_141:
        case EIT_TESTCASE_142:
        {
            /* Testcase to get the grid events by passing NULL params */
            status = EIT_136_GWEGetEventsForNullParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_143:
        case EIT_TESTCASE_144:
        case EIT_TESTCASE_145:
        {
            /* Testcase to get the event info By event-id & event time
               AND compare the events with grid_resp */
            status = EIT_143_GWGetEventsByEventIdAndEventTime(testcase_id);
        }
        break;


        case EIT_TESTCASE_146:
        case EIT_TESTCASE_147:
        case EIT_TESTCASE_148:
        {
            /* Testcase to get event-info and compare with grid-resp
               during STANDBY mode */
            status = EIT_146_GWGetEventsByEventIdAndTimeInStandByMode(testcase_id);
        }
        break;

        case EIT_TESTCASE_149:
        case EIT_TESTCASE_150:
        case EIT_TESTCASE_151:
        {
            /* Testcase to get the event-info and compare with grid-resp
               by changing the SI Language */
            status = EIT_149_GWGetEventsByEventIdAndTimeByChangingLang(testcase_id);
        }
        break;

        case EIT_TESTCASE_152:
        case EIT_TESTCASE_153:
        {
            /* Testcase to get the event info after disabling the eit service */
            status = EIT_152_GWGetEventInfoAfterDisableEitService(testcase_id);
        }
        break;

        case EIT_TESTCASE_154:
        case EIT_TESTCASE_155:
        {
            /* Testcase to get the events for passing unlike time */
            status = EIT_154_GWGetEventInfoForPastAndFutureTime(testcase_id);
        }
        break;

        case EIT_TESTCASE_156:
        case EIT_TESTCASE_157:
        {
            /* Testcase to get the event-name for the required length */
            status = EIT_156_GWGetEventInfoForRequiredLength(testcase_id);
        }
        break;

        case EIT_TESTCASE_158:
        case EIT_TESTCASE_159:
        case EIT_TESTCASE_160:
        {
            /* Testcase to get the extended event info for invalid params */
            status = EIT_158_GWGetExtendedEventInfoForInvalidParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_161:
        case EIT_TESTCASE_162:
        case EIT_TESTCASE_163:
        {
            /* Testcase to get the extended event info for NULL params */
            status = EIT_161_GWGetExtendedEventInfoForNullParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_164:
        case EIT_TESTCASE_165:
        case EIT_TESTCASE_166:
        {
            /* Testcase to get the event-info by event-id by passing invalid
               params */
            status = EIT_164_GWGetEventInfoByEventIdForInvalidParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_167:
        case EIT_TESTCASE_168:
        case EIT_TESTCASE_169:
        {
            /* Testcase to get the event info by event-id for NULL params */
            status = EIT_167_GWGetEventInfoByEventIdForNullParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_170:
        case EIT_TESTCASE_171:
        case EIT_TESTCASE_172:
        {
            /* Testcase to get the event-info by event-time by passing
               invalid params */
            status = EIT_170_GWGetEventInfoByTimeForInvalidParams(testcase_id);
        }
        break;

        case EIT_TESTCASE_173:
        case EIT_TESTCASE_174:
        case EIT_TESTCASE_175:
        {
            /* Testcase to get the event-info by event-time by passing
               NULL params */
            status = EIT_173_GWGetEventInfoByTimeForNullParams(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_EitGridWindow", "!!!!!! INVALID TESTCASE ID, testcase=[%d]",
            testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EitGridWindow", "EXIT, STATUS=[%d]", status));

    return(status);
}
