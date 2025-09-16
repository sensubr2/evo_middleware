/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_dynamic_tests ms_dynamic_tests
 * @{
 */

/**
 * 
 * @file   ms_dynamic_tests.c
 * @author Elad Dinur
 * @date   May 2011
 * 
 * @brief  CUnit dynamic tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <unistd.h>
#include <stdlib.h>

/* project include files */						    
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"

/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/

#define MAIN_ASSET_XCONNECTION (1000)
#define AD_XCONNECTION (2)

#define SPLICE_MAX_WAIT_SEC (30)
#define SPLICE_SLEEP_TIME (5)
#define MAX_TEST_VERIFICATION (100)

typedef struct _LAST_EDGE_OF_CONTENT_MESSAGE
{
    XBOOL              edge_reached ;
    MS_TEST_SESSION    test_session; 
    XBOOL              isEof ; 
} LAST_EDGE_OF_CONTENT_MESSAGE; 

typedef struct _SPLICE_EVENT
{
    XCONNECTION                  main_asset_xcon;
    MS_TEST_STATUS               status;
    XLONG                        speed;
    MS_TEST_SPLICE_EVENT         event_type;
    unsigned int                 cur_displayed_playlist_entry_id;
    XCONNECTION                  cur_media_connection;
    XI64                         position_in_cur_entry;
    unsigned int                 prev_displayed_playlist_entry_id;
    XCONNECTION                  prev_media_connection;
    XI64                         position_in_prev_entry;
    unsigned int                 to_playlist_entry_id_too_late;
    unsigned int                 from_playlist_entry_id_too_late; 
} SPLICE_EVENT ; 

typedef struct _TEST_VERIFICATION
{
    XBOOL                        should_verify_splice_event; 
    MS_TEST_SPLICE_EVENT         event_type;
    XBOOL                        should_verify_speed; 
    XLONG                        speed;
} TEST_VERIFICATION; 

/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void SplicingCallback(XCONNECTION main_asset_xcon,
		      MS_TEST_STATUS               status,
		      XLONG                        speed,
		      MS_TEST_SPLICE_EVENT         event_type,
		      unsigned int                 cur_displayed_playlist_entry_id,
		      XCONNECTION                  cur_media_connection,
		      XI64                         position_in_cur_entry,
		      unsigned int                 prev_displayed_playlist_entry_id,
		      XCONNECTION                  prev_media_connection,
		      XI64                         position_in_prev_entry,
		      unsigned int                 to_playlist_entry_id_too_late,
		      unsigned int                 from_playlist_entry_id_too_late); 


void ms_live_to_ad_substitution(void);
void ms_live_to_ad_to_live_substitution(void); 
void ms_play_to_ad_to_play_substitution(void); 
void ms_playback_substitution_set_position(void); 
void ms_subst_setup(void);
void EdgeOfContentListener(MS_TEST_SESSION  test_session, XBOOL isEof); 
void VerifyCurrentSpliceEvent(SPLICE_EVENT cur_splice_event, int s_splice_event_count); 
void SetTestVerificationSpliceEvent(int index,MS_TEST_SPLICE_EVENT event_to_verify); 
void WaitForEvent(int stage, int timeout); 

/*****************************************************************************\
\Variables
\*****************************************************************************/

static LAST_EDGE_OF_CONTENT_MESSAGE s_last_edge_of_content ; 

static int s_splice_count = 0; 

static int s_splice_event_count = 0 ; 
static SPLICE_EVENT s_last_splice_event; 

static int               s_perform_verification = 0 ; 
static TEST_VERIFICATION s_test_verification[MAX_TEST_VERIFICATION]; 

/*****************************************************************************\
\Private Functions
\*****************************************************************************/

void SetTestVerificationSpliceEvent(int i,MS_TEST_SPLICE_EVENT event_to_verify)
{
    s_test_verification[i].should_verify_splice_event = XTRUE ; 
    s_test_verification[i].event_type = event_to_verify ; 
}

void EdgeOfContentListener(MS_TEST_SESSION  test_session, XBOOL isEof)
{
    s_last_edge_of_content.edge_reached = XTRUE ; 
    s_last_edge_of_content.test_session = test_session ;
    s_last_edge_of_content.isEof = isEof ; 
}

void VerifyCurrentSpliceEvent(SPLICE_EVENT cur_splice_event, int cur_s_splice_event_count)
{
    if (XTRUE == s_test_verification[cur_s_splice_event_count-1].should_verify_splice_event)
    {
	MS_CUNIT_ASSERT( cur_splice_event.event_type == s_test_verification[cur_s_splice_event_count-1].event_type ,
			 "ms_dynamic_tests",
			 "Event type is not as expected");
    }
    if (XTRUE == s_test_verification[cur_s_splice_event_count-1].should_verify_speed)
    {
	MS_CUNIT_ASSERT( cur_splice_event.speed == s_test_verification[cur_s_splice_event_count-1].speed ,
			 "ms_dynamic_tests",
			 "Event speed is not as expected");
    }
}

void WaitForEvent(int stage, int timeout)
{
    int inner_timeout = 0; 
    printf(" mscunit s_splice_event_count=%d, stage=%d\n", s_splice_event_count,stage); 
    while (((s_splice_event_count - 1) < stage) && (inner_timeout < timeout))
    {
	++inner_timeout; 
	sleep(1); 
    } 
}


/*****************************************************************************\
\Tests
\*****************************************************************************/
void SplicingCallback(XCONNECTION main_asset_xcon,
		      MS_TEST_STATUS               status,
		      XLONG                        speed,
		      MS_TEST_SPLICE_EVENT         event_type,
		      unsigned int                 cur_displayed_playlist_entry_id,
		      XCONNECTION                  cur_media_connection,
		      XI64                         position_in_cur_entry,
		      unsigned int                 prev_displayed_playlist_entry_id,
		      XCONNECTION                  prev_media_connection,
		      XI64                         position_in_prev_entry,
		      unsigned int                 to_playlist_entry_id_too_late,
		      unsigned int                 from_playlist_entry_id_too_late)
{
    SPLICE_EVENT cur_splice_event ; 
    if (MS_TEST_SPLICE_EVENT_SPLICE == event_type)
    {
	++s_splice_count; 
    }

    ++s_splice_event_count; 
    printf(" mscunit s_splice_event_count=%d\n", s_splice_event_count); 
    cur_splice_event.main_asset_xcon = main_asset_xcon ; 
    cur_splice_event.status = status; 
    cur_splice_event.speed = speed;
    cur_splice_event.event_type = event_type;
    cur_splice_event.cur_displayed_playlist_entry_id = cur_displayed_playlist_entry_id;
    cur_splice_event.cur_media_connection = cur_media_connection;
    cur_splice_event.position_in_cur_entry = position_in_cur_entry; 
    cur_splice_event.prev_displayed_playlist_entry_id = prev_displayed_playlist_entry_id; 
    cur_splice_event.prev_media_connection = prev_media_connection;
    cur_splice_event.position_in_prev_entry = position_in_prev_entry; 
    cur_splice_event.to_playlist_entry_id_too_late = to_playlist_entry_id_too_late ;
    cur_splice_event.from_playlist_entry_id_too_late = from_playlist_entry_id_too_late; 

    if (0 != s_perform_verification)
{
	VerifyCurrentSpliceEvent(cur_splice_event, s_splice_event_count); 
    }

    s_last_splice_event.main_asset_xcon = cur_splice_event.main_asset_xcon ; 
    s_last_splice_event.status = cur_splice_event.status; 
    s_last_splice_event.speed = cur_splice_event.speed ;
    s_last_splice_event.event_type = cur_splice_event.event_type ;
    s_last_splice_event.cur_displayed_playlist_entry_id = cur_splice_event.cur_displayed_playlist_entry_id ;
    s_last_splice_event.cur_media_connection = cur_splice_event.cur_media_connection ;
    s_last_splice_event.position_in_cur_entry = cur_splice_event.position_in_cur_entry ; 
    s_last_splice_event.prev_displayed_playlist_entry_id = cur_splice_event.prev_displayed_playlist_entry_id ; 
    s_last_splice_event.prev_media_connection = cur_splice_event.prev_media_connection ;
    s_last_splice_event.position_in_prev_entry = cur_splice_event.position_in_prev_entry ; 
    s_last_splice_event.to_playlist_entry_id_too_late = cur_splice_event.to_playlist_entry_id_too_late  ;
    s_last_splice_event.from_playlist_entry_id_too_late = cur_splice_event.from_playlist_entry_id_too_late ; 

     
}

void ms_live_to_ad_substitution(void) 
{
    MS_TEST_SESSION live_session;
    MS_TEST_SESSION record_session;

    MS_TEST_TRANSITION_POINT_DEFINITION from_transition_point; 
    MS_TEST_TRANSITION_POINT_DEFINITION to_transition_point; 
    int timeout = 0;
    MS_TEST_RegisterSpliceEventCallback(SplicingCallback);

    from_transition_point.is_pts_valid = XTRUE; 
    XI64SetLong(&from_transition_point.pts,0,100); 
    from_transition_point.is_pos_time_valid = XFALSE; 
    from_transition_point.is_packet_number_valid = XFALSE ; 

    to_transition_point.is_packet_number_valid = XTRUE ; 
    XI64SetLong(&to_transition_point.packet_number,0,0); 
    to_transition_point.is_pos_time_valid = XTRUE; 
    XI64SetLong(&to_transition_point.pos_time,0,0); 
    to_transition_point.is_pts_valid = XTRUE; 
    XI64SetLong(&to_transition_point.pts,0,2000); 

    
    MS_TEST_LiveDummyBegin(&live_session); 
    
    MS_TEST_PlaybackBegin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			  (char*)"mp2c_2\\str.str",
			  1000,
			  MS_TEST_SEEK_START,
			  0,
			  &record_session);

    MS_TEST_SwitchDef(live_session,
		      live_session,
		      record_session,
		      1,
		      2,
		      from_transition_point,
		      to_transition_point,
		      from_transition_point); 
		      
    while ((s_splice_count != 1) && (timeout < SPLICE_MAX_WAIT_SEC))
    {
        sleep(SPLICE_SLEEP_TIME);
	timeout += SPLICE_SLEEP_TIME;
    }


    /* verify that we're out since splice was done, and not because of
       timeout */
    MS_CUNIT_ASSERT(s_splice_count == 1, 
		    "ms_live_to_ad_substitution",
		    "Splicing to ad wasn't done");

    s_splice_count = 0; 
    from_transition_point.is_pts_valid = XTRUE; 
    XI64SetLong(&from_transition_point.pts,0,300); 
    from_transition_point.is_packet_number_valid = XTRUE ; 
    XI64SetLong(&from_transition_point.packet_number,0,120000); 
    from_transition_point.is_pos_time_valid = XTRUE; 
    XI64SetLong(&from_transition_point.pos_time,0,10000); 
    to_transition_point.is_pts_valid = XTRUE; 
    XI64SetLong(&to_transition_point.pts,0,2000); 
    to_transition_point.is_packet_number_valid = XFALSE ; 
    to_transition_point.is_pos_time_valid = XFALSE; 
    
    MS_TEST_SwitchDef(live_session,
		      record_session,
		      live_session,
		      2,
		      3,
		      from_transition_point,
		      to_transition_point,
		      from_transition_point); 

    while ((s_splice_count != 1) && (timeout < SPLICE_MAX_WAIT_SEC))
    {
        sleep(SPLICE_SLEEP_TIME);
	timeout += SPLICE_SLEEP_TIME;
    }

    MS_CUNIT_ASSERT(s_splice_count == 1, 
		    "ms_live_to_ad_substitution",
		    "Splicing back to live wasn't done");

    MS_TEST_PlaybackEnd(record_session); 
    MS_TEST_LiveDummyEnd(live_session); 

}

void ms_live_to_ad_to_live_substitution(void) 
{
    MS_TEST_STATUS status;
    int session ; 
    
    s_perform_verification = 0 ;     

    status = MS_TEST_LiveSubstBegin(MS_TEST_CHANNEL_TYPE_LIVE_SD_FOR_SUBST, 4, 15, &session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_SubstBegin failed");
    MS_TEST_WaitForEndLiveScenario(session, 900, &status); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_SubstEnd failed");
    MS_TEST_SubstEnd(session); 
}

void ms_play_to_ad_to_play_substitution(void) 
{
    MS_TEST_STATUS status;
    int session ; 

    MS_TEST_RegisterEofNfyCb(EdgeOfContentListener); 
    s_last_edge_of_content.edge_reached = XFALSE ; 
    s_splice_count = 0; 

    status = MS_TEST_PlaybackSubstBegin("SMA", 4, 15, MS_TEST_SUBST_MODE_WINDOW, &session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstBegin failed");

    while (XFALSE == s_last_edge_of_content.edge_reached)
    {
	sleep(1) ; 
    }
    
    MS_CUNIT_ASSERT( 2 == s_splice_count,
		     "ms_dynamic_tests",
		     "Missing splice messages one ad");

    MS_CUNIT_ASSERT( s_last_edge_of_content.test_session == session,
		     "ms_dynamic_tests",
		     "Edge Of content session is not correct");

    MS_CUNIT_ASSERT( XTRUE == s_last_edge_of_content.isEof,
		     "ms_dynamic_tests",
		     "Somehow beginnig of file was received");
    
    MS_TEST_SubstEnd(session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_SubstEnd failed");

    s_last_edge_of_content.edge_reached = XFALSE ; 
    s_splice_event_count = 0 ;
    s_perform_verification = 1 ;     
    memset(s_test_verification,0,MAX_TEST_VERIFICATION*sizeof(TEST_VERIFICATION)); 

    SetTestVerificationSpliceEvent(0,MS_TEST_SPLICE_EVENT_START_DISPLAYING_ASSET); 
    SetTestVerificationSpliceEvent(1,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(2,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(3,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(4,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(5,MS_TEST_SPLICE_EVENT_STOP_DISPLAYING_ASSET); 

    status = MS_TEST_PlaybackSubstBegin("SMA", 1, 15, MS_TEST_SUBST_MODE_WINDOW, &session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstBegin failed");

    while (XFALSE == s_last_edge_of_content.edge_reached)
    {
	sleep(1) ; 
    }

    MS_CUNIT_ASSERT( s_last_edge_of_content.test_session == session,
		     "ms_dynamic_tests",
		     "Edge Of content session is not correct");

    MS_CUNIT_ASSERT( XTRUE == s_last_edge_of_content.isEof,
		     "ms_dynamic_tests",
		     "Somehow beginnig of file was received");
    
    MS_TEST_SubstEnd(session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_SubstEnd failed");
    s_perform_verification = 0 ;     
}

void ms_playback_substitution_set_position(void) 
{
    MS_TEST_STATUS status;
    int session ; 
    XLONG  high; 
    XULONG low; 

    MS_TEST_RegisterSpliceEventCallback(SplicingCallback);

    MS_TEST_RegisterEofNfyCb(EdgeOfContentListener); 
    s_last_edge_of_content.edge_reached = XFALSE ; 
    s_splice_event_count = 0 ;
    s_perform_verification = 1 ;     
    memset(s_test_verification,0,MAX_TEST_VERIFICATION*sizeof(TEST_VERIFICATION)); 

    SetTestVerificationSpliceEvent(0,MS_TEST_SPLICE_EVENT_START_DISPLAYING_ASSET); 
    SetTestVerificationSpliceEvent(1,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(2,MS_TEST_SPLICE_EVENT_SET_POSITION); 
    SetTestVerificationSpliceEvent(3,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(4,MS_TEST_SPLICE_EVENT_SET_POSITION); 
    SetTestVerificationSpliceEvent(5,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(6,MS_TEST_SPLICE_EVENT_SPLICE); 
    SetTestVerificationSpliceEvent(7,MS_TEST_SPLICE_EVENT_STOP_DISPLAYING_ASSET); 
    SetTestVerificationSpliceEvent(8,MS_TEST_SPLICE_EVENT_SET_POSITION); 
    SetTestVerificationSpliceEvent(9,MS_TEST_SPLICE_EVENT_START_DISPLAYING_ASSET); 
    SetTestVerificationSpliceEvent(10,MS_TEST_SPLICE_EVENT_STOP_DISPLAYING_ASSET); 


    status = MS_TEST_PlaybackSubstBegin("SMA", 1, 15, MS_TEST_SUBST_MODE_WINDOW, &session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstBegin failed");

    WaitForEvent(1, 61); 
        
    status = MS_TEST_PlaybackSubstSetPosition(session, 0); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstSetPosition failed");

    WaitForEvent(3, 61); 
 
    XI64GetLong(&s_last_splice_event.position_in_prev_entry,&high,&low); 
    printf(" mscunit pos to set is =%ld\n",low) ; 
    status = MS_TEST_PlaybackSubstSetPosition(session, low - 3000); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstSetPosition failed");

    WaitForEvent(6, 61); 

    printf(" mscunit pos to set is =%d\n", 125000) ; 
    status = MS_TEST_PlaybackSubstSetPosition(session, 125000); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_PlaybackSubstSetPosition failed");

    WaitForEvent(9, 61); 

    sleep(6); 

    status =  MS_TEST_SubstEnd(session); 
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_SubstEnd failed");

    s_perform_verification = 0 ;     
}


void ms_subst_setup(void)
{
    MS_TEST_STATUS status;
    int session ; 

    MS_TEST_RegisterSpliceEventCallback(SplicingCallback);
    int result;

    result=system("/setup.sh"); 
    
    status = MS_TEST_Setup_DB_for_Dynamic(&session);
    MS_CUNIT_ASSERT( MS_TEST_OK == status ,
		     "ms_dynamic_tests",
		     "MS_TEST_Setup_DB_for_Dynamic failed");
}



/** @}
    * End of group belonging
    */

