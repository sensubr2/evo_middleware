/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  dbcnfdoc.c
*  Author              :  Alex J
*  Originated          :  30/5/08
*
*  Description         :  This file has all the fucntions related to localization
                          in DBMAN
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef ENABLE_CONFIG_DOC_SUPPORT
/* General includes */
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"
#include "apiprov.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apierror.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "coredbg.h"
#include "svmevent.h"
#include "provmgr.h"
#include "oct_nq.h"
#include "dbm_if.h"
#include "cmi_cmm.h"
#include "oob.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "netutils.h"
#include "dldevent.h"
#include "dbcnfdoc.h"
#include "rtc.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"

#ifndef CORE_IP_CONFIG_DOC_QUERY_PERIOD
/* Default query delay of one day in terms of timer ticks is configured for
   Configuration document if delay is not configured from Core config defines. */
#define CORE_IP_CONFIG_DOC_QUERY_PERIOD     (SECONDS_PER_DAY * TIMER_TICKS_PER_SEC)
#endif

static DBMAN_CONFDOC_ACQ_PARAMS f_confdoc_acq_params;

static DBMAN_CONFDOC_STORE f_confdoc_store;

static HANDLE f_config_doc_alarm = NULL;

static OS_EVENT *f_confdoc_store_sem;
static void DBMANSendOobConfigRequest(void *handle);
static void DBMANUpdateConfigDoc(TAG new_config_doc_tag, UBYTE new_config_doc_ver);

static STATUS DBMANConfigDocNotifyCB(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);

static STATUS SendOobConfigDocReq(DBMAN_CONFDOC_ACQ_PARAMS *oig_config_doc_params, OOB_CALLBACK config_doc_cb);

/*****************************************************************************
 *
 *  Function Name : ProcessSendConfigDocReq
 *
 *  Description   : This function is used to obtain the Config Doc params used to req
 *                  config doc and register Config Doc acquisition callback.
 *
 *  Parameters    : Input-    None
 *                  Output-   None
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void ProcessSendConfigDocReq(void)
{
    STATUS status = NOT_OK;
    DIAG_ERROR_INFO error_info = {0};

    CFGDOC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSendConfigDocReq",
               "locale_id = %s, locale_id_len = %d, server_name = [%s],port = [%s]",
               f_confdoc_acq_params.locale_id,
               f_confdoc_acq_params.locale_id_len,
               f_confdoc_acq_params.server_name,
               f_confdoc_acq_params.server_port));

    status = SendOobConfigDocReq(&f_confdoc_acq_params, DBMANConfigDocNotifyCB);

    if(status == OK)
    {
        error_info.error_code = CONF_DOC_ACQUISITION_IN_PROGRESS;
        StoreDiagErrorInfo(CONF_DOC_ACQUISITION, &error_info, 1);

    }

}

/*****************************************************************************
 *
 *  Function Name : OOB_SendConfigDocReq
 *
 *  Description   : This function is used to obtain the Config Document based
 *                  on locale id from the OIG Server.
 *
 *  Parameters    : Input/Output-  oig_config_doc_params
 *                  Input-         config_doc_cb          : call back function to be called
                                                            once the response is received
                                                            from OIG server
 *
 *  Changes       : None
 *  Returns       :
 *                  OK                                     Success.
 *                  ERROR                                  Memory could not be allocated.
 *                  OS_COULD_NOT_POST                      Failed to post the req to OOB_EV_QUEUE
 *
 ******************************************************************************/
STATUS SendOobConfigDocReq(DBMAN_CONFDOC_ACQ_PARAMS *oig_config_doc_params, OOB_CALLBACK config_doc_cb)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG config_doc_resp_tag;
    ULONG response_size;
    STATUS status = OK;

    oob_info_req.synch = FALSE;
    oob_info_req.oob_callback = config_doc_cb;
    oob_info_req.info_req.oig_info_req.oig_api = OIG_API_GET_CONFIG_DOC;
    oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.identifier_len = oig_config_doc_params->locale_id_len;

    memcpy(oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.identifier_byte, oig_config_doc_params->locale_id, oig_config_doc_params->locale_id_len);

    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;
    oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.port = atoi( oig_config_doc_params->server_port);
    oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.timeout = OOB_DEFAULT_SERVER_TIMEOUT;   /*timeout*/
    oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.retries = OOB_DEFAULT_SERVER_RETRIES;   /*retries*/
    strcpy(oob_info_req.info_req.oig_info_req.oig_req.get_config_doc_req.server, oig_config_doc_params->server_name);

    response_size = sizeof(OIG_GET_CONFIG_DOC_RES);

    status = CMIMemoryRequest(&config_doc_resp_tag, NO_DISCARD, response_size);

    if(status == OK)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        status = OOB_InfoRequest(&oob_info_req, config_doc_resp_tag);

        if(status == OK)
        {
            oig_config_doc_params->req_id = oob_info_req.oob_req_id;
        }
        else
        {
            CMIMemoryRelease(&config_doc_resp_tag);
        }
    }
    else
    {
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SendOobConfigDocReq",
                      "ERROR!! Memory Request Failed"));
    }
    return(status);
}

void ProcessNewConfigDoc(void *payload)
{
  DBM_PL_NEW_CONFIG_DOC *pld = (DBM_PL_NEW_CONFIG_DOC*)payload;
  OIG_GET_CONFIG_DOC_RES    *config_doc_res;
  DIAG_ERROR_INFO error_info = {0};
  PRIV_PROV_INFO_VERSION priv_prov_info_ver;


  if((CMIMemoryLock(pld->oob_config_doc_tag, &config_doc_res))== OK)
  {
    priv_prov_info_ver.prov_info_src = SRC_CONFIG_DOC;
    priv_prov_info_ver.prov_info_ver.config_doc.raw_config_doc = config_doc_res->config_doc_byte;
    priv_prov_info_ver.prov_info_ver.config_doc.raw_config_doc_len = config_doc_res->config_doc_len;


    if((GetProvisionInformation(PRIV_PROV_INFO_SRC_VERSION, &priv_prov_info_ver, TRUE)) == OK)
    {
       if((f_confdoc_store.config_doc_length == 0) || (f_confdoc_store.config_doc_version != priv_prov_info_ver.prov_info_ver.config_doc.config_doc_ver) )
       {
          error_info.error_code = DIAG_NO_ERROR;

          StoreDiagErrorInfo(LOCALISATION, &error_info, 1);

          DBMANUpdateConfigDoc(pld->oob_config_doc_tag, priv_prov_info_ver.prov_info_ver.config_doc.config_doc_ver);

          /* Update the length of config doc */
          f_confdoc_store.config_doc_length = config_doc_res->config_doc_len;

          OSQEasyPostDlyLoop(NULL,0, SVM_EV_QUEUE,DBM_TASK, SVM_TASK, SVM_EV_NEW_CONFIG_DOC_ACQ, DBM_WAIT_TICKS, DBM_FOREVER);

          FGDLNewConfigDoc();

          OOB_UpdateServerList();

          OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_NEW_CONFIG_DOC_ACQUIRED);

          CMIMemoryUnlock(pld->oob_config_doc_tag);
       }
       else
       {
            /*config doc version has not changed so free the one that we got*/
            CMIMemoryUnlock(pld->oob_config_doc_tag);
            CMIMemoryRelease(&pld->oob_config_doc_tag);
       }
    }
    else
    {
        CMIMemoryUnlock(pld->oob_config_doc_tag);
    }
  }
}

/*****************************************************************************
 *
 *  Function Name : DBMANConfigDocNotifyCB
 *
 *  Description   : This callback is called once Config Doc Response comes
 *                  from the OIG Server and notifies dbman task about new config
 *                  doc if the response is OOB_OK.
 *
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       : OK                                     Success.
 *  Comments      :
 *
 *   • If config doc acquisition fails
 *     o Doing retry after 5 seconds
 *     o If it fails, we continue retrying with 5 seconds,
 *     o After 24 such retries, we start retrying after 5 minutes of delay, instead of 5 seconds,
 *     o This will continue indefinitely, till config doc gets acquired
 *   • Once config doc gets acquired
 *     o We set alarm for 24 hours, for the config doc update
 *
******************************************************************************/
/* ULive01715488: Retrying config doc acquisition on failure */
STATUS DBMANConfigDocNotifyCB(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id)
{
    DBM_PL_NEW_CONFIG_DOC pl_new_config_doc;
    DIAG_ERROR_INFO error_info = {0};
    STATUS status = OK;
    ULONG config_doc_query_period = 0;
    static ULONG num_of_retries = 0;

    req_id = req_id; /* pc-lint */

    pl_new_config_doc.oob_config_doc_tag = resp_tag;

    if(OOB_OK == oob_status)
    {
        error_info.error_code = DIAG_NO_ERROR;

        OSQEasyPost(&pl_new_config_doc, sizeof(pl_new_config_doc), DBM_EV_QUEUE,
                    OSGetTaskID(), DBM_TASK, DBM_EV_NEW_CONFIG_DOC);

        config_doc_query_period = (ULONG)CORE_IP_CONFIG_DOC_QUERY_PERIOD;
        num_of_retries = 0;
    }
    else
    {
        error_info.error_code = CONF_DOC_UNSPECIFIED;

        if(24 > num_of_retries)
        {/* The frequency of reties should be more, at least for first few minutes(2 min) */
            config_doc_query_period = (ULONG)(5 * TIMER_TICKS_PER_SEC);
        }
        else
        {
            config_doc_query_period = (ULONG)(5 * 60 * TIMER_TICKS_PER_SEC);
        }

        num_of_retries++;
    }

    StoreDiagErrorInfo(CONF_DOC_ACQUISITION, &error_info, 1);

    f_config_doc_alarm = CORE_SetAlarm(config_doc_query_period, DBMANSendOobConfigRequest);

    return(status);
}

static void DBMANUpdateConfigDoc(TAG new_config_doc_tag, UBYTE new_config_doc_ver)
{
    UBYTE err;

    OSSemPend(f_confdoc_store_sem, 0, &err);

    if(f_confdoc_store.config_doc_tag != NULL)
    {
        CMIMemoryRelease(&f_confdoc_store.config_doc_tag);
    }

    f_confdoc_store.config_doc_tag = new_config_doc_tag;

    f_confdoc_store.config_doc_version = new_config_doc_ver;

    OSSemPost(f_confdoc_store_sem);
}

STATUS DBMANLockConfigDoc(UBYTE **config_doc, USHORT *config_doc_length)
{
    STATUS status = NOT_OK;
    OIG_GET_CONFIG_DOC_RES *config_doc_res;
    UBYTE err;

    if(f_confdoc_store.config_doc_tag != NULL)
    {
        /* It is required to PEND on the semaphore. */
        OSSemPend(f_confdoc_store_sem, 0, &err);

        if((status = CMIMemoryLock(f_confdoc_store.config_doc_tag ,(void**)&config_doc_res)) == OK)
        {
            *config_doc = config_doc_res->config_doc_byte;
            *config_doc_length = config_doc_res->config_doc_len;
        }
    }
    return status;
}

/*****************************************************************************
 *
 *  Function Name : DBMANUnlockConfigDoc
 *
 *  Description   : This function unlocks the config doc tag,
 *                  and releases the f_confdoc_store_sem.
 *
 *  Parameters    : Input/Output-  None
 *
 *  Changes       : None
 *  Returns       :
 *                  OK                               Success.
 *                  NOT_OK                           Config Doc Tag Unlock fails.
 *
 ******************************************************************************/

STATUS DBMANUnlockConfigDoc()
{
    STATUS status = NOT_OK;

    if(f_confdoc_store.config_doc_tag != NULL)
    {
        status = CMIMemoryUnlock(f_confdoc_store.config_doc_tag);

        /* It is required to Post the semaphore which was locked */
        OSSemPost(f_confdoc_store_sem);
    }

    return status;
}

/* This function will be called during init. */
STATUS DBMANConfigDocInit(void)
{
    STATUS  status = OK;

    /* Create the semaphore for config Doc lock. */
    f_confdoc_store_sem = OSSemCreate(1);

    f_confdoc_store.config_doc_length = 0;
    f_confdoc_store.config_doc_tag = NULL;
    f_confdoc_store.config_doc_version = 0;

    return status;
}
/*****************************************************************************
 *
 *  Function Name : DBMANSendOobConfigRequest
 *
 *  Description   : This function sends event to dbman task to req for config doc.
 *
 *  Parameters    : Input-   handle
 *                  Output-  None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void DBMANSendOobConfigRequest(void *handle)
{
            OSQEasyPost(NULL,
                0,
                DBM_EV_QUEUE,
                OSGetTaskID(),
                DBM_TASK,
                DBM_EV_SEND_OOB_CONFDOC_REQ);
}

/******************************************************************************
 *
 *  Function Name : DBMANAcquireConfigDoc
 *  Description   : This function post event to dbman to acquire config document
 *                : Usually called by SVM task upon receving DHCP new ip
 *                  notification
 *
 *  Input Params  : None
 *  Output Params : None
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS DBMANAcquireConfigDoc(void)
{
    OS_STATUS post_status = NOT_OK;
    STATUS return_status = NOT_OK;

    post_status = OSQEasyPost(NULL,
                              0,
                              DBM_EV_QUEUE,
                              OSGetTaskID(),
                              DBM_TASK,
                              DBM_EV_ACQUIRE_CONFDOC);
    if(post_status == OK)
    {
         return_status = OK;
    }

    return return_status;
}

/*****************************************************************************
 *
 *  Function Name : GetConfDocParamsFromDeliveryDesc
 *
 *  Description   : This function gets oig server and port from Delivery descriptor
 *                  to send config doc request
 *  Parameters    : Input-   None
 *                  Output-  oig_port
 *                  Output-  oig_name
 *  Changes       : None
 *  Returns       :
 *                  OK                               Success.
 *                  NOT_OK                           Failure.
 *
 ******************************************************************************/

static STATUS GetConfDocParamsFromDeliveryDesc(UBYTE *oig_name,UBYTE *oig_port)
{
    DELIVERY_DESC delivery_data;
    STATUS status = NOT_OK;

    memset((void *)&delivery_data,0,sizeof(DELIVERY_DESC));

    SvmGetManualTuneDeliveryDesc(&delivery_data);

    if(delivery_data.tag == IP_DELIVERY_TAG)
    {
        if(delivery_data.network.ip.stream_type == IP_STREAM_TYPE_OIG_DATA)
        {
            if(oig_name != NULL)
            {
                if(delivery_data.network.ip.address_type == ADDRESS_TYPE_IP_ADDRESS)
                {
                    /*ShardaB There should be check here for IPv4 or IPv6*/
                    stritoa(delivery_data.network.ip.address.ip_address.address.IPv4_Address,
                        oig_name, MAX_IP_ADDR_STR_LEN /*MAX_SERV_STR_LEN*/);

                }
                else
                {
                   strcpy(oig_name, delivery_data.network.ip.address.host_name);
                }
            }
            if(oig_port != NULL)
            {
                stritoa(delivery_data.network.ip.port,oig_port, 10);
            }
            status = OK;
        }
    }
    return status;
}

/*****************************************************************************
 *
 *  Function Name : AcquireNewConfigDOC
 *
 *  Description   : This function collects config doc params info obtained either
 *                  from DHCP or delivery descriptor and sends events to
 *                  dbman task to req for config doc
 *  Parameters    : Input-   None
 *                  Output-  None
 *  Changes       : None
 *  Returns       :
 *                  OK                               Success.
 *                  NOT_OK                           Failure.
 *
 ******************************************************************************/

STATUS AcquireNewConfigDOC(void)
{
    DBMAN_CONFDOC_ACQ_PARAMS dbman_confdoc_acq_params = {0};
    ULONG server_name_len = MAX_SERV_STR_LEN;
    BOOLEAN copy_port = FALSE;
    STATUS return_status = OK;
    ULONG domain_name_suffix_len = MAX_SERV_STR_LEN;
    UBYTE domain_name_suffix[MAX_SERV_STR_LEN] = {0};
    UBYTE i = 0;
    UBYTE j = 0;

    /*Initialize all used memories*/
    memset(domain_name_suffix, 0, MAX_SERV_STR_LEN);
    memset(&dbman_confdoc_acq_params,0,sizeof(DBMAN_CONFDOC_ACQ_PARAMS));
    dbman_confdoc_acq_params.locale_id_len = MAX_LOCALE_ID_LEN;

    do
    {
         if((NUGetDHCPPrivateParameter(NU_IF_TYPE_ETHERNET_0, NU_DHCP_PO_VENDOR_SPECIFIC,
                                NU_DHCP_VENDOR_OPTION_LOCALE_ID,
                                (void *)dbman_confdoc_acq_params.locale_id,
                                &dbman_confdoc_acq_params.locale_id_len)) != OK)

         {
#ifdef CORE_IP_CONFIG_DOC_LOCALE_ID

               /* for Viasat IPTV locale -id is not available from DHCP server hence it is currently hardcoded here */

               memset(dbman_confdoc_acq_params.locale_id, 0, MAX_LOCALE_ID_LEN);
               strcpy((char *)dbman_confdoc_acq_params.locale_id, CORE_IP_CONFIG_DOC_LOCALE_ID);
               dbman_confdoc_acq_params.locale_id_len = strlen ((char*)dbman_confdoc_acq_params.locale_id);

               CFGDOC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AcquireNewConfigDOC",
                                    "Using default locale-id from core configuration define, Locale-id = %s  locale-id length = %d",
                                    (char*)dbman_confdoc_acq_params.locale_id,dbman_confdoc_acq_params.locale_id_len));

#else

                CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"AcquireNewConfigDOC",
                                     "Locale ID not available from DHCP and CORE config define!!!!"));

                return_status = NOT_OK;
                break;

#endif /* CORE_IP_DEFAULT_LOCALE_ID_USED */
         }

         if((NUGetDHCPPrivateParameter(NU_IF_TYPE_ETHERNET_0, NU_DHCP_PO_DOMAIN_NAME, (NU_DHCP_VENDOR_SPECIFIC_OPTIONS)0,
                               (void *)domain_name_suffix, &domain_name_suffix_len)) != OK)
         {

                 CFGDOC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AcquireNewConfigDOC",
                                      "Domain name suffix not available."));

         }

         if(NUGetDHCPPrivateParameter(NU_IF_TYPE_ETHERNET_0, NU_DHCP_PO_VENDOR_SPECIFIC,
                                       NU_DHCP_VENDOR_OPTION_OIG_IP,
                                       (void *)&dbman_confdoc_acq_params.server_name[0],
                                       &server_name_len) == OK)
         {
              for(i = 0; i < server_name_len; i++)
              {
                  if(dbman_confdoc_acq_params.server_name[i] == ':')
                  {
                      dbman_confdoc_acq_params.server_name[i] = '\0';
                      copy_port = TRUE;
                  }
                  else if(copy_port == TRUE)
                  {
                      dbman_confdoc_acq_params.server_port[j] = dbman_confdoc_acq_params.server_name[i];
                      j++;
                  }
              }

              if(dbman_confdoc_acq_params.server_port[0] == 0)
              {
                  /*Use the default port that was passed by ENGINE from client.h*/
                  return_status = GetConfDocParamsFromDeliveryDesc(NULL, dbman_confdoc_acq_params.server_port);
              }
              else
              {
                  /*Use the port we got along with the OIG server name from the DHCP server*/
                  CFGDOC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AcquireNewConfigDOC",
                             "OIG Port from DHCP Server = [%s]",dbman_confdoc_acq_params.server_port));
              }
         }
         else
         {
               return_status = GetConfDocParamsFromDeliveryDesc(dbman_confdoc_acq_params.server_name,
                                                                dbman_confdoc_acq_params.server_port);
         }
         if(return_status != OK)
         {
               CFGDOC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AcquireNewConfigDOC",
                                      " Failed to get server name from Delivery Desc"));

               break;
         }

           /* copy name and port passed from client.h*/
         if((strstr((char *)dbman_confdoc_acq_params.server_name,(char *) domain_name_suffix) != NULL) ||
                          (inet_aton((char *)dbman_confdoc_acq_params.server_name)))
         {
              /*it is fqdn or IP address- so don't need to append domain name suffix*/
              CFGDOC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AcquireNewConfigDOC",
                                   "OIG name(fqdn or IP addr) from DHCP Server = [%s]",
                                   dbman_confdoc_acq_params.server_name));
         }
         else
         {
              /*it is hostname so we should append it with the domain name suffix*/
              if(strlen((char *)domain_name_suffix) >0 )
              {
                  strcat((char *)dbman_confdoc_acq_params.server_name, ".");
                  strcat((char *)dbman_confdoc_acq_params.server_name, (char *)domain_name_suffix);
              }
         }

         memcpy(&f_confdoc_acq_params,&dbman_confdoc_acq_params,sizeof(DBMAN_CONFDOC_ACQ_PARAMS));

         OSQEasyPost(NULL,
                            0,
                            DBM_EV_QUEUE,
                            OSGetTaskID(),
                            DBM_TASK,
                            DBM_EV_SEND_OOB_CONFDOC_REQ);

    }while (FALSE);

    CFGDOC_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"AcquireNewConfigDOC",
                           "Exiting with status = %d \n", return_status));

    return return_status;
}
#endif /*ENABLE_CONFIG_DOC_SUPPORT*/


