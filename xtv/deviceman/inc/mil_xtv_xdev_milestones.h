#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID 		MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID 	_MIL_G_XDEV

typedef enum XTV_XDEV_MILESTONES_
{
    /*Deviceman init status*/
    DEVICEMAN_INIT__STATUS_d = 1,
	/*Register new client to device manager*/
	DEVICEMAN_REGISTER_CLIENT__CLIENT_NAME_s_NOTIFY_DEVICES_x_CLIENT_HANDLE_x,
	/*Unregister client from device manager*/
	DEVICEMAN_UNREGISTER_CLIENT__CLIENT_HANDLE_x,
    /*The power state change from the disk/client point of view*/
    DEVICEMAN_POWER_NEED_CHANGE__CLIENT_HANDLE_x_DEVICE_x_POWER_NEED_d,
    /*The Deviceman really changes power state*/
    DEVICEMAN_POWER_STATE_CHANGED__DEVICE_x_PREVIOUS_STATE_d_NEW_STATE_d
} XTV_XDEV_MILESTONES;

