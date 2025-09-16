/* copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************
*
*  Project Name               :  
*  Task/Module Name           :  XTV
*  File Name                  :  http_nonts_play.h
*  Author                     :  prashanth
*  Description                :  Provides API to Uplayer to play non TS content.
******************************************************************************/

#ifndef _HTTP_NONTS_PLAY_H_
#define _HTTP_NONTS_PLAY_H_

#include "uplayer.h"
#include "uplugin.h"

/* A playback handle */
typedef int HTTP_NON_TS_PLAY_HANDLE;

/* illegal playback handle value */
#define HTTP_NON_TS_PLAY_HANDLE_ILLEGAL                         (-1)

/* Maximum number of httpNonTsPlay sessions */
#define HTTP_NON_TS_PLAY_MAX_HANDLES_NUM                         2

PUBFUNC XSTATUS HTTPNonTSPlay_Init(void);

PUBFUNC XSTATUS HTTPNonTSPlay_Term(_in_ XBOOL term_fsm);

PUBFUNC XSTATUS HTTPNonTSPlay_DebugDisplay(void);

PUBFUNC XSTATUS HTTPNonTSPlay_Notify(_in_ E_PSC_EVENT event,
                                     _in_ PSC_EVENT_DATA* pEventData);

PUBFUNC XSTATUS HTTPNonTSPlay_ReceiveMsg (_in_ XMSG* msg);

PUBFUNC STATUS HTTPNonTSPlay_Start(PLUGIN_SESSION_START_PARAM* start_param,
                                   PLAYER_SESSION_HANDLE* phandlePlugin);

PUBFUNC XSTATUS HTTPNonTSPlay_Stop(_in_ PLAYER_SESSION_HANDLE play_handle,
                                   PLAYER_STOP_MODE stop_mode,
                                   ULONG errorcode);

PUBFUNC STATUS HTTPNonTSPlay_GetDuration(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        LONG* position);

PUBFUNC XSTATUS HTTPNonTSPlay_SetSpeed(_in_ PLAYER_SESSION_HANDLE play_handle,
                                       _in_ XLONG speed);

PUBFUNC XSTATUS HTTPNonTSPlay_SetPosition(_in_ PLAYER_SESSION_HANDLE play_handle,
                                          PLAYER_OFFSET offset,
                                          LONG position);

PUBFUNC XSTATUS HTTPNonTSPlay_GetSpeed(_in_ PLAYER_SESSION_HANDLE play_handle,
                                       _out_ XLONG* speed);

PUBFUNC STATUS HTTPNonTSPlay_GetPosition(_in_ PLAYER_SESSION_HANDLE play_handle,
                                         _out_ LONG *pPosition);

PUBFUNC STATUS HTTPNonTSPlay_GetConfig(_in_ PLAYER_SESSION_HANDLE play_handle,
                                       _out_ PLAYER_CONFIG_PARAM *pconfig_param);

PUBFUNC STATUS HTTPNonTSPlay_GetNumberOfActiveHandes(_out_ XULONG* num_of_handles);

PUBFUNC XSTATUS HTTPNonTSPlay_GetPlayackInfo(_in_ XCONNECTION xconn, _out_ XCONN_EXT_INFO *xconn_ext_info);


PUBFUNC STATUS HTTPNonTSPlay_GetAdlist(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_AD_LIST *ad_list);

PUBFUNC STATUS HTTPNonTSPlay_GetPlayStatusInfo(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_PLAY_STATUS_INFO *play_status_info);

PUBFUNC STATUS HTTPNonTSPlay_GetPlayerMetaData(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_METADATA *player_metadata);

PUBFUNC STATUS HTTPNonTSPlay_GetBufferProgressMetadata(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_BUFFER_PROGRESS_METADATA *player_buffer_progress_metadata);


#endif /* _HTTP_NONTS_PLAY_H_ */
