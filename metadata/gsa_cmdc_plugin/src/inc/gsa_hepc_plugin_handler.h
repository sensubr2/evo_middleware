/*****************************************************************************
*  Copyright (c) 2014  : CISCO Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA HEPC Plugin
*  Task/Module Name    : Handler Interfaces prototypes
*  File Name           :
*  Author              : Karuppaiya.K
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_HEPC_PLUGIN_HANDLER_H_
#define _GSA_HEPC_PLUGIN_HANDLER_H_

void GSA_HEPC_Plugin_ValidateCriteriaHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                             void *handler_param);

void GSA_HEPC_Plugin_StartSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_HEPC_Plugin_StopSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param);

void GSA_HEPC_Plugin_CloseSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_HEPC_Plugin_NotifySearchStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                               void *handler_param);

void GSA_HEPC_Plugin_RtrvSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param);

void GSA_HEPC_Plugin_RtrvSearchResultsCbHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                                void *handler_param);

void GSA_HEPC_Plugin_DestroyHEPCRespHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_HEPC_Plugin_DestroySrchDlistHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

#endif /* _GSA_HEPC_PLUGIN_HANDLER_H_ */

