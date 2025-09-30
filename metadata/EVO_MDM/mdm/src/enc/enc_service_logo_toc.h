/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : EVO MDM
 *  Task/Module Name      : ENC
 *  File Name             : enc_service_logo_toc.h
 *  Author                : Devendhiran Subbaiah
 *  Originated            : 17/11/2020
 *
 *  Description           : This module maintains ServiceLogoIndex table inside
 *                          service_logo_toc.db to manage Service logo from
 *                          multiple source.
 *
 *                          Feature is controled via MDM_ENC_SERVICE_LOGO_TOC
 *                          and a boolean flag, ENC_SERVICE_LOGO_TOC_USED
 *                          from enc.cfg
 *
 ******************************************************************************/
#ifndef SERVICE_LOGO_TOC_H
#define SERVICE_LOGO_TOC_H

/* Changes done on version 2. This is done to avoid service triplet changes when service moved across TS.
 * 1. Changed from s_serviceTriplet to s_service_id to store only service id instead of storing service triplet.
 * 2. Changed from s_lcn to lcn for query simplification.
 */
#define ENC_SERVICE_LOGO_DB_SCHEMA_USER_VERSION     (0x00000002)/* Don't decrement */
#define ENC_SERVICE_LOGO_TOC_MAX_URL_LEN            (32)

#define ENC_SERVICE_LOGO_INDEX_TABLE                "ServiceLogoIndex"

/* Config values (enc.cfg) */
#define MDM_ENC_SERVICE_LOGO_TOC                    ("MDM_ENC_SERVICE_LOGO_TOC")
#define ENC_SERVICE_LOGO_TOC_USED                   ("ENC_SERVICE_LOGO_TOC_USED")

/* DB handle index */
typedef enum _ENC_TOC_DB_INDEX_
{
    ENC_TOC_DB_INDEX_PRIMARY = 0,
    ENC_TOC_DB_INDEX_BACKUP,
    ENC_TOC_DB_INDEX_MAX
} ENC_TOC_DB_INDEX;

/* Service logo preference */
typedef enum _ENC_LOGO_PREFERENCE_
{
    ENC_LOGO_PREFERENCE_INVALID = -1,
    ENC_LOGO_PREFERENCE_MHC     = 0,        /* logo downloaded from ENC (RMD) */
    ENC_LOGO_PREFERENCE_SENSARA = 1     /* logo downloaded from Sensara server.
                                            Currently it was preloaded */
} ENC_LOGO_PREFERENCE;

typedef struct _ENC_SERVICE_LOGO_TOC_RECORD_
{
    ENC_LOGO_PREFERENCE preference;
    char                *sensara_url;
    uint16_t            sensara_url_len;
} ENC_SERVICE_LOGO_TOC_RECORD;

typedef struct _ENC_SERVICE_LOGO_TOC_COUNT_
{
    char        *base_path;
    uint16_t    num_poster_configured;
    uint16_t    num_poster_available;
} ENC_SERVICE_LOGO_TOC_COUNT;

/* Check and open service_logo_toc db */
MDM_ENC_STATUS SERVICELOGO_TOC_OpenDb(void);

/* Method to check whether service logo toc feature enabled or not */
bool SERVICELOGO_TOC_IsSupported(void);

/* Update service_logo_toc db based on Service db. Update LCN/Triplet changes if any */
MDM_ENC_STATUS SERVICELOGO_TOC_UpdateServiceInfo(char *service_db);

/* Update service_logo_toc db based on Service_Logo db. Update latest MHC logos if any */
MDM_ENC_STATUS SERVICELOGO_TOC_UpdateUrl(char *service_logo, char *service_db);

/* Check for the availability of MHC logo
 * Expected existing_alternate_url as array of ENC_SERVICE_LOGO_TOC_MAX_URL_LEN size
 */
bool SERVICELOGO_TOC_IsMhcLogoExist(char                    *media_url,
                                    uint16_t                media_url_len,
                                    char                    *existing_alternate_url,
                                    DBENGINE_API_DbContext  *db_handle);

/* Reset the service logo TOC entries */
MDM_ENC_STATUS SERVICELOGO_TOC_ResetInfo(void);

/* Get diagnostics info */
MDM_ENC_STATUS SERVICELOGO_TOC_GetDiagnosticsInfo(char *diaginfo_buffer, uint16_t buffer_size);
#endif /* SERVICE_LOGO_TOC_H */

