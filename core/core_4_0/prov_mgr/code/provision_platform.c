/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/**
 * ============================
 * provision_platform.c
 * ============================
 *
 * @Author - Anto Pradiph
 * @Created date - 18-02-2021
 *
 * @brief This file contains the interfaces to communicate with  Xprovisioner library
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "system_common.h"
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "netutils.h"

#include "coredbg.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "xprov_helper.h"
#include "provision_api.h"
#include "provision_init.h"
#include "provision_platform.h"
#include "provision_http.h"
#include "provision_task.h"


#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */


/*Structure to store Provision type  information and callback function pointers used to manage the provision types*/
typedef struct _xProv_InterfaceInfo
{
    XProv_info                     m_xprovInfo;
    xprov_notifyChallenge          m_challengeCb;
    xprov_notifyReset              m_resetCb;
    xprov_notifyBlobSet            m_blobHandledCb;
    xprov_notifyProvisioningStatus m_statusCb;
    xprov_notifyServerStatus       m_serverStatusCb;
    xprov_notifyServerPayload      m_payloadReadyCb;
    xprov_notifyProvisioningUpdate m_updateCb;
} txProv_InterfaceInfo;

/*callback notification function invoked from provision lirary*/
static int32_t  notifyChallenge(const unsigned char *provisioning_name, const unsigned char *challenge, uint32_t size);
static int32_t  notifyBlobStatus(const unsigned char *provisioning_name, uint32_t status, uint32_t initiateCallback,uint32_t callbackPayloadSize, const unsigned char *callbackPayload);
static int32_t  notifyReset(const unsigned char *provisioning_name);
static int32_t  notifyProvisionStatus(const unsigned char *provisioning_name,   uint32_t status);
static int32_t  notifyProvisionServerStatus(const unsigned char *provisioning_name,uint32_t status);
static int32_t  notifyServerPayloadReady(const unsigned char *provisioning_name,const uint32_t server_Payload_Size,const unsigned char *server_Payload);
static void     platformSetInterface(uint8_t  nrProvTypes, XProv_info *pXProv);
static PROVISION_STATUS platformGetInterface(uint8_t* provisioning_name,txProv_InterfaceInfo *pXProv);
int32_t Provision_PlatformGetProvTypes(PROVISION_TYPE * prov_types, uint8_t* no_of_prov_types);
static int32_t notifyUpdateStatus(const unsigned char *provisioning_name, uint32_t status);

static XProvisionerInterfaceV0     f_XProvInterfaceV0= {0, NULL, NULL};
static int32_t f_XProvInterfaceVersion =-1;
static txProv_InterfaceInfo f_txProv[MAX_NO_OF_PROVISIONING_SUPPORTED]={0};
static uint8_t f_nrProvTypes=0;
static uint32_t f_provisionState=XPROV_PROVISIONING_NOT_INITIALIZED;
static XProv_info *f_pProvInfo ={0};

/**
 * @brief platformSetInterface()      store  provision  interface .
 * @param nrProvTypes              number of provisioning types supported.
 * @param pXProv         provisioning type.
 * @return  NONE..
 */
static void  platformSetInterface(uint8_t  nrProvTypes, XProv_info *pXProv)
{
    int32_t provType=0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    for(provType=0;provType<nrProvTypes;provType++,pXProv++)
    {
        f_txProv[provType].m_xprovInfo=*pXProv;
        f_txProv[provType].m_blobHandledCb.provisioningBlobSet=notifyBlobStatus;
        f_txProv[provType].m_challengeCb.challenge=notifyChallenge;
        f_txProv[provType].m_resetCb.confirmProvisioningReset=notifyReset;
        f_txProv[provType].m_serverStatusCb.serverStatus=notifyProvisionServerStatus;
        f_txProv[provType].m_statusCb.provisioningStatus=notifyProvisionStatus;
        f_txProv[provType].m_payloadReadyCb.payloadReady=notifyServerPayloadReady;
        f_txProv[provType].m_updateCb.provisioningUpdate=notifyUpdateStatus;
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "provisoningName provisontype[%d]:%s\n",provType,f_txProv[provType].m_xprovInfo.provisioningName));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}


/**
 * @brief platformGetInterface()      Get  provision  interface .
 * @param provisioning_name              number of provisioning types supported.
 * @param pXProv         provisioning type.
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *              PROVISION_STATUS_FAILED  on failure.
 */
static int32_t  platformGetInterface(uint8_t* provisioning_name,txProv_InterfaceInfo *pXProv)
{
    int32_t provtype=0;
    PROVISION_STATUS ret_status = NOT_OK;
    int32_t match=0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    if((f_provisionState == XPROV_PROVISIONING_INITIALIZED) && (provisioning_name !=NULL) )
    {
        for(provtype=0;provtype<MAX_NO_OF_PROVISIONING_SUPPORTED;provtype++)
        {
            if(strcmp_s(f_txProv[provtype].m_xprovInfo.provisioningName,XPROV_NAME_SIZE, provisioning_name, &match) != EOK)
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed safec strcmp_s for provisioning name ..!!"));
            }
            else
            {
                if(!match)
                {
                   *pXProv=f_txProv[provtype];
                   ret_status = OK;
                   break;
                }
            }
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "EXIT ..!!"));
    return ret_status;
}

/*PROVISION MOCK LIBRARY STUBS */
#ifdef USE_XPROVLIBMOCK_STUB
int32_t xprovisioner_initialize(const int priority)
{
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "DUMMY STUB ..!!"));
   return 0;
}
int32_t xprovisioner_terminate(void)
{
    return 0;
}
int32_t xprovisioner_get_interface_versions(uint32_t *versions)
{
    return 0;
}
int32_t xprovisioner_get_interface(const uint32_t interfaceVersion,
                           void *ptrInterface)
{
    return 0;
}
#endif


/**
 * @brief   Provision_PlatformInit Provision Library initialize
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformInit(uint32_t  thread_priority)
{
    int32_t xreturn = NOT_OK;
    int32_t  version = -1;
    XProvisionerInterfaceV0 XprovInterfaceV0 = {0, NULL, NULL};
    uint8_t nrProvTypes=0;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    xreturn =  xprovisioner_initialize(thread_priority);
    if(xreturn != OK)
    {
       PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_initialize() failed  with errno=%d",xreturn));
    }
    else
    {
       PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_initialize() Sucess"));
       xreturn =  xprovisioner_get_interface_versions(&version);
       if(xreturn != OK)
       {
          PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_get_interface_versions() failed  with errno=%d",xreturn));
       }
       else
       {
             PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_get_interface_versions() Sucess"));
             if((version == XPROV_INTERFACE_V0))
             {
                            /*For Interface version V0*/
                  f_XProvInterfaceVersion= XPROV_INTERFACE_V0;
                  xreturn =  xprovisioner_get_interface(version,(void*)&XprovInterfaceV0);
                  if(xreturn != OK)
                  {
                      PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_get_interface() failed  with errno=%d",xreturn));
                  }
                  else
                  {
                      if ((XprovInterfaceV0.getProvisioningInfo != NULL) && (XprovInterfaceV0.getProvisionTypes != NULL))
                      {
                          PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_get_interface() Sucess"));
                          f_XProvInterfaceV0 = XprovInterfaceV0;
                          xreturn=f_XProvInterfaceV0.getProvisionTypes(&nrProvTypes);
                          if(xreturn != OK)
                          {
                             PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "getProvisionTypes() failed  with errno=%d",xreturn));
                          }
                          else
                          {
                             f_nrProvTypes=nrProvTypes;
                             if((nrProvTypes > 0) && (nrProvTypes <= MAX_NO_OF_PROVISIONING_SUPPORTED))
                             {
                                  f_pProvInfo = (XProv_info*) Provision_AllocateMem(nrProvTypes*sizeof(XProv_info));
                                  if( f_pProvInfo != NULL)
                                  {
                                       xreturn = f_XProvInterfaceV0.getProvisioningInfo(f_pProvInfo,nrProvTypes);
                                       if(xreturn != OK)
                                       {
                                          PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "getProvisioningInfo() failed with errno=%d",xreturn));
                                          Provision_FreeMem(f_pProvInfo);
                                          f_pProvInfo = NULL;
                                       }
                                       else
                                       {
                                          platformSetInterface(nrProvTypes,f_pProvInfo);
                                          f_provisionState = XPROV_PROVISIONING_INITIALIZED;
                                          ret_status = PROVISION_STATUS_SUCCESS;
                                      }
                                  }
                             }
                             else
                             {
                                 PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "getProvisioningInfo() failed with errno=%d",xreturn));
                             }
                          }
                      }
                  }
             }
       }
    }
    if (xreturn != OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to initialize xprovisioner platform lib ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   Provision_PlatformGetStatus       Retrieve Provisioning status
 *
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetStatus(uint8_t* provisioning_name)
{
    int32_t status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv ={0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed  with errno=%d",status));
    }
    else
    {
        status=pXProv.m_xprovInfo.api.provisionStatus(provisioning_name,pXProv.m_statusCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed    with errno=%d",status));
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
            ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   Provision_PlatformGetProvTypes       send Provition interface to client.
 * * @param   prov_types              provisioning type
  * @param   no_of_prov_types         number of provisioning types supported.
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetProvTypes(PROVISION_TYPE * prov_types, uint8_t* no_of_prov_types)
{
    uint32_t provtype =0;
    int32_t status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    for(provtype=0; provtype < f_nrProvTypes; provtype++)
    {
            if (strncpy_s(prov_types[provtype].provisioning_name,
                    XPROV_NAME_SIZE,
                    f_txProv[provtype].m_xprovInfo.provisioningName,
                    strlen(f_txProv[provtype].m_xprovInfo.provisioningName)) != EOK)
            {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to copy provision name ..!!"));
                    status=PROVISION_STATUS_FAILED;
            }
            else
            {
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "provisioning_name provisontype[%d]:%s\n",provtype,prov_types[provtype].provisioning_name));
            }
     }
    *no_of_prov_types = f_nrProvTypes;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "EXIT ..!!"));
    return status;
}


/**
 * @brief   Provision_SetSrvrProvStatus    Store the status of provisioning information
 * @param   provisioning_name       pointer to provisioning name
 * @param   server_response_code                 HTTP status code returned by the server
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_SetSrvrProvStatus(uint8_t* provisioning_name,uint32_t serverResponseCode)
{
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv ={0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
       PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed  with errno=%d",status));
    }
    else
    {
        status=pXProv.m_xprovInfo.api.provisionServerStatus(provisioning_name,serverResponseCode,pXProv.m_serverStatusCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed with errno=%d",status));
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
            ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   Provision_GetSrvrProvPayload         Retrieve the provisioning information
 * @param   provisioning_name                       pointer to provisioning name
 * @param   payloadSize                                 size of the payload to be sent to the server
 * @param   provisioning_payload                    Provisioning information
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_GetSrvrProvPayload(uint8_t* provisioning_name)
{
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv ={0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed  with errno=%d",status));
    }
    else
    {
        status=pXProv.m_xprovInfo.api.serverPayload(provisioning_name,pXProv.m_payloadReadyCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed with errno=%d",status));
        }
        else
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
           ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/*
 * @brief   Provision_PlatformGetChallenge          Retrieve the challenge required for fetching the provisioning information
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
     *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetChallenge(uint8_t* provisioning_name)
{
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv ={0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
       PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed   with errno=%d",status));
    }
    else
    {
        status=pXProv.m_xprovInfo.api.provisionChallenge(provisioning_name,pXProv.m_challengeCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed with errno=%d",status));
        }
        else
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
           ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   Provision_PlatformSetBlob              Store the provided provisioning information
 * @param   provisioning_name                      pointer to provisioning name
 * @param   payloadSize                                Size of the provisioning information.
 * @param   server_response_code                 HTTP status code returned by the server
 * @param   provisioning_payload                    Provisioning information
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *              PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformSetBlob(unsigned char *provisioning_name,
                                                uint32_t payloadSize,
                                                uint32_t serverResponseCode,
                                                unsigned char *provisioning_payload)
{
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv = {0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed  with errno=%d",status));
    }
    else
    {
        /*Invalidating the cached provisioning status as once setBlob we need to use the new status*/
        Provision_InvalidateCache(provisioning_name);
        status=pXProv.m_xprovInfo.api.provisionBlob(provisioning_name,payloadSize,serverResponseCode,provisioning_payload,pXProv.m_blobHandledCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed with errno=%d",status));
        }
        else
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
           ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   provision_platformReset  Reset the provisioning information stored to factory defaults
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformReset(uint8_t* provisioning_name)
{
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv = {0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status=platformGetInterface(provisioning_name,&pXProv);
    if(status != OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provision_platformGetInterface() failed  with errno=%d",status));
    }
    else
    {
        status=pXProv.m_xprovInfo.api.provisionReset(provisioning_name,pXProv.m_resetCb);
        if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed with errno=%d",status));
        }
        else
        {
           PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
           ret_status = PROVISION_STATUS_SUCCESS;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   notify_provision_status               notifies the challenge string
 *@param   provisiioning_name -           Provision name for which the challenge is notfied
 * @param          status            -Provisioning Status
 * @return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyProvisionStatus(const unsigned char *provisioning_name, uint32_t status)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;
    PL_PROV_STATUS_CB * prov_status_cb_pld = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    prov_status_cb_pld = &xprov_notification_pld->notification_pld.provision_status_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_PROVISION_STATUS;
    strncpy_s(prov_status_cb_pld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name));
    prov_status_cb_pld->provision_status = status;
    sys_status = Provision_PostEvent(&msg);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post challenge callback payload to provision task"));
        ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   notify_challenge notifies the challenge string
 *
 * @param   provisiioning_name - Provision name for which the challenge is notfied
 * @param          challenge          - Challenge string
 * @param          size               - Size of the challenge string
 * @return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyChallenge(const unsigned char *provisioning_name, const unsigned char *challenge, uint32_t size)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    PL_CHALLENGE_CB *challenge_cb_pld = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    challenge_cb_pld = &xprov_notification_pld->notification_pld.challenge_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_CHALLENGE;

    if (EOK == strncpy_s(challenge_cb_pld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name)))
    {
        if (EOK == memcpy_s(challenge_cb_pld->challenge_string, XPROV_CHALLENGE_STRING_LENGTH_MAX, challenge, size))
        {
            challenge_cb_pld->size = size;

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "size  %d",size));

            status = Provision_PostEvent(&msg);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post challenge callback payload to provision task"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to copy challenge string to notify challenge event payload"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to copy provision name to notify challenge event payload"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   notify_blob_status  notify callback function about  blob storage operation completion
 * @param   provisioning_name - Name of the provision for which the status is notified
 * @param          status            -Provisioning Status
 * @param          initiate_callback - Indication to send the status to server or not
 * @param          callback_payload  - Payload to send to server
 * @return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyBlobStatus(const unsigned char *provisioning_name, uint32_t status, uint32_t initiate_callback,uint32_t callbackPayloadSize, const unsigned char *callback_payload)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    PL_SET_BLOB_STATUS_CB * set_blob_status_cb_pld;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    set_blob_status_cb_pld = &xprov_notification_pld->notification_pld.set_blob_status_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_SET_BLOB_STATUS;
    strncpy_s(set_blob_status_cb_pld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name));
    set_blob_status_cb_pld->set_blob_status = status;
    set_blob_status_cb_pld->initiate_callback = initiate_callback;
    set_blob_status_cb_pld->callbackPayloadSize = callbackPayloadSize;
    memcpy_s(set_blob_status_cb_pld->callback_payload, XPROV_BLOB_STATUS_STRING_LENGTH_MAX, callback_payload, callbackPayloadSize);

    sys_status = Provision_PostEvent(&msg);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post set blob callback payload to provision task"));
        ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   notifyReset                 notifies  the reset operation status.
 *
 * @param   provisioning_name - Name of the provision for which the status is notified
 *
 * @return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyReset(const unsigned char *provisioning_name)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    PL_PROV_RESET_CB * resetPld;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    resetPld = &xprov_notification_pld->notification_pld.reset_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_RESET;
    strncpy_s(resetPld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name));
    sys_status = Provision_PostEvent(&msg);
     if(!SYSTEM_STATUS_IS_OK(sys_status))
     {
         PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post set blob callback payload to provision task"));
         ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
     }
     PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
     return ret_status;
}


/**
 * @brief   notifyProvisionServerStatus     Notification call-back invoked by theprovisioning helper library after the server
                                            provisioning status is stored
 * @param   provisioning_name - Name of the provision for which the status is notified
.* @param   status -               provisioning status
 * @return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyProvisionServerStatus(const unsigned char *provisioning_name,uint32_t status)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    PL_SET_SRVR_PROV_STATUS_CB * set_srvr_prov_status_pld;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    set_srvr_prov_status_pld = &xprov_notification_pld->notification_pld.set_srvr_prov_status_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_SET_SRVR_PROV_STATUS;
    strncpy_s(set_srvr_prov_status_pld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name));
    set_srvr_prov_status_pld->status = status;
    sys_status = Provision_PostEvent(&msg);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post set blob callback payload to provision task"));
        ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief     notifyServerPayloadReady               notifies the challenge string
 *@param   provisiioning_name -                     Provision name for which the challenge is notfied
 *@param   serverPayloadSize                -       Size of the payload
 *@param   serverPayload                -             Payload to send to the provisioning server
 *@return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
                 XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
int32_t notifyServerPayloadReady(const unsigned char *provisioning_name,const uint32_t server_Payload_Size,const unsigned char *server_Payload)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    PL_GET_SRVR_PAYLOAD_CB* get_server_payload;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;

    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    get_server_payload = &xprov_notification_pld->notification_pld.get_srvr_pld;

    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_GET_SRVR_PAYLOAD;

    if (EOK == strncpy_s(get_server_payload->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strlen(provisioning_name)))
    {
        get_server_payload->server_payload_length = server_Payload_Size;

        if (EOK == memcpy_s(get_server_payload->server_payload, XPROV_BLOB_STATUS_STRING_LENGTH_MAX, server_Payload, server_Payload_Size))
        {
            sys_status = Provision_PostEvent(&msg);

            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post set blob callback payload to provision task"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to copy the server payload"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to copy the provision name ot the payload"));
    }

     PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}



/**
 * @brief   provision_platform_term does platform related termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformTerm(void)
{
    int32_t xreturn = NOT_OK;
    int32_t status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    status =  xprovisioner_terminate();
    if(status != OK)
    {
       PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprovisioner_terminate() failed  with errno=%d",xreturn));
       ret_status = PROVISION_STATUS_FAILED;
    }
    f_provisionState == XPROV_PROVISIONING_NOT_INITIALIZED;
    if(f_pProvInfo != NULL)
    {
         Provision_FreeMem(f_pProvInfo);
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   Provision_PlatformGetUpdateInfo  Retrieve provisioning(DRM) update status
 *
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetUpdateInfo(uint8_t* provisioning_name)
{
    int32_t status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    txProv_InterfaceInfo pXProv ={0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if(provisioning_name != NULL)
    {
        status=platformGetInterface(provisioning_name,&pXProv);
        if(status != OK)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "platformGetInterface() failed  with errno=%d",status));
        }
        else
        {
            status=pXProv.m_xprovInfo.api.provisioningUpdateInfo(provisioning_name,pXProv.m_updateCb);
            if(status != XPROV_CALLBACK_RETURN_STATUS_OK)
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisionStatus() from prosivion library failed    with errno=%d",status));
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "xprovisioner platform lib Sucess..!!"));
                ret_status = PROVISION_STATUS_SUCCESS;
            }
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 *@brief    notifyUpdateStatus - notifies whether we need DRM update
 *@param    provisiioning_name - Provision name for which the update is notfied
 *@param    status             - Provisioning Status
 *@return   XPROV_CALLBACK_RETURN_STATUS_OK        on Success
            XPROV_CALLBACK_RETURN_STATUS_NOT_OK    on failure.
 */
static int32_t notifyUpdateStatus(const unsigned char *provisioning_name, uint32_t status)
{
    PL_PROVISION_TASK_MSG msg = {0};
    PLD_XPROV_NOTIFICATION* xprov_notification_pld = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    int32_t ret_status = XPROV_CALLBACK_RETURN_STATUS_OK;
    PL_PROV_STATUS_CB * update_cb_pld = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    msg.event = EV_XPROV_ASYNC_RESP;
    xprov_notification_pld = &msg.event_pld.xprov_notify_pld;
    update_cb_pld = &xprov_notification_pld->notification_pld.provision_update_pld;
    xprov_notification_pld->notification_type = XPROV_NOTIFICATION_TYPE_UPDATE_STATUS;
    strncpy_s(update_cb_pld->provisioning_name, XPROV_NAME_SIZE, provisioning_name, strnlen_s(provisioning_name,XPROV_NAME_SIZE));
    update_cb_pld->provision_status = status;
    sys_status = Provision_PostEvent(&msg);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, "Failed to post challenge callback payload to provision task"));
        ret_status = XPROV_CALLBACK_RETURN_STATUS_NOT_OK;
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


