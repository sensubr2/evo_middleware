/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            :  Cisco Verifier Process
*  Task/Module Name    :
*  File Name                  :   main.c
*  Author                       :
*  Originated                  :
*
*  Description                 :
*
*                                   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Sivakumar Arumugam     $$Date:   Jan 07 2014 12:03:00  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "verifier_common.h"
#include "process.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "verifier_client.h"
#ifdef NSK2_NEXUS
#include "nsk2hdi.h"
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/
/****************************************Defines*********************************/
#ifdef FEATURE_VGC_SESSION_SUPPORT
#define VERIFIER_CLIENT_THREAD      "VERIFIER_CLIENT_THREAD"

static SYSTEMUTIL_THR_Thread_t f_verifier_client_thread = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE msgqhndl;

extern SYSTEMUTIL_CTX_Context  gverifier_server_context;

SYSTEM_STATUS Verifier_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
    const char *thread_name, void *(*start_routine)(void* routine_args),
    void *arg, uint32_t detatch_state);

#endif /*FEATURE_VGC_SESSION_SUPPORT*/

#ifdef VR_PROCESS_DEBUG
#define VERIFIER_PROC_DBG(params)         printf("[VERIFIERPROC ] "); printf params; printf("\n")
#define VERIFIER_PROC_ERROR_DBG(params)   printf("[VERIFIERPROC ERROR] "); printf params; printf("\n")
#else
#define VERIFIER_PROC_DBG(params)
#define VERIFIER_PROC_ERROR_DBG(params)
#endif/*VR_PROCESS_DEBUG*/

#ifdef FEATURE_VGC_SESSION_SUPPORT
/*VG_INIT_STAGE Stages*/
#define VG_INIT_STAGE			  0x01U /*!<  @brief VG (CADRM) may interact with OS, Drivers and system components*/
#define VG_ACTIVE_STAGE			  0x03U /*!<  @brief VG (CADRM) may interact with all MW components */
#define VG_RUN_STAGE			     0x04U /*!<  @brief MW Components may interact with VG(CADRM)*/
#define VG_SUSPEND_RESUME_STAGE		      0x05U /*!<  @brief VG (CADRM) shall enter resume from suspended mode*/
/*End of VG_INIT_STAGE Stages*/
/*VG_TERM_STAGE Stages*/
#define VG_STANDBY_STAGE		0x10U /*!<  @brief VG (CADRM) shall enter standby mode.*/
#define VG_SHUTDOWN_STAGE		0x11U /*!<  @brief All resources used by VG (CADRM) shall be released  */
#define VG_SUSPEND_STANDBY_STAGE		0x12U /*!<  @brief VG (CADRM) shall enter standby suspended mode*/
/*End of VG_TERM_STAGE Stages*/
#define VG_STAGE_COMPLETED		0x00U

typedef unsigned long VG_STATUS;   /*!<  @brief VG API interface return status */
typedef unsigned long VG_ULONG;   /*!<  @brief VG API interface return status */
typedef unsigned char  VG_UBYTE;   /*!<  @brief VG API interface return status */

VG_STATUS VGSS_InitCallback(VG_ULONG stage, VG_ULONG init_status);
VG_STATUS VGSS_TermCallback(VG_ULONG stage, VG_ULONG term_status);
#endif /*FEATURE_VGC_SESSION_SUPPORT*/

/*****************************************************************************
 Global Variables
 ****************************************************************************/
   SYSTEMUTIL_CTX_Context               gverifier_client_context;
   extern    int gVerifierClientCount ;

/*****************************************************************************
 Externals
 ****************************************************************************/

 void APIVerifierMWClientCreate (void);


SYSTEM_STATUS VerifierProc_CreateClient( uint8_t   *process_name,uint8_t  *server_process_name,uint8_t *interface_name ,uint32_t server_index ,IPCUTIL_RequestHandler callback,VERIFIER_COMM_IPC_COMPONENT_ID comp_id, IPCUTIL_CLIENT_HANDLE *handle);

extern IPCUTIL_CLIENT_HANDLE ver_startup_handle;
extern IPCUTIL_CLIENT_HANDLE N3T008_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T009_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T002_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE RECCTL_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T044_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE CA_META_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE SSFAPI_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T309_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T060_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE OFS_client_mw_handle;

#ifdef FEATURE_MASTER_SLAVE
extern IPCUTIL_CLIENT_HANDLE N3T582_client_mw_handle;
#endif

/* For fixing Warning Type - [-Wmissing-prototypes] */
//#ifndef ENABLE_LP64_SUPPORT
extern SYSTEM_STATUS Client_Listener_Callback(uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);
//#endif

SYSTEM_STATUS VerifierProc_StartupClientListener(uint32_t msgId,
                                              uint8_t *message,
                                              uint32_t messageLen,
                                              IPCUtil_Message *msg);

SYSTEM_STATUS VC_EventListener();


/*******************************************************************************
 *  Function Name : APIVerifierMWClientCreate
 *  Description   :  This api is used to create a verifier client for MW process(all verifier related interfaces )
 *
 *
 *  Parameters    : Params passed arc and argc
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
void APIVerifierMWClientCreate (void)
{
    SYSTEM_STATUS                   status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE       cfg_file;
    uint32_t                                 bufferlen;
    uint8_t                                  process_name[VERIFIER_MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
    uint8_t                                  server_process_name[VERIFIER_MAX_IPC_NAME_LENGTH]= {0};
    uint8_t                                  interface_name[VERIFIER_MAX_IPC_NAME_LENGTH] ={0};
    uint32_t                                 server_index = 0;

    VERIFIER_PROC_DBG(("APIVerifierMWClientCreate: Enter"));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read VERIFIER_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              MW_PROCESS_CONFIG_SECTION_ID,
                                              "MW_SERVER_VERIFIER_COMP_NAME_INDEX",
                                              &server_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read MW_SERVER_VERIFIER_COMP_NAME_INDEX process name \n"));
            break;
        }


        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_CASM_T008_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name, server_process_name, interface_name, server_index, Client_Listener_Callback, VERIFIER_CASM_T008_COMPONENT, &N3T008_client_mw_handle))
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_CASM_T009_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_CASM_T009_COMPONENT, &N3T009_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_CASM_T002_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_CASM_T002_COMPONENT, &N3T002_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_CASM_T044_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_CASM_T044_COMPONENT, &N3T044_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_CASM_T060_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_CASM_T060_COMPONENT, &N3T060_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

#ifdef FEATURE_MASTER_SLAVE
        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_DRV_T582_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read MW_PROCESS_DRV_T582_INF_KEY_ID interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_DRV_T582_COMPONENT, &N3T582_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }
#endif

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_RECTL_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_RECTL_COMPONENT, &RECCTL_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_OFS_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }


        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_OFS_COMPONENT, &OFS_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_MDI_XT058_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_MDI_XT058_COMPONENT, &CA_META_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_AMS_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_AMS_COMPONENT, &SSFAPI_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_IENGINE_T309_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,VERIFIER_IENGINE_T309_COMPONENT, &N3T309_client_mw_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierMWClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        /*Close the configuration file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file);

    }while(FALSE);

    VERIFIER_PROC_DBG(("APIVerifierMWClientCreate: Exit"));

    return;
}

/*******************************************************************************
 *  Function Name : VerifierProc_CreateClient
 *  Description      :  This api is used to create a verifier processor client
 *
 *
 *  Parameters     : Params passed arc and argc
 *  Changes         :
 *  Returns           : Will run till the execution terminate
 ******************************************************************************/
SYSTEM_STATUS VerifierProc_CreateClient( uint8_t   *process_name,uint8_t  *server_process_name,uint8_t *interface_name ,uint32_t server_index,IPCUTIL_RequestHandler callback,VERIFIER_COMM_IPC_COMPONENT_ID comp_id, IPCUTIL_CLIENT_HANDLE *handle)
{
    SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;

    OSEnterCritical();

    do
    {
      int ret = -1;
      uint8_t                 clientthread_infoname[4*VERIFIER_MAX_IPC_NAME_LENGTH];
      IPC_ComponentVersion componentVersion;
      IPC_CLIENT_INFO ipc_client_info_v;

      VERIFIER_PROC_DBG(("VerifierProc_CreateClient: Enter"));
      strcpy((char *) ipc_client_info_v.process_name , (char *) process_name);
      strcpy((char *) ipc_client_info_v.server_process_name , (char *) server_process_name);
      strcpy((char *) ipc_client_info_v.interface_name , (char *) interface_name);

      ipc_client_info_v.server_comp_name_index = server_index;
      ipc_client_info_v.version = (uint32_t)getpid();
      ipc_client_info_v.req_handler =  callback;
      ipc_client_info_v.event_handle = VC_EventListener;

      *handle = IPCClient_Create(&ipc_client_info_v);

      if (*handle	== -1)
      {
         VERIFIER_PROC_DBG(("VerifierProc_CreateClient IPCCLIENT_Create() Failed"));
      }
      else
      {
        VERIFIER_PROC_DBG(("VerifierProc_CreateClient IPCCLIENT_Create() Success"));
        status =   IPC_CLIENT_STATUS_OK;

       ++gVerifierClientCount;
      }

      VERIFIER_PROC_DBG(("VerifierProc_CreateClient: Exit"));

    }while(FALSE);

    OSExitCritical();


    return status;
}


/*******************************************************************************
 *  Function Name : VerifierProc_StartupClientListener
 *  Description      :  This api is used as the IPC CLient listener for processing request from Server
 *
 *
 *  Parameters     : Params passed arc and argc
 *  Changes         :
 *  Returns           : Will run till the execution terminate
 ******************************************************************************/


 SYSTEM_STATUS VerifierProc_StartupClientListener(uint32_t msgId,
                                              uint8_t *message,
                                              uint32_t messageLen,
                                              IPCUtil_Message *msg)
{
   SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_OK;
   uint8_t *message_local = NULL;
  VERIFIER_INTERNAL_CLIENT_INFO* clientinfo = NULL;

  switch(msgId)
  {
     case IPC_PROC_EVENT_INIT:
     {
         static int second_time_check = 0;

         if (!second_time_check)
         {
             second_time_check = 1;
             VERIFIER_PROC_DBG(("VerifierProc_StartupClientListener: Processing IPC_PROC_EVENT_INIT"));

             /*Create Verifier Server and register all interfaces*/
             VerifierIPC_CreateServerForMW();
#ifdef FEATURE_VGC_SESSION_SUPPORT
             VerifierIPC_CreateVerifierControlServer();
#endif /*FEATURE_VGC_SESSION_SUPPORT*/
             /*Create Verifier client for MW Server interfaces*/
             APIVerifierMWClientCreate();
         }
         else
         {
             VERIFIER_PROC_DBG(("ERROR! 2nd call to VerifierProc_StartupClientListener with IPC_PROC_EVENT_INIT\n"));
         }
    }
    break;

      case IPC_PROC_EVENT_RUN:
      {
        	VERIFIER_PROC_DBG(("VerifierProc_StartupClientListener: Processing IPC_PROC_EVENT_RUN"));
      }
         break;

    default:
         VERIFIER_PROC_ERROR_DBG(("VerifierProc_StartupClientListener: Invalid Message ID"));
         status  = SYSTEMUTIL_STATUS_FAILED;
         break;
  }

  VERIFIER_PROC_DBG(("VerifierProc_StartupClientListener: Exit"));

   return status;
}


/*Dummy callback */
SYSTEM_STATUS VC_EventListener()
{
    VERIFIER_PROC_DBG(("VC_EventListener Dummy callback executed"));
    return SYSTEMUTIL_STATUS_OK;
}

#ifdef FEATURE_VGC_SESSION_SUPPORT

void Verifier_Client_PostMsgToThread ( VR_CLIENT_THREAD_HANDLE_MSG_Q *msg, int msgsize)
{
    SYSTEM_STATUS status;

    VERIFIER_PROC_DBG(("Verifier_Client_PostMsgToThread::msg->event[%d]",msg->event));

    status = SYSTEMITC_API_PostEvent(&msgqhndl, msg->event, msg, msgsize);

    if (status!=SYSTEMITC_OK)
    {
        VERIFIER_PROC_ERROR_DBG(("Verifier_Client_PostMsgToThread:: Msg posting failed %d", status ));
    }
    return;
}


VG_STATUS VGSS_InitCallback(VG_ULONG stage, VG_ULONG init_status)
{
    VG_STATUS ret_status;
    VR_CLIENT_THREAD_HANDLE_MSG_Q  msg;

    VERIFIER_PROC_DBG(("VGSS_InitCallback:stage:0x%x  init_status:0x%x",stage,init_status));

    if((VG_INIT_STAGE == stage) &&(VG_STAGE_COMPLETED == init_status))
    {
        VERIFIER_PROC_DBG(("VGSS_InitCallback:Posting for  VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_INIT_COMPLETE::time[%u]",OSTimeGet()));

        msg.event = VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_INIT_COMPLETE;
        Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
    }

    if((VG_ACTIVE_STAGE == stage) &&(VG_STAGE_COMPLETED == init_status))
    {
        VERIFIER_PROC_DBG(("VGSS_InitCallback:Posting for  VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_ACTIVE_COMPLETE:: time[%u]",OSTimeGet()));

        msg.event = VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_ACTIVE_COMPLETE;
        Verifier_Client_PostMsgToThread(&msg, sizeof(msg));

    }

    if((VG_RUN_STAGE == stage) &&(VG_STAGE_COMPLETED == init_status))
    {
        VERIFIER_PROC_DBG(("VGSS_InitCallback:Posting for  VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_RUN_COMPLETE:: time[%u]",OSTimeGet()));

        msg.event = VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_RUN_COMPLETE;
        Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
    }

    if((VG_SUSPEND_RESUME_STAGE == stage) &&(VG_STAGE_COMPLETED == init_status))
    {
        VERIFIER_PROC_DBG(("VGSS_InitCallback: Got stage as VG_SUSPEND_RESUME_STAGE :: time[%u]",OSTimeGet()));
    }

    return 0;
}

VG_STATUS VGSS_TermCallback(VG_ULONG stage, VG_ULONG term_status)
{
	VG_STATUS ret_status;
    VR_CLIENT_THREAD_HANDLE_MSG_Q  msg;

    VERIFIER_PROC_DBG(("VGSS_TermCallback:stage:0x%x  term_status:0x%x",stage,term_status));

    if((VG_STANDBY_STAGE == stage) &&(VG_STAGE_COMPLETED == term_status))
    {
        VERIFIER_PROC_DBG(("VGSS_TermCallback:Posting for  VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY_COMPLETE::time[%u]",OSTimeGet()));

        msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY_COMPLETE;
        Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
    }

    if((VG_SHUTDOWN_STAGE == stage) &&(VG_STAGE_COMPLETED == term_status))
    {
        VERIFIER_PROC_DBG(("VGSS_TermCallback:Posting for  VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT_COMPLETE::time[%u]",OSTimeGet()));

        msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT_COMPLETE;
        Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
    }

	return 0;
}

/* Method to Create event queue to post messages Veirifer Client Thread handler */
void Verifier_ClientCreateMessageQueue(void)
{
    SYSTEM_STATUS  status;

    VERIFIER_PROC_DBG(("Verifier_ClientCreateMessageQueue::entry"));

    status = SYSTEMITC_API_Init();

    VERIFIER_PROC_DBG(("Verifier_ClientCreateMessageQueue:SYSTEMITC_API_Init::status[%d]",status));

    status = SYSTEMITC_API_CreateEventQueue(&msgqhndl);
    if(status!=SYSTEMITC_OK)
    {
        VERIFIER_PROC_ERROR_DBG(("Verifier_ClientCreateMessageQueue: event queue create Failed"));
    }
    VERIFIER_PROC_DBG(("Verifier_ClientCreateMessageQueue::exit::status[%d]",status));
}

void *Verifier_ClientThreadHandler( void *arg )
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t pl_size;
#else
    uint32_t event;
    uint32_t pl_size;
#endif /*ENABLE_LP64_SUPPORT*/
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];

    SYSTEM_STATUS status = SYSTEMITC_OK;
    VG_STATUS ret_status = 0;
    VR_CLIENT_THREAD_HANDLE_MSG_Q *msg;
#ifdef NSK2_NEXUS
    NSK2HDI_STATUS nsk_status = NSK2HDI_STATUS_FAILED;
#endif

    while (TRUE)
    {
        status = SYSTEMITC_API_PendEvent(&msgqhndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            VERIFIER_PROC_ERROR_DBG(("Verifier_ClientThreadHandler:: Invalid Msg received"));
            continue;
        }

        /* Read event*/
        pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&msgqhndl, &event,
            (uint8_t *)pl, &pl_size);

        if (status != SYSTEMITC_OK)
        {
            VERIFIER_PROC_ERROR_DBG(("Verifier_ClientThreadHandler:: ReadEvent Failed"));
            continue;
        }

        msg = (VR_CLIENT_THREAD_HANDLE_MSG_Q*)pl;

        switch (msg->event)
        {
            case VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_INIT_COMPLETE:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_INIT_COMPLETE"));
                ret_status = VG_Init(VG_ACTIVE_STAGE, VGSS_InitCallback);

                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_ACTIVE_COMPLETE:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_ACTIVE_COMPLETE"));
                ret_status = VG_Init(VG_RUN_STAGE, VGSS_InitCallback);

                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_RUN_COMPLETE:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_RUN_COMPLETE"));
                Verifier_Server_IPCSendVGInitComplete();

                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_INIT:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_INIT"));
#ifdef NSK2_NEXUS
                NSK2HDX_Usrlib_Init(0, NULL, NULL);
                nsk_status = NSK2HDI_CaMasterDevice_Init();
#endif
                ret_status = VG_Init(VG_INIT_STAGE, VGSS_InitCallback);
                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT"));
                ret_status = VG_Shut(VG_SHUTDOWN_STAGE, VGSS_TermCallback);
                /*After this call - we should not wait for the event shutdown complete, that event wont come becuase VG is already is shutdown*/
                Verifier_Server_IPCSendVGTermComplete();

                break;
            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY"));
                ret_status = VG_Shut(msg->data, VGSS_TermCallback);
                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY_COMPLETE:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY_COMPLETE"));
                Verifier_Server_IPCSendVGStandByComplete();
                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT_COMPLETE:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT_COMPLETE"));
                break;

            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_NW_STATUS:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_NW_STATUS"));
                UpdateAndNotify_NW_Status(msg->data);
                break;

#ifdef NSK2_NEXUS /*This code will be removed once VGV approach to pass parser band is finalized*/
            case VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_NEXUS_PARSER_BAND:
                VERIFIER_PROC_DBG(("Verifier_ClientThreadHandler:: VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_NEXUS_PARSER_BAND"));
                NSKUsrlib_SetParserBand((unsigned long) msg->data);
                break;
#endif

            default:
                VERIFIER_PROC_ERROR_DBG((" Verifier_ClientThreadHandler::Invalid Event"));
                break;
        }
    }
    return 0;
}

SYSTEM_STATUS Verifier_Client_ThreadCreateForVGV(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;

    VERIFIER_PROC_DBG(("Verifier_Client_ThreadCreateForVGV::enter"));
    Verifier_ClientCreateMessageQueue();

    status = Verifier_ThreadCreate( &f_verifier_client_thread, VERIFIER_CLIENT_THREAD,
                    Verifier_ClientThreadHandler, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);

    VERIFIER_PROC_DBG(("Verifier_Client_ThreadCreateForVGV::exit::status[%d]",status));

    return status;
}


SYSTEM_STATUS Verifier_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
    const char *thread_name, void *(*start_routine)(void* routine_args),
    void *arg, uint32_t detatch_state)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;

   VERIFIER_PROC_DBG(("Verifier_ThreadCreate"));

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread,
        IPCUTIL_CONFIG_FILENAME, thread_name)))
    {
        VERIFIER_PROC_ERROR_DBG(("Verifier_ThreadCreate: Failed to set Thread param config file"));
        return status;
    }
    else
    {
        VERIFIER_PROC_DBG(("Verifier_ThreadCreate: Task:%s, Priority:%d, StackSize:%d",
            thread_name, thread->prio, thread->stacksize));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(thread, detatch_state)))
    {
        VERIFIER_PROC_ERROR_DBG(("Verifier_ThreadCreate: Failed to set detach state"));
        return status;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(thread, thread_name, start_routine,
            arg, gverifier_server_context)))
    {
        VERIFIER_PROC_ERROR_DBG(("Verifier_ThreadCreate: System util thread create Failed"));
        return status;
    }
    else
    {
        VERIFIER_PROC_DBG(("Verifier_ThreadCreate: Task:%s Created", thread_name));
    }

    status = SYSTEMCONFIG_STATUS_OK;

    return status;
}

#endif/*FEATURE_VGC_SESSION_SUPPORT*/


