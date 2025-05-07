/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>


/* system includes */
#include "ucos.h"
#include "api_ffs.h"

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"

#include "apimhsi.h"
#include "mhsi_log.h"
#include "mhsi_internal.h"

#include "apimhc.h"
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "apimhsi_service.h"
#include "apimhsi_event.h"
#include "apimhsi_event_ext.h"

/* mhsi test */
#include "mhsi_test_internal.h"
#include "apimhsi_ext_evnt.h"

#define TEST_SUITE_API_ROUTE_TO_FILE(__X__) \
                            if ( fp != NULL ) \
                            { \
                                fprintf __X__; \
                            } \
                            else \
                            { \
                                MHSI_CUNIT_LOG_INFO(("\nFile Open Failed")); \
                            }
#define LIVE_DB_FILE

#define TEST_SUITE_API_SEGMENT0_START	SEGMENT0_START
#define TEST_SUITE_API_SEGMENT0_END		SEGMENT0_END

#define TEST_SUITE_API_SEGMENT1_START	SEGMENT1_START
#define TEST_SUITE_API_SEGMENT1_END		SEGMENT1_END

#define TEST_SUITE_API_SEGMENT2_START	SEGMENT2_START
#define TEST_SUITE_API_SEGMENT2_END		SEGMENT2_END

#define TEST_SUITE_API_SEGMENT3_START	SEGMENT3_START
#define TEST_SUITE_API_SEGMENT3_END		SEGMENT3_END

#define TEST_SUITE_API_SEGMENT_0_UPDATED    0x01
#define TEST_SUITE_API_SEGMENT_1_UPDATED    0x02
#define TEST_SUITE_API_SEGMENT_2_UPDATED    0x04
#define TEST_SUITE_API_SEGMENT_3_UPDATED    0x08

#define TEST_SUITE_API_TOTAL_SEGMENTS   ( TEST_SUITE_API_SEGMENT_0_UPDATED | \
                                        TEST_SUITE_API_SEGMENT_1_UPDATED | \
                                        TEST_SUITE_API_SEGMENT_2_UPDATED )

static bool gScheduleFlag,gScheduleCompleted;

OS_EVENT        *g_mhc_debug_sem;
OS_EVENT        *gsemSegmentUpdateCompleted;
OS_EVENT        *gsemStartAquisition;
OS_EVENT        *gsemSegment_0;
OS_EVENT        *Event_Language_Change;
OS_EVENT        *g_Test_App_Kill;

ULONG   gcurrentRTC,
        SEGMENT0_START,
        SEGMENT0_END,
        SEGMENT1_START,
        SEGMENT1_END,
        SEGMENT2_START,
        SEGMENT2_END,
        SEGMENT3_START,
        SEGMENT3_END;

uint8_t ui8is_stop_section_filter;

MHSI_API_SERVICE_REF ServiceArray[ ]=
                                {
#include "service_ref_info.h"
                                };

MHSI_API_STATUS TEST_SUITE_API_GetEventByTime( void );

MHSI_API_STATUS TEST_SUITE_API_PrintScheduleExtInfo(
                        MHSI_API_INPUT_EVENT_EXT *ext_evn_input,
                        MHSI_API_OUTPUT_EVENT_EXT *ext_evn_output,
                        unsigned char* filename );

MHSI_API_STATUS SMiT_API_PrintScheduleExtInfo(
                        MHSI_API_INPUT_EVENT_EXT *ext_evn_input,
                        MHSI_API_OUTPUT_EVENT_EXT *pOutput_events );

MHSI_API_STATUS TEST_SUITE_API_ExtractAllSegmentEventBySingleRequest( void );

static MHSI_API_STATUS TEST_SUITE_API_SetTime( ULONG ui32Time );

/*------------------------------------------------------------------------------------
 * Main()
 * Invoking the cunit application.
 *------------------------------------------------------------------------------------
*/

int main(int argc, char *argv[])
{
    UBYTE * err;

    fflush(stdout);

    printf("\n*****Test Main Start*******");

    g_mhc_debug_sem = OSSemCreate(1);

    if ( NULL != g_mhc_debug_sem )
    {
        printf("\n*****Debug Sem Success*******");
    }

    g_Test_App_Kill =  OSSemCreate(0);

    if ( NULL != g_Test_App_Kill )
    {
        printf("\n*****g_Test_App_Kill Sem Success*******");
    }

    CMCF_Mutex_Init();

#ifndef LIVE_DB_FILE
        TEST_SUITE_API_SetTime (1369008000);
#else
        TEST_SUITE_API_SetTime (1396569600);
#endif

    MHSI_CUNIT_Init( );

    OSSemPend ( g_Test_App_Kill, 0x00, err );

#ifdef NEVER
    while ( 1 )
    {
        OSTimeDly( 10000 );
    }
#else

#endif /* NEVER */

    return (0);
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_UpdateScheduleInfo
 * Updating the schedule flag
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS TEST_SUITE_API_UpdateScheduleInfo(
                            MHSI_API_SCHEDULE_INFO* schedule_info,
                            MHSI_API_SCHEDULE_INFO_NOTIFICATION NotificationType )
{
    MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT *pstSegmentInfo;
    uint32_t ui32StartTime;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_UpdateScheduleInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do
    {
        switch ( NotificationType )
        {
            case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            {
                if ( NULL == schedule_info )
                {
                    MHSI_CUNIT_LOG_ERR(("\n Shedule ListerInfo NULL " ));

                    break;
                }

                pstSegmentInfo = ( MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT *) \
                                schedule_info->schedule_info .evt_segment_info;

                if ( NULL == pstSegmentInfo )
                {
                    MHSI_CUNIT_LOG_ERR(("\n SegmentInfo NULL "));
                    break;
                }

                ui32StartTime = pstSegmentInfo ->epoch_start_date_time;

                if( TEST_SUITE_API_SEGMENT0_START == ui32StartTime )
                {
                    if ( ui8is_stop_section_filter )
                    {
                        MHC_MOCK_SECTION_SetSectionFilterStat(
                                        ui8is_stop_section_filter );
                    }
                    gScheduleFlag |= TEST_SUITE_API_SEGMENT_0_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                                "\n Segment 0 updated with Language :%s ",
                                pstSegmentInfo ->iso_lang_code));

                    if ( NULL == gsemSegment_0 )
                    {
                        break; /* Break the case. */
                    }

                    OSSemPost ( gsemSegment_0 );

                }
                else if( TEST_SUITE_API_SEGMENT1_START == ui32StartTime )
                {
                    gScheduleFlag |= TEST_SUITE_API_SEGMENT_1_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                                "\n Segment 1 updated with Language :%s ",
                                pstSegmentInfo ->iso_lang_code));
                }
                else if( TEST_SUITE_API_SEGMENT2_START == ui32StartTime )
                {
                    gScheduleFlag |= TEST_SUITE_API_SEGMENT_2_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                                "\n Segment 2 updated with Language :%s ",
                                pstSegmentInfo ->iso_lang_code));
                }
                else if( TEST_SUITE_API_SEGMENT3_START == ui32StartTime )
                {
                    gScheduleFlag |= TEST_SUITE_API_SEGMENT_3_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                                "\n Segment 3 updated with Language :%s ",
                                pstSegmentInfo ->iso_lang_code));
                }
                /* check is any segment get updated */

                if ( TEST_SUITE_API_TOTAL_SEGMENTS & gScheduleFlag )
                {
                    if ( NULL == gsemStartAquisition )
                    {
                        MHSI_CUNIT_LOG_INFO((
                                "\n Already send Aqusition get signaled"));

                        break; /* Break the case. */
                    }

                    OSSemPost ( gsemStartAquisition );
                }
            }
                break;

            case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            {
                gScheduleCompleted = TRUE;
                /* Check semaphore if its there then should be signal */
                if ( NULL == gsemSegmentUpdateCompleted )
                {
                    MHSI_CUNIT_LOG_ERR(("\n Semapore Not Created.. "));
                    break;
                }
                OSSemPost ( gsemSegmentUpdateCompleted );

                MHSI_CUNIT_LOG_INFO(("\n CALLBACK Released Semapore.... "));
            }
                break;

            case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            {
                if ( NULL == schedule_info )
                {
                    MHSI_CUNIT_LOG_ERR(("\n Shedule ListerInfo NULL " ));

                    break;
                }

                pstSegmentInfo = ( MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT *) \
                                schedule_info->schedule_info .evt_segment_info;

                if ( NULL == pstSegmentInfo )
                {
                    MHSI_CUNIT_LOG_ERR(("\n SegmentInfo NULL "));
                    break;
                }

                ui32StartTime = pstSegmentInfo ->epoch_start_date_time;

                if( TEST_SUITE_API_SEGMENT0_START == ui32StartTime )
                {
                    gScheduleFlag &= ~TEST_SUITE_API_SEGMENT_0_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                                    "\n Segment 0 deleted with Language :%s ",
                                    pstSegmentInfo ->iso_lang_code));
                }
                else if( TEST_SUITE_API_SEGMENT1_START == ui32StartTime )
                {
                    gScheduleFlag &= ~TEST_SUITE_API_SEGMENT_1_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                        "\n Segment 1 deleted with Language :%s ",
                        pstSegmentInfo ->iso_lang_code));
                }
                else if( TEST_SUITE_API_SEGMENT2_START == ui32StartTime )
                {
                    gScheduleFlag &= ~TEST_SUITE_API_SEGMENT_2_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                            "\n Segment 2 deleted with Language :%s ",
                            pstSegmentInfo ->iso_lang_code));
                }
                else if( TEST_SUITE_API_SEGMENT3_START == ui32StartTime )
                {
                    gScheduleFlag &= ~TEST_SUITE_API_SEGMENT_3_UPDATED;
                    MHSI_CUNIT_LOG_INFO((
                            "\n Segment 3 deleted with Language :%s ",
                            pstSegmentInfo ->iso_lang_code));
                }

            }
                break;

        }

        mhsi_status = MHSI_API_STATUS_OK;

    }while( 0 );

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_ServiceLineup
 * Building the service Lineup
 *------------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_ServiceLineup( void )
{
    MHSI_API_SERVICE_PROPERTIES service_properties;
    MHSI_API_STATUS mhsi_status;
    uint16_t    ui16NoOfService,
                ui16OutLoop;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_ServiceLineup"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ui16NoOfService = sizeof( ServiceArray )/ sizeof( ServiceArray[0] );

    mhsi_status = MHSI_API_ServiceLineUpTransaction(
                            MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    MHSI_CUNIT_LOG_INFO((
                "\nServiceLineupBEGIN, mhsi_status:[0x%x]", mhsi_status));

    for ( ui16OutLoop = 0; ui16OutLoop < ui16NoOfService; ui16OutLoop++ )
    {
        memset(&service_properties,0x00,sizeof(service_properties));

        service_properties.lcn           = 0U;
        service_properties.service_flag  = 0U;
        service_properties.service_genre = 0U;

        service_properties.service_reference.service_id =
                            ServiceArray[ui16OutLoop].service_id;
        service_properties.service_reference.network_id =
                            ServiceArray[ui16OutLoop].network_id;
        service_properties.service_reference.ts_id      =
                            ServiceArray[ui16OutLoop].ts_id;

        MHSI_API_AddToServiceLineUp(1U, &service_properties);
    }

    mhsi_status = MHSI_API_ServiceLineUpTransaction(
                        MHSI_API_SERVICE_LINE_UP_ACTION_END);

    MHSI_CUNIT_LOG_INFO(("\nServiceLineupEND, mhsi_status:[0x%x]", mhsi_status));

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------
 * TEST_SUITE_API_ExtractEventInfo
 * Extract EventInformation
 * Specific to Test Suit2 and TestCase 2
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_ExtractEventInfo( void )
{
    MHSI_API_STATUS mhsi_status;
    uint8_t err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_ExtractEventInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Check is schedule completed */
    if ( FALSE == gScheduleCompleted )
    {
        /* Create semapore to ensure the schedule completion */
        if ( NULL == gsemSegmentUpdateCompleted )
        {
            gsemSegmentUpdateCompleted = OSSemCreate( 0 );
        }

        TEST_ASSERT_NOT_EQUAL(gsemSegmentUpdateCompleted, NULL);

        /* Wait to complete the sechedule */

        MHSI_CUNIT_LOG_INFO(("\nPending in Schedule Semapore"));

        OSSemPend ( gsemSegmentUpdateCompleted, 0x00, &err );

        MHSI_CUNIT_LOG_INFO(("\nReleased Schedule Semapore"));

        mhsi_status = TEST_SUITE_API_GetEventByTime( );

        /* No more need */
        OSSemDestory( gsemSegmentUpdateCompleted );

        gsemSegmentUpdateCompleted = NULL;
    }
    else
    {
        mhsi_status = TEST_SUITE_API_GetEventByTime( );
    }

    return ( mhsi_status );
}

/*-----------------------------------------------------------------------------
 * TEST_SUITE_API_SwitchLanguageToEnglish
 * Starting the collection.
 * Specific to Test Suit2 and TestCase 1
 *-----------------------------------------------------------------------------
*/
MHSI_API_STATUS TEST_SUITE_API_SwitchLanguageToEnglish( void )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    uint8_t err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_SwitchLanguageToEnglish"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_Start ( "eng", 2 );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* Create semapore to ensure the segment updation start */
    if ( NULL == gsemStartAquisition )
    {
        gsemStartAquisition = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemStartAquisition, NULL);

    /* Wait upto get respose from SecheduleAquisition listener */

    OSSemPend( gsemStartAquisition, 0x00, &err);

    mhsi_status = TEST_SUITE_API_GetEventByTime ( );

/* No more require this semaphore */

    OSSemDestory( gsemStartAquisition );

    gsemStartAquisition = NULL;

    return ( mhsi_status );
}

/*-----------------------------------------------------------------------------
 * TEST_SUITE_API_SwitchLanguage
 * Starting the collection.
 *-----------------------------------------------------------------------------
*/
MHSI_API_STATUS TEST_SUITE_API_SwitchLanguage( unsigned char *Langcode )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_SwitchLanguage"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_Stop ( );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    if ( NULL == Event_Language_Change )
    {
        Event_Language_Change = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(Event_Language_Change, NULL);

    OSSemPend ( Event_Language_Change, 0x00, &err );

    /* Aquire new schedule */
    gScheduleFlag = 0x00;
    gScheduleCompleted = 0x00;

    mhsi_status = MHSI_API_Start ( Langcode, 2 );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

/* No more need */
    OSSemDestory ( Event_Language_Change );

    Event_Language_Change = NULL;

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------
 * TEST_SUITE_API_StateChangedToStop
 * Signal to start the MHSI
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_StateChangedToStop( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_StateChangedToStop"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Ensure the sem */
    TEST_ASSERT_NOT_EQUAL(Event_Language_Change, NULL);

    OSSemPost( Event_Language_Change );
}

/*------------------------------------------------------------------------------
 * TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate
 * Applicable for Siute3
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate(
                                            unsigned char *LangCode )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN((
                        "TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Switched the language to english first */

    mhsi_status = TEST_SUITE_API_SwitchLanguage( "eng" );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    if ( NULL == gsemStartAquisition )
    {
        gsemStartAquisition = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemStartAquisition, NULL);

    /* Wait here to get segment update signal */

    OSSemPend( gsemStartAquisition, 0x00, &err);

    OSSemDestory( gsemStartAquisition );

    gsemStartAquisition = NULL;

    /* Start collection imm */
    mhsi_status = TEST_SUITE_API_SwitchLanguage( "hin" );

    /* Wait to schedule complete */

    if ( NULL == gsemSegmentUpdateCompleted )
    {
        gsemSegmentUpdateCompleted = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemSegmentUpdateCompleted, NULL);

    /* Wait here to get schedule complete signal */

    OSSemPend( gsemSegmentUpdateCompleted, 0x00, &err);

    OSSemDestory( gsemSegmentUpdateCompleted );

    gsemSegmentUpdateCompleted = NULL;

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------
 * TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate
 * Applicable for Siute3
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_ChangeLanguageFromSuitLangSwitch(
                                                    unsigned char *LangCode )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN((
                    "TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate"));

    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = TEST_SUITE_API_SwitchLanguage( LangCode );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    if ( NULL == gsemSegmentUpdateCompleted )
    {
        gsemSegmentUpdateCompleted = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemSegmentUpdateCompleted, NULL);

    /* Wait here to get schedule complete signal */

    OSSemPend( gsemSegmentUpdateCompleted, 0x00, &err);

    OSSemDestory( gsemSegmentUpdateCompleted );

    gsemSegmentUpdateCompleted = NULL;

    mhsi_status = TEST_SUITE_API_GetEventByTime();

    return ( mhsi_status );
}


/*------------------------------------------------------------------------------
 * TEST_SUITE_API_PrintScheduleInfo
 * Print Scheduled EventInformation
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_PrintScheduleInfo( void )
{
    MHSI_API_EVENT_INPUT_DATE_TIME  stEvntInput ={ 0 };
    MHSI_API_EVENT_INPUT_CRITERIA   input_criteria ={ 0 };

    MHSI_API_EVENT_INFO             event_info[ 10 ] = { 0 };
    MHSI_API_EVENT_OUTPUT           output_event = { 0 };

    MHSI_API_STATUS mhsi_status;
    uint8_t ui8SegmentNo, acFileName[30], index;

    static uint8_t ui8FileIndex;
    FILE *fp;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_PrintScheduleInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ui8SegmentNo = gScheduleFlag;

    sprintf(acFileName,"ScheduleInfo_%0d.txt", ui8FileIndex );
    ui8FileIndex++;

    fp = fopen(acFileName,"w");

    while(  ui8SegmentNo )
    {
        /* Check First segment */
        if ( TEST_SUITE_API_SEGMENT_0_UPDATED & ui8SegmentNo )
        {
            MHSI_CUNIT_LOG_INFO(("\nExtract Segment 0 Event"));
            TEST_SUITE_API_ROUTE_TO_FILE((fp,"\nExtract Segment 0 Event"));
            /* Reterived First day segment events */
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_0_UPDATED) & ui8SegmentNo;

            stEvntInput .start_date_time = TEST_SUITE_API_SEGMENT0_START;

            stEvntInput .service_ref .network_id = ServiceArray[10].network_id;
            stEvntInput .service_ref .service_id = ServiceArray[10].service_id;
            stEvntInput .service_ref .ts_id = ServiceArray[10].ts_id;
        }
        else if(TEST_SUITE_API_SEGMENT_1_UPDATED & ui8SegmentNo )
        {
            MHSI_CUNIT_LOG_INFO(("\nExtract Segment 1 Event"));
            TEST_SUITE_API_ROUTE_TO_FILE((fp,"\nExtract Segment 1 Event"));
            /* Reterived Second day segment events */
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_1_UPDATED) & ui8SegmentNo;

            stEvntInput .start_date_time = TEST_SUITE_API_SEGMENT1_START;

            stEvntInput .service_ref .network_id = ServiceArray[0].network_id;
            stEvntInput .service_ref .service_id = ServiceArray[0].service_id;
            stEvntInput .service_ref .ts_id = ServiceArray[0].ts_id;
        }
        else if( TEST_SUITE_API_SEGMENT_2_UPDATED & ui8SegmentNo )
        {
            MHSI_CUNIT_LOG_INFO(("\nExtract Segment 2 Event"));
            TEST_SUITE_API_ROUTE_TO_FILE((fp,"\nExtract Segment 2 Event"));

            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_2_UPDATED) & ui8SegmentNo;
            /* Reterived Third day segment events */
            stEvntInput .start_date_time = TEST_SUITE_API_SEGMENT2_START;

            stEvntInput .service_ref .network_id = ServiceArray[6].network_id;
            stEvntInput .service_ref .service_id = ServiceArray[6].service_id;
            stEvntInput .service_ref .ts_id = ServiceArray[6].ts_id;
        }
        else if( TEST_SUITE_API_SEGMENT_3_UPDATED & ui8SegmentNo )
        {
            MHSI_CUNIT_LOG_INFO(("\nExtract Segment 3 Event"));
            TEST_SUITE_API_ROUTE_TO_FILE((fp,"\nExtract Segment 3 Event"));

            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_3_UPDATED) & ui8SegmentNo;
            /* Reterived Third day segment events */
            stEvntInput .start_date_time = TEST_SUITE_API_SEGMENT3_START;

            stEvntInput .service_ref .network_id = ServiceArray[6].network_id;
            stEvntInput .service_ref .service_id = ServiceArray[6].service_id;
            stEvntInput .service_ref .ts_id = ServiceArray[6].ts_id;
        }
        else
        {
            break;
        }
        stEvntInput .num_of_events  = 10;

        input_criteria .criteria .event_date_time = &stEvntInput;
        input_criteria .request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;

        output_event .elem .event_info = &event_info[0];

        mhsi_status = MHSI_API_GetEventInformation (
                            &input_criteria,
                            &output_event );

        if ( MHSI_API_STATUS_OK == mhsi_status )
        {
            for ( index = 0; index < output_event .num_of_results; index++ )
            {
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nStartTime : %u",event_info[index] .start_date_time));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nDuration : %u ",event_info[index] .duration));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nEntID : %u",event_info[index] .event_id));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nCNipple : %u",event_info[index] .content_nibbles));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nUNible : %u",event_info[index] .user_nibbles));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nRating : %u",event_info[index] .event_rating));
                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nDesc : %s",event_info[index] .event_description));

                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nDesc Len : %u",
                        event_info[index] .event_description_length));

                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nEvntName :%s",event_info[index] .event_name));

                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                        "\nEvntNameLen :%u",
                        event_info[index] .event_name_length));
            }
        }

        MHSI_CUNIT_LOG_INFO((
                        "\nExtractEvntInfo, mhsi_status:[0x%x]", mhsi_status));
    }

    if ( NULL != fp )
    {
        fclose( fp );
    }

    return ( mhsi_status );
}

#define TEST_SUITE_MAX_EVENT_RESULTS_REQD_BY_TIME   ( 400 )
#define TEST_SUITE_MAX_IN_PARAM_BAGS                ( 5 )

/*------------------------------------------------------------------------------
 * TEST_SUITE_API_GetEventByTime
 * Get the Event Infromation and route information to file.
 *------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_GetEventByTime( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EXT input_event;
    MHSI_API_OUTPUT_EVENT_EXT output_event;
    MHSI_API_IN_PARAM in_param_bag[TEST_SUITE_MAX_IN_PARAM_BAGS];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT service_ref;
    uint32_t memory_chunk_value = 0,
            ui32BagCount,
            ui32ServRef,
            start_time,
            end_time;

    uint8_t ui8SegmentNo;

    unsigned char* filename ="DEFAULT";

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_GetEventByTime"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ui8SegmentNo = gScheduleFlag;

    while ( ui8SegmentNo )
    {
        ui32BagCount = 0;

        if ( TEST_SUITE_API_SEGMENT_0_UPDATED & ui8SegmentNo )
        {
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_0_UPDATED) & ui8SegmentNo;
            start_time = TEST_SUITE_API_SEGMENT0_START;
            end_time = TEST_SUITE_API_SEGMENT0_END;
            filename = "SEGMENT0";
        }
        else if ( TEST_SUITE_API_SEGMENT_1_UPDATED & ui8SegmentNo )
        {
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_1_UPDATED) & ui8SegmentNo;
            start_time = TEST_SUITE_API_SEGMENT1_START;
            end_time = TEST_SUITE_API_SEGMENT1_END;
            filename = "SEGMENT1";
        }
        else if ( TEST_SUITE_API_SEGMENT_2_UPDATED & ui8SegmentNo )
        {
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_2_UPDATED) & ui8SegmentNo;
            start_time = TEST_SUITE_API_SEGMENT2_START;
            end_time = TEST_SUITE_API_SEGMENT2_END;
            filename = "SEGMENT2";
        }
        else if ( TEST_SUITE_API_SEGMENT_3_UPDATED & ui8SegmentNo )
        {
            ui8SegmentNo = (~TEST_SUITE_API_SEGMENT_3_UPDATED) & ui8SegmentNo;
            start_time = TEST_SUITE_API_SEGMENT3_START;
            end_time = TEST_SUITE_API_SEGMENT3_END;
            filename = "SEGMENT3";
        }
        else
        {
            break;
        }

        in_param_bag[ui32BagCount].param_type   =
                    MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME;
        in_param_bag[ui32BagCount].element.int_value    = start_time;
        ui32BagCount++;

        in_param_bag[ui32BagCount].param_type   =
                    MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME;
        in_param_bag[ui32BagCount].element.int_value    = end_time;
        ui32BagCount++;

        in_param_bag[ui32BagCount].param_type   =
                    MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID;
        in_param_bag[ui32BagCount].element.int_value    = 356; /* Currency ID */
        ui32BagCount++;

        ui32ServRef = sizeof(ServiceArray)/sizeof(ServiceArray[0]);

        service_ref.service_reference   = &ServiceArray[0];
        service_ref.num_of_service_refs = ui32ServRef;

        in_param_bag[ui32BagCount].param_type =
                    MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST;

        in_param_bag[ui32BagCount].element.aggr_data.pdata = &service_ref;
        in_param_bag[ui32BagCount].element.aggr_data.data_len =
                    sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT);

        ui32BagCount++;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = ui32BagCount;

        input_event.num_of_results = TEST_SUITE_MAX_EVENT_RESULTS_REQD_BY_TIME;

        input_event.request_fields  =
                            MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT;

        input_event.request_fields |=
                            MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT;

        status = MHSI_API_ComputeSingleEventResult(input_event.request_fields,
                                            input_event.in_param_bag,
                                            input_event.num_of_params,
                                            &memory_chunk_value);

        /* For all service events */
        memory_chunk_value *=
                (service_ref.num_of_service_refs * input_event.num_of_results);

        /* Memory for services */
        memory_chunk_value +=
            (sizeof(MHSI_API_EVENT_INFO_EX) * service_ref.num_of_service_refs);

        input_event.memory_chunk =
            (uint8_t *)MHSI_CUNIT_MemMalloc( memory_chunk_value );

        input_event.memory_size = memory_chunk_value;

        TEST_ASSERT_NOT_EQUAL(input_event.memory_chunk, NULL);

        status = MHSI_API_GetEventInfoBasedOnReqFields(
                                    &input_event,
                                    &output_event);

        if ( status != MHSI_API_STATUS_OK )
        {
            MHSI_CUNIT_LOG_INFO ((
                "\n{FAILED}Extended Event Information:0x%x",status ));
        }
        else
        {
            TEST_SUITE_API_PrintScheduleExtInfo(
                                            &input_event,
                                            &output_event,
                                            filename );
        }

        if ( NULL != input_event.memory_chunk )
        {
            MHSI_CUNIT_MemFree(input_event.memory_chunk);
        }
    }

    return status;
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_UpdateNewDBFiles
 * Extract EventInformation
 * Specific to Test Suit4 and TestCase 1
 *------------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_UpdateNewDBFiles( void )
{
    MHSI_API_STATUS mhsi_status;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_UpdateNewDBFiles"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = TEST_SUITE_API_SwitchLanguage("eng");

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    if ( NULL == gsemStartAquisition )
    {
        gsemStartAquisition = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemStartAquisition, NULL);

    /* Wait here to get segment update signal */

    OSSemPend( gsemStartAquisition, 0x00, &err);

    OSSemDestory( gsemStartAquisition );

    gsemStartAquisition = NULL;

#ifndef LIVE_DB_FILE
    TEST_SUITE_API_SetTime( 1369008000 );
    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
            ".//test//src//db_files//monitoring_db//appcontainer_v0p01.txt" );
#else
    TEST_SUITE_API_SetTime( 1396569600 );
    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
            ".//test//src//db_files//live_db//dbs_monitor//appcontainer.txt" );
#endif
    /* Again wait here to get new version event DB file. */
    if ( NULL == gsemSegment_0 )
    {
        gsemSegment_0 = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemSegment_0, NULL);

    /* Wait here to get segment update signal */

    OSSemPend( gsemSegment_0, 0x00, &err);

    OSSemDestory( gsemSegment_0 );

    gsemSegment_0 = NULL;

    TEST_SUITE_API_GetEventByTime( );

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_UpdateNewDBOnceAquisitionDone
 * Update new event dbfiles
 * Specific to Test Suit4 and TestCase 2
 *------------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_UpdateNewDBOnceAquisitionDone( void )
{
    MHSI_API_STATUS mhsi_status;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_UpdateNewDBOnceAquisitionDone"));
    MHSI_CUNIT_LOG_FN_ENTRY();

#ifndef LIVE_DB_FILE
    TEST_SUITE_API_SetTime (1369008000);
    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
                ".//test//src//db_files//appcontainer.txt" );
#else
    TEST_SUITE_API_SetTime (1396569600);

    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
                ".//test//src//db_files//live_db//dbs//appcontainer.txt" );
#endif
    /* Again wait here to get new version event DB file. */
    if ( NULL == gsemSegment_0 )
    {
        gsemSegment_0 = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemSegment_0, NULL);

    /* Wait here to get segment update signal */

    OSSemPend( gsemSegment_0, 0x00, &err);

    OSSemDestory( gsemSegment_0 );

    gsemSegment_0 = NULL;

    mhsi_status = TEST_SUITE_API_GetEventByTime( );

    return ( mhsi_status );
}

MHSI_API_STATUS TEST_SUITE_API_PrintScheduleExtInfo(
            MHSI_API_INPUT_EVENT_EXT *ext_evn_input,
            MHSI_API_OUTPUT_EVENT_EXT *ext_evn_output,
            unsigned char* filename )
{
    FILE *fp;
    MHSI_API_EVENT_INFO_EX *event_info;
    MHSI_API_OUT_PARAM  *result_param_bag;
    MHSI_API_EVENT_RESULT_EXT *event_result_info;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    uint8_t acFileName[30];
    uint32_t    ui32ExtInfoCount,ui32EventResult,ui32paramcount,ui32Count;
    uint32_t    start_date_time;

    static uint8_t ui8FileIndex;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_PrintScheduleExtInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    sprintf(acFileName,"%s_%0d.txt", filename, ui8FileIndex );
    ui8FileIndex++;

    fp = fopen(acFileName,"w");

    do
    {
        if (( NULL == ext_evn_output ) || ( NULL == ext_evn_input ) ||
            ( NULL == ext_evn_output ->event_info ) )
        {
            MHSI_CUNIT_LOG_INFO(("\nInvalid Param"));

            break;
        }

        event_info = ext_evn_output ->event_info;

        /* Service list count loop */
        for ( ui32ExtInfoCount = 0;
                ui32ExtInfoCount < ext_evn_output ->num_of_results;
                ui32ExtInfoCount++ )
        {
            event_result_info = event_info ->event_results;
            start_date_time = 0;
            /* Event result count loop */
            for( ui32EventResult = 0;
                    ui32EventResult <event_info->num_events;
                    ui32EventResult++ )
            {
                result_param_bag = event_result_info ->result_param_bag;

                if( NULL != result_param_bag )
                {
                    /* Param list count loop */
                    for( ui32paramcount = 0;
                        ui32paramcount <event_result_info->num_of_result_params;
                        ui32paramcount++ )
                    {
                        if(result_param_bag->validity ==
                                MHSI_API_PARAM_VALIDITY_VALID)
                        {
                            if (
                                MHSI_API_RESULT_PARAM_TYPE_EXT_EVENT_BASIC_INFO == \
                                            result_param_bag ->result_params )
                            {
                                MHSI_API_EVENT_INFO *event_info;

                                event_info =
                                    result_param_bag->element.aggr_data.pdata;

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nservice_id:%u ts_id:%u network_id:%u",
                                        event_info->sref.service_id,
                                        event_info->sref.ts_id,
                                        event_info->sref.network_id));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nStartTime : %u",
                                        event_info->start_date_time));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nDuration : %u ",
                                        event_info->duration));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nEntID : %u",
                                        event_info->event_id));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nCNipple : %u",
                                        event_info->content_nibbles));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nUNible : %u",
                                        event_info->user_nibbles));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nRating : %u",
                                        event_info->event_rating));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nDesc : %s",
                                        event_info->event_description));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nDesc Len : %u",
                                        event_info->event_description_length));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nEvntName :%s",
                                        event_info->event_name));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nEvntNameLen :%u",
                                        event_info->event_name_length));

                                if ( !start_date_time )
                                {
                                    start_date_time =
                                        event_info->start_date_time;
                                }
                                if ( start_date_time >
                                        event_info->start_date_time )
                                {
                                    TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                                    "\nMatched"));
                                    start_date_time = \
                                        event_info->start_date_time;
                                }
                            }
                            else if (
                                MHSI_API_RESULT_PARAM_TYPE_EXT_PURCHASE_INFO == \
                                    result_param_bag ->result_params )
                            {
                                MHSI_API_PURCHASE_INFO  *purchase_info;

                                purchase_info =
                                    result_param_bag->element.aggr_data.pdata;

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                            "\nCurr Code = %c%c%c",
                                            purchase_info->currency_code[0],
                                            purchase_info->currency_code[1],
                                            purchase_info->currency_code[2]));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                                "\nType = %d: 0-oppv 1-ippv",
                                                purchase_info->purchase_model));

                                TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                                "\nPrice = %d",
                                                purchase_info->price));
                            }
                        }
                        result_param_bag++;
                    }
                }
                else
                {
                    TEST_SUITE_API_ROUTE_TO_FILE((fp, "\nInvalid param bag" ));
                }
                /* Get the next result info */
                event_result_info++;
            }

            event_info++;
        }

        mhsi_status = MHSI_API_STATUS_OK;

    }while(false);

    if ( NULL != fp )
    {
        fclose( fp );
    }

    return ( mhsi_status );
}

/*-----------------------------------------------------------------------------
 * TEST_SUITE_API_ExtractAllSegmentEventBySingleRequest
 * Get the Event Infromation and route information to file.
 *-----------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_ExtractAllSegmentEventBySingleRequest( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EXT input_event;
    MHSI_API_OUTPUT_EVENT_EXT output_event;
    MHSI_API_SERVICE_REF service_reference[ 10 ] = {0};
    MHSI_API_IN_PARAM in_param_bag[TEST_SUITE_MAX_IN_PARAM_BAGS];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT service_ref;
    uint32_t memory_chunk_value = 0,
            ui32BagCount,
            ui32ServRef,
            start_time,
            end_time;

    MHSI_CUNIT_LOG_DECLARE_FN((
        "TEST_SUITE_API_ExtractAllSegmentEventBySingleRequest"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ui32BagCount = 0;

    start_time = TEST_SUITE_API_SEGMENT0_START;
    end_time = TEST_SUITE_API_SEGMENT3_END;

    in_param_bag[ui32BagCount].param_type   = \
                    MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME;

    in_param_bag[ui32BagCount].element.int_value    = start_time;
    ui32BagCount++;

    in_param_bag[ui32BagCount].param_type   = \
                    MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME;

    in_param_bag[ui32BagCount].element.int_value    = end_time;
    ui32BagCount++;

    in_param_bag[ui32BagCount].param_type   = \
                    MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID;

    in_param_bag[ui32BagCount].element.int_value    = 356; /* Currency ID */
    ui32BagCount++;

    ui32ServRef = sizeof(ServiceArray)/sizeof(ServiceArray[0]);

    service_ref.service_reference   = &ServiceArray[0];
    service_ref.num_of_service_refs = ui32ServRef;

    in_param_bag[ui32BagCount].param_type = \
                    MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST;

    in_param_bag[ui32BagCount].element.aggr_data.pdata = &service_ref;
    in_param_bag[ui32BagCount].element.aggr_data.data_len = \
                    sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT);

    ui32BagCount++;

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = ui32BagCount;

    input_event.num_of_results = TEST_SUITE_MAX_EVENT_RESULTS_REQD_BY_TIME;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT;

    status = MHSI_API_ComputeSingleEventResult(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    /* For all service events */
    memory_chunk_value *= (service_ref.num_of_service_refs *
                                        input_event.num_of_results);

    /* Memory for services */
    memory_chunk_value += (sizeof(MHSI_API_EVENT_INFO_EX) *
                                        service_ref.num_of_service_refs);

    input_event.memory_chunk =
                (uint8_t *)MHSI_CUNIT_MemMalloc( memory_chunk_value );

    input_event.memory_size = memory_chunk_value;

    TEST_ASSERT_NOT_EQUAL(input_event.memory_chunk, NULL);

    status = MHSI_API_GetEventInfoBasedOnReqFields(&input_event, &output_event);

    if ( status != MHSI_API_STATUS_OK )
    {
        MHSI_CUNIT_LOG_INFO ((
                "\n{FAILED}Extended Event Information:0x%x",status ));
    }
    else
    {
        TEST_SUITE_API_PrintScheduleExtInfo(&input_event, &output_event,"SMIT");
    }

    if ( NULL != input_event.memory_chunk )
    {
        MHSI_CUNIT_MemFree(input_event.memory_chunk);
    }

    return status;
}

MHSI_API_STATUS SMiT_API_PrintScheduleExtInfo(
                        MHSI_API_INPUT_EVENT_EXT *ext_evn_input,
                        MHSI_API_OUTPUT_EVENT_EXT *pOutput_events )
{
    FILE *fp;
    unsigned long svc_count, event_count, param_count;
    unsigned long max_event_count;
    MHSI_API_EVENT_INFO_EX* svc_results;
    MHSI_API_EVENT_RESULT_EXT *event_results;
    MHSI_API_OUT_PARAM *output_param = NULL;
    uint8_t acFileName[30];
    static uint8_t ui8FileIndex;

    svc_count = 0;

    MHSI_CUNIT_LOG_DECLARE_FN(("SMiT_API_PrintScheduleExtInfo"));

    sprintf(acFileName,
            "ScheduleExtInfo_%0d_%0d.txt", ui8FileIndex, ui8FileIndex );
    ui8FileIndex++;

    fp = fopen(acFileName,"w");

    while(svc_count < pOutput_events->num_of_results)
    {
        svc_results = &(pOutput_events->event_info[svc_count]);
        max_event_count = svc_results->num_events;
        event_count = 0;

        while(event_count < max_event_count)
        {
            MHSI_API_EVENT_INFO* event_info = NULL;

            event_results = &(svc_results->event_results[event_count]);

            param_count = 0;

            while(param_count < event_results->num_of_result_params)
            {
                output_param = &(event_results->result_param_bag[param_count]);

                if(output_param->validity == MHSI_API_PARAM_VALIDITY_VALID)
                {
                    if(output_param->result_params == \
                            MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT)
                    {
                        event_info = \
                        (MHSI_API_EVENT_INFO*)output_param->element
                                        .aggr_data.pdata;

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nservice_id:%u ts_id:%u network_id:%u",
                                event_info->sref.service_id,
                                event_info->sref.ts_id,
                                event_info->sref.network_id));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nStartTime : %u",
                                event_info->start_date_time));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nDuration : %u ",event_info->duration));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nEntID : %u",event_info->event_id));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nCNipple : %u",event_info->content_nibbles));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nUNible : %u",event_info->user_nibbles));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nRating : %u",event_info->event_rating));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nDesc : %s",event_info->event_description));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nDesc Len : %u",
                                event_info->event_description_length));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nEvntName :%s",
                                event_info->event_name));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                "\nEvntNameLen :%u",
                                event_info->event_name_length));
                    }
                    else if ( MHSI_API_RESULT_PARAM_TYPE_EXT_PURCHASE_INFO == \
                                                   output_param ->result_params )
                    {
                        MHSI_API_PURCHASE_INFO  *purchase_info;

                        purchase_info = output_param->element.aggr_data.pdata;

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nCurr Code = %c%c%c",
                                        purchase_info->currency_code[0],
                                        purchase_info->currency_code[1],
                                        purchase_info->currency_code[2]));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nType = %d: 0-oppv 1-ippv",
                                        purchase_info->purchase_model));

                        TEST_SUITE_API_ROUTE_TO_FILE((fp,
                                        "\nPrice = %d",
                                        purchase_info->price));
                    }
                }
                param_count++;
            }
            event_count++;
        }
        svc_count++;
    }

    fclose(fp);

    return( MHSI_API_STATUS_OK );
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_UpdateNewSchedule
 *------------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_UpdateNewSchedule( void )
{
    MHSI_API_STATUS mhsi_status;
    uint8_t * err;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_SUITE_API_UpdateNewSchedule"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = TEST_SUITE_API_SwitchLanguage("hin");

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    if ( NULL == gsemStartAquisition )
    {
        gsemStartAquisition = OSSemCreate( 0 );
    }

    TEST_ASSERT_NOT_EQUAL(gsemStartAquisition, NULL);

    /* Wait here to get segment update signal */

    ui8is_stop_section_filter = true;

    OSSemPend( gsemStartAquisition, 0x00, &err);

    OSSemDestory( gsemStartAquisition );

    gsemStartAquisition = NULL;

#ifndef LIVE_DB_FILE
    #This is applicable for live db.
#else
    TEST_SUITE_API_SetTime ( 1396656000 );
    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
        ".//test//src//db_files//live_db//dbs_full_update//appcontainer.txt" );
#endif

    ui8is_stop_section_filter = false;

    MHC_MOCK_SECTION_SetSectionFilterStat( ui8is_stop_section_filter );

    mhsi_status = TEST_SUITE_API_ExtractEventInfo( );

    return ( mhsi_status );
}

/*------------------------------------------------------------------------------------
 * TEST_SUITE_API_UpdateNewScheduleOnceAquisitionDone
 * Update new event dbfiles
 * Specific to Test Suit5 and TestCase 2
 *------------------------------------------------------------------------------------
*/

MHSI_API_STATUS TEST_SUITE_API_UpdateNewScheduleOnceAquisitionDone( void )
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN((
                "TEST_SUITE_API_UpdateNewScheduleOnceAquisitionDone"));

    MHSI_CUNIT_LOG_FN_ENTRY();

#ifndef LIVE_DB_FILE
    TEST_SUITE_API_SetTime (1369008000);
    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
                ".//test//src//db_files//appcontainer.txt" );
#else
    TEST_SUITE_API_SetTime (1396569600);

    mhsi_status = MHC_MOCK_SECTION_AddNewApplicationContainer(
                ".//test//src//db_files//live_db//dbs//appcontainer.txt" );
#endif

    /* Full update. so we will get update complete notification */

    gScheduleFlag = 0x00;

    gScheduleCompleted = FALSE;

    mhsi_status = TEST_SUITE_API_ExtractEventInfo( );

    return ( mhsi_status );
}

static MHSI_API_STATUS TEST_SUITE_API_SetTime( ULONG ui32Time )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;

    if ( 1369008000 == ui32Time )
    {
        SEGMENT0_START  = 1369008000;
        SEGMENT0_END    = 1369094399;

        SEGMENT1_START  = 1369094400;
        SEGMENT1_END    = 1369180799;

        SEGMENT2_START  = 1369180800;
        SEGMENT2_END    = 1369267199;

        SEGMENT3_START  = 1369267200;
        SEGMENT3_END    = 1369353599;
        gcurrentRTC     = ui32Time;
    }
    else if ( 1396569600 == ui32Time )
    {
        SEGMENT0_START  = 1396569600;
        SEGMENT0_END    = 1396655999;

        SEGMENT1_START  = 1396656000;
        SEGMENT1_END    = 1396742399;

        SEGMENT2_START  = 1396742400;
        SEGMENT2_END    = 1396828799;

        SEGMENT3_START  = 1396828800;
        SEGMENT3_END    = 1396915199;
        gcurrentRTC     = ui32Time;
    }
    else if ( 1396656000 == ui32Time )
    {
        SEGMENT0_START  = 1396656000;
        SEGMENT0_END    = 1396742399;

        SEGMENT1_START  = 1396742400;
        SEGMENT1_END    = 1396828799;

        SEGMENT2_START  = 1396828800;
        SEGMENT2_END    = 1396915199;

        SEGMENT3_START  = 1396915200;
        SEGMENT3_END    = 1397001599;

        gcurrentRTC     = ui32Time;
    }
    else
    {
       mhsi_status = MHSI_API_STATUS_NOT_OK;
    }

    return ( mhsi_status );
}
