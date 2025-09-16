#include "xdebug_ng.h"
#include "xdb_common.h"
#include "dbpower.h"
#include "xdevman_xtv.h"
#include "deviceman.h"
#include "pscser_common.h"
#include "xinit_int.h"

#ifndef NO_POWER_SAVE

XDEBUG_DEFINE_FILE(__FILE__, XDB)

static XDEVMAN_USER_HANDLE		DbPowerClientHandle;

static void		DbPowerResolveNeed(XDB_DEVICE_TYPE xdb_device_type);


#define GET_SEM		DBUTIL_GetSem(DBUTIL_POWERSEM);
#define RELEASE_SEM	DBUTIL_ReleaseSem(DBUTIL_POWERSEM);
/* message macros */
#define DISK_POWER_ON info.l[0]
#define WAIT_TIME (60)
extern XDB_DEVICE xdb_dev[XDB_DEVICE_LAST];

static void DbPowerResolveNeed(XDB_DEVICE_TYPE xdb_device_type)
{
    XDEBUG_DEFINE_FUNC(DbPowerResolveNeed)

	XBOOL	current_need;
	XSTATUS status;
	XDEVMAN_LOGICAL_DEVICE_HANDLE handle = xdb_dev[xdb_device_type].p_info->handle;
	XULONG nTimeout = WAIT_TIME * 1000;
	XDEVMAN_DEVICE_NEED pDeviceNeed;

	XSTATUS pwr_status = XDEVMAN_GetDeviceNeed(DbPowerClientHandle, handle, &pDeviceNeed);
	current_need = I2XBOOL(pwr_status != X_OK || pDeviceNeed == XDEVMAN_DEVICE_NEED_SHARE);

	if (current_need != XTRUE) {

		status = XDEVMAN_SetDeviceNeed(DbPowerClientHandle, handle, XDEVMAN_DEVICE_NEED_SHARE);

		//XDEBUG_ASSERT (status == X_OK);

		// if we have just asserted a need,
		// wait until disk power is on

		if (status == X_OK) {

			status = XDEVMAN_WaitForDeviceIsReadyForUser(DbPowerClientHandle, handle, nTimeout);

			XDEBUG_ASSERT (status == X_OK);
		}
	}
}

void _DBPOWER_SetNeed(int increment, XDB_DEVICE_TYPE xdb_device_type)
{
    XDEBUG_DEFINE_FUNC(_DBPOWER_SetNeed)

	GET_SEM

	xdb_dev[xdb_device_type].p_info->power_ref_count += increment;

	XDEBUG_ASSERT ( xdb_dev[xdb_device_type].p_info->power_ref_count >= 0 );
	XDEBUG_ASSERT ( xdb_dev[xdb_device_type].p_info->power_ref_count < 100 );

    if (xdb_dev[xdb_device_type].p_info->power_ref_count > 0)
        DbPowerResolveNeed(xdb_device_type);
	else{
		XDEVMAN_SetDeviceNeed(DbPowerClientHandle, xdb_dev[xdb_device_type].p_info->handle, XDEVMAN_DEVICE_NEED_NONE);
	}

	RELEASE_SEM
}

XBOOL DbPowerIsPowerOn (XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle)
{
	XDEBUG_DEFINE_FUNC(DbPowerIsPowerOn)

    XSTATUS                  pwr_status;
	XBOOL	pIsReady;

	pwr_status = XDEVMAN_DeviceIsReadyForUser(DbPowerClientHandle, devHandle, &pIsReady);

    XDEBUG_HIGH_REPORT_1(0u, "powerState = %d\n", pIsReady);

    return (I2XBOOL(pwr_status != X_OK || (pIsReady == XTRUE) ));
}

static void DbpowerDeviceManCallback ( XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, 
										XDEVMAN_STATE_TYPE stateType,
										XUSHORT oldState,
										XUSHORT newState,
										XULONG nData)
/*!<
  \Description: Callback function for device manager notifications to PSC. If disk power state
				has changed - sends notification to PSC.
  \Parameters:
      \- data : User data transfered from device manager (currently null).
      \- eventData1 : Parameter no. 1 from device manager.
      \- eventData2 : Parameter no. 2 from device manager.
  \Returns:
\*----------------------------------------------------------------------------*/
{	
    XDEBUG_DEFINE_FUNC(DbpowerDeviceManCallback)
		
	XMSG msg;
	
	XDEBUG_LOW_REPORT_4(0u, "DeviceManCallback - DevHandle: %x, stateType: %d state: %d was %d\n",devHandle,stateType,newState,oldState);
	(void)nData;

	if(oldState != newState){
		switch(stateType) {
		case XDEVMAN_STATE_TYPE_POWER:
		case XDEVMAN_STATE_TYPE_ACTIVATION:	
			msg.XCLASS = PSC_MSG_CLASS;
			msg.XTYPE = E_PSC_NOTIFY_INTERNAL_XDB_DEVICE_STATE_CHANGE;
			msg.DEV_HANDLE = devHandle;
			msg.STATE_TYPE = stateType;

                     if(stateType == XDEVMAN_STATE_TYPE_ACTIVATION)
                     {
                        if (newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
                        {
                           XTV_SendMessage(&msg);
                        }
                     }
                     else
                     {
			XTV_SendMessage(&msg);
                     }

			break;
        
        case XDEVMAN_STATE_TYPE_DISK_SUSPEND:           
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
		case XDEVMAN_STATE_TYPE_RELEASE_DISK:
#endif
            DEVICEMAN_CommandStatusCallback(DbPowerClientHandle,DEVICEMAN_NOTIFY_COMMAND_TAG(nData),E_COMMAND_STATUS_SUCCESS);
            break;
		default:
			break;
		}
	}
}

XSTATUS DBPOWER_Init(void)
{
    XDEBUG_DEFINE_FUNC(DBPOWER_Init)

	XSTATUS	status = X_OK;

	status = XDEVMAN_AddDevicesNativeUser((XCHAR *)"XDB", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,  
		&DbpowerDeviceManCallback,	0, &DbPowerClientHandle);

	return (status);
}

void DBPOWER_Get_last_device_power_state(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XBOOL *pow_state)
{	
	int i = 0;
	GET_SEM
	*pow_state = XFALSE;
	
	for(i = 0; i < XDB_DEVICE_LAST; i++){
		if(xdb_dev[i].p_info != XNULL && xdb_dev[i].p_info->handle == devHandle){
			*pow_state = xdb_dev[i].p_info->last_power_state;
			break;
		}
	}
	
	RELEASE_SEM
}



void DBPOWER_Set_last_device_power_state(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XBOOL pow_state)
{
	int i = 0;	
	GET_SEM
		
	for(i = 0; i < XDB_DEVICE_LAST; i++){
		if(xdb_dev[i].p_info != XNULL && xdb_dev[i].p_info->handle == devHandle){
			xdb_dev[i].p_info->last_power_state = pow_state;
			break;
		}
	}
	
	RELEASE_SEM
}


XSTATUS DBPOWER_Term(void)
{
	return XDEVMAN_RemoveDevicesUser(DbPowerClientHandle, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
}




#endif
