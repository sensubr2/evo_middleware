/*
 * vg_drmplayreadyutils.c
 *
 *  Created on: 01-Mar-2017
 *      Author: vshivaji
 */
/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name             :    Netflix and Playready related DRM Interface
 *  Task/Module Name    :    Netflix and Playready related DRM Interface
 *  File Name                  :    vg_drmplayreadyutils.c
 *  Author                      :    Viveak Shivaji
 *  Originated                 :
 *
 *  Description                :    This file contains the common routunes used by DRM and DSAM
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  $Revision:    $$Author:     $$Date:     $
 *
 ******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"

#include "apitype.h"

#if 0
/* API includes */

#include "apicagen.h"
#include "apixdbg.h"
#include "ca_core.h"
#include "netutils.h"
#include "sac_support.h"

/* Intermodule includes */
#include "caoshndl.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "sac_support.h"

#ifdef ENABLE_PROXIMITY_SUPPORT
#include "capxm.h"
#endif

#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "vg_dsam.h"
//#include "casm_ev.h"

#endif

#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "vgc_dsam.h"
#include "vgc_api.h"
/* Intramodule includes */

#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_freelist.h"
#endif /*(defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)*/

//#include "vgc_init.h"
//#include "vgc_fprnt.h"
#include "vgc_in.h"
#include "vgc_drm_hardening.h"

//#include "drmmanagertypes.h"
#include "drmstrings.h"
#include "pr_drmtypes.h"
#include "drmresults.h"
#include "drmmanager.h"

#include "avcu_cdm_common.h"
/** AVCU segment ID for DIAG */
extern uint32_t gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

#define VGC_PR_SESSION_ID_LEN 16

typedef enum CipherOp
{
    DOENCRYPT, DODECRYPT
} CipherOp;

typedef enum _NetflixKeyType
{
    KEY_NETFLIX_INVALID,
    KEY_NETFLIX_AES, //DKE - AES
    KEY_NETFLIX_HMAC, //DKH - HMAC
    KEY_NETFLIX_WRAPPING, //DKW
    KEY_NETFLIX_STORAGE, //DKS
    KEY_NETFLIX_RAM_PROTECTION, //DKR?
} NETFLIX_KEY_TYPE;


static VGC_DRM_HANDLE gVGCDRMObjectHandle = VGC_DRM_INVALID_OBJECT_HANDLE;

/*Function definitions*/
extern DRM_APP_CONTEXT* AVCU_UTIL_DRM_GetAppContext ();



/* BEGIN Static Functions */

static VGC_DRM_HANDLE getVGCDRMHandle ()
{
    return gVGCDRMObjectHandle;
}

static VGC_DRM_HARDENING_KEY_TYPE getVgdrmKeyType ( ULONG keyHandle )
{
    VGC_DRM_HARDENING_KEY_TYPE keyType = VGC_DRM_HARDENING_KEY_INVALID;
    switch ( keyHandle )
    {
        case KEY_NETFLIX_AES:
            case KEY_NETFLIX_HMAC:
            keyType = VGC_DRM_HARDENING_KEY_NETFLIX_AUTH;
            break;
        case KEY_NETFLIX_STORAGE:
            keyType = VGC_DRM_HARDENING_KEY_NETFLIX_STORAGE;
            break;
        case KEY_NETFLIX_WRAPPING:
            keyType = VGC_DRM_HARDENING_KEY_NETFLIX_WRAPPING;
            break;
        default:
            keyType = VGC_DRM_HARDENING_KEY_INVALID;
            break;
    }
    return keyType;
}
static ULONG getKeyType ( UBYTE * keyName )
{
    /*
     VGC_DRM_HARDENING_KEY_INVALID,
     VGC_DRM_HARDENING_KEY_NETFLIX_AUTH             --> DKE,DKH: used for encrypt / decrypt / sign of Netflix content using Netflix keys
     VGC_DRM_HARDENING_KEY_NETFLIX_STORAGE,         --> DKS Load and Store: used to encrypt / decrypt Netflix data that will be stored on the device
     VGC_DRM_HARDENING_KEY_NETFLIX_WRAPPING,        --> DKW: Netflix session key
     VGC_DRM_HARDENING_KEY_NETFLIX_RAM_PROTECTION,  --> Netflix key for encrypting session data / keys
     VGC_DRM_HARDENING_KEY_LAST                     --> not for use
     */

    ULONG keyType = KEY_NETFLIX_INVALID;
    SHORT keyIndex = 0;

    if ( NULL == keyName )
    {
        return keyType;
    }
    else if ( 0 == strcmp ( keyName, "DKW" ) )
    {
        keyType = KEY_NETFLIX_WRAPPING;
    }
    else if ( 0 == strcmp ( keyName, "DKS" ) )
    {
        keyType = KEY_NETFLIX_STORAGE;
    }
    else if ( 0 == strcmp ( keyName, "DKE" ) )
    {
        keyType = KEY_NETFLIX_AES;
    }
    else if ( 0 == strcmp ( keyName, "DKH" ) )
    {
        keyType = KEY_NETFLIX_HMAC;
    }
    else
    {
        keyType = KEY_NETFLIX_INVALID;
    }

    return keyType;
}

static VGC_DRM_STATUS InitializeVGCDRMHardening ( VGC_DRM_HANDLE *vgcDrmHandle,
                                                  int32_t service )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "InitializeVGCDRMHardening" );
    if ( gVGCDRMObjectHandle != VGC_DRM_INVALID_OBJECT_HANDLE )
    {
        *vgcDrmHandle = gVGCDRMObjectHandle;
        return VGC_DRM_STATUS_OK;
    }
    status = VGC_DRM_HARDENING_Init ( ); //TODO where do we VGC_DRM_HARDENING_Term?
    if ( VGC_DRM_STATUS_OK == status )
    {
        status = VGC_DRM_HARDENING_CreateObject ( vgcDrmHandle ); //TODO where do we destroy objects?
        if ( VGC_DRM_STATUS_OK == status )
        {
            //int32_t service = VGC_DRM_HRDN_SERVICE_NETFLIX /*| VGC_DRM_HRDN_SERVICE_PLAYREADY*/;
            status = VGC_DRM_HARDENING_SetService ( *vgcDrmHandle, service );
            if ( VGC_DRM_STATUS_OK == status )
            {
                status = VGC_DRM_HARDENING_PrepareService ( *vgcDrmHandle );
                if ( VGC_DRM_STATUS_OK == status )
                {
                    AVCU_CDM_DIAG_LOG_ERROR(
                            ( "[%s] set services: status = %d \n", __FUNCTION__, status ) );
                    if ( ( *vgcDrmHandle != VGC_DRM_INVALID_OBJECT_HANDLE )
                            && ( *vgcDrmHandle != getVGCDRMHandle ( ) ) )
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(
                                ( "Warning: handles are unique. change the logic to store every handle\n" ) );
                    }

                    gVGCDRMObjectHandle = *vgcDrmHandle;
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(
                            ( "error: [%s] Unable to prepare services: status = %d \n", __FUNCTION__, status ) );
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(
                        ( "error: [%s] Unable to set services: status = %d \n", __FUNCTION__, status ) );
            }
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(
                    ( "error: [%s] Unable to create object: status = %d \n", __FUNCTION__, status ) );
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "error: [%s] VGC_DRM_HARDENING_Init failed status = %d\n", __FUNCTION__, status ) );
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGCDRMHardenGetESN
 *  Description      : Get ESN of Netflix
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static VGC_DRM_STATUS VGCDRMHardenGetESN ( UBYTE *esn, ULONG esnLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGCDRMHardenGetESN" );

    status = InitializeVGCDRMHardening ( &obj_handle,
                                         VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK == status )
    {
        status = VGC_DRM_HARDENING_GetIdentifier ( obj_handle, esn, esnLength );
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGCDRMHardenGetESNLength
 *  Description      : Get ESN of Netflix
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static VGC_DRM_STATUS VGCDRMHardenGetESNLength ( ULONG* esnLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGCDRMHardenGetESNLength" );

    status = InitializeVGCDRMHardening ( &obj_handle,
                                         VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != status )
    {
        return ( status );
    }

    status = VGC_DRM_HARDENING_GetIdentifierLength ( obj_handle, esnLength );
    if ( VGC_DRM_STATUS_OK != status )
    {
        AVCU_CDM_DIAG_LOG_ERROR( ( " Request Failed status %d", status ) );
    }

    return ( status );
}

static STATUS VGC_PR_GetSecureStop ( /*_in_*/void *context,/* _in_*/
                                     UBYTE* sessionId,
                                     UBYTE *rawData,
                                     SHORT *rawSize )
{
    STATUS status = OK;
    int32_t sessionIdLength = VGC_PR_SESSION_ID_LEN;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_GetSecureStop" );

    // if secure stop is not supported, return NotAllowed
    BOOLEAN supported = Drm_SupportSecureStop ( );
    if ( supported == FALSE )
        return NOT_OK;

    // convert our vector to the uuid, sessionID is only supposed to be 16 bytes long
    /*        DRM_BYTE uuid[sessionIdLength];
     memcpy(&uuid[0], &sessionId[0], sessionIdLength);*/

    // call once with zero size to determine actual size of secure stop
    BYTE dummy;
    int32_t err = Drm_GetSecureStop ( ( DRM_APP_CONTEXT * ) context,
                                      ( DRM_BYTE* ) sessionId,
                                      ( DRM_BYTE * ) ( &dummy ),
                                      ( DRM_WORD* ) ( rawSize ) );
    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "Drm_GetSecureStop(0) returned 0x%lx\n", err ) );
        return NOT_OK;
    }

    // now get the secure stop
    err = Drm_GetSecureStop ( context, sessionId, rawData,
                              ( DRM_WORD* ) ( &rawSize ) );
    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "Drm_GetSecureStop(1) returned 0x%lx\n", err ) );
        return NOT_OK;
    }
    return status;
}

/**
 * Returns all the secure stop ids used by the device
 *
 * @param[out] sessionIds vector of session ids (16 byte vector)
 * @return NFErr_OK if successful;
 *         NFErr_Bad if something went wrong;
 *         NFErr_NotAllowed if secure stop is not supported
 *         (e.g. Janus and PlayReady).
 */
static STATUS VGC_PR_GetSecureStopIDs ( /*_in_*/void *context,/* _in_*/
                                        UBYTE** sessionIds,
                                        /*UBYTE *rawData,*/SHORT *count )
{
    STATUS status = OK;
    int32_t sessionIdLength = VGC_PR_SESSION_ID_LEN;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_GetSecureStopIDs" );

    // if secure stop is not supported, return NotAllowed
    BOOLEAN supported = Drm_SupportSecureStop ( );
    if ( supported == FALSE || sessionIds == NULL )
        return NOT_OK;

    //assuming sessionIds [ TEE_MAX_NUM_SECURE_STOPS ] [ TEE_SESSION_ID_LEN ];
    int32_t err = Drm_GetSecureStopIds ( ( DRM_APP_CONTEXT * ) context,
                                         sessionIds,
                                         ( DRM_WORD* ) ( count ) );
    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "Drm_GetSecureStop(0) returned 0x%lx\n", err ) );
        return NOT_OK;
    }

    return status;
}

/**
 * Enables/disables secure stop usage on this device
 */
static void VGC_PR_enableSecureStop ( BOOLEAN use )
{
    STATUS status = OK;
    int32_t sessionIdLength = VGC_PR_SESSION_ID_LEN;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_enableSecureStop" );

    // if secure stop is not supported, return NotAllowed
    BOOLEAN supported = Drm_SupportSecureStop ( );
    if ( supported == FALSE )
        return;
    Drm_TurnSecureStop ( use );
}

static BOOLEAN VGC_PR_isSecureStopSupported ()
{
    return Drm_SupportSecureStop ( );
}

static STATUS VGC_PR_commitSecureStop ( /*_in_*/void *context,/* _in_*/
                                        UBYTE* sessionId )
{
    int32_t err = DRM_SUCCESS;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_commitSecureStop" );

    err = Drm_CommitSecureStop ( context, sessionId );
    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR( ( "%s: err = 0x%x\n", __FUNCTION__, err ) );
    }
    return ( err == DRM_SUCCESS ) ? OK : NOT_OK;
}

static STATUS VGC_PR_resetSecureStop ( /*_in_*/void *context,/* _in_*/
                                       ULONG* count )
{
    STATUS status = OK;
    int32_t err = DRM_E_FAIL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_resetSecureStop" );

    err = Drm_ResetSecureStops ( context, count );
    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR( ( "%s: err = 0x%x\n", __FUNCTION__, err ) );
    }
    return ( err == DRM_SUCCESS ) ? OK : NOT_OK;
}

static STATUS VGC_PR_GetLdlSessionsLimit ( /*_in_*/void *context,
                                           ULONG *ldlLimit )
{
    DRM_RESULT err;
    ULONG ui32ldlLimit = 0;
    STATUS status = OK;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_GetLdlSessionsLimit" );

    AVCU_CDM_DIAG_LOG_ERROR(
            ( "%s: Drm_LicenseAcq_GetLdlSessionsLimit_Netflix Enter : gm_poAppContext[%p]\n", __FUNCTION__, context ) );

    err = Drm_LicenseAcq_GetLdlSessionsLimit_Netflix (
            ( DRM_APP_CONTEXT * ) context, &ui32ldlLimit );

    AVCU_CDM_DIAG_LOG_ERROR(
            ( "%s: Drm_LicenseAcq_GetLdlSessionsLimit_Netflix Exit  : ui32ldlLimit = %ld & returned 0x%x\n", __FUNCTION__, ui32ldlLimit, err ) );

    if ( err != DRM_SUCCESS )
    {
        *ldlLimit = 0;
        status = NOT_OK;
    }
    else
    {
        *ldlLimit = ui32ldlLimit;
        status = OK;
    }

    AVCU_CDM_DIAG_LOG_ERROR(
            ( "%s: Drm_Clock_GetSystemTime() *ldlLimit = %ld\n", __FUNCTION__, *ldlLimit ) );

    return status;
}

static STATUS VGC_PR_Clock_GetSystemTime ( /*_in_*/void *context,
                                           ULONG *utctimelow,
                                           ULONG *utctimehigh )
{
    DRM_RESULT err;
    DRM_UINT64 utctime64 = 0;
    STATUS status = OK;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "VGC_PR_Clock_GetSystemTime" );

    err = Drm_Clock_GetSystemTime ( ( DRM_APP_CONTEXT * ) context, &utctime64 );

    if ( err != DRM_SUCCESS )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "Drm_Clock_GetSystemTime() returned 0x%x\n", err ) );
        *utctimelow = 0;
        *utctimehigh = 0;
        status = NOT_OK;
    }
    else
    {
        *utctimelow = DRM_UI64Low32 ( utctime64 );        //utctime64.val[0];
        *utctimehigh = DRM_UI64High32 ( utctime64 ); //utctime64.val[1];
        status = OK;
    }

    AVCU_CDM_DIAG_LOG_ERROR(
            ( "%s: Drm_Clock_GetSystemTime() *utctimelow = %ld & *utctimehigh = %ld\n", __FUNCTION__, *utctimelow, *utctimehigh ) );

    return status;

}
/* END Static Functions */

/*******************************************************************************
 *
 *  Function Name : AVCU_Netflix_PR_HardenGetKPW
 *  Description      : Get KPH of Netflix
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
STATUS AVCU_Netflix_PR_HardenGetKPW ( UBYTE *KPW, ULONG KPWLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    VGC_DRM_HARDENING_KEY_TYPE keyType = VGC_DRM_HARDENING_KEY_INVALID;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_PR_HardenGetKPW" );

    status = InitializeVGCDRMHardening ( &obj_handle,
                                         VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != status )
    {
        return SYSTEM_STATUS_GET_STATUS( status );
    }
    keyType = getVgdrmKeyType ( KEY_NETFLIX_WRAPPING );
    status = VGC_DRM_HARDENING_GetKey ( obj_handle, keyType, KPW, KPWLength );

    return SYSTEM_STATUS_GET_STATUS( status );
}

/*******************************************************************************
 *
 *  Function Name : AVCU_Netflix_PR_HardenGetKPWLength
 *  Description      : Get KPH of Netflix
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
STATUS AVCU_Netflix_PR_HardenGetKPWLength ( ULONG* KPWLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    VGC_DRM_HARDENING_KEY_TYPE keyType = VGC_DRM_HARDENING_KEY_INVALID;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_PR_HardenGetKPWLength" );

    status = InitializeVGCDRMHardening ( &obj_handle,
                                         VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != status )
    {
        return SYSTEM_STATUS_GET_STATUS( status );
    }
    keyType = getVgdrmKeyType ( KEY_NETFLIX_WRAPPING );
    status = VGC_DRM_HARDENING_GetKeyLength ( obj_handle, keyType, KPWLength );
    if ( VGC_DRM_STATUS_OK != status )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "APICaDRMHardenGetKPH", " Request Failed status %d", status ) );
    }

    return SYSTEM_STATUS_GET_STATUS( status );
}

STATUS AVCU_Netflix_PR_Clock_GetSystemTime ( /*_in_*/void *context,
                                             ULONG *utctimelow,
                                             ULONG *utctimehigh )
{
    DRM_APP_CONTEXT *drm_app_context = AVCU_UTIL_DRM_GetAppContext ( );

    return VGC_PR_Clock_GetSystemTime ( ( void * ) drm_app_context, utctimelow,
                                        utctimehigh );
}

STATUS AVCU_Netflix_PR_GetLdlSessionsLimit ( /*_in_*/void *context,
                                             ULONG *ldlLimit )
{
    DRM_APP_CONTEXT *drm_app_context = AVCU_UTIL_DRM_GetAppContext ( );

    return VGC_PR_GetLdlSessionsLimit ( ( void * ) drm_app_context, ldlLimit );
}

STATUS AVCU_Netflix_PR_HardenGetESNLength ( ULONG *esnLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    VGC_DRM_HANDLE vgcDrmHandle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_PR_HardenGetESNLength" );
    status = VGCDRMHardenGetESNLength ( esnLength );
    AVCU_CDM_DIAG_LOG_INFO( ( "AVCU: esnlength = %d\n", esnLength ) );
    return SYSTEM_STATUS_GET_STATUS( status );
}

STATUS AVCU_Netflix_PR_HardenGetESN ( UBYTE *esn, ULONG esnLength )
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    VGC_DRM_HANDLE vgcDrmHandle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_PR_HardenGetESN" );

    status = VGCDRMHardenGetESN ( esn, esnLength );
    AVCU_CDM_DIAG_LOG_INFO( ( "esn = %x\n", esn ) );
    return SYSTEM_STATUS_GET_STATUS( status );
}

STATUS AVCU_Netflix_PR_EnableSecureStop ( BOOLEAN use )
{
    STATUS status = OK;
    VGC_PR_enableSecureStop ( use );
    return status;
}

STATUS AVCU_Netflix_PR_GetSecureStop ( /*_in_*/void * context,/* _in_*/
                                       UBYTE* sessionId,
                                       UBYTE *rawData,
                                       SHORT *rawSize )
{
    return SYSTEM_STATUS_GET_STATUS(
            VGC_PR_GetSecureStop ( context, sessionId, rawData, rawSize ) );
}

STATUS AVCU_Netflix_PR_GetSecureStopIDs ( /*_in_*/void *context,/* _in_*/
                                          UBYTE** sessionIds,
                                          /*UBYTE *rawData,*/SHORT *count )
{
    return SYSTEM_STATUS_GET_STATUS(
            VGC_PR_GetSecureStopIDs ( context, sessionIds, count ) );
}

BOOLEAN AVCU_Netflix_PR_SupportSecureStop ( void )
{
    return SYSTEM_STATUS_GET_STATUS( VGC_PR_isSecureStopSupported ( ) );
}

STATUS AVCU_Netflix_PR_CommitSecureStop ( /*_in_*/void *context,/* _in_*/
                                          UBYTE* sessionId )
{
    return SYSTEM_STATUS_GET_STATUS(
            VGC_PR_commitSecureStop ( context, sessionId ) );
}

STATUS AVCU_Netflix_PR_ResetSecureStop ( /*_in_*/void *context,/* _in_*/
                                         ULONG* count )
{
    return SYSTEM_STATUS_GET_STATUS(
                                     VGC_PR_resetSecureStop ( context, count ) );
}

/*Implementation of WebCrypto functions*/

STATUS AVCU_Netflix_WebCrypto_Init /*const DataBuffer &prngSeed*/()
{
    STATUS status = NOT_OK;
    VGC_DRM_HANDLE vgcDrmHandle = VGC_DRM_INVALID_OBJECT_HANDLE;
    if ( VGC_DRM_STATUS_OK
            == InitializeVGCDRMHardening ( &vgcDrmHandle,
                                           VGC_DRM_HRDN_SERVICE_NETFLIX ) )
    {
        status = OK;
    }
    return status;
}

void addEntropy ( const UBYTE * entropyBytes )
{
}

//return keyType as keyHandle
STATUS AVCU_Netflix_WebCrypto_getNamedKey ( const UBYTE * name,
                                            /*out*/ULONG * keyHandle )
{

    STATUS status = NOT_OK;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_getNamedKey" );
    *keyHandle = getKeyType ( name );
    if ( ( *keyHandle != VGC_DRM_HARDENING_KEY_INVALID )
            && ( *keyHandle != VGC_DRM_HARDENING_KEY_LAST ) )
        status = OK;
    return status;
}

STATUS AVCU_Netflix_WebCrypto_aesCbc ( ULONG keyHandle,
                                       const UBYTE * ivIn,
                                       const UBYTE * dataIn,
                                       const ULONG dataInLength,
                                       ULONG cipherOp,
                                       /*out*/UBYTE * dataOut,
                                       ULONG* dataOut_len )
{
    VGC_DRM_STATUS vgcStatus = VGC_DRM_STATUS_FAIL;

    ULONG p_cipher_len = 0;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_aesCbc" );
    switch ( cipherOp )
    {
        case DOENCRYPT:
            vgcStatus = VGC_DRM_HARDENING_EncryptData ( gVGCDRMObjectHandle,
                                                        keyHandle,
                                                        dataIn,
                                                        dataInLength,
                                                        ivIn,
                                                        dataOut,
                                                        dataOut_len );
            break;
        case DODECRYPT:
            vgcStatus = VGC_DRM_HARDENING_DecryptData ( gVGCDRMObjectHandle,
                                                        keyHandle,
                                                        dataIn,
                                                        dataInLength,
                                                        ivIn,
                                                        dataOut,
                                                        dataOut_len );
            break;
        default:
            AVCU_CDM_DIAG_LOG_ERROR( ( "Error: unknown cipherOp\n" ) );
            break;
    }
    return SYSTEM_STATUS_GET_STATUS( vgcStatus );
}

STATUS AVCU_Netflix_WebCrypto_hmac ( ULONG keyHandle, const ULONG algorithm,
                                     const UBYTE * data,
                                     const ULONG dataLen,
                                     /*out*/UBYTE * hmac, /*out*/
                                     ULONG hmacLen )
{
    ( void ) ( algorithm ); //TODO what is the impact
    int index = 0;
    VGC_DRM_STATUS vgcStatus = VGC_DRM_STATUS_FAIL;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_hmac" );
    VGC_DRM_HARDENING_KEY_TYPE keyType = VGC_DRM_HARDENING_KEY_INVALID;
    vgcStatus = InitializeVGCDRMHardening ( &obj_handle,
                                            VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "InitializeVGCDRMHardening failed:status = %d\n", vgcStatus ) );

        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }
    keyType = getVgdrmKeyType ( keyHandle );
    vgcStatus = VGC_DRM_HARDENING_SignData ( obj_handle,
                                             keyType,
                                             data,
                                             dataLen,
                                             hmac,
                                             hmacLen
                                             );
#if 0
    /* Keeping it for debugging */
    printf("signature: hmac dump\n");
    for(index=0;index<hmacLen;index++)
    printf("%02x",hmac[index]);
    printf("\n");
#endif
    return SYSTEM_STATUS_GET_STATUS( vgcStatus );
}

STATUS AVCU_Netflix_WebCrypto_hmacVerify ( ULONG keyHandle,
                                           const ULONG algorithm,
                                           const UBYTE * data,
                                           ULONG data_len,
                                           const UBYTE * signature,
                                           ULONG signature_len,
                                           /*out*/BOOLEAN * isVerified )
{
    VGC_DRM_STATUS vgcStatus = VGC_DRM_STATUS_FAIL;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    ULONG keyType = VGC_DRM_HARDENING_KEY_INVALID;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_hmacVerify" );
    ( void ) ( algorithm );
    vgcStatus = InitializeVGCDRMHardening ( &obj_handle,
                                            VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "InitializeVGCDRMHardening failed:status = %d\n", vgcStatus ) );
        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }
    keyType = getVgdrmKeyType ( keyHandle );
    vgcStatus = VGC_DRM_HARDENING_VerifyData ( obj_handle,
                                               keyType,
                                               data,
                                               data_len,
                                               signature,
                                               signature_len,
                                               isVerified );
    return SYSTEM_STATUS_GET_STATUS( vgcStatus );
}

STATUS AVCU_Netflix_WebCrypto_loadDecryptedData ( ULONG keyHandle,
                                                  const UBYTE* cipherData,
                                                  const ULONG cipherDataLength,
                                                  const UBYTE* iv,
                                                  UBYTE* clearDataOut,
                                                  ULONG* clearDataOutLength )
{
    VGC_DRM_STATUS vgcStatus = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_loadDecryptedData" );

    vgcStatus = InitializeVGCDRMHardening ( &obj_handle,
                                            VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "InitializeVGCDRMHardening failed:status = %d\n", vgcStatus ) );
        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }
    ULONG keyType = getVgdrmKeyType ( keyHandle );
    vgcStatus = VGC_DRM_HARDENING_DecryptData ( obj_handle, keyType,
                                                cipherData,
                                                cipherDataLength,
                                                iv,
                                                clearDataOut,
                                                clearDataOutLength );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "VGC_DRM_HARDENING_EncryptData failed:status = %d\n", vgcStatus ) );

        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }
    return SYSTEM_STATUS_GET_STATUS( vgcStatus );
}

STATUS AVCU_Netflix_WebCrypto_storeEncryptedData ( ULONG keyHandle,
                                                   const UBYTE* clearData,
                                                   const ULONG clearDataLength,
                                                   const UBYTE* iv,
                                                   UBYTE* cipherDataOut,
                                                   ULONG* cipherDataOutLength )
{
    VGC_DRM_STATUS vgcStatus = VGC_DRM_STATUS_FAIL;
    ULONG hardening_id_length = 0;
    VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY( "AVCU_Netflix_WebCrypto_loadDecryptedData" );

    vgcStatus = InitializeVGCDRMHardening ( &obj_handle,
                                            VGC_DRM_HRDN_SERVICE_NETFLIX );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "InitializeVGCDRMHardening failed:status = %d\n", vgcStatus ) );

        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }
    ULONG keyType = getVgdrmKeyType ( keyHandle );
    vgcStatus = VGC_DRM_HARDENING_EncryptData ( obj_handle, keyType,
                                                clearData,
                                                clearDataLength,
                                                iv,
                                                cipherDataOut,
                                                cipherDataOutLength );
    if ( VGC_DRM_STATUS_OK != vgcStatus )
    {
        AVCU_CDM_DIAG_LOG_ERROR(
                ( "VGC_DRM_HARDENING_EncryptData failed:status = %d\n", vgcStatus ) );

        return SYSTEM_STATUS_GET_STATUS( vgcStatus );
    }

    AVCU_CDM_DIAG_LOG_INFO( ( "outlength = %d\n", *cipherDataOutLength ) );
    return SYSTEM_STATUS_GET_STATUS( vgcStatus );
}

