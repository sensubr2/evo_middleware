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

/** @addtogroup ms_abr_tests ms_abr_tests
 * @{
 */
/**
 * 
 * @file   ms_abr_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit abr tests for MS regression.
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

/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */

/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/
/* NOTE! the urls are not realy in use, as MSL takes the URL from the "..stream.cfg" DB */
#define MS_TEST_ABR_LIVE_URL "http://avery/abr_assets/backtothefuture/backtothefuture.ptr\0"
#define MS_TEST_ABR_VOD_URL "http://avery/abr_assets/backtothefuture/backtothefuture.ptr\0"

static char g_abr_url[1024];

/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_abr_live(void);
void ms_abr_live_chanel_change_series(void);
void ms_abr_live_pause(void);
void ms_abr_vod(void);
void ms_abr_vod_pause(void);
void ms_abr_vod_seek(void);
/***************************************************************************** \
\Tests - Choose content
\*****************************************************************************/

void ms_abr_live(void)
{
    MS_TEST_SESSION session;
   
    ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE, 
		      g_abr_url,
			     1000,
		      MS_TEST_SEEK_START,
		      0,
		      &session);
    
    sleep(40);
    
    ms_playback_end(session);    
}

/*================================================================================*/
void ms_abr_live_chanel_change_series(void)
{
    MS_TEST_SESSION session;
    int i = 0;
    for(i=0; i<7; i++)
    {
	
	sprintf(g_abr_url,"%s", MS_TEST_ABR_LIVE_URL);
	
	ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE, 
				 g_abr_url,
				 1000,
				 MS_TEST_SEEK_START,
				 0,
				 &session);
	
	sleep(10);
	
	ms_playback_end(session);    
	
	sleep(1);
    }
}

/*================================================================================*/
void ms_abr_live_pause(void)
{
    MS_TEST_SESSION session;
    
    sprintf(g_abr_url,"%s", MS_TEST_ABR_LIVE_URL);
    
    ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE, 
		      g_abr_url,
		      1000,
		      MS_TEST_SEEK_START,
		      0,
		      &session);
    
    
    sleep(30);
    
    ms_playback_set_speed(session, 0);
    
    sleep(5);
    
    ms_playback_set_speed(session, 1000);
    
    sleep(10);
    
    ms_playback_end(session);    
}

/*================================================================================*/
void ms_abr_vod(void)
{
    MS_TEST_SESSION session;
    
    sprintf(g_abr_url,"%s", MS_TEST_ABR_VOD_URL);
    
    ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_VOD, 
		      g_abr_url,
		      1000,
		      MS_TEST_SEEK_START,
		      0,
		      &session);
    
    
    sleep(40);
    
    ms_playback_end(session);    
}

/*================================================================================*/
void ms_abr_vod_pause(void)
{
    MS_TEST_SESSION session;
    
    sprintf(g_abr_url,"%s", MS_TEST_ABR_VOD_URL);
    
    ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_VOD, 
		      g_abr_url,
		      1000,
		      MS_TEST_SEEK_START,
		      0,
		      &session);
    
    
    sleep(30);
    
    ms_playback_set_speed(session, 0);
    
    sleep(5);
    
    ms_playback_set_speed(session, 1000);
    
    sleep(10);
    
    ms_playback_end(session);    
}

/*================================================================================*/
void ms_abr_vod_seek(void)
{
    MS_TEST_SESSION session;
    sprintf(g_abr_url,"%s", MS_TEST_ABR_VOD_URL);
    
    ms_playback_begin(MS_TEST_SESSION_TYPE_STREAM_ABR_VOD, 
		      g_abr_url,
		      1000,
		      MS_TEST_SEEK_START,
		      0,
		      &session);
    
    sleep(30);
    
    ms_abr_vod_set_and_get_pos(
	10000,
	session);
    
    ms_playback_end(session);    
}


