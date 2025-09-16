#if 1

/*#ifdef __cplusplus
extern "C" {
#endif*/
#include "uplayer.h"
/*#ifdef __cplusplus
}
#endif*/


STATUS PLAYER_RegisterClient (
				_in_ UBYTE * client_name,
				_in_ PLAYER_CLIENT_CALLBACK_FUNC  nCallback,
				_in_ LONG client_data,
				_in_ PLAYER_NOTIFY_EVENT_MASK event_group,
				_out_ PLAYER_CLIENT_HANDLE *hClient )
{
	*hClient = 1;
	return PLAYER_STATUS_OK;
}

STATUS PLAYER_StartSession ( 
				_in_ PLAYER_SESSION_START_PARAM start_param,
				_out_ PLAYER_SESSION_HANDLE *hPlayer )
{
	*hPlayer = 1;
	//return PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE;
	return PLAYER_STATUS_OK;
}

/* 
Returns : PLAYER_STATUS_OK / PLAYER_STATUS_ASYNCHRONOUS
*/
STATUS PLAYER_StopSession ( 
			_in_ PLAYER_SESSION_HANDLE	hPlayer,
			_in_ PLAYER_STOP_MODE		stop_mode,  
			_in_ LONG					stop_reason )
{
	return PLAYER_STATUS_ASYNCHRONOUS;
}
#endif