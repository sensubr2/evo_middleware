#include "../inc/vnc_if.h"

VNC_STATUS my_ret_status = 0;
VNC_STATUS my_server_status = 0;
VNC_STATUS my_server_status_ret= 0;

void setMyVNCRetStatus(SYSTEM_STATUS my_stat) 
{
	my_ret_status= my_stat;
	return;
}

void setMyVNCServerStatusRet(SYSTEM_STATUS my_stat) 
{
	my_server_status_ret= my_stat;
	return;
}

void setMyVNCServerStatus(VNC_STATUS my_stat) 
{
	my_server_status= my_stat;
	return;
}

SYSTEM_STATUS VNC_IF_RegisterCallback(uint32_t valid_callback_flags, VNC_IF_Callback *callback)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_ServerInit(VNC_IF_InitParams *init_params_p)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_GetServerStatus(VNC_IF_SERVER_STATUS *server_status)
{
	printf("HERE 1\n");
	printf("HERE 1\n");
	*server_status = my_server_status;
		printf("HERE 2\n");
			printf("HERE 2\n");
	return my_server_status_ret;
}

SYSTEM_STATUS VNC_IF_ServerStart(void)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_ServerStop(void)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_UpdateDirtyRectangles(uint32_t nb_rectangles, VNC_IF_Rectangle *rect)

{
	return my_ret_status;
}


SYSTEM_STATUS VNC_IF_GetSessionInfo(uint16_t *nb_session,VNC_IF_SessionID *session_id)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_ServerTerm(void)
{
	return my_ret_status;
}

SYSTEM_STATUS  VNC_IF_UpdateScreenInfo(VNC_IF_ScreenInfo *screen_info)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_NotifyFBUpdateComplete(uint32_t fb_update_request_id, uint32_t fb_update_status)
{
	return my_ret_status;
}

SYSTEM_STATUS VNC_IF_SendBellMsg(VNC_IF_SessionID *session_id)
{
	return my_ret_status;
}
SYSTEM_STATUS VNC_IF_SendServerCutMsg(char *server_cut_msg)
{
	return my_ret_status;
}


