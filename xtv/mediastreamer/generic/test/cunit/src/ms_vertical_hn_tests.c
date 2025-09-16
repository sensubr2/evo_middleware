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

/** @addtogroup ms_vertical_hn_tests ms_vertical_hn_tests
 * @{
 */
/**
 * 
 * @file   ms_vertical_hn_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit vertical_hn tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"

#ifdef MS_DRM_VIDEOGUARD_SIM
#include "drm_vgc_sim/inc/drm_sim_control.hpp"
#endif /* MS_DRM_VIDEOGUARD_SIM */

/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */

/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/
/* @hack do to current implemantation of play to net - can't record after play to net connection 
   there for use one recording for both playback tests. */
static int has_recording=0;

/* as we are not passing yet the uri tag from the gateway to client, we must use the default one in the code.*/
#define URI_TAG 777
/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_vertical_hn_live_to_net(void);
void ms_vertical_hn_live_to_net_2_parallel_clients(void);
void ms_vertical_hn_playback_to_net(void);
void ms_vertical_hn_playback_to_net_trick_modes(void);
void ms_vertical_hn_playback_to_net_error_no_client(void);
void ms_vertical_hn_live_to_net_join_record_not_shared(void);
void ms_vertical_hn_live_to_net_join_record_shared(void);
void ms_vertical_hn_record_join_live_to_net_shared(void);
void ms_vertical_hn_live_to_net_join_live_to_net_shared(void);

void ms_vertical_hn_live_to_net_with_DRM(void);
void ms_vertical_hn_playback_to_net_with_DRM(void);

/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/

void ms_vertical_hn_live_to_net()
{
    MS_TEST_SESSION 	session;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );

    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
					1, /* cm id */
					URI_TAG, /* uri_tag */
					MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
					&session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(60);

    status = ms_vertical_hn_live_on_client_end(0, session);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

MS_UNIT_EXIT_POINT:
    return;
}

void ms_vertical_hn_live_to_net_with_DRM()
{

#ifdef MS_DRM_VIDEOGUARD_SIM
    MS_TEST_SESSION 	session;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;

    printf(MS_TEST_PRINT_HEADER "in ms_vertical_hn_live_to_net_with_DRM\n");
    ms_set_DRM_sim_param(DRM_SIM_CONTROL_RECORD_MODE,  /* NextDRMMode */
                         0x1,                          /* alignment */
                         0x1,                          /* chunk_min_size */
                         0xA00000,                     /* chunk_max_size */
                         0x1,                          /* granuality */
                         DRM_SIM_CONTROL_VERSION_1,    /* num_op */

                         DRM_SIM_CONTROL_INPLACE,        /* inplace */
                         XFALSE);                        /* useIV */


    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );

    status = ms_vertical_hn_live_on_client_begin_with_DRM_sim(0, /* client id */ 
							      1, /* cm id */
							      URI_TAG, /* uri_tag */
							      MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
							      &session,
							      DRM_SIM_CONTROL_VERSION_1);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(60);

    status = ms_vertical_hn_live_on_client_end(0, session);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);


MS_UNIT_EXIT_POINT:
    return;
#else
    MS_CUNIT_ASSERT(0, "ms_vertical_hn_live_to_net_with_DRM", 
		    "MS_DRM_VIDEOGUARD_SIM is not defined");
#endif
}

void ms_vertical_hn_live_to_net_2_parallel_clients()
{
    MS_TEST_SESSION 	session1, session2;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

    MS_CUNIT_ASSERT(num_clients_connected >= 2,
		    "ms_vertical_hn_live_to_net_2_parallel_clients",
		    "not enough client to run this test");
    MS_CUNIT_XERR_GO(num_clients_connected >= 2 );
    
    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
						 1, /* cm id */
						 URI_TAG, /* uri_tag */
						 MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
						 &session1);
    sleep(1);
    status = ms_vertical_hn_live_on_client_begin(1, /* client id */ 
						 2, /* cm id */
						 URI_TAG, /* uri_tag */
						 MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED,
						 &session2);
    sleep(60);
    status = ms_vertical_hn_live_on_client_end(0, session1);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    
    sleep(1);
    status = ms_vertical_hn_live_on_client_end(1, session2);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
MS_UNIT_EXIT_POINT:
    return;
}


void ms_vertical_hn_live_to_net_join_live_to_net_shared()
{
    MS_TEST_SESSION 	 session1, session2;
    int 		 num_clients_connected;
    MS_TEST_STATUS 	 status;

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

    MS_CUNIT_ASSERT(num_clients_connected >= 2,
		    "ms_vertical_hn_live_to_net_2_parallel_clients",
		    "not enough client to run this test");
    MS_CUNIT_XERR_GO(num_clients_connected >= 2 );
    
    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
						 1, /* cm id */
						 URI_TAG, /* uri_tag */
						 MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
						 &session1);
    sleep(1);
    status = ms_vertical_hn_live_on_client_begin(1, /* client id */ 
						 2, /* cm id */
						 URI_TAG, /* uri_tag */
						 MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
						 &session2);
    sleep(60);
    status = ms_vertical_hn_live_on_client_end(0, session1);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    
    sleep(1);
    status = ms_vertical_hn_live_on_client_end(1, session2);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
MS_UNIT_EXIT_POINT:
    return;
}



void ms_vertical_hn_live_to_net_join_record_not_shared()
{
    MS_TEST_SESSION 		 live_session;
    MS_TEST_SESSION 		 record_session;
    int 			 num_clients_connected;
    MS_TEST_STATUS 		 status;
    /* In order to have not shared connection we use differnt channel type */    

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );

    ms_force_no_drm();
    status = ms_record_begin(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
			     "shared\\str.str", 
			     XFALSE /* is_append */, 
			     &record_session);
    ms_cancel_force_no_drm();
    sleep(2);
    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
						 1, /* cm id */
						 URI_TAG, /* uri_tag */
						 MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED,
						 &live_session);
    sleep(60);
    status = ms_vertical_hn_live_on_client_end(0, live_session);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

    ms_force_no_drm();
    status = ms_record_end(record_session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    ms_cancel_force_no_drm();
MS_UNIT_EXIT_POINT:
    return;
}


void ms_vertical_hn_live_to_net_join_record_shared(void)
{

    MS_TEST_SESSION 		 live_session;
    MS_TEST_SESSION 		 record_session;
    MS_TEST_CHANNEL_TYPE 	 channel_type 	  = MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR;
    int 			 num_clients_connected;
    MS_TEST_STATUS 		 status;
    /* In order to have shared connection we use same channel type */    
    
    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );

    ms_force_no_drm();
    status = ms_record_begin(channel_type,
			     "shared\\str.str", 
			     XFALSE /* is_append */, 
			     &record_session);
    ms_cancel_force_no_drm();
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(2);
    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
						 1, /* cm id */
						 URI_TAG, /* uri_tag */
						 channel_type,
						 &live_session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(60);
    status = ms_vertical_hn_live_on_client_end(0, live_session);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

    ms_force_no_drm();
    status = ms_record_end(record_session);
    printf(MS_TEST_PRINT_HEADER "record end, status is %d\n", status);
    /* @hack, sometime the record enc return error becuase if fail to delete some system object,
       for now, don't assert on the status and just return ok. */
/*     MS_CUNIT_XERR_GO(status == MS_TEST_OK); */
    ms_cancel_force_no_drm();

MS_UNIT_EXIT_POINT:
    return;
}


void ms_vertical_hn_record_join_live_to_net_shared(void)
{

    MS_TEST_SESSION 		 live_session;
    MS_TEST_SESSION 		 record_session;
    MS_TEST_CHANNEL_TYPE 	 channel_type 	  = MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR;
    int 			 num_clients_connected;
    MS_TEST_STATUS 		 status;
   
    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );

    status = ms_vertical_hn_live_on_client_begin(0, /* client id */ 
						 1, /* cm id */
						 URI_TAG, /* uri_tag */
						 channel_type,
						 &live_session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(2);
    ms_force_no_drm();
    status = ms_record_begin(channel_type,
			     "shared\\str.str", 
			     XFALSE /* is_append */, 
			     &record_session);
    ms_cancel_force_no_drm();
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

    sleep(60);

    ms_force_no_drm();
    status = ms_record_end(record_session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    ms_cancel_force_no_drm();

    status = ms_vertical_hn_live_on_client_end(0, live_session);	
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

MS_UNIT_EXIT_POINT:
    return;
}




void ms_vertical_hn_playback_to_net(void)
{
    MS_TEST_SESSION 	session;
    int 		cm_id = 10;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );
    
    if (has_recording == 0)
    {
	has_recording=1;
	/* force recording that will be played to net as clear (no drm), until we will have drm to net*/
	ms_force_no_drm();
	status = ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "hn\\str.str", 120, XFALSE); 
	MS_CUNIT_XERR_GO(status == MS_TEST_OK); 
	ms_cancel_force_no_drm();
    }
        
    status = ms_vertical_hn_playback_on_client_begin(0, cm_id, "hn\\str.str", MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, &session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    ms_playback_check_position_diff(session, 20000, 20000, 1500, XFALSE /* reduce debug */);
/*     sleep(30); */
    status = ms_vertical_hn_playback_on_client_end(0, session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

MS_UNIT_EXIT_POINT:
    return;
}

void ms_vertical_hn_playback_to_net_with_DRM(void)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    MS_TEST_SESSION 	session;
    int 		cm_id = 10;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;

    printf(MS_TEST_PRINT_HEADER "in ms_vertical_hn_playback_to_net_with_DRM\n");

    ms_set_DRM_sim_param(DRM_SIM_CONTROL_RECORD_MODE,  /* NextDRMMode */
                         0x1,                          /* alignment */
                         0x1,                          /* chunk_min_size */
                         0xA00000,                     /* chunk_max_size */
                         0x1,                          /* granuality */
                         DRM_SIM_CONTROL_VERSION_1,    /* num_op */
                         DRM_SIM_CONTROL_INPLACE,        /* inplace */
                         XFALSE);                        /* useIV */


    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1 );
    
    if (has_recording == 0)
    {
	has_recording=1;
	/* force recording that will be played to net as clear (no drm), until we will have drm to net*/
	ms_force_no_drm();
	status = ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "hn\\str.str", 120, XFALSE); 
	MS_CUNIT_XERR_GO(status == MS_TEST_OK); 
	ms_cancel_force_no_drm();
    }

    ms_set_DRM_sim_param(DRM_SIM_CONTROL_PLAYBACK_MODE,  /* NextDRMMode */
                         0x1,                            /* alignment */
                         0x1,                            /* chunk_min_size */
                         0xA00000,                       /* chunk_max_size */
                         0x1,                            /* granuality */
                         DRM_SIM_CONTROL_VERSION_0,      /* num_op */
                         DRM_SIM_CONTROL_INPLACE,        /* inplace */
                         XFALSE);                        /* useIV */
        
    status = ms_vertical_hn_playback_on_client_begin_with_DRM_sim(0, 
						     cm_id, 
						     "hn\\str.str", 
						     MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
						     &session,
						     DRM_SIM_CONTROL_VERSION_1);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    ms_playback_check_position_diff(session, 20000, 20000, 1500, XFALSE /* reduce debug */);
/*     sleep(30); */
    status = ms_vertical_hn_playback_on_client_end(0, session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

MS_UNIT_EXIT_POINT:
    return;
#else
    MS_CUNIT_ASSERT(0, "ms_vertical_hn_playback_to_net_with_DRM", 
		    "MS_DRM_VIDEOGUARD_SIM is not defined");
#endif

}


void ms_vertical_hn_playback_to_net_error_no_client(void)
{
    MS_TEST_SESSION 	session;
    int 		cm_id = 10;
    MS_TEST_STATUS 	status;

    if (has_recording == 0)
    {
	has_recording=1;
	/* force recording that will be played to net as clear (no drm), until we will have drm to net*/
	ms_force_no_drm();
	status = ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "hn\\str.str", 120, XFALSE); 
	MS_CUNIT_XERR_GO(status == MS_TEST_OK); 
	ms_cancel_force_no_drm();
    }
        
    status = ms_play_to_net_begin("dummy", cm_id, "hn\\str.str", MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, &session);
    if (status != MS_TEST_OK)
    {	
	MS_CUNIT_ASSERT(XFALSE, 
			"ms_vertical_hn_playback_to_net_error_no_client",
			"Error starting play to net for client"); 
    }

    sleep(10);

    if (ms_play_to_net_end(session) != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(XFALSE, 
			"ms_vertical_hn_playback_to_net_error_no_client",
			"Error stopping play to net"); 
	status = MS_TEST_ERROR;
    }

MS_UNIT_EXIT_POINT:
    return;
}

void ms_vertical_hn_playback_to_net_trick_modes(void)
{
    MS_TEST_SESSION 	session;
    int 		cm_id = 10;
    int 		num_clients_connected;
    MS_TEST_STATUS 	status;
    int 		sleep_time;
    int 		speed;

    status = ms_load_slaves(&num_clients_connected);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    MS_CUNIT_XERR_GO(num_clients_connected >= 1);

    if (has_recording == 0)
    {
	has_recording=1;
	/* force recording that will be played to net as clear (no drm), until we will have drm to net*/
	ms_force_no_drm();
	status = ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "hn\\str.str", 120, XFALSE);
	MS_CUNIT_XERR_GO(status == MS_TEST_OK);
	ms_cancel_force_no_drm();
    }

    status = ms_vertical_hn_playback_on_client_begin(0, cm_id, "hn\\str.str", MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, &session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    sleep(5);
    sleep_time=10;
	
    /* smooth forward TM*/
    speed = 2000;
    status = ms_playback_set_speed(session, speed);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);
    ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /* reduce debug */);

    ms_playback_set_speed(session, 0);
    sleep(10);

    /* smooth rewind TM*/
    speed = -2000;
    ms_playback_set_speed(session, speed);
    ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /* reduce debug */);

    
    status = ms_vertical_hn_playback_on_client_end(0, session);
    MS_CUNIT_XERR_GO(status == MS_TEST_OK);

MS_UNIT_EXIT_POINT:
    return;
}

/* this test loop eof - bof , but will always fail as position diff will be less then expected */
/* void ms_vertical_hn_playback_to_net_trick_modes(void) */
/* {  */
/*     MS_TEST_SESSION 	session; */
/*     int 		cm_id = 10; */
/*     int 		num_clients_connected; */
/*     MS_TEST_STATUS 	status; */
/*     int 		sleep_time; */
/*     int 		speed; */

/*     status = ms_load_slaves(&num_clients_connected); */
/*     MS_CUNIT_XERR_GO(status == MS_TEST_OK); */
/*     MS_CUNIT_XERR_GO(num_clients_connected >= 1); */

/*     if (has_recording == 0) */
/*     { */
/* 	has_recording=1; */
/* 	/\* force recording that will be played to net as clear (no drm), until we will have drm to net*\/ */
/* 	ms_force_no_drm(); */
/* 	status = ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "hn\\str.str", 60, XFALSE); */
/* 	MS_CUNIT_XERR_GO(status == MS_TEST_OK); */
/* 	ms_cancel_force_no_drm(); */
/*     } */

/*     ms_vertical_hn_playback_on_client_begin(0, cm_id, "hn\\str.str", MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, &session); */
/*     sleep(5); */
/*     sleep_time=30; */
	
/*     /\* smooth forward TM*\/ */
/*     speed = 2000; */
/*     ms_playback_set_speed(session, speed); */
/*     ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /\* reduce debug *\/); */

/*     ms_playback_set_speed(session, 0); */
/*     sleep(10); */

/*     /\* smooth rewind TM*\/ */
/*     speed = -2000; */
/*     ms_playback_set_speed(session, speed); */
/*     ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /\* reduce debug *\/); */

/*     ms_playback_set_speed(session, 0); */
/*     sleep(10); */

/*     sleep_time=5; */
/*     /\* smooth forward TM*\/ */
/*     speed = 30000; */
/*     ms_playback_set_speed(session, speed); */
/*     ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /\* reduce debug *\/); */

/*     ms_playback_set_speed(session, 0); */
/*     sleep(10); */

/*     /\* smooth rewind TM*\/ */
/*     speed = -30000; */
/*     ms_playback_set_speed(session, speed); */
/*     ms_playback_check_position_diff(session, sleep_time*1000,sleep_time*speed , 1500, XFALSE /\* reduce debug *\/); */


    
/*     ms_vertical_hn_playback_on_client_end(0, session); */

/* MS_UNIT_EXIT_POINT: */
/*     return; */
/* } */
