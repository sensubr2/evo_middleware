
/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

    

/*
Panorama API parameter list file
*/

#ifndef PAN_PARAMS_H
#define PAN_PARAMS_H

#include "panmw_common.h"

/* param naming conventions
PAN_PARAM_<I|U|B|S|I64|D>_<param_name>
param_name will optionally have 'i's for indicating indexes required for getting the param
*/

/* Decription:  */
#define PAN_PARAM_S_INFO_MANUFACTURER                                            ((PAN_PARAM)1U)

/* Decription:  */
#define PAN_PARAM_S_INFO_MANUFACTURER_OUI                                        ((PAN_PARAM)2U)

/* Decription:  */
#define PAN_PARAM_S_INFO_PRODUCT_CLASS                                           ((PAN_PARAM)3U)

/* Decription:  */
#define PAN_PARAM_S_INFO_SERIAL_NUMBER                                           ((PAN_PARAM)4U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_APP_CRASHES_LAST_READ                                ((PAN_PARAM)5U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_APP_CRASHES_LOG_i_TIME                               ((PAN_PARAM)6U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_BIT_RATE_LAST_READ                                   ((PAN_PARAM)7U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_BIT_RATE_LOG_i_TIME                                  ((PAN_PARAM)8U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_BIT_RATE_LOG_i_VALUE                                 ((PAN_PARAM)9U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LAST_READ                 ((PAN_PARAM)10U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_TIME                ((PAN_PARAM)11U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_VALUE               ((PAN_PARAM)12U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CDN_ERRORS_LAST_READ                                 ((PAN_PARAM)13U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_CDN_ERRORS_LOG_i_TIME                                ((PAN_PARAM)14U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CH_CH_LAST_READ                                      ((PAN_PARAM)15U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_CH_CH_LOG_i_TIME                                     ((PAN_PARAM)16U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CH_CH_LOG_i_VALUE                                    ((PAN_PARAM)17U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_CONCURRENCY_ERRORS_LAST_READ                         ((PAN_PARAM)18U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_CONCURRENCY_ERRORS_LOG_i_TIME                        ((PAN_PARAM)19U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_D3_MODEM_CHECK_ERRORS_LAST_READ                      ((PAN_PARAM)20U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_D3_MODEM_CHECK_ERRORS_LOG_i_TIME                     ((PAN_PARAM)21U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LAST_READ                             ((PAN_PARAM)22U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_DROPPED_FRAMES_LOG_i_TIME                            ((PAN_PARAM)23U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LOG_i_VALUE                           ((PAN_PARAM)24U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_ERRORS_STAT_LAST_READ                                ((PAN_PARAM)25U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_ERRORS_STAT_LOG_i_TIME                               ((PAN_PARAM)26U)

/* Decription:  */
#define PAN_PARAM_S_HISTORY_ERRORS_STAT_LOG_i_VALUE                              ((PAN_PARAM)27U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_IN_HOME_ERRORS_LAST_READ                             ((PAN_PARAM)28U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_IN_HOME_ERRORS_LOG_i_TIME                            ((PAN_PARAM)29U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LAST_READ                            ((PAN_PARAM)30U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_LAUNCH_DURATION_LOG_i_TIME                           ((PAN_PARAM)31U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LOG_i_VALUE                          ((PAN_PARAM)32U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_LOGIN_DURATION_LAST_READ                             ((PAN_PARAM)33U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_LOGIN_DURATION_LOG_i_TIME                            ((PAN_PARAM)34U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_LOGIN_DURATION_LOG_i_VALUE                           ((PAN_PARAM)35U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_MB_TRANSFERED_LAST_READ                              ((PAN_PARAM)36U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_MB_TRANSFERED_LOG_i_TIME                             ((PAN_PARAM)37U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_MB_TRANSFERED_LOG_i_VALUE                            ((PAN_PARAM)38U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LAST_READ                         ((PAN_PARAM)39U)

/* Decription:  */
#define PAN_PARAM_D_HISTORY_SEGMENT_DOWNLOADED_LOG_i_TIME                        ((PAN_PARAM)40U)

/* Decription:  */
#define PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LOG_i_VALUE                       ((PAN_PARAM)41U)

/* Decription: Value of the last read index  */
#define PAN_PARAM_U_HISTORY_STALLS_LAST_READ                                     ((PAN_PARAM)42U)

/* Decription: The time the sample has been taken */
#define PAN_PARAM_D_HISTORY_STALLS_LOG_i_TIME                                    ((PAN_PARAM)43U)

/* Decription: The value of the sample */
#define PAN_PARAM_U_HISTORY_STALLS_LOG_i_VALUE                                   ((PAN_PARAM)44U)


#endif /* PAN_PARAMS_H */
