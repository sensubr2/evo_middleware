/*****************************************************************************
*  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO VIDEO Technologies Limited
*  without whose prior written permission its contents must not be published,
*  adaptedc or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM Local Agent interfaces prototypes
*  File Name           : ppm_la_cfg.h
*  Author              : ShrinivasK
*  Originated          :
*
*  Description         : PPM Local agent client data types
*
******************************************************************************/
#ifndef __PPM_LA_CFG_H__
#define __PPM_LA_CFG_H__

/* These settings were originally part of EPG build time configurations, now moved to PPM       */
/* to sopport PDL bookings.                                                                     */
/* Original path to theset settinsg - JEPG_CAFE/config/frameworks/feature/pdl/pdlsettings.xml   */
typedef struct _CLIENT_PDL_SETTINGS
{
    uint32_t min_notification_frequency_time;       /* Minimum time between session progress notifications */
    uint32_t max_notification_frequency_time;       /* Maximum time between session progress notifications */
    uint8_t mode;                                   /* Session provider mode AUTOMATIC - 0 / MANUAL - 1 */
    uint8_t max_download_list_size;                 /* Max items that can be added to download list */
    uint8_t retry_failed_flag;                      /*  */
} CLIENT_PDL_SETTINGS;

/* Number of session control requests that can be honoured at a time */
#define PPM_VALID_SESSION_CONTROL_REQUEST_COUNT     (1)

#endif
