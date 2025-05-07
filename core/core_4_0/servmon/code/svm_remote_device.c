/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svm_client_device.c
*  Author              :  Content Streaming / Gaurav
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "hdiipstr.h"
#ifdef CDI
#include "hdishim_av.h"
#include "shimip.h"
#endif


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicc.h"
#include "apicontext.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT    /* ULive01481504 */
#include "apievent.h"
#include "apidbm.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apirtc.h"
#include "locator.h"



/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "strlib.h"
#include "cmi_cmm.h"
#include "netutils.h"
#include "ip_util.h"
#include "power_mgr.h"
#include "dbm_svm.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "svmar.h"
#include "intevent.h"
#include "svmxconn.h"
#include "context.h"
#include "svm_remote_device.h"

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined (ENABLE_MEDIA_GATEWAY)

static SVM_REMOTE_DEVICE  f_remote_devices[SVM_MAX_REMOTE_DEVICE];
static USHORT num_remote_devices;

#define SVM_CLIENT_DEVICE_ID_PREFIX     0x40
#define SVM_CLIENT_DEVICE_INDX_TO_ID(__INDX__)      ((__INDX__) + SVM_CLIENT_DEVICE_ID_PREFIX)
#define SVM_CLIENT_DEVICE_ID_TO_INDX(__ID__)        ((__ID__) - SVM_CLIENT_DEVICE_ID_PREFIX)

/*******************************************************************************
 *
 *  Function Name : SVM_GetNumRemoteClients
 *  Description   : This function gets  number of connected client 
 *
 *
 *
 *  Parameters     : pointer for num_client_connected
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS  SVM_GetNumRemoteClients(USHORT *num_client_connected)
{
    STATUS  status = NOT_OK;
    
    if(num_client_connected == NULL)
      return status;

    XCGetLock();
    
    *num_client_connected = num_remote_devices;
     status = OK;
    
    XCFreeLock();
    return status;
}
/*******************************************************************************
 *
 *  Function Name : SVM_GetRemoteClientsInfo
 *  Description   : This function gets  client device to remote device list
 *
 *
 *
 *  Parameters     : num_client_connected, remote_client_info
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS  SVM_GetRemoteClientsInfo(USHORT *num_client_connected,REMOTE_CLIENT_INFO *remote_client_info)
{

    STATUS  status = NOT_OK;
    int i = 0;
    int j = 0;
    
    if(num_client_connected == NULL)
      return status;
    
    XCGetLock();
    
    if(remote_client_info != NULL)
    {
      for (i=0;i<SVM_MAX_REMOTE_DEVICE;i++)
      {
          if(*num_client_connected == j)
             break;
          if (f_remote_devices[i].dev_name[0]!= 0)
          {
              strcpy(remote_client_info[j].dev_name,f_remote_devices[i].dev_name);
              strcpy(remote_client_info[j].dev_ip,f_remote_devices[i].dev_ip);
              j++;
          }
      }
    }
    *num_client_connected = num_remote_devices;
    status = OK;

    XCFreeLock();
	
    return status;
}
/*******************************************************************************
 *
 *  Function Name : SVM_AddRemoteDevice
 *  Description   : This function adds a client device to remote device list
 *
 *
 *
 *  Parameters     : new_client, client_dev_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_AddRemoteDevice(SVM_REMOTE_DEVICE *new_client, SVM_REMOTE_DEVICE_ID *client_dev_id)
{
    int i;
    STATUS  status = NOT_OK;

    *client_dev_id = SVM_REMOTE_DEVICE_ID_INVALID;

    XCGetLock();
    for (i=0;i<SVM_MAX_REMOTE_DEVICE;i++)
    {
        if (f_remote_devices[i].dev_name[0] == 0)
        {
            memcpy (&f_remote_devices[i], new_client, sizeof (SVM_REMOTE_DEVICE));
            *client_dev_id = SVM_CLIENT_DEVICE_INDX_TO_ID(i);
            num_remote_devices++;
            status = OK;
            break;
        }
    }
    XCFreeLock();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_RemoveRemoteDevice
 *  Description   : This function removes a client device from the list
 *
 *
 *
 *  Parameters     : client_dev_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_RemoveRemoteDevice(SVM_REMOTE_DEVICE_ID client_dev_id)
{
    STATUS  status = NOT_OK;
    int indx;

    indx = SVM_CLIENT_DEVICE_ID_TO_INDX(client_dev_id);

    XCGetLock();
    if ((0<=indx) && (indx<SVM_MAX_REMOTE_DEVICE))
    {
        f_remote_devices[indx].dev_name[0] =0; 
        f_remote_devices[indx].dev_ip[0] = 0;
        num_remote_devices--;
        status  = OK;
    }
    XCFreeLock();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_GetRemoteDeviceInfo
 *  Description   : This function returns the remote device info
 *
 *  Parameters     : client_dev_id, client_dev
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_GetRemoteDeviceInfo(SVM_REMOTE_DEVICE_ID client_dev_id, SVM_REMOTE_DEVICE **client_dev)
{
    STATUS  status = NOT_OK;
    int indx;

    indx = SVM_CLIENT_DEVICE_ID_TO_INDX(client_dev_id);

    if ((0<=indx) && (indx<SVM_MAX_REMOTE_DEVICE))
    {
        *client_dev = &f_remote_devices[indx];
        status  = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_GetRemoteDeviceIdByDeviceName
 *  Description   : This function returns the remote device id
 *
 *  Parameters     : device_name, remote_dev_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_GetRemoteDeviceIdByDeviceName(UBYTE *device_name, SVM_REMOTE_DEVICE_ID *remote_dev_id)
{
    int indx;
    STATUS  status = NOT_OK;

    *remote_dev_id = SVM_REMOTE_DEVICE_ID_INVALID;

    for (indx=0;indx<SVM_MAX_REMOTE_DEVICE;indx++)
    {
        if (strcmp((char *)device_name,(char *)(f_remote_devices[indx].dev_name)) == 0)
        {
            *remote_dev_id = SVM_CLIENT_DEVICE_INDX_TO_ID(indx);
            status = OK;
            break;
        }
    }

    return status;
}
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO || ENABLE_MEDIA_GATEWAY */

