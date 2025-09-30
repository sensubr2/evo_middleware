/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF LIB
*  Task/Module Name    : SP
*  File Name           :vwss_sp_ref_vod_cmdc.h
*  Author              : Jaison Francis
*  Originated          : 01-Aug-2018
*
*  Description         : This file provides the interfaces to interact
*                        with the REF LIB VOD CMDC module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_VOD_CMDC_H__
#define __VWSS_SP_REF_VOD_CMDC_H__

typedef struct VWSS_SP_VOD_CMDC_METADATA_{
    UBYTE content_id[VWS_TEMP_STRING_LENGTH_64B];
    UBYTE asset_id[VWS_TEMP_STRING_LENGTH_64B];
    UBYTE asset_uri[VWS_TEMP_STRING_LENGTH_256B];
    UBYTE oecm_url[VWS_TEMP_STRING_LENGTH_256B];
    UBYTE fecm_url[VWS_TEMP_STRING_LENGTH_256B];
} VWSS_SP_VOD_CMDC_METADATA;


typedef void (*VWSS_SP_REF_VOD_CMDC_FetchMetadataCb)(
                            SYSTEM_STATUS status,
                            const VWSS_SP_VOD_CMDC_METADATA * const vod_metadata,
                            void* user_data);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_CMDC_FetchMetadata
 *****************************************************************************/
 /*!
 *  \brief          An interface to get metadata for a VOD asset
 *
 *  \param[IN]      content_identifier - content identifier
 *  \param[IN]      callback - callback to be called
 *  \param[IN]      user_data - user_data
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS  VWSS_SP_REF_VOD_CMDC_FetchMetadata(
                    UBYTE *content_identifier ,
                    VWSS_SP_REF_VOD_CMDC_FetchMetadataCb callback,
                    void *user_data);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_CMDCInit
 *****************************************************************************/
 /*!
 *  \brief          Init function
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_VOD_CMDCInit(void);


#endif /* __VWSS_SP_REF_H__ */
