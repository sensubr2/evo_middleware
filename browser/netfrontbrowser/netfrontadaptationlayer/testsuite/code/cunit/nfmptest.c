/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  MediaPlayer debugging
*  File Name           :  nfmptest.c
*  Author              :  Kannan Muthu
*
*  Description         :  NetFront Media Player debugging support functions
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#ifdef CUNIT_FRAME_WORK
#include "Automated.h"
#include "TestDB.h"

#include "apitype.h"

#include <slim/mediaplayer/mp_peer.h>
#include "nfengine.h"

#include "nfunittest.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_ENG_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

static TOIPFInstanceID  f_in_id;
static TBrowserWindow   f_in_bw;

static void MediaPlayer_UnitTestExecute( void );
static void MediaPlayer_PrintResult(UBYTE* Msg1, UBYTE* Msg2);
static int MediaPlayer_InitSuite(void);
static int MediaPlayer_CleanSuite(void);

static void MediaPlayer_CreateInstance(void);
static void MediaPlayer_RemoveInstance(void);
static void MediaPlayer_SetSrc(void);
static void MediaPlayer_Play(void);
static void MediaPlayer_UpdateVideoWindow(void);
static void MediaPlayer_GetErrorCode(void);
static void MediaPlayer_Pause(void);
static void MediaPlayer_Seek(void);
static void MediaPlayer_FullScreen(void);
static void MediaPlayer_GetSrc(void);
static void MediaPlayer_GetCurrentSrc(void);
static void MediaPlayer_GetNetworkState(void);
static void MediaPlayer_Load(void);
static void MediaPlayer_CanPlayType(void);
static void MediaPlayer_CurrentTime(void);
static void MediaPlayer_GetDuration(void);
static void MediaPlayer_DefaultPlaybackRate(void);
static void MediaPlayer_PlaybackRate(void);
static void MediaPlayer_AutoPlay(void);
static void MediaPlayer_Loop(void);
static void MediaPlayer_Controls(void);
static void MediaPlayer_Volume(void);
static void MediaPlayer_Mute(void);
static void MediaPlayer_VideoWidthHeight(void);

void cunit_MediaPlayer(void)
{
    NF_ENTRY_DBG(("cunit_MediaPlayer"));

    CU_initialize_registry();
    MediaPlayer_UnitTestExecute();
    CU_set_output_filename("MediaPlayer");
    CU_automated_run_tests();
    CU_list_tests_to_file();

    NF_EXIT_DBG(("cunit_MediaPlayer"));
}

static void MediaPlayer_UnitTestExecute(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    NF_ENTRY_DBG(("MediaPlayer_UnitTestExecute"));

    suite_handle = CU_add_suite( "MediaPlayer_UnitTest", MediaPlayer_InitSuite, MediaPlayer_CleanSuite );
    test_handle  = CU_add_test(suite_handle, "CreateInstance", MediaPlayer_CreateInstance);
    test_handle  = CU_add_test(suite_handle, "SetSrc", MediaPlayer_SetSrc);
    test_handle  = CU_add_test(suite_handle, "FullScreen", MediaPlayer_FullScreen);
    test_handle  = CU_add_test(suite_handle, "GetSrc", MediaPlayer_GetSrc);
    test_handle  = CU_add_test(suite_handle, "GetCurrentSrc", MediaPlayer_GetCurrentSrc);
    test_handle  = CU_add_test(suite_handle, "CanPlayType", MediaPlayer_CanPlayType);
    test_handle  = CU_add_test(suite_handle, "CurrentTime", MediaPlayer_CurrentTime);
    test_handle  = CU_add_test(suite_handle, "AutoPlay", MediaPlayer_AutoPlay);
    test_handle  = CU_add_test(suite_handle, "Loop", MediaPlayer_Loop);
    test_handle  = CU_add_test(suite_handle, "Controls", MediaPlayer_Controls);
    test_handle  = CU_add_test(suite_handle, "UpdateVideoWindow", MediaPlayer_UpdateVideoWindow);
    test_handle  = CU_add_test(suite_handle, "VideoWidthHeight", MediaPlayer_VideoWidthHeight);
    test_handle  = CU_add_test(suite_handle, "DefaultPlaybackRate", MediaPlayer_DefaultPlaybackRate);
    test_handle  = CU_add_test(suite_handle, "PlaybackRate", MediaPlayer_PlaybackRate);
    test_handle  = CU_add_test(suite_handle, "Play", MediaPlayer_Play);
    test_handle  = CU_add_test(suite_handle, "Pause", MediaPlayer_Pause);
    test_handle  = CU_add_test(suite_handle, "Load", MediaPlayer_Load);
    test_handle  = CU_add_test(suite_handle, "Seek", MediaPlayer_Seek);
    test_handle  = CU_add_test(suite_handle, "GetNetworkState", MediaPlayer_GetNetworkState);
    test_handle  = CU_add_test(suite_handle, "GetDuration", MediaPlayer_GetDuration);
    test_handle  = CU_add_test(suite_handle, "Volume", MediaPlayer_Volume);
    test_handle  = CU_add_test(suite_handle, "Mute", MediaPlayer_Mute);
    test_handle  = CU_add_test(suite_handle, "RemoveInstance", MediaPlayer_RemoveInstance);

    NF_EXIT_DBG(("MediaPlayer_UnitTestExecute"));
}

static int MediaPlayer_InitSuite(void)
{
    return(0);
}

static int MediaPlayer_CleanSuite(void)
{
    return(0);
}

static void MediaPlayer_PrintResult(UBYTE* Msg1, UBYTE* Msg2)
{
    NF_DBG(("%s %s", Msg1, Msg2));
}

static void MediaPlayer_CreateInstance(void)
{
    UBYTE       *Msg1, *Msg2;
    slim_bool   res             = slim_false;

    NF_ENTRY_DBG(("MediaPlayer_CreateInstance"));

    Msg1 = (UBYTE*) "MP_CreateInstancePeer: in_bw is valid and inout_id is null";
    res = MP_CreateInstancePeer(&f_in_bw, slim_nil);
    Msg2 = (UBYTE*) ((res != slim_true)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_CreateInstancePeer: in_bw and inout_id are valid";
    res = MP_CreateInstancePeer(&f_in_bw, &f_in_id);
    Msg2 = (UBYTE*) ((res == slim_true)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_CreateInstance"));
}

static void MediaPlayer_RemoveInstance(void)
{
    UBYTE       *Msg1, *Msg2;
    slim_bool   res             = slim_false;

    NF_ENTRY_DBG(("MediaPlayer_RemoveInstance"));

    Msg1 = (UBYTE*) "MP_RemoveInstancePeer: in_bw and inout_id are valid";
    res = MP_RemoveInstancePeer(&f_in_bw, &f_in_id);
    Msg2 = (UBYTE*) ((res == slim_true)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_RemoveInstancePeer: in_bw is valid and inout_id is null";
    res = MP_RemoveInstancePeer(&f_in_bw, slim_nil);
    Msg2 = (UBYTE*) ((res == slim_false)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_RemoveInstance"));
}

static void MediaPlayer_SetSrc(void)
{
    MP_E    res             = MP_E_INVALID_VALUE;
    UBYTE   *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_SetSrc"));

    Msg1 = (UBYTE*) "MP_SetSrcPeer: inout_instance is null and in_val is valid";
    res = MP_SetSrcPeer(slim_nil, (slim_char *)"http://10.201.76.208/ubuntuone-Uploaded-contents/IncredibleIndia.mp4");
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetSrcPeer: inout_instance is valid and in_val is null";
    res = MP_SetSrcPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetSrcPeer: inout_instance and in_val are null";
    res = MP_SetSrcPeer(slim_nil, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetSrcPeer: inout_instance and in_val are valid";
    res = MP_SetSrcPeer(&f_in_id, (slim_char *)"http://10.201.76.208/ubuntuone-Uploaded-contents/IncredibleIndia.mp4");
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_SetSrc"));
}

static void MediaPlayer_Play(void)
{
    MP_E    res             = MP_E_INVALID_VALUE;
    UBYTE   *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Play"));

    Msg1 = (UBYTE*) "MP_PlayPeer: inout_instance is null and in_val is valid";
    res = MP_PlayPeer(slim_nil, 1.0);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_PlayPeer: inout_instance and in_rate are valid";
    res = MP_PlayPeer(&f_in_id, 1.0);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Play"));
}

static void MediaPlayer_UpdateVideoWindow(void)
{
    MP_E    res             = MP_E_INVALID_VALUE;
    UBYTE   *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_UpdateVideoWindow"));

    Msg1 = (UBYTE*) "MP_UpdateScreenRectanglePeer: inout_instance is NULL and video co-ordinates are valid";
    res = MP_UpdateScreenRectanglePeer(slim_nil, 0, 0, 400, 300);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_UpdateScreenRectanglePeer: inout_instance is NULL and video co-ordinates are invalid";
    res = MP_UpdateScreenRectanglePeer(slim_nil, -20, -10, 400, 300);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_UpdateScreenRectanglePeer: inout_instance is valid and video co-ordinates are invalid";
    res = MP_UpdateScreenRectanglePeer(&f_in_id, -10, -20, 400, 300);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_UpdateScreenRectanglePeer: inout_instance and video co-ordinates are valid";
    res = MP_UpdateScreenRectanglePeer(&f_in_id, 0, 0, 400, 300);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_UpdateVideoWindow"));
}

static void MediaPlayer_GetErrorCode(void)
{
    MP_E            res     = MP_E_INVALID_VALUE;
    MP_MEDIA_ERR    mp_err  = MEDIA_ERR_NO_ERROR;
    UBYTE           *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_GetErrorCode"));

    Msg1 = (UBYTE*) "MP_GetErrorCodePeer: inout_instance is valid and out_retval is null";
    res = MP_GetErrorCodePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetErrorCodePeer: inout_instance and out_retval are valid";
    res = MP_GetErrorCodePeer(&f_in_id, &mp_err);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_GetErrorCode"));
}

static void MediaPlayer_Pause(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Pause"));

    Msg1 = (UBYTE*) "MP_PausePeer: inout_instance is null";
    res = MP_PausePeer(slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_PausePeer: inout_instance is valid";
    res = MP_PausePeer(&f_in_id);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsPausedPeer: inout_instance is valid and out_retval is null";
    res = MP_IsPausedPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsPausedPeer: inout_instance and out_retval are valid";
    res = MP_IsPausedPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Pause"));
}

static void MediaPlayer_Seek(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Seek"));

    Msg1 = (UBYTE*) "MP_SeekPeer: inout_instance and in_pos are valid";
    res = MP_SeekPeer(&f_in_id, 6);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsSeekingPeer: inout_instance is valid and out_retval is null";
    res = MP_IsSeekingPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsSeekingPeer: inout_instance and out_retval are valid";
    res = MP_IsSeekingPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Seek"));
}

static void MediaPlayer_FullScreen(void)
{
    MP_E            res     = MP_E_INVALID_VALUE;
    slim_bool       out_val = slim_false;
    UBYTE           *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_FullScreen"));

    Msg1 = (UBYTE*) "MP_GetFullScreenPeer: inout_instance is valid and out_retval is null";
    res = MP_GetFullScreenPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetFullScreenPeer: inout_instance and out_retval are valid";
    res = MP_GetFullScreenPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetFullScreenPeer: inout_instance and in_val are valid";
    res = MP_SetFullScreenPeer(&f_in_id, slim_true);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_FullScreen"));
}

static void MediaPlayer_GetSrc(void)
{
    MP_E            res     = MP_E_INVALID_VALUE;
    MPString        out_val;
    UBYTE           *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_GetSrc"));

    Msg1 = (UBYTE*) "MP_GetSrcPeer: inout_instance is valid and out_retval is null";
    res = MP_GetSrcPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetSrcPeer: inout_instance and out_retval are valid";
    res = MP_GetSrcPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_GetSrc"));
}

static void MediaPlayer_GetCurrentSrc(void)
{
    MP_E            res     = MP_E_INVALID_VALUE;
    MPString        out_val;
    UBYTE           *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_GetCurrentSrc"));

    Msg1 = (UBYTE*) "MP_GetCurrentSrcPeer: inout_instance is valid and out_retval is null";
    res = MP_GetCurrentSrcPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetCurrentSrcPeer: inout_instance and out_retval are valid";
    res = MP_GetCurrentSrcPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_GetCurrentSrc"));
}

static void MediaPlayer_GetNetworkState(void)
{
    MP_E                res     = MP_E_INVALID_VALUE;
    MP_NETWORK_STATE    out_val;
    UBYTE               *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_GetNetworkState"));

    Msg1 = (UBYTE*) "MP_GetNetworkStatePeer: inout_instance is valid and out_retval is null";
    res = MP_GetNetworkStatePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetNetworkStatePeer: inout_instance and out_retval are valid";
    res = MP_GetNetworkStatePeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_GetNetworkState"));
}

static void MediaPlayer_Load(void)
{
    MP_E    res     = MP_E_INVALID_VALUE;
    UBYTE   *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Load"));

    Msg1 = (UBYTE*) "MP_LoadPeer: inout_instance is null";
    res = MP_LoadPeer(slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_LoadPeer: inout_instance is null";
    res = MP_LoadPeer(&f_in_id);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Load"));
}

static void MediaPlayer_CanPlayType(void)
{
    MP_E                res     = MP_E_INVALID_VALUE;
    MPString            out_val;
    UBYTE               *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_CanPlayType"));

    Msg1 = (UBYTE*) "MP_CanPlayTypePeer: inout_instance is valid and in_type & out_retval are null";
    res = MP_CanPlayTypePeer(&f_in_id, slim_nil, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_CanPlayTypePeer: inout_instance is valid and in_type are valid & out_retval is null";
    res = MP_CanPlayTypePeer(&f_in_id, (slim_char *)"video/mp4", slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_CanPlayTypePeer: inout_instance, in_type & out_retval are valid";
    res = MP_CanPlayTypePeer(&f_in_id, (slim_char *)"video/mp4", &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_CanPlayType"));
}

static void MediaPlayer_CurrentTime(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_double out_val;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_CurrentTime"));

    Msg1 = (UBYTE*) "MP_GetCurrentTimePeer: inout_instance is valid and out_retval is null";
    res = MP_GetCurrentTimePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetCurrentTimePeer: inout_instance and out_retval are valid";
    res = MP_GetCurrentTimePeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetCurrentTimePeer: inout_instance and in_val are valid";
    res = MP_SetCurrentTimePeer(&f_in_id, 2.0);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_CurrentTime"));
}

static void MediaPlayer_GetDuration(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_double out_val;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_GetDuration"));

    Msg1 = (UBYTE*) "MP_GetDurationPeer: inout_instance is valid and out_retval is null";
    res = MP_GetDurationPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetDurationPeer: inout_instance and out_retval are valid";
    res = MP_GetDurationPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_GetDuration"));
}

static void MediaPlayer_DefaultPlaybackRate(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_double out_val;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_DefaultPlaybackRate"));

    Msg1 = (UBYTE*) "MP_GetDefaultPlaybackRatePeer: inout_instance is valid and out_retval is null";
    res = MP_GetDefaultPlaybackRatePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetDefaultPlaybackRatePeer: inout_instance and out_retval are valid";
    res = MP_GetDefaultPlaybackRatePeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetDefaultPlaybackRatePeer: inout_instance and in_val are valid";
    res = MP_SetDefaultPlaybackRatePeer(&f_in_id, 2.0);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_DefaultPlaybackRate"));
}

static void MediaPlayer_PlaybackRate(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_double out_val;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_PlaybackRate"));

    Msg1 = (UBYTE*) "MP_GetPlaybackRatePeer: inout_instance is valid and out_retval is null";
    res = MP_GetPlaybackRatePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetPlaybackRatePeer: inout_instance and out_retval are valid";
    res = MP_GetPlaybackRatePeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetPlaybackRatePeer: inout_instance and in_val are valid";
    res = MP_SetPlaybackRatePeer(&f_in_id, 2.0);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_PlaybackRate"));
}

static void MediaPlayer_AutoPlay(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_AutoPlay"));

    Msg1 = (UBYTE*) "MP_SetAutoplayPeer: inout_instance and in_val are valid";
    res = MP_SetAutoplayPeer(&f_in_id, slim_false);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsAutoplayPeer: inout_instance is valid and out_retval is null";
    res = MP_IsAutoplayPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsAutoplayPeer: inout_instance and out_retval are valid";
    res = MP_IsAutoplayPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_AutoPlay"));
}

static void MediaPlayer_Loop(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Loop"));

    Msg1 = (UBYTE*) "MP_SetLoopPeer: inout_instance and in_val are valid";
    res = MP_SetLoopPeer(&f_in_id, slim_false);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsLoopPeer: inout_instance is valid and out_retval is null";
    res = MP_IsLoopPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsLoopPeer: inout_instance and out_retval are valid";
    res = MP_IsLoopPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Loop"));
}

static void MediaPlayer_Controls(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Controls"));

    Msg1 = (UBYTE*) "MP_SetControlsPeer: inout_instance and in_val are valid";
    res = MP_SetControlsPeer(&f_in_id, slim_false);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetControlsPeer: inout_instance is valid and out_val is null";
    res = MP_IsControlsPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_SetControlsPeer: inout_instance and out_val are valid";
    res = MP_IsControlsPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Controls"));
}

static void MediaPlayer_Volume(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_double out_val;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Volume"));

    Msg1 = (UBYTE*) "MP_SetVolumePeer: inout_instance and in_val are valid";
    res = MP_SetVolumePeer(&f_in_id, 30.0);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetVolumePeer: inout_instance is valid and out_retval is null";
    res = MP_GetVolumePeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetVolumePeer: inout_instance and out_retval are valid";
    res = MP_GetVolumePeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Volume"));
}

static void MediaPlayer_Mute(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_bool   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_Mute"));

    Msg1 = (UBYTE*) "MP_SetMutedPeer: inout_instance and in_val are valid";
    res = MP_SetMutedPeer(&f_in_id, slim_false);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsMutedPeer: inout_instance is valid and out_retval is null";
    res = MP_IsMutedPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_IsMutedPeer: inout_instance and out_retval are valid";
    res = MP_IsMutedPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_Mute"));
}

static void MediaPlayer_VideoWidthHeight(void)
{
    MP_E        res     = MP_E_INVALID_VALUE;
    slim_word   out_val = slim_false;
    UBYTE       *Msg1, *Msg2;

    NF_ENTRY_DBG(("MediaPlayer_VideoWidthHeight"));

    Msg1 = (UBYTE*) "MP_GetVideoWidthPeer: inout_instance is valid and out_retval is null";
    res = MP_GetVideoWidthPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetVideoWidthPeer: inout_instance and out_retval are valid";
    res = MP_GetVideoWidthPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetVideoHeightPeer: inout_instance is valid and out_retval is null";
    res = MP_GetVideoHeightPeer(&f_in_id, slim_nil);
    Msg2 = (UBYTE*) ((res != MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "MP_GetVideoHeightPeer: inout_instance and out_retval are valid";
    res = MP_GetVideoHeightPeer(&f_in_id, &out_val);
    Msg2 = (UBYTE*) ((res == MP_E_OK)? "PASSED" : "FAILED");
    MediaPlayer_PrintResult(Msg1, Msg2);

    NF_EXIT_DBG(("MediaPlayer_VideoWidthHeight"));
}
#endif /* CUNIT_FRAME_WORK */

