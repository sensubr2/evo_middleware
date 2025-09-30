/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Handler Interfaces prototypes
*  File Name           :
*  Author              : Dilip Kumar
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

#ifndef _GSA_CMDC_PLUGIN_HANDLER_H_
#define _GSA_CMDC_PLUGIN_HANDLER_H_

void GSA_CMDC_Plugin_ValidateCriteriaHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                             void *handler_param);

/* Autocomplete start handler */
void GSA_CMDC_Plugin_StartACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param);

/* Autocomplete Stop Handler */
void GSA_CMDC_Plugin_StopACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                          void *handler_param);

/* Auto Complete Destroy handler */
void GSA_CMDC_Plugin_DestroyACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                             void *handler_param);

/* Autocomplete Notify CallBack Handler */
void GSA_CMDC_Plugin_ACNotifyResultHandler(GSA_CMDC_PLUGIN_EV_TYPE payload_type,
                                           void *handler_param);

void GSA_CMDC_Plugin_StartSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_CMDC_Plugin_StopSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param);

void GSA_CMDC_Plugin_CloseSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_CMDC_Plugin_NotifySearchStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                               void *handler_param);

void GSA_CMDC_Plugin_RtrvSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param);

void GSA_CMDC_Plugin_RtrvSearchResultsCbHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                                void *handler_param);

void GSA_CMDC_Plugin_DestroyCMDCRespHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param);

void GSA_CMDC_Plugin_ExpdSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param);

void GSA_CMDC_Plugin_StartQuerySessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

void GSA_CMDC_Plugin_CloseQuerySessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

void GSA_CMDC_Plugin_NotifyQueryStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

void GSA_CMDC_Plugin_CancelOnGoingRetrievalHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

void GSA_CMDC_Plugin_UpdateAvailabilityStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param);

#endif /* _GSA_CMDC_PLUGIN_HANDLER_H_ */

