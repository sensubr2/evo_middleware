/****************************Copyright (c) 2010  : NDS********************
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
*************************************************************************
*
*  Project Name         : NDS Core Droid
*  Task/Module Name     : http player
*  File Name            : player_testcase.c
*  Author               : Manjunath B
*  Originated           : 03/01/2011
*
*  Description          : Http player test cases
*
*************************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"

/* Intermodule includes */
#include "coredbg.h"
#include "tv_core.h"
#include "core_cfg.h"
#include "semaphore.h"
#include "coretask.h"

/* Intramodule includes */
#include "suite_player.h"


#define     DELAY_IN_TICKS      (1000)  /* Delay 10 seconds */
#define     DELAY_FIVE_SECS     (500)   /* Delay 5 seconds */

//#define     CONTENT_LOCATION    "http://indtiex-w50.in.nds.com:42200/getres/video/mp2tmpeg1;res=240x180;fps=24_1;vb=24611/543/_f_.ts"
#define     CONTENT_LOCATION    "http://indtiex-w50.in.nds.com:42200/getres/video/mp2tmpeg1;res=240x180;fps=24_1;vb=24611/543/_f_.ts"


#define     USER_AGENT          "NDS VM Engine/8.1.0 Jun 18 2010 (STBSERIALNO: 8f-12345678 / 9f-12345678; OSD: 32; HNCLIENTPRODUCTID: Yes MediaShare - NDS"


/*******************************************************************************
*
*  Function Name   :    StartPlayerSession_OSQPend
*
*  Description     :    Check the event posted by APIStartPlayerSession

*  Parameters      :    [IN] ULONG system_time [gives the current system time]
*
*  Changes         :    NONE.
*
*  Returns         :    EV_PLAYER_SESSION_CREATE_SUCCESS
*                       EV_PLAYER_SESSION_CREATE_FAILURE
*
******************************************************************************/
ULONG StartPlayerSession_OSQPend(ULONG system_time)
{
    ULONG   loop_time   =   0;
    UBYTE   err;
    OSMsg   *msg;

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + DELAY_IN_TICKS))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlayerSession_OSQPend",
                             "APIStartPlayerSession - Event FAILED"));
            break;
        }

        /* Access the posted event */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);
        if((msg->msg_ev) == EV_PLAYER_SESSION_CREATE_SUCCESS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlayerSession_OSQPend",
                             "APIStartPlayerSession - EV_PLAYER_SESSION_CREATE_SUCCESS"));
            break;
        }
        else
        if((msg->msg_ev) == EV_PLAYER_SESSION_CREATE_FAILURE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlayerSession_OSQPend",
                             "APIStartPlayerSession - EV_PLAYER_SESSION_CREATE_FAILURE"));
            break;
        }
    }

    return msg->msg_ev;
}

/*******************************************************************************
*
*  Function Name   :    DestroyPlayerSession_OSQPend
*
*  Description     :    Check the event posted by APIDestroyPlayerSession

*  Parameters      :    [IN] ULONG system_time [gives the current system time]
*
*  Changes         :    NONE.
*
*  Returns         :    EV_PLAYER_SESSION_DESTROY_SUCCESS
*                       EV_PLAYER_SESSION_DESTROY_FAILURE
*
******************************************************************************/
ULONG DestroyPlayerSession_OSQPend(ULONG system_time)
{
    ULONG   loop_time   =   0;
    UBYTE   err;
    OSMsg   *msg;

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + DELAY_IN_TICKS))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DestroyPlayerSession_OSQPend",
                             "DestroyPlayerSession - Event FAILED"));
            break;
        }

        /* Access the posted event */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);

        if(EV_PLAYER_SESSION_DESTROY_SUCCESS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DestroyPlayerSession_OSQPend",
                             "DestroyPlayerSession - EV_PLAYER_SESSION_DESTROY_SUCCESS"));
            break;
        }
        else
        if(EV_PLAYER_SESSION_DESTROY_FAILURE == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DestroyPlayerSession_OSQPend",
                             "DestroyPlayerSession - EV_PLAYER_SESSION_DESTROY_FAILURE"));
            break;
        }
    }

    return msg->msg_ev;
}

/*******************************************************************************
*
*  Function Name   :    StartPlay_OSQPend
*
*  Description     :    Check the event posted by APIStartPlay

*  Parameters      :    [IN] ULONG system_time [gives the current system time]
*
*  Changes         :    NONE.
*
*  Returns         :    EV_PLAYER_PLAY_SUCCESS
*                       EV_PLAYER_PLAY_FAILURE
*
******************************************************************************/
ULONG StartPlay_OSQPend(ULONG system_time)
{
    ULONG   loop_time   =   0;
    UBYTE   err;
    OSMsg   *msg;

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + DELAY_IN_TICKS))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlay_OSQPend",
                             "StartPlay - Event FAILED"));
            break;
        }

        /* Access the posted event */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);

        if(EV_PLAYER_PLAY_SUCCESS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlay_OSQPend",
                             "StartPlay - EV_PLAYER_PLAY_SUCCESS"));
            break;
        }
        else
        if(EV_PLAYER_PLAY_FAILURE == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StartPlay_OSQPend",
                             "StartPlay - EV_PLAYER_PLAY_FAILURE"));
            break;
        }
    }

    return msg->msg_ev;
}

/*******************************************************************************
*
*  Function Name   :    StopPlay_OSQPend
*
*  Description     :    Check the event posted by APIStopPlay

*  Parameters      :    [IN] ULONG system_time [gives the current system time]
*
*  Changes         :    NONE.
*
*  Returns         :    EV_PLAYER_STOP_SUCCESS
*                       EV_PLAYER_STOP_FAILURE
*
******************************************************************************/
ULONG StopPlay_OSQPend(ULONG system_time)
{
    ULONG   loop_time   =   0;
    UBYTE   err;
    OSMsg   *msg;

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + DELAY_IN_TICKS))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StopPlay_OSQPend",
                             "StopPlay - Event FAILED"));
            break;
        }

        /* Access the posted event */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);

        if(EV_PLAYER_STOP_SUCCESS == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StopPlay_OSQPend",
                             "StopPlay - EV_PLAYER_STOP_SUCCESS"));
            break;
        }
        else
        if(EV_PLAYER_STOP_FAILURE == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StopPlay_OSQPend",
                             "StopPlay - EV_PLAYER_STOP_FAILURE"));
            break;
        }
    }

    return msg->msg_ev;
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_1
*
*  Description     : Test to check http playback

*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS  Player_TestCase_1(ULONG testcase_id)
{
    ULONG   player_status       =       NOT_OK;
    ULONG   status              =       NOT_OK;
    ULONG   msg;
    ULONG   player_handle;
    ULONG   session_handle;
    ULONG   system_time;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_1",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_1",
                      "APICreatePlayer, status:[%u]", status));
    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                      "APICreatePlayerSessionEx, status:[%u]", status));

        if (OK == status)
        {
            /* start a session with the HTTP player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                      "APIStartPlayerSession, status:[%u]", status));

            if(OK == status)
            {
                /* get the current system time */
                system_time = OSTimeGet();
                /* Check the event posted by APIStartPlayerSession */
                msg = StartPlayerSession_OSQPend(system_time);

                if (EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                         CONTENT_LOCATION,
                                         strlen(CONTENT_LOCATION),
                                         0, END_POSITION, 1, 1, NULL);

                     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                                      "APIStartPlay, status:[%u]", status));
                     if(OK == status)
                     {
                        system_time = OSTimeGet();
                        /* Check the event posted by APIStartPlay */
                        msg = StartPlay_OSQPend(system_time);

                        if (EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            HDIEnableVideoPlaneXt(0, TRUE);
                            OSTimeDly(DELAY_FIVE_SECS);

                            /* stop the running play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                                             "APIStopPlay, status:[%u]", status));
                            if (OK == status)
                            {
                                system_time = OSTimeGet();
                                /* Check the event posted by APIStopPlay */
                                msg = StopPlay_OSQPend(system_time);

                                player_status = ((EV_PLAYER_STOP_SUCCESS == msg) ? OK : NOT_OK);
                            }
                        }
                    }
                }
            }
            /* Destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                /* Check the event posted by APIDestroyPlayerSession */
                msg = DestroyPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_DESTROY_SUCCESS != msg)
                    player_status = NOT_OK;
            }
            else
                player_status = NOT_OK;
        }
        /* Destroy the created HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_1",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
            player_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_1",
                     "Returning the status:[%u]", player_status));

    return (player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_2
*
*  Description     : Test to create player with invalid parameters
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_2(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_2",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a player with invalid player type */
    status = APICreatePlayer(50, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_2",
                     "APICreatePlayer, status:[%u]", status));

    if(ILLEGAL_PARAMETER == status)
    {
        /* Create a HTTP player with player handle as NULL */
        status = APICreatePlayer(HTTP_PLAYER, NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_2",
                         "APICreatePlayer, status:[%u]", status));

        player_status = ((ILLEGAL_PARAMETER == status) ? OK : NOT_OK);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_2",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}



/*******************************************************************************
*
*  Function Name   : Player_TestCase_3
*
*  Description     : Test to Destroy player with invalid parameters
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_3(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_3",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_3",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* Destroy the created HTTP player with valid parameter */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_3",
                         "APIDestroyPlayer, status:[%u]", status));

        if(OK == status)
        {
            /* Destroy the player with invalid parameter */
            status = APIDestroyPlayer(player_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_3",
                             "APIDestroyPlayer, status:[%u]", status));

            player_status = ((ILLEGAL_PARAMETER == status) ? OK : NOT_OK);
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_3"
                     "Returning the status:[%u]", player_status));

    return(player_status);
}



/*******************************************************************************
*
*  Function Name   : Player_TestCase_4
*
*  Description     : Test to create player session with invalid parameters
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_4(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_4",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a player */
        status = APICreatePlayerSessionEx(player_handle, NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                         "APICreatePlayerSessionEx, status:[%u]", status));

        if(ILLEGAL_PARAMETER == status)
        {
            /* destroy the created HTTP player */
            status = APIDestroyPlayer(player_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                             "APIDestroyPlayer, status:[%u]", status));

            if(OK == status)
            {
                /* Again set up a session with destroyed player */
                status = APICreatePlayerSessionEx(player_handle, &session_handle);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                                 "APICreatePlayerSessionEx, status:[%u]", status));

                player_status = ((NOT_OK == status) ? OK : NOT_OK);
                if(OK == status)
                {
                    /* Destroy the player session */
                    status = APIDestroyPlayerSession(player_handle, session_handle);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                                     "APIDestroyPlayerSession, status:[%u]", status));
                    if(OK == status)
                    {
                        status = APIDestroyPlayer(player_handle);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                                         "APIDestroyPlayer, status:[%u]", status));
                    }
                }
            }
        }
        else
        if(OK == status)
        {
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                status = APIDestroyPlayer(player_handle);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_4",
                                 "APIDestroyPlayer, status:[%u]", status));
            }
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_4",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_5
*
*  Description     : Test to destroy player session which already destroyed
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_5(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    STATUS      return_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_5",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                         "APICreatePlayerSessionEx, status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the HTTP player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                             "APIStartPlayerSession:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                /* Check the event posted by APIStartPlayerSession */
                msg = StartPlayerSession_OSQPend(system_time);

                if (EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                            CONTENT_LOCATION,
                                            strlen(CONTENT_LOCATION),
                                            0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                                     "APIStartPlay - status=%d",status));
                     if(OK == status)
                     {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);

                        if (EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            HDIEnableVideoPlaneXt(0, TRUE);
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* stop the play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                                             "APIStopPlay - status=%d",status));

                            if (OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);
                                player_status = ((EV_PLAYER_STOP_SUCCESS == msg) ? OK : NOT_OK);
                            }
                        }
                    }
                }
            }
            /* destroy the player session with valid parameter */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_DESTROY_SUCCESS == msg)
                {
                    /* destroy the player session which already destroyed */
                    status = APIDestroyPlayerSession(player_handle, session_handle);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                                     "APIDestroyPlayerSession, status:[%u]", status));
                    if(OK == status)
                    {
                        system_time = OSTimeGet();
                        msg = DestroyPlayerSession_OSQPend(system_time);

                        return_status = (((EV_PLAYER_SESSION_DESTROY_SUCCESS == msg) && (OK == player_status)) ? OK : NOT_OK);
                    }
                }
            }
        }
        /* destroy the HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_5",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
            return_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_5",
                     "Returning the status:[%u]", return_status));

    return(return_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_6
*
*  Description     : Test to destroy player session in the destroyed player
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_6(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    STATUS      return_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_6",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                         "APICreatePlayerSessionEx, status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the HTTP player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                             "APIStartPlayerSession:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);

                if (EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                            CONTENT_LOCATION,
                                            strlen(CONTENT_LOCATION),
                                            0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                                     "APIStartPlay - status=%d",status));
                     if(OK == status)
                     {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);

                        if (EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            HDIEnableVideoPlaneXt(0, TRUE);
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* Stop the running play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                                             "APIStopPlay - status=%d",status));

                            if(OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);

                                player_status = ((EV_PLAYER_STOP_SUCCESS == msg) ? OK : NOT_OK);
                            }
                        }
                    }
                }
            }
        }
        /* destroy the HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK == status)
        {
            /* destroy the player session with invalid player handle */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);

                return_status = (((EV_PLAYER_SESSION_DESTROY_FAILURE == msg) && (OK == player_status)) ? OK : NOT_OK);
            }
        }
        else
        {
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);

                if(EV_PLAYER_SESSION_DESTROY_SUCCESS == msg)
                {
                    status = APIDestroyPlayer(player_handle);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_6",
                                     "APIDestroyPlayer, status:[%u]", status));
                }
            }
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_6",
                     "Returning the status:[%u]", return_status));

    return(return_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_7
*
*  Description     : Test to Start Player Session with invalid session_handle
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_7(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    STATUS      return_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_7",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                         "APICreatePlayerSessionEx, status:[%u]", status));
        if(OK == status)
        {
            /* start a session with the HTTP player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                             "APIStartPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                        CONTENT_LOCATION,
                                        strlen(CONTENT_LOCATION),
                                        0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                                     "APIStartPlay, status:[%u]", status));
                    if(OK == status)
                    {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);
                        if(EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* stop the play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                                             "APIStopPlay, status:[%u]", status));
                            if(OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);
                                player_status = ((EV_PLAYER_STOP_SUCCESS == msg) ? OK : NOT_OK);
                            }
                        }
                    }
                }
            }
            /* Destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);

                if(EV_PLAYER_SESSION_DESTROY_SUCCESS == msg)
                {
                    /* again start a session with invalid session handle */
                    status = APIStartPlayerSession(player_handle, session_handle);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                                     "APIStartPlayerSession, status:[%u]", status));

                    if(OK == status)
                    {
                        system_time = OSTimeGet();
                        msg = StartPlayerSession_OSQPend(system_time);

                        return_status = (((EV_PLAYER_SESSION_CREATE_FAILURE == msg) && (OK == player_status)) ? OK : NOT_OK);
                    }
                }
            }
        }
        /* destroy the player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_7",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
        {
            return_status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_7",
                     "Returning the status:[%u]", return_status));

    return(return_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_8
*
*  Description     : Test to Start Player Session in the destroyed player
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_8(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time;
    ULONG       loop_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_8",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                         "APICreatePlayerSessionEx, status:[%u]", status));
        if(OK == status)
        {
            /* destroy the HTTP player */
            status = APIDestroyPlayer(player_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                             "APIDestroyPlayer, status:[%u]", status));
            if(OK == status)
            {
                /* start a session with the player which already destroyed */
                status = APIStartPlayerSession(player_handle, session_handle);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                                 "APIStartPlayerSession:[%u]", status));
                if(OK == status)
                {
                    system_time = OSTimeGet();
                    msg = StartPlayerSession_OSQPend(system_time);
                    player_status = ((EV_PLAYER_SESSION_CREATE_FAILURE == msg) ? OK : NOT_OK);
                }
            }
            else
            {
                status = APIDestroyPlayer(player_handle);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                                 "APIDestroyPlayer - status=[%u]", status));
            }
        }
        else
        {
            status = APIDestroyPlayer(player_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_8",
                             "APIStartPlayerSession - status=[%u]",status));

        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_8",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}



/*******************************************************************************
*
*  Function Name   : Player_TestCase_9
*
*  Description     : Test to check the start play with NULL parameter
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_9(ULONG testcase_id)
{
    ULONG   player_handle;
    ULONG   session_handle;
    ULONG   msg;
    STATUS  status          =   NOT_OK;
    STATUS  player_status   =   NOT_OK;
    ULONG   system_time     =   0;
    ULONG   loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_9",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                      "APICreatePlayer - status:[%u]", status));
    if(OK == status)
    {
        /* set up a session with a HTTP player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                         "APICreatePlayerSessionEx - status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                             "APIStartPlayerSession - status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);

                if(EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* start the play with NULL parameter */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                 NULL,
                                 strlen(CONTENT_LOCATION),
                                 0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                                     "APIStartPlay - status:[%u]", status));
                    player_status = ((NOT_OK == status) ? OK : NOT_OK);
                }
            }
            /* Destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                             "APIDestroyPlayerSession - status:[%u]", status));
        }
        /* Destroy the player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_9",
                         "APIDestroyPlayer - status:[%u]", status));
        if(OK != status)
        {
            player_status = NOT_OK;
        }

    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_9",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_10
*
*  Description     : Test to start the play in the destroyed session
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_10(ULONG testcase_id)
{
    ULONG   player_handle;
    ULONG   session_handle;
    ULONG   msg;
    STATUS  status          =   NOT_OK;
    STATUS  player_status   =   NOT_OK;
    STATUS  return_status   =   NOT_OK;
    ULONG   system_time     =   0;
    ULONG   loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_10",
                      "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                      "APICreatePlayer - status:[%u]", status));
    if(OK == status)
    {
        /* set up a session with a player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                         "APICreatePlayerSessionEx - status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                             "APIStartPlayerSession - status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);

                if(EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                     CONTENT_LOCATION,
                                     strlen(CONTENT_LOCATION),
                                     0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                                     "APIStartPlay - status:[%u]", status));
                    if(OK == status)
                    {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);
                        if(EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* Stop the running play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                                             "APIStopPlay - status:[%u]", status));
                            if(OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);
                                player_status = ((EV_PLAYER_STOP_SUCCESS == msg) ? OK : NOT_OK);
                            }
                        }
                    }
                }
            }
            /* destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                             "APIDestroyPlayerSession - status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_DESTROY_SUCCESS == msg)
                {
                    /* Start the play after destroyed the player session */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                          CONTENT_LOCATION,
                                          strlen(CONTENT_LOCATION),
                                          0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                                     "APIStartPlay - status:[%u]", status));
                    if(OK == status)
                    {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);
                        return_status = (((EV_PLAYER_PLAY_FAILURE == msg) && (OK == player_status)) ? OK : NOT_OK);

                        if(EV_PLAYER_PLAY_SUCCESS == msg)
                            status = APIStopPlay(player_handle, session_handle);
                    }
                }
            }
        }
        /* destroy the HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_10",
                         "APIDestroyPlayer - status:[%u]", status));
        if(OK != status)
        {
            return_status = NOT_OK;
        }

    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_10",
                     "Returning the status:[%u]", return_status));

    return(return_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_11
*
*  Description     : Test to check Stop the play multiple times
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_11(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_11",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* set up a session with a player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                         "APICreatePlayerSessionEx, status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                             "APIStartPlayerSession:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);

                if (EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                            CONTENT_LOCATION,
                                            strlen(CONTENT_LOCATION),
                                            0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                                     "APIStartPlay - status=%d",status));
                     if(OK == status)
                     {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);

                        if (EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            HDIEnableVideoPlaneXt(0, TRUE);
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* stop the play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                                             "APIStopPlay - status=%d",status));

                            if (OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);

                                if(EV_PLAYER_STOP_SUCCESS == msg)
                                {
                                    /* Again stop the play */
                                    status = APIStopPlay(player_handle, session_handle);
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                                                     "APIStopPlay - status=%d",status));
                                    if(OK == status)
                                    {
                                        system_time = OSTimeGet();
                                        msg = StopPlay_OSQPend(system_time);
                                        player_status = ((EV_PLAYER_STOP_FAILURE == msg) ? OK : NOT_OK);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            /* destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_DESTROY_FAILURE == msg)
                    player_status = NOT_OK;
            }
        }
        /* destroy the HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_11",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
        {
            player_status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_11",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_12
*
*  Description     : Test to create the player multiple times.
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_12(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_12",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_12",
                     "APICreatePlayer, status:[%u]", status));
    if(OK == status)
    {
        /* Again create the HTTP player */
        status = APICreatePlayer(HTTP_PLAYER, &player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_12",
                     "APICreatePlayer, status:[%u]", status));
        player_status = ((FEATURE_NOT_SUPPORTED == status) ? OK : NOT_OK);
        if(OK == status)
        {
            status = APIDestroyPlayer(player_handle);
        }
        /* destroy the created HTTP player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_12",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
        {
            player_status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_12",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_13
*
*  Description     : Test to create the player session multiple times.
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_13(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_13",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* create a player session with the player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                         "APICreatePlayerSessionEx, status:[%u]", status));
        if(OK == status)
        {
            /* again create the player session for the same HTTP player */
            status = APICreatePlayerSessionEx(player_handle, &session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                             "APICreatePlayerSessionEx, status:[%u]", status));

            player_status = ((NOT_OK == status) ? OK : NOT_OK);

            if(OK == status)
            {
                status = APIDestroyPlayerSession(player_handle, session_handle);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                                 "APIDestroyPlayerSession in Failed case, status:[%u]", status));
                player_status = NOT_OK;
            }
            /* destroy the player session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK != status)
            {
                player_status = NOT_OK;
            }
        }
        /* destroy the player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_13",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
        {
            player_status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_13",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}


/*******************************************************************************
*
*  Function Name   : Player_TestCase_14
*
*  Description     : Test to Start the Multiple play.
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Player_TestCase_14(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      player_status   =   NOT_OK;
    ULONG       player_handle;
    ULONG       session_handle;
    ULONG       msg;
    ULONG       system_time     =   0;
    ULONG       loop_time       =   0;

    GENERIC_EVENT_REF ev_ref = {0};
    APIOfsConfigUserAgent(USER_AGENT);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Player_TestCase_14",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* Create a HTTP player */
    status = APICreatePlayer(HTTP_PLAYER, &player_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                     "APICreatePlayer, status:[%u]", status));

    if(OK == status)
    {
        /* create a player session with the player */
        status = APICreatePlayerSessionEx(player_handle, &session_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                         "APICreatePlayerSessionEx, status:[%u]", status));

        if(OK == status)
        {
            /* start a session with the player */
            status = APIStartPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                             "APIStartPlayerSession:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = StartPlayerSession_OSQPend(system_time);

                if (EV_PLAYER_SESSION_CREATE_SUCCESS == msg)
                {
                    /* play entitled content over IP */
                    status = APIStartPlay(player_handle, session_handle, ev_ref,
                                          CONTENT_LOCATION,
                                          strlen(CONTENT_LOCATION),
                                          0, END_POSITION, 1, 1, NULL);

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                                     "APIStartPlay - status=%d",status));
                     if(OK == status)
                     {
                        system_time = OSTimeGet();
                        msg = StartPlay_OSQPend(system_time);

                        if (EV_PLAYER_PLAY_SUCCESS == msg)
                        {
                            HDIEnableVideoPlaneXt(0, TRUE);
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* again start the play in the same IP */
                            status = APIStartPlay(player_handle, session_handle, ev_ref,
                                                  CONTENT_LOCATION,
                                                  strlen(CONTENT_LOCATION),
                                                  0, END_POSITION, 1, 1, NULL);

                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                                             "APIStartPlay - status=%d",status));
                            if(OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StartPlay_OSQPend(system_time);
                                player_status = ((EV_PLAYER_PLAY_FAILURE == msg) ? OK : NOT_OK);

                                if(EV_PLAYER_PLAY_SUCCESS == msg)
                                status = APIStopPlay(player_handle, session_handle);
                            }
                            OSTimeDly(DELAY_FIVE_SECS);
                            /* stop the play */
                            status = APIStopPlay(player_handle, session_handle);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                                             "APIStopPlay - status=%d",status));

                            if (OK == status)
                            {
                                system_time = OSTimeGet();
                                msg = StopPlay_OSQPend(system_time);

                                if(EV_PLAYER_STOP_FAILURE == msg)
                                    player_status = NOT_OK;
                            }
                            else
                                player_status = NOT_OK;
                        }
                    }
                }
            }
            /* destroy the palyer session */
            status = APIDestroyPlayerSession(player_handle, session_handle);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                             "APIDestroyPlayerSession, status:[%u]", status));
            if(OK == status)
            {
                system_time = OSTimeGet();
                msg = DestroyPlayerSession_OSQPend(system_time);
                if(EV_PLAYER_SESSION_DESTROY_SUCCESS != msg)
                    player_status = NOT_OK;
            }
            else
                player_status = NOT_OK;
        }
        /* destroy the player */
        status = APIDestroyPlayer(player_handle);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Player_TestCase_14",
                         "APIDestroyPlayer, status:[%u]", status));
        if(OK != status)
            player_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Player_TestCase_14",
                     "Returning the status:[%u]", player_status));

    return(player_status);
}
