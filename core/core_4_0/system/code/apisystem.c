/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  System
*  File Name           :  apisystem.c
*  Author              :  Madhusudhan Nagaraju
*  Originated          :  29/03/10
*
*  Description         :  source file for the API functions relating to
*                      :  the System.
******************************************************************************/
/* ANSI includes */
#include <string.h> /* for memcpy */

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apiinit.h"

/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"
#ifdef CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD
#include "ca_core.h"
#endif /* CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD */
#include "coredbg.h"
#include "dldevent.h"

#ifdef CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD
#define NUM_BYTES_TO_CARD    (6)
#define HD_ISO_SEND_TYPE     (1)    /* if command is sent to the card */
#define DEFAULT_CARD_TIMEOUT (0) /* default card timeout will be 0 */
/* below mentioned values are the verifier commands to be set to differentiate between an
 *  satellite EMM and an IP EMM.These are hard-coded values which are interpreted by verifier so
 * we send it as it is. This is currently used for Astro IP MDU */
static UBYTE f_verifier_command_for_ip[NUM_BYTES_TO_CARD] = {0xD0,0x63,0x03,0x00,0x01,0x01};
static UBYTE f_verifier_command_for_sat[NUM_BYTES_TO_CARD] = {0xD0,0x63,0x03,0x00,0x01,0x02};
#endif /* CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD */

UBYTE** f_cmd_line_arguments;
ULONG f_cmd_line_arg_count;

void CoreSetCommandLineArguments(ULONG argc, UBYTE** argv);

/*******************************************************************************
 *
 *  Function Name : APISetDeliveryType
 *  Description   : This API sets the type of delivery in FDCA to be used for downloading.
 *                  This API sets the default delivery parameters provided by the application
 *                  only if the delivery type passed is different from what is already present in FDCA.
 *
 *  Parameters    : DELIVERY_DESC *default_params - in - default delivery parameters
 *                  void *info - in/out - reserved for future use.
 *  Returns       : OK - success
                    NOT_OK - Failure
                    ILLEGAL_PARAMETER - invalid parameter passed as argument
 *
 ******************************************************************************/

STATUS APISetDeliveryType(DELIVERY_DESC *default_params,void *info)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

#ifdef HYBRID_FDCA_USED
    ret_status = ILLEGAL_FEATURE;
#else

    DLD_PL_NEW_DELIVERY_TYPE pl_new_delivery_type;
    DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG delivery_desc_tag = NULL;

#ifdef CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD
    STATUS ca_status = NOT_OK;
    UBYTE *data_to_card = NULL;
#endif /* CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD */

    info = info; /* to avoid compiler warnings */

    if(NULL != default_params)
    {
        if((SATELLITE_DELIVERY_TAG != default_params->tag) &&
           (CABLE_DELIVERY_TAG != default_params->tag) &&
           (TERRESTRIAL_DELIVERY_TAG != default_params->tag) &&
           (IP_UNICAST_DELIVERY_TAG != default_params->tag) &&
           (IP_DELIVERY_TAG != default_params->tag))/* SC_SATELLITE_DELIVERY_TAG and SC_CABLE_DELIVERY_TAG not considered as of now */
           {
                API_SYSTEM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APISetDeliveryType", "Invalid tag passed"));
           }
           else
           {
/* The below define is used for Astro IP MDU . It is used to set a verifier command which helps verifier to choose the type of EMM to trigger software download */
#ifdef CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD
                if(SATELLITE_DELIVERY_TAG == default_params->tag)
                {
                    data_to_card = &(f_verifier_command_for_sat[0]);
                }
                else if(IP_DELIVERY_TAG == default_params->tag)
                {
                    data_to_card = &(f_verifier_command_for_ip[0]);
                }
                else
                {
                    API_SYSTEM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APISetDeliveryType", "Tag not supported"));
                }
                if(NULL != data_to_card)
                {
                    ca_status = CA_IssueSmartCardCommand((void*)data_to_card, NUM_BYTES_TO_CARD, NULL, NULL, HD_ISO_SEND_TYPE, DEFAULT_CARD_TIMEOUT);

                    API_SYSTEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetDeliveryType", "CA_IssueSmartCardCommand returned with status = %d \n",ca_status));

                }
#endif /*CORE_CA_SET_EMM_DELVIERY_TYPE_FOR_DOWNLOAD*/
                if((ret_status = CMIMemoryRequest(&delivery_desc_tag, NO_DISCARD, sizeof(DELIVERY_DESC))) == OK)
                {
                    if((ret_status = CMIMemoryLock(delivery_desc_tag, (void **)(&new_delivery_desc))) == OK)
                    {
                        memset(new_delivery_desc,0,sizeof(DELIVERY_DESC));
                        memcpy((void*)new_delivery_desc,(void*)default_params, sizeof(DELIVERY_DESC));

                        if((ret_status = CMIMemoryUnlock(delivery_desc_tag)) == OK)
                        {
                            pl_new_delivery_type.delivery_desc_tag = delivery_desc_tag;

                            if((ret_status = OSQEasyPost((void *)&pl_new_delivery_type, sizeof(DLD_PL_NEW_DELIVERY_TYPE),
                                                          DLD_EV_QUEUE, OSGetTaskID(), DLD_TASK, DLD_EV_SET_DELIVERY_TYPE)) != OK)
                              {
                                   API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "OSQEasyPost Failed!!! with status = %d\n",
                                                  ret_status));
                              }
                        }
                        else
                        {
                            API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "CMIMemoryUnlock Failed!!! with status = %d\n",
                                            ret_status));
                        }
                    }
                    else
                    {
                        API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "CMIMemoryLock Failed!!! with status = %d\n",
                                        ret_status));
                    }
                    if(ret_status != OK)
                    {
                        if(CMIMemoryRelease(&delivery_desc_tag) != OK)
                        {
                             API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "CMIMemoryRelease failed\n"));
                        }
                    }
                }
                else
                {
                      API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "CMIMemoryRequest Failed!!! with status = %d\n",
                                      ret_status));
                }
           }
    }
    else
    {
         API_SYSTEM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDeliveryType", "Invalid parameters passed"));
    }

    API_SYSTEM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APISetDeliveryType", "returned with status = %d\n",
                    ret_status));

#endif

    return ret_status;
}

/*CQ1292247-Implementation of command line argument caching and posting to lower layer */
/*******************************************************************************
 *
 *  Function Name : CoreSetCommandLineArguments
 *  Description   : This API set the command line arguments comes to nds_main function.
 *
 *  Parameters    : ULONG argc  - in - Set the count of command line arguments to global variable f_cmd_line_arg_count
 *                  UBYTE** argv - in - Set the command line arguments to global 2D pointer f_cmd_line_arguments
 *  Returns       : void
 *
 ******************************************************************************/
void CoreSetCommandLineArguments(ULONG argc, UBYTE** argv)
{
    f_cmd_line_arg_count = argc;
    f_cmd_line_arguments = argv;
}

/*******************************************************************************
 *
 *  Function Name : APIGetCommandLineArguments
 *  Description   : This API gets the command line arguments comes to nds_main function.
 *
 *  Parameters    : ULONG *argc  - out - Get the command line arguments count stored in global variable f_cmd_line_arg_count
 *                  const UBYTE*** const argv - out - Get the command line arguments stored in global 2D pointer f_cmd_line_arguments
 *  Returns       : void
 *
 ******************************************************************************/
void APIGetCommandLineArguments(ULONG *argc, const UBYTE*** const argv)
{
    *argc = f_cmd_line_arg_count;
    *argv = (const UBYTE** const)f_cmd_line_arguments;
}




