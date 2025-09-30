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
*  Project Name             :    Product
*  Task/Module Name    :    VG Session Support
*  File Name                  :    vg_response.c
*  Author                       :    Ramesh Arsam
*  Originated                  :
*
*  Description                 :    This file contains the VG Session Support related functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "n3t009.h"
#include "netutils.h"
#include "vg_cadrm_api.h"

/* Intramodule includes */
#include "ca_core.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vg_common.h"
#include "vgc_drm.h"
#include "sac_support.h"
#include "vg_util.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "casm_ev.h"
#include "vg_session.h"
#include "vg_freelist.h"
#include "vg_mpeg_dvb.h"
#include "cautil.h"
#include "vgc_parental.h"
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
#include "sub_mon.h"
#include "caoshndl.h"
#endif

#define ATTRIBUTE_ID_SIZE                             (1)
#define  ATTRIBUTE_VALUE_SIZE                      (1)

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
typedef struct
{
    TAG     connection;
    USHORT  event_id;
    USHORT  service_id;
    ULONG   rced_expiry_date;
    BOOLEAN is_expiry_notified;
}VGSS_RECORD_EXPIRY_DATE;

static VGSS_RECORD_EXPIRY_DATE f_record_expiry_date[MAX_NUM_SIMULTANEOUS_RECORDINGS] = {{0}};

extern HANDLE GetEitPfHandle(TAG connection);
extern GCA_STATUS CheckNewPfAcquired (HANDLE current_eitpf_hdl);
extern GCA_STATUS CaTableGetDvbEventRef(DVB_EVENT_REF *event_ref, TAG connection);
#endif

typedef struct ca_response_blob
{
   HANDLE ca_blob_tag;
   ULONG ca_blob_length;
   ULONG ca_condition_identifier;
}CA_RESPONSE_BLOB;

static void VGSS_ProcessDescriptorList(void* payload);
static void VGSS_ProcessCloseAck(CA_PL_VG_SESSION_RESPONSE *payload);
static STATUS VGSS_ProcessDRMResponseBlob(VG_SESSION_RESPONSE_INFO *response_info, ULONG *viewing_status);
static void VGSS_ProcessLicenseIdentifer(UBYTE *license_id, USHORT license_id_length);
static void VGSS_ExtractDRMResponseBlobInfo(UBYTE* payload, ULONG bytes_processed,
        VG_SESSION_RESPONSE_INFO *response_info);
static void VGSS_ExtractLicenseIdentifierInfo(UBYTE *payload,
        ULONG bytes_processed, VG_SESSION_RESPONSE_INFO *response_info);
static void VGSS_ExtractOperationStatusInfo(UBYTE *payload, ULONG bytes_processed,
                VG_SESSION_OPERATION_STATUS_INFO *operation_info);
static void VGSS_PerformPostProcessing(VG_SESSION *vg_session, VG_SESSION_RESPONSE_INFO *response_info);
static UBYTE *VGSS_GetDescriptorList (CA_PL_VG_SESSION_RESPONSE *pld);
static void VGSS_FreeResponseData (HANDLE tag);
static void VGSS_CopyResponseData (CA_PL_VG_SESSION_RESPONSE *vg_session_response, UBYTE *desc_list);
static void VGSS_ExtractAndProcessUCCSData (UBYTE * descp, ULONG bytes_processed, ULONG desc_len, ULONG xconnection);
static void VGSS_ExtractCAConditionIdentifierInformation (UBYTE * descp, ULONG bytes_processed,
                                                                         ULONG * ca_condition_identifier,
                                                                         ULONG * ca_condition_flag);
static void VGSS_ExtractStreamListInformation (UBYTE * descp, UBYTE bytes_processed,
                                                                          PMT_RESPONSE * pmt_resp);
#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
static void VGSS_ExtractCAOperationStatusInfo(UBYTE *payload, ULONG bytes_processed, PMT_RESPONSE *pmt_resp);
#endif
static void VGSS_ExtractPMTRequestIdentifier (UBYTE *descp, ULONG bytes_processed,
                                                            ULONG *request_identifier);

static void VGSS_ExtractGroupDescriptor( UBYTE *descp, ULONG desc_list_length,
                                                       PMT_RESPONSE *pmt_response,
                                                       ULONG xconnection,
                                                       VG_SESSION_OPERATION_STATUS_INFO *operation_info);

static void VGSS_ExtractCARespBlobData (UBYTE * descp, ULONG bytes_processed,
                                                       CA_RESPONSE_BLOB * response_blob, UBYTE * num_ca_cond_identifiers);

static void VGSS_ProcessCAResponseBlobData (PMT_RESPONSE *pmt_response,
                                            USHORT num_pmt_group_resp,
                                            CA_RESPONSE_BLOB *ca_resp_blob,
                                            UBYTE num_ca_cond_identifiers,
                                            VG_SESSION* vg_session);

static void VGSS_ExtractDescHeader(UBYTE *desc_start,
                                   unsigned int *bytes_processed,
                                   UBYTE *desc_tag,
                                   ULONG *desc_len);

static void VGSS_setHDCPDataFromUCCSData(UBYTE hdcp_value);

static void VGSS_setCGMSADataFromUCCSData(UBYTE cgms_value);

static void ReportViewingProblemToCore(VG_SESSION* vg_session);

extern void VGSS_UpdateNumberOfCAConditionIdentifier (ULONG xconnection,
                                                                UBYTE num_ca_cond_identifier);

extern ULONG GetULongFromBigEndienDesc(UBYTE *inbytes);
extern USHORT GetUShortFromBigEndienDesc(UBYTE *inbytes);
extern void CaPpvHandleEventStatus(ULONG payload_length, UBYTE *payload_ptr,
                                                 ULONG ca_condition_identifier,  STREAM_INFO *streams,
                                                 UBYTE num_streams, VG_SESSION* vg_session);
extern STATUS CORE_SetParentalRating(ULONG xconnection, UBYTE p_rating);
#ifdef ENABLE_MW_PARENTAL_HANDLING
static void VGSS_ExtractCAParentalRatingAndPostToCore(VG_SESSION *vg_session,
                                                      UBYTE *desc_data,
                                                      ULONG desc_len,
                                                      CA_RESPONSE_BLOB *ca_response_blob,
                                                      ULONG num_ca_cond_identifiers);
#endif /*ENABLE_MW_PARENTAL_HANDLING*/

extern OS_EVENT *f_svm_vgc_sync_sem;
extern ULONG f_svm_vgc_close_xconn;

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
static void VGSS_SetEventExpiryDateFromUCCSData(TAG xconnection, ULONG rced_expiry_date);
static void SetRecordExpiryDateInStoredList(VGSS_RECORD_EXPIRY_DATE rced_expiry_date);
static STATUS GetRecordExpiryDateFromStoredList(TAG xconnection, UBYTE *stored_exp_date_idx);
static BOOLEAN IsRecordExpiryDateNotified(DVB_EVENT_REF event_ref);
#endif


/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractOperationStatusInfo
 *  Description   :  This function extracts the CA/DRM opeation status flags from the
 *              Operation status info descriptor.
 *
 *  Parameters    : Operation Status Info Descriptor List Pointer
 *  Changes       : none
 *  Returns       : ca_operation_flag, drm_operation_flag
 *
 ******************************************************************************/
static void VGSS_ExtractOperationStatusInfo(UBYTE *payload, ULONG bytes_processed,
                VG_SESSION_OPERATION_STATUS_INFO *operation_info)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractOperationStatusInfo",
                                                 "bytes_processed %d", bytes_processed));

    operation_info->operation_status = GetULongFromBigEndienDesc(&payload[bytes_processed]);
    bytes_processed += 4;

    operation_info->ca_operation_flag = GetULongFromBigEndienDesc(&payload[bytes_processed]);
    bytes_processed += 4;

    operation_info->drm_operation_flag = GetULongFromBigEndienDesc(&payload[bytes_processed]);
    bytes_processed += 4;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractOperationStatusInfo",
                                                 "operation_status %x  ca_flags %x drm_flags %x",
                                                 operation_info->operation_status,
                                                 operation_info->ca_operation_flag,
                                                 operation_info->drm_operation_flag));
}

#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractCAOperationStatusInfo
 *  Description   :  This function extracts the group specific CA operation status flags from the
 *              CA Operation status info descriptor.
 *
 *  Parameters    : CA Operation Status Info Descriptor List Pointer
 *  Changes       : none
 *  Returns       : ca_operation_flag
 *
 ******************************************************************************/
static void VGSS_ExtractCAOperationStatusInfo(UBYTE *payload, ULONG bytes_processed, PMT_RESPONSE *pmt_resp)
{
    pmt_resp->ca_operation_flag = GetULongFromBigEndienDesc(&payload[bytes_processed]);
    bytes_processed += 4;

    pmt_resp->ca_operation_status_presence = TRUE;
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractCAOperationStatusInfo",
                                                 "<GROUP_SPECIFIC_OP_STATUS> ca_flags %x",pmt_resp->ca_operation_flag));
}
#endif
/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessDRMResponseBlob
 *  Description   : This function Passes the DRM response blob to VGDRM through
 *              Pass on the DRM Error Response Blob received from VG Session to VG DRM
 *              VGDRM will parse, process the blob and provide actual error code to CASM
 *
 *  Parameters    : Pointer to blob descriptor, length of drm blob descriptor
 *  Changes       :  none
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS VGSS_ProcessDRMResponseBlob(VG_SESSION_RESPONSE_INFO *response_info, ULONG *viewing_status)
{
#ifdef ENABLE_DRM_CRYPTO_HANDLING
    VGC_DRM_HANDLE status_object_handle = 0;
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    ULONG license_status_flags = 0;
#endif
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDRMResponseBlob", "Entry"));

    do
    {
#ifdef ENABLE_DRM_CRYPTO_HANDLING
        /*Create status object*/
        status = VGDRM_Support_OpenStatusObject(&status_object_handle);
        if(status != OK)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDRMResponseBlob", "status=%d", status));
            break;
        }

        /*Set the drm response blob with DRMA*/
        drm_status = VGC_DRM_Status_SetStatusBlob(status_object_handle,
                                              VGC_DRM_STATUS_BLOB_TYPE_BIN,
                                              response_info->drm_response_blob_info.drm_response_blob,
                                              response_info->drm_response_blob_info.drm_response_blob_length);

        if(drm_status == VGC_DRM_STATUS_OK)
        {
            status = VGDRM_Support_StatusGetStatus(status_object_handle, &license_status_flags);
            if(status == OK)
            {
                *viewing_status = VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus(license_status_flags);
            }
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDRMResponseBlob",
				     "VGC_DRM_Status_SetStatusBlob failed. status=0x%x", drm_status));
        }

        /* We can destroy the status object now */
        VGDRM_Support_DestroyStatusObject(status_object_handle);

#endif /*ENABLE_DRM_CRYPTO_HANDLING*/
    }while(FALSE);

    /*Free the memory which is holding the drm response blob*/
    if (response_info->drm_response_blob_info.drm_response_blob_tag != NULL)
    {
        CORE_MFree (response_info->drm_response_blob_info.drm_response_blob_tag);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDRMResponseBlob", "memory tag is NULL"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractDRMResponseBlobInfo
 *  Description   : This function extracts the DRM response blob from the DRM blob descriptor
 *
 *  Parameters    : payload , bytes_processed, drm_response_blob, drm_blob_length
 *  Changes       :  drm_response_blob, drm_blob_length
 *  Returns       : none
 *
 ******************************************************************************/
static void VGSS_ExtractDRMResponseBlobInfo(UBYTE* payload,
                  ULONG bytes_processed, VG_SESSION_RESPONSE_INFO *response_info)
{
    USHORT drm_blob_length;
    HANDLE tag;
    UBYTE *drm_blob = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractDRMResponseBlobInfo", "Entry"));

    /* DRM blob length is stored in 2 bytes */
    drm_blob_length = GetUShortFromBigEndienDesc(&payload[bytes_processed]);
    response_info->drm_response_blob_info.drm_response_blob_length = drm_blob_length;
    bytes_processed += 2;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractDRMResponseBlobInfo",
                                                 "blob_length %d",drm_blob_length));

    if (drm_blob_length != 0)
    {
        tag = (void*)CORE_MAlloc (drm_blob_length);
        response_info->drm_response_blob_info.drm_response_blob_tag = tag;

        if (tag != NULL)
        {
            drm_blob =  (UBYTE*)CORE_MLock (tag);
            if (drm_blob != NULL)
            {
                /* Extract the DRM error response blob */
                memcpy (drm_blob, &payload[bytes_processed], drm_blob_length);
                response_info->drm_response_blob_info.drm_response_blob = drm_blob;
                CORE_MUnlock (tag);
            }
         }
     }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessLicenseIdentifer
 *  Description   : This function processes the license id
 *
 *  Parameters    : payload, bytes_processed, vg_session
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void VGSS_ProcessLicenseIdentifer(UBYTE *license_id, USHORT license_id_length)
{
    void * temp_tag;
    UBYTE * temp_license_id = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessLicenseIdentifer", "Entry"));

    /*Allocate temp buffer for manupulation purpose*/
    temp_tag = (void*)CORE_MAlloc(license_id_length);
    if(temp_tag != NULL)
    {
        temp_license_id = (UBYTE*)CORE_MLock (temp_tag);
        if(temp_license_id != NULL)
        {
            memcpy(temp_license_id, license_id, license_id_length);

            /*Convert to ascii string*/
            CA_ConvertHexToAscii(license_id, temp_license_id, license_id_length);

            /*Each nibble in hex is converted to 1 byte in ascii, so actual length of license id is twice the size of hex array*/
            /* SHIM expects the Null terminated License Identifier Byte array, so convert and terminate!!! */
            license_id[license_id_length *2] = '\0';
            license_id[license_id_length *2 + 1] = '\0';

        /*Free the temporary allocated memory*/
        CORE_MUnlock(temp_tag);
        CORE_MFree(temp_tag);
        }
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessLicenseIdentifer",
                                                     "license_id: %s", license_id));
}


/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractLicenseIdentifierInfo
 *  Description   : This function extracts the license id from the license id descriptor
 *
 *  Parameters    : payload, bytes_processed, vg_session
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void VGSS_ExtractLicenseIdentifierInfo(UBYTE *payload,
        ULONG bytes_processed, VG_SESSION_RESPONSE_INFO *response_info)
{
    USHORT license_id_length = 0;
    UBYTE *license_identifier = NULL;

    if(response_info != NULL)
    {

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractLicenseIdentifierInfo",
                "bytes_processed=%d", bytes_processed));

        license_id_length = GetUShortFromBigEndienDesc(&payload[bytes_processed]);

        bytes_processed += 2;

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractLicenseIdentifierInfo",
                "license_id_len %d bytes_processed=%d",license_id_length, bytes_processed));

        if (license_id_length != 0)
        {
            /*Below memory shall be freed by SVM after event SVM_EV_DRM_LICENSE_ACQUIRED is consumed*/
            /*Memory required shall be equal to double the size of license_id length + 2 bytes for string termination*/

            response_info->drm_license_id_info.tag = (void*)CORE_MAlloc ((license_id_length * 2) + 2);
            if(response_info->drm_license_id_info.tag != NULL)
            {
                license_identifier = (UBYTE*)CORE_MLock (response_info->drm_license_id_info.tag);
                if(license_identifier != NULL)
                {
                    /* Extract the License Identifier information */
                    memcpy (license_identifier, &payload[bytes_processed], license_id_length);
                    response_info->drm_license_id_info.license_id_length = license_id_length * 2; /*Fixed - Store the string lenght, not hex length */

                    /*Convert the license id to ascii*/
                    VGSS_ProcessLicenseIdentifer(license_identifier, license_id_length);

                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractLicenseIdentifierInfo",
                            "license_identifier=%s response_info->drm_license_id_info.license_id_length = %d",
                            license_identifier, response_info->drm_license_id_info.license_id_length));

                    CORE_MUnlock (response_info->drm_license_id_info.tag);
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ExtractAndProcessCARespBlobInfo
 *  Description      :
 *
 *  Parameters      :
 *  Changes          :
 *  Returns           :
 *
 ******************************************************************************/
static void VGSS_ExtractCARespBlobData (UBYTE *descp,
                                                        ULONG bytes_processed,
                                                        CA_RESPONSE_BLOB *ca_response_blob,
                                                        UBYTE *num_ca_cond_identifiers)
{
    ULONG ca_condition_identifier = 0;
    ULONG desc_length = 0;
    UBYTE indx = 0;
    UBYTE *blob = NULL;

    /* first 4 bytes of CA response blob is reserved, so skip 4 bytes*/
    bytes_processed += 4;

    *num_ca_cond_identifiers = descp[bytes_processed++];

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "VGSS_ExtractCARespBlobData",
                                  "num_ca_cond_identifier : %d",
                                   *num_ca_cond_identifiers));


    for (indx = 0; indx < *num_ca_cond_identifiers; indx++)
    {
        ca_condition_identifier =  GetULongFromBigEndienDesc (&descp[bytes_processed]);
        bytes_processed += 4;

        desc_length =  GetULongFromBigEndienDesc (&descp[bytes_processed]);
        bytes_processed += 4;

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "VGSS_ExtractCARespBlobData",
                                      "ca_condition_identifier : %d, desc_length : %d",
                                       ca_condition_identifier, desc_length));

        if ((ca_response_blob[indx].ca_blob_tag = CORE_MAlloc (desc_length)) != NULL)
        {
            if ((blob = (UBYTE*) CORE_MLock (ca_response_blob[indx].ca_blob_tag)) !=NULL)
            {
                memcpy (blob, &descp[bytes_processed], desc_length);
                ca_response_blob[indx].ca_condition_identifier = ca_condition_identifier;
                ca_response_blob[indx].ca_blob_length = desc_length;
                CORE_MUnlock (ca_response_blob[indx].ca_blob_tag);

                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractCARespBlobData",
                                "Copied CA response Blob for ca_condition_identifier=%d desc_length=%d",
                                ca_condition_identifier, desc_length));
            }
            else
            {
                CORE_MFree (ca_response_blob[indx].ca_blob_tag);
                ca_response_blob[indx].ca_blob_tag = NULL;
            }
        }

       bytes_processed += desc_length;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractPMTRequestIdentifier
 *  Description      :
 *
 *  Parameters      :
 *  Changes          :
 *  Returns           :
 *
 ******************************************************************************/
static void VGSS_ExtractPMTRequestIdentifier (UBYTE *descp,
                                                                        ULONG bytes_processed,
                                                                        ULONG *request_identifier)
{

    *request_identifier = GetULongFromBigEndienDesc (&descp[bytes_processed]);
    bytes_processed += 4;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractPMTRequestIdentifier",
                                    " request_identifier : %d ", *request_identifier));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractStreamListInformation
 *  Description      :
 *
 *  Parameters      :
 *  Changes          :
 *  Returns           :
 *
 ******************************************************************************/
static void VGSS_ExtractStreamListInformation (UBYTE *descp,
                                                                            UBYTE bytes_processed,
                                                                            PMT_RESPONSE *pmt_resp)
{
   USHORT indx = 0;

   pmt_resp->num_streams = descp[bytes_processed++];

   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractStreamListInformation",
                                   "num_streams : %d ", pmt_resp->num_streams));

   for (indx = 0; indx < pmt_resp->num_streams; indx++)
   {
      pmt_resp->streams[indx].es_pid = GetUShortFromBigEndienDesc( &descp[bytes_processed]);
      bytes_processed += 2;

      VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractStreamListInformation",
                                  "stream_pid_list: [indx=%d ]  [es_pid=%d]", indx, pmt_resp->streams[indx].es_pid));
   }
}

/*******************************************************************************
 *
 *  Function Name : ExtractSessionCAConditionIDInformation
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void VGSS_ExtractCAConditionIdentifierInformation (UBYTE *descp,
                                                                                        ULONG bytes_processed,
                                                                                        ULONG *ca_condition_identifier,
                                                                                        ULONG *ca_condition_flag)
{

    *ca_condition_identifier = GetULongFromBigEndienDesc(&descp[bytes_processed]);
    bytes_processed += 4;

    *ca_condition_flag = GetULongFromBigEndienDesc(&descp[bytes_processed]);
    bytes_processed += 4;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "VGSS_ExtractCAConditionIdentifierInformation",
                                   "ca_condition_identifier : %d ca_condition_flag: %d",
                                   *ca_condition_identifier,
                                   *ca_condition_flag));

}
/*******************************************************************************
 *
 *  Function Name  : ExtractUCCSInformation
 *  Description       :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void VGSS_ExtractAndProcessUCCSData(UBYTE *descp,
                                          ULONG bytes_processed,
                                          ULONG desc_len,
                                          ULONG xconnection)
{
    UBYTE attribute_id = 0;
    UBYTE attribute_value_size = 0;
    UBYTE macrovision_attr_value = 0;
    UBYTE cgms_attr_value = 0;
    UBYTE hdcp_attr_value = 0;
    UBYTE image_constrain_value = 0;
    UBYTE ca_to_drm_export = 0;
    BOOLEAN anti_taping_info;
    ULONG bytes_read = 0;
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
    ULONG rced_data = 0;
#endif

#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
    UBYTE ng_watermark_id = 0;
    STATUS status = NOT_OK;
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */


    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractAndProcessUCCSData",
                            "Found VG_SESSION_UCCS_DESC_TAG with len %u",
                            desc_len));

    while (bytes_read < desc_len)
    {
        attribute_id = descp[bytes_processed++];

        attribute_value_size = descp[bytes_processed++];

        if (attribute_value_size != 0)
        {
            switch (attribute_id)
            {
                case VG_SESSION_UCCS_ATTR_APS:
                    macrovision_attr_value = descp[bytes_processed];
                    anti_taping_info = (macrovision_attr_value & 0x03)? TRUE : FALSE;
                    CORE_SetMacrovisionAntiTaping ((TAG)xconnection, anti_taping_info);
                    break;

                case VG_SESSION_UCCS_ATTR_HDCP:
                    hdcp_attr_value = descp[bytes_processed];
                    break;

                case VG_SESSION_UCCS_ATTR_CGMSA:
                    cgms_attr_value = descp[bytes_processed];
                    VGSS_setCGMSADataFromUCCSData(cgms_attr_value);
                    break;

                case VG_SESSION_UCCS_ATTR_ICT:
                    image_constrain_value = descp[bytes_processed];
                    break;

                case VG_SESSION_UCCS_ATTR_CADRM_EXP:
                    ca_to_drm_export = descp[bytes_processed];
                    ca_to_drm_export &= 0x03;
                    CORE_SetCAToDRMExport ((TAG)xconnection, ca_to_drm_export);
                    break;

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
                case VG_SESSION_UCCS_ATTR_RCED: /*extract record content expiry date*/
                    rced_data = GetULongFromBigEndienDesc(&descp[bytes_processed]);
                    VGSS_SetEventExpiryDateFromUCCSData((TAG)xconnection,rced_data);
                    break;
#endif

#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
                case VG_SESSION_UCCS_ATTR_WM:
                    ng_watermark_id = descp[bytes_processed];
                    status = VGSS_SetNGWatermarkingID ((TAG)xconnection, ng_watermark_id);
                    if (status != OK)
                    {
                        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_ExtractAndProcessUCCSData",
                                  "VG_SetNGWatermakringID() is failed status %d", status));
                    }
                    break;
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */

                default:
                    break;
            }
            bytes_processed += attribute_value_size;
        }

        bytes_read += (ATTRIBUTE_ID_SIZE + ATTRIBUTE_VALUE_SIZE + attribute_value_size);
    }

    CORE_SetCopyProtection ((TAG)xconnection, (BOOLEAN)hdcp_attr_value, (BOOLEAN)image_constrain_value);

    /* check UCCS DATA and set HDCP */
    VGSS_setHDCPDataFromUCCSData(hdcp_attr_value);

    CORE_SetVBIData ((TAG)xconnection, macrovision_attr_value, cgms_attr_value);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractAndProcessUCCSData",
                       "anti_taping_info 0x%x   hdcp_attr_value: 0x%x cgms_attr_value: 0x%x image_constrain_value: 0x%x",
                       anti_taping_info,
                       hdcp_attr_value,
                       cgms_attr_value,
                       image_constrain_value));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractGroupDescriptor
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void VGSS_ExtractGroupDescriptor( UBYTE *descp,
                                                         ULONG desc_list_length,
                                                         PMT_RESPONSE *pmt_response,
                                                         ULONG xconnection,
                                                         VG_SESSION_OPERATION_STATUS_INFO *operation_info)
{
    UBYTE desc_tag = 0;
    ULONG desc_len = 0;
    unsigned int  bytes_processed = 0;

    pmt_response->xconnection = xconnection;
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractGroupDescriptor",
                     "for xconnection %d", xconnection));

    do
    {
        /*Extract the descriptor tag and length for each of the individual descriptors.
             this increments bytes_processed */
        VGSS_ExtractDescHeader(descp, &bytes_processed, &desc_tag, &desc_len);

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractGroupDescriptor",
                                                 "desc_tag 0x%x desc_len=%d bytes_processed=%d",
                                                 desc_tag, desc_len, bytes_processed));

        VGSS_PrintDescriptorData(&descp[bytes_processed], desc_len);
        switch (desc_tag)
        {
            case VG_SESSION_STREAM_LIST_DESC_TAG:
            VGSS_ExtractStreamListInformation (descp, bytes_processed, pmt_response);
            GetStreamTypeForStreamPid (pmt_response);
            break;

            case VG_SESSION_UCCS_DESC_TAG:
            VGSS_ExtractAndProcessUCCSData (descp, bytes_processed, desc_len, xconnection);
            break;

            case VG_SESSION_CA_CONDITION_DESC_TAG:
            VGSS_ExtractCAConditionIdentifierInformation (descp,
                                                                                 bytes_processed,
                                                                                 &(pmt_response->ca_condition_identifier),
                                                                                 &(pmt_response->ca_condition_flag));
			VGSS_UpdateCAConditionStatus(xconnection, pmt_response);
            break;

#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
			case VG_SESSION_CA_OPERATION_STATUS_DESC_TAG:
			VGSS_ExtractCAOperationStatusInfo(descp, bytes_processed, pmt_response);
            break;
#endif
            default:
            break;
        }

      /*Point to start of next desc*/
      bytes_processed += desc_len;
    }while (bytes_processed < desc_list_length);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetDescriptorList
 *  Description      : Returns the stored Desc list
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns           : Desc list on success else NULL
 *
 ******************************************************************************/
static UBYTE *VGSS_GetDescriptorList (CA_PL_VG_SESSION_RESPONSE *pld)
{
    UBYTE* desc_list = NULL;

    if (pld->tag !=  NULL)
    {
        desc_list = (UBYTE*)CORE_MLock (pld->tag);
        if (desc_list != NULL)
        {
            VGSS_PrintDescriptorData(desc_list, pld->desc_list_length);
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDescriptorList", "failed to lock"));
            CORE_MFree (pld->tag);
        }
    }

   return desc_list;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_FreeResponseData
 *  Description      : Frees VG session response data
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_FreeResponseData (HANDLE tag)
{
    if (tag != NULL)
    {
        CORE_MFree (tag);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "VGSS_FreeResponseData", "Memory Freed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CopyResponseData
 *  Description      :
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_CopyResponseData (CA_PL_VG_SESSION_RESPONSE *vg_session_response,
                                        UBYTE *desc_list)
{
    UBYTE *descp_list_ptr;

    vg_session_response->tag = (void*)CORE_MAlloc (vg_session_response->desc_list_length);
    if  (vg_session_response->tag !=  NULL)
    {
        descp_list_ptr = (UBYTE*)CORE_MLock (vg_session_response->tag);
        if (descp_list_ptr != NULL)
        {
            memcpy (descp_list_ptr, desc_list, vg_session_response->desc_list_length);
            CORE_MUnlock (vg_session_response->tag);
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CopyResponseData", "copied"));
         }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CopyResponseData", "failed to lock"));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_PerformPostProcessing
 *  Description      : This function performs post processing of response
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_PerformPostProcessing(VG_SESSION *vg_session, VG_SESSION_RESPONSE_INFO *response_info)
{
    STATUS status = NOT_OK;
    ULONG viewing_status = CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED;

    /*Avoid PCLint*/
    status = status;

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)
    CA_PL_ENABLE_STREAM_DRM_CONTENT stream_drm_content_pl;
#endif

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_PerformPostProcessing", "Entry"));

    do
    {
        if(response_info == NULL)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing","response_info is NULL"));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing",
                "response_info->operation_status_info.drm_operation_flag  = %#X",
                response_info->operation_status_info.drm_operation_flag ));

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
        if(response_info->operation_status_info.drm_operation_flag & VG_SESSION_DRM_OPERATION_STATUS_UPDATED)
        {
            viewing_status = CADRM_LICENSE_STATUS_FLAGS_READY;
            status = OK;

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing",
                    "Factory card feature - Pass on the license identifier to Core. License identifier is %s",
                    ((NULL == response_info->drm_license_id_info.tag)?"NULL":"Not NULL")));

            if (NULL != response_info->drm_license_id_info.tag)
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing",
                        "Forcefully setting response_info->drm_license_id_info.tag to NULL"));

                CORE_MFree((HANDLE)response_info->drm_license_id_info.tag);

                response_info->drm_license_id_info.tag = NULL;
            }

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing","calling CORE_DRMLicenseAcquired"));

            /* Pass on the License Identifier Id to Core and subsequently to SHIM */
            CORE_DRMLicenseAcquired( vg_session->xconnection,
                                   response_info->drm_license_id_info.tag);
        }
#else
        if(response_info->operation_status_info.drm_operation_flag == VG_SESSION_DRM_OPERATION_STATUS_UPDATED)
        {
            viewing_status = CADRM_LICENSE_STATUS_FLAGS_READY;
            status = OK;

            /* Cache the license identifier */
            VGSS_CacheLicenseIdentifier(vg_session, &(response_info->drm_license_id_info));

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing",
                    "Pass on the license identifier to Core. License identifier is %s",
                    ((NULL == response_info->drm_license_id_info.tag)?"NULL":"VALID")));

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing","calling CORE_DRMLicenseAcquired"));

            /* Pass on the License Identifier Id to Core and subsequently to SHIM */
            CORE_DRMLicenseAcquired( vg_session->xconnection,
                                   response_info->drm_license_id_info.tag);


#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)
            if((vg_session->sessionType == SESSION_TYPE_IMPORT)
                || (vg_session->sessionType == SESSION_TYPE_DRM_PLAYBACK)
                || (vg_session->sessionType == SESSION_TYPE_DRM_TRANSCODE)
                ||((vg_session->sessionType == SESSION_TYPE_PLAYBACK_EXPORT)
                    &&  (vg_session->drm_protected == TRUE)))
            {
                stream_drm_content_pl.connection = (void*)vg_session->xconnection;

                StartDRMContent(&stream_drm_content_pl);
            }
#endif

        }
        else
        {
            /*operation does not involve DRM  no need to set the status blob with DRMA  only Failure case need to set the blob with DRMA*/
            if(response_info->operation_status_info.drm_operation_flag != VG_SESSION_DRM_OPERATION_STATUS_UNDEFINED)
            {
                /*In error scenarios, blob is set with VGDRM to get the license status */
                status = VGSS_ProcessDRMResponseBlob(response_info, &viewing_status);
            }

        }
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PerformPostProcessing","status=%d", status));

        if(status == OK)
        {
            /* Assign the status in the session */
            vg_session->drm_authstatus = viewing_status;
#ifdef ENABLE_DRM_CRYPTO_HANDLING
/*TO DO: Revisit this code,as it is not required while handling transcoding DRM error*/
            if ((viewing_status != CADRM_LICENSE_STATUS_FLAGS_READY)
                && ((vg_session->sessionType == SESSION_TYPE_PLAYBACK_EXPORT)
                    ||(vg_session->sessionType == SESSION_TYPE_TRANSCODE_EXPORT)
                    || (vg_session->sessionType == SESSION_TYPE_TRANSCODE)
                    || (vg_session->sessionType == SESSION_TYPE_DRM_TRANSCODE)))
            {
                CORE_NotifyDRMLicenseStatus(vg_session->xconnection, viewing_status);
            }
/* Notify the DRM STATUS APPENGINE if any one of below conditin is satisfy:
	1. OTT DRM Live or,
	2. OTT DRM VOD it is && because session type is not introduced while doing OTT DRM VOD. This needs to be corected in future. or,
	3. DRM PLAYBACK (Note In case DRM CA Error, it will get actual CA error from CA blob and convert CA to DRM and prapogate to EPG)
*/
            else if ((vg_session->sessionType == SESSION_TYPE_OTT_DRM_LIVE)
                    || ((vg_session->sessionType == SESSION_TYPE_VOD) && (vg_session->drm_protected))
                    || ((vg_session->sessionType == SESSION_TYPE_DRM_PLAYBACK)&&
                        (viewing_status != CADRM_LICENSE_STATUS_FLAGS_CA_ERROR)))
                    {
                        /*  Notify viewing status to APP */
                        VGDRM_Support_SendDRMViewingStatusToApp(viewing_status, 0, vg_session->xconnection, vg_session->event_ref);
                    }
#endif /* ENABLE_DRM_CRYPTO_HANDLING */
        }

    }while(FALSE);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_PerformPostProcessing", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessCAResponseBlobData
 *  Description      :
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_ProcessCAResponseBlobData (PMT_RESPONSE *pmt_response,
                                            USHORT num_pmt_group_resp,
                                            CA_RESPONSE_BLOB *ca_resp_blob,
                                            UBYTE num_ca_cond_identifiers,
                                            VG_SESSION* vg_session)
{
   USHORT pmt_grp_indx = 0;
   USHORT blob_indx = 0;
   UBYTE *descp = NULL;

   VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "VGSS_ProcessCAResponseBlobData",
                                   "num_ca_cond_identifiers: %d num_pmt_group_resp: %d ",
                                    num_ca_cond_identifiers, num_pmt_group_resp));

   while ((blob_indx < num_ca_cond_identifiers) && (ca_resp_blob[blob_indx].ca_blob_tag != NULL))
   {
      for (pmt_grp_indx = 0; pmt_grp_indx < num_pmt_group_resp; pmt_grp_indx++)
      {

         VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessCAResponseBlobData",
            "pmt_response.ca_condition_identifier=%d, ca_resp_blob.ca_condition_identifier=%d",
            pmt_response[pmt_grp_indx].ca_condition_identifier,
            ca_resp_blob[blob_indx].ca_condition_identifier));

         if (pmt_response[pmt_grp_indx].ca_condition_identifier == ca_resp_blob[blob_indx].ca_condition_identifier)
         {
            if ((descp = CORE_MLock (ca_resp_blob[blob_indx].ca_blob_tag)) != NULL)
            {
                VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessCAResponseBlobData",
                                    "ca_blob_length=%d CA blob data: xconnection [%d]",
                                    ca_resp_blob[blob_indx].ca_blob_length,
                                    pmt_response->xconnection));

                VGSS_PrintDescriptorData(descp, ca_resp_blob[blob_indx].ca_blob_length);
                CaPpvHandleEventStatus (ca_resp_blob[blob_indx].ca_blob_length,descp,
                                                          ca_resp_blob[blob_indx].ca_condition_identifier,
                                                          pmt_response[pmt_grp_indx].streams,
                                                          pmt_response[pmt_grp_indx].num_streams,
                                                          vg_session);

                CORE_MUnlock (ca_resp_blob[blob_indx].ca_blob_tag);
            }
            CORE_MFree (ca_resp_blob[blob_indx].ca_blob_tag);
            ca_resp_blob[blob_indx].ca_blob_tag = NULL;
            break;
         }
      }
      blob_indx++;
   }
}
/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessDescriptors
 *  Description      : This function processes the Descriptor list received from VG Session.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_ProcessDescriptors(UBYTE *desc_data,
                                    ULONG desc_list_length,
                                    VG_SESSION_RESPONSE_INFO *response_info,
                                    ULONG session_handle)
{
    VG_SESSION* vg_session = NULL;
    ULONG bytes_processed = 0;
    UBYTE desc_tag = 0;
    ULONG desc_len = 0;
    ULONG request_identifier = 0;
    PMT_RESPONSE pmt_response[MAX_STREAM_TYPE];
    USHORT num_pmt_resp_groups = 0;
    CA_RESPONSE_BLOB ca_response_blob[MAX_STREAM_TYPE];
    UBYTE num_ca_cond_identifiers = 0;
#ifdef ENABLE_MW_PARENTAL_HANDLING
     UBYTE *local_data;
#endif

    memset(pmt_response, 0x00, sizeof(PMT_RESPONSE) * MAX_STREAM_TYPE);
    memset(ca_response_blob, 0x00, sizeof(CA_RESPONSE_BLOB) * MAX_STREAM_TYPE);

    /*Get matching session object from list*/
    vg_session = VGSS_CASession_GetSessionObjectByVGSessionHandle(session_handle);

    if(vg_session == NULL)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSession_ProcessDescriptorList", "session obj is null"));
        return;
    }

    do
    {
        /*Extract the descriptor tag and length for each of the individual descriptors. */
        VGSS_ExtractDescHeader(desc_data, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptors",
                                                     "desc_tag 0x%x desc_len=%d bytes_processed=%d",
                                                     desc_tag, desc_len, bytes_processed));
        VGSS_PrintDescriptorData(&desc_data[bytes_processed], desc_len);

        switch (desc_tag)
        {
            case VG_SESSION_OPERATION_STATUS_DESC_TAG:
                VGSS_ExtractOperationStatusInfo(desc_data, bytes_processed, &(response_info->operation_status_info));
                break;

            case VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG:
                VGSS_ExtractDRMResponseBlobInfo(desc_data, bytes_processed, response_info);
                break;

            case VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG:
                VGSS_ExtractLicenseIdentifierInfo(desc_data, bytes_processed, response_info);
                break;

            case VG_SESSION_UCCS_DESC_TAG:
                VGSS_ExtractAndProcessUCCSData (desc_data, bytes_processed, desc_len,  vg_session->xconnection);
                break;

            case VG_SESSION_REQUEST_ID_DESC_TAG:
                VGSS_ExtractPMTRequestIdentifier(desc_data, bytes_processed, &request_identifier);
                break;

            case VG_SESSION_CA_RESPONSE_BLOB_DESC_TAG:
                {
                    VGSS_ExtractCARespBlobData(desc_data, bytes_processed, &ca_response_blob[0], &num_ca_cond_identifiers);
                    VGSS_UpdateNumberOfCAConditionIdentifier (vg_session->xconnection, num_ca_cond_identifiers);

#ifdef ENABLE_MW_PARENTAL_HANDLING
                    local_data = &desc_data[bytes_processed];

                     VGSS_ExtractCAParentalRatingAndPostToCore(vg_session,
                                                                local_data, desc_len,
                                                                &ca_response_blob[0],
                                                                num_ca_cond_identifiers);
#endif /*ENABLE_MW_PARENTAL_HANDLING*/
                }
                break;

            case VG_SESSION_GROUP_DESC_TAG:
                {
                    VGSS_ExtractGroupDescriptor(&desc_data[bytes_processed],
                                                      desc_len,
                                                      &pmt_response[num_pmt_resp_groups],
                                                      vg_session->xconnection,
                                                      &(response_info->operation_status_info));

                    num_pmt_resp_groups++;
                }
                break;

            default:
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptors",
                                                             "Received unexpected desc_tag %d", desc_tag));
                break;
        }

        /*Point to start of next desc*/
        bytes_processed += desc_len;
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptors",
                                                     "bytes_processed=%d", bytes_processed));

    }while (bytes_processed < desc_list_length);

    /*Perform Post processing*/
    VGSS_PerformPostProcessing(vg_session, response_info);

    /*Process PMT response only if request identifer matches*/
    if (vg_session->pmt_request_id == request_identifier)
    {
        VGSS_ProcessStreamOperationStatus(response_info, pmt_response, num_pmt_resp_groups);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptors",
                                            "vg_session->pmt_request_id=%d request_identifier=%d",
                                            vg_session->pmt_request_id, request_identifier));
    }

    /*Process CA response blob*/
    VGSS_ProcessCAResponseBlobData (pmt_response, num_pmt_resp_groups,
                             ca_response_blob, num_ca_cond_identifiers, vg_session);

    ReportViewingProblemToCore(vg_session);

}

/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessDescriptorList
 *  Description      : This function processes the Descriptor list received from VG Session.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_ProcessDescriptorList(void* payload)
{
    CA_PL_VG_SESSION_RESPONSE *pld = (CA_PL_VG_SESSION_RESPONSE*)payload;
    VG_SESSION_RESPONSE_INFO response_info = {{0}};
    UBYTE* desc_list = NULL;
    VG_SESSION* vg_session = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptorList",
                                                 "Received VG_SESSION_NOTIFICATION_COMMON"));

    do
    {
        /*Lock to the memory and get descriptor data*/
        desc_list = VGSS_GetDescriptorList (pld);
        if (desc_list == NULL)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptorList", "desc list is null"));
            break;
        }

        /*Get matching session object from list*/
        vg_session = VGSS_CASession_GetSessionObjectByVGSessionHandle(pld->session_handle);
        if(vg_session == NULL)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessDescriptorList", "session obj is null"));
            break;
        }

        /*Process descriptor list*/
        VGSS_ProcessDescriptors(desc_list, pld->desc_list_length, &response_info, pld->session_handle);
#if 0
        /* Cache the license identifier */
        VGSS_CacheLicenseIdentifier(vg_session, &(response_info.drm_license_id_info));
#endif
        /*Processing of response is finished, free the memory allocated for response data*/
        VGSS_FreeResponseData (pld->tag);
    }while(FALSE);
}


/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessCloseAck
 *  Description      : process the vgsession close acknowledgement
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_ProcessCloseAck(CA_PL_VG_SESSION_RESPONSE *payload)
{
    VG_SESSION *vg_session = NULL;

    if(payload != NULL)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessCloseAck",
                                                     "Received VG_SESSION_NOTIFICATION_CLOSE_ACK"));

        vg_session = VGSS_CASession_GetSessionObjectByVGSessionHandle(payload->session_handle);

        if(vg_session != NULL)
        {
            vg_session->session_state = VG_SESSION_STATE_CLOSED;

             VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_ProcessCloseAck",
                "session_info_tag=%x", vg_session->session_info_tag));

            if((f_svm_vgc_close_xconn != INVALID_XCONNECTION) && (f_svm_vgc_close_xconn == vg_session->xconnection))
            {
                OSSemPost(f_svm_vgc_sync_sem);
            }

            /*Free the memory which was allocated to cache the session information*/
            if (vg_session->session_info_tag != NULL)
            {
                CORE_MUnlock (vg_session->session_info_tag);

                CORE_MFree (vg_session->session_info_tag);
            }

#ifdef ENABLE_DRM_ABR
            /*Destroy status object if it was created*/
            if(vg_session->status_obj_handle != VGC_DRM_INVALID_OBJECT_HANDLE)
            {
                VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_STATUS, vg_session->status_obj_handle);
            }
#endif
            /*Remove the object and release it to free pool*/
            VGSS_CASession_RemoveSessionObject (vg_session->session_handle);
            VGSS_CASession_ReturnSessionObjectToPool (vg_session);
        }
        else
        {
           OSSemPost(f_svm_vgc_sync_sem);
        }
        VGSS_CheckPendingSessions();
    }
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_ProcessResponse
 *  Description      : This function processes the response from the vg session
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void Action_VGSS_ProcessResponse(void* payload)
{
    CA_PL_VG_SESSION_RESPONSE *pld = (CA_PL_VG_SESSION_RESPONSE*)payload;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_ProcessResponse",
                                                 "Notification_type %d", pld->notification_type));
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_ProcessResponse",
                                                 "List Length %d", pld->desc_list_length));

    switch (pld->notification_type)
    {
        case VG_SESSION_NOTIFICATION_COMMON:
            VGSS_ProcessDescriptorList(pld);
            break;

        case VG_SESSION_NOTIFICATION_CLOSE_ACK:
            VGSS_ProcessCloseAck(pld);
            break;

        default:
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_ProcessResponse",
                                                    "Received unexpected notification type %d", pld->notification_type));
            break;
    }
}


/*******************************************************************************
 *
 *  Function Name : VGSS_setCGMSADataFromUCCSData
 *  Description   : This function processes the CGMS-A bits received from VG Session
 *
 *  Parameters    :CGMSA value
 *  Changes       :none
 *  Returns       :void
 *
 ******************************************************************************/
static void VGSS_setCGMSADataFromUCCSData(UBYTE cgms_value)
{
    PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED pl = {0};
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_setCGMSADataFromUCCSData",
                                                 "uccs data type  [%d]", pl.data_type));

    pl.data_type = UCCS_DATA_TYPE_CGMSA;
    pl.attr_value = cgms_value;

    /*Post event to APP task*/
    CaOsEventSendToApp(EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED, &pl, sizeof(PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_setHDCPDataFromUCCSData
 *  Description   : This function processes the HDCP bit set for card on VG Session
 *
 *  Parameters    :HDCP value
 *  Changes       :none
 *  Returns       :void
 *
 ******************************************************************************/
static void VGSS_setHDCPDataFromUCCSData(UBYTE hdcp_value)
{
    PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED pl = {0};
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_setHDCPDataFromUCCSData",
                                                 "uccs data type  [%d]", pl.data_type));

    pl.data_type = UCCS_DATA_TYPE_HDCP;
    pl.attr_value = hdcp_value;

    /*Post event to APP task*/
    CaOsEventSendToApp(EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED, &pl, sizeof(PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractDescHeader
 *  Description   : Extract the Jupiter descripter tag and length
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void VGSS_ExtractDescHeader(UBYTE *desc_start,
                                                            unsigned int *bytes_processed,
                                                            UBYTE *desc_tag,
                                                            ULONG *desc_len)
{
    /*Get the descriptor tag and length*/
    *desc_tag = desc_start[*bytes_processed];
    (*bytes_processed)++;
    *desc_len = desc_start[*bytes_processed];
    (*bytes_processed)++;

    /*If the length of descriptor is more than 256 bytes then extended descriptor is sent by VGV.*/
    if (*desc_len == 0)
    {
        *desc_len = GetULongFromBigEndienDesc(&desc_start[*bytes_processed]);
        (*bytes_processed) += 4;
    }
}

#ifdef ENABLE_MW_PARENTAL_HANDLING
/*******************************************************************************
 *
 *  Function Name : VGSS_ExtractCAParentalRatingAndPostToCore
 *  Description   : Extract the parental rating through VGC interface
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void VGSS_ExtractCAParentalRatingAndPostToCore(VG_SESSION *vg_session,
                                                      UBYTE *desc_data,
                                                      ULONG desc_len,
                                                      CA_RESPONSE_BLOB *ca_response_blob,
                                                      ULONG num_ca_cond_identifiers)
{
    UBYTE p_rating;
    UBYTE max_parental_rating = 0;
    UBYTE idx;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractCAParentalRatingAndPostToCore",
                                "xconnection %d, desc_list_length %d vg_session->session_type [%d]",
                                vg_session->xconnection ,
                                num_ca_cond_identifiers,
                                vg_session->sessionType));

    /* Currently added to handle CA nad DRM record , It could be extended
      further session type
    */
    if ((vg_session->sessionType == SESSION_TYPE_CA_LIVE)||
        (vg_session->sessionType == SESSION_TYPE_PLAYBACK)||
        (vg_session->sessionType == SESSION_TYPE_DRM_RECORD) ||
        (vg_session->sessionType == SESSION_TYPE_LIVE_EXPORT))
     {
        /* if No rataing has been found, Min rating is posted as 1,
           So user can watch AV */
           max_parental_rating = 1;

        /*Go through all the descriptor and find the max rating for a service */
        for(idx = 0; idx < num_ca_cond_identifiers; idx++)
        {
            if (OK == VGC_GetParentalRating(desc_data, desc_len,
                                            ca_response_blob[idx].ca_condition_identifier,
                                            &p_rating))
            {
                /*Take the Max rating from all the descriptor and apply to service*/
                if (max_parental_rating < p_rating)
                    max_parental_rating = p_rating;
            }
        }

        CORE_SetParentalRating(vg_session->xconnection, max_parental_rating);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractCAParentalRatingAndPostToCore",
                                    "max_parental_rating %d", max_parental_rating));
     }
     else
     {
         VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ExtractCAParentalRatingAndPostToCore",
                                "Igonre the Call as session type is [%d]", vg_session->sessionType));
     }
}
#endif /*ENABLE_MW_PARENTAL_HANDLING*/

/*******************************************************************************
 *
 *  Function Name : VGSS_ClientNotifyCallback
 *  Description      : This is callback that is called by VG Session to notify middleware of type of response
 *                          VG Session invokes this callback function while sending response to CASM
 *                          we use the notification_type to understand the type of response. The desc_list can
 *                          be a collection of one or more descriptors with desc_list_length denoting total length
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VG_STATUS
 *
 ******************************************************************************/
VG_STATUS VGSS_ClientNotifyCallback(VG_ULONG client_id, VG_ULONG session_handle,
        VG_ULONG notification_type, VG_ULONG desc_list_length, VG_UBYTE* desc_list)
{
    STATUS post_status = NOT_OK;
    CA_PL_VG_SESSION_RESPONSE vg_session_response;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ClientNotifyCallback",
                                "client_id %d, session_handle 0x%x notification_type %d, desc_list_length %d",
                                client_id, session_handle, notification_type, desc_list_length));

    vg_session_response.client_id = client_id;
    vg_session_response.session_handle = session_handle;
    vg_session_response.notification_type = notification_type;
    vg_session_response.desc_list_length = desc_list_length;

    /*Dont have to process the descriptor list for close ACK, since it is empty list*/
     if((desc_list != NULL) && (notification_type != VG_SESSION_NOTIFICATION_CLOSE_ACK))
     {
          VGSS_CopyResponseData (&vg_session_response, desc_list);
     }

    /*Post event to casm task*/
    post_status = (STATUS)SendCasmEventDlyLoop(CA_EV_VG_SESSION_RESPONSE,
                                               &vg_session_response,
                                               sizeof(CA_PL_VG_SESSION_RESPONSE));
    /*Handle if posting the event fails*/
    if(post_status != OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_ClientNotifyCallback",
                                                         "Error in posting CA_EV_VG_VGSESSION_RESPONSE"));

        VGSS_FreeResponseData(vg_session_response.tag);
    }
    return post_status;
}


/*******************************************************************************
 *
 *  Function Name : CA_GetCaDrmAuthStatus
 *  Description      : This function is to be called by core to get CA or DRM error status, if any
 *  Parameters     : xconnection number
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/

void CA_GetCaDrmAuthStatus(ULONG xconnection,	CADRM_AUTH_STATUS *auth_status)
{
    VG_SESSION *vg_session = NULL;

    vg_session = VGSS_CASession_GetSessionObjectByXconnection(xconnection);
    if(NULL != vg_session)
    {
        auth_status->ca_authstatus = vg_session->ca_viewing_problem;
        auth_status->drm_authstatus = vg_session->drm_authstatus;
    }
}


/************************************************************************
*   Function     : ReportViewingProblemToCore
*   Description  : Inform Core about the viewing problem.
*                  Take CA and DRM viewing problems from Session and inform it to
*                  CORE.
*
*   Parameter    : [IN] vg_session - vg_session
*   Returns      : void
*
*************************************************************************/
static void ReportViewingProblemToCore(VG_SESSION* vg_session)
{
    switch (vg_session->sessionType)
    {
        /* currently notify only for live streaming session */
        case SESSION_TYPE_LIVE_EXPORT:
        case SESSION_TYPE_PLAYBACK_EXPORT:
        {
            CORE_NotifyCADRMViewingProblem( vg_session->xconnection,
                                            vg_session->ca_viewing_problem,
                                            vg_session->drm_authstatus);
        }
        break;

        default:
            break;
    }
}

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED

/*******************************************************************************
 *  Function Name : VGSS_SetEventExpiryDateFromUCCSData
 *  Description   : set OPPV expiry date extracted from RCED field of UCCS
 *  Parameters    : TAG xconnection, ULONG rced_expiry_date
 *  Returns       : void
 ******************************************************************************/
static void VGSS_SetEventExpiryDateFromUCCSData(TAG xconnection, ULONG rced_expiry_date)
{
    CA_STREAM_OPERATION                 x_operation;
    DVB_EVENT_REF                       present_event_ref = {0};
    HANDLE                              eitpf_hdl = NULL;
    VGSS_RECORD_EXPIRY_DATE             store_rced_expiry_date = {0};
    PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED pl = {0};

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetEventExpiryDateFromUCCSData",
                                                "xconnection %u, rced_expiry_date 0x%x",
                                                (ULONG)xconnection, rced_expiry_date));

    x_operation = GetXconnOperation(xconnection);

    if((STREAM_OP_RECORD == x_operation) && (0xFFFFFFFF != (uint32_t)rced_expiry_date))
    {
        if(GCA_OK != CaTableGetDvbEventRef(&present_event_ref,xconnection))
        {
            /*In case EIT PF is not available this moment, notify expiry on EIT PF update*/
            store_rced_expiry_date.connection = xconnection;
            store_rced_expiry_date.event_id = 0;
            store_rced_expiry_date.service_id = 0;
            store_rced_expiry_date.rced_expiry_date = rced_expiry_date;
            store_rced_expiry_date.is_expiry_notified = FALSE;

            SetRecordExpiryDateInStoredList(store_rced_expiry_date); /*Store event expiry in list*/

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SetEventExpiryDateFromUCCSData",
                                                             "Event info not available, Expiry will be notified on PF update"));
        }
        else if(present_event_ref.event_id != 0xFFFF)
        {
            if((eitpf_hdl = GetEitPfHandle(xconnection)) != NULL)
            {
                store_rced_expiry_date.connection = xconnection;
                store_rced_expiry_date.event_id = present_event_ref.event_id;
                store_rced_expiry_date.service_id = present_event_ref.service_id;
                store_rced_expiry_date.rced_expiry_date = rced_expiry_date;

                if(GCA_OK == CheckNewPfAcquired(eitpf_hdl))
                {
                    /*Notify expiry for current event*/
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetEventExpiryDateFromUCCSData",
                                                                    "expiry for current event %u notified",
                                                                    present_event_ref.event_id));

                    pl.event_ref = present_event_ref;
                    pl.expiry_date = rced_expiry_date;

                    CaOsEventSendToApp(EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED, &pl, sizeof(PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED));

                    store_rced_expiry_date.is_expiry_notified = TRUE;
                    SetRecordExpiryDateInStoredList(store_rced_expiry_date); /*Store event expiry in list*/
                }
                else
                {
                    /*Not current event, notify expiry on EIT PF update*/
                    store_rced_expiry_date.is_expiry_notified = FALSE;

                    SetRecordExpiryDateInStoredList(store_rced_expiry_date); /*Store event expiry in list*/

                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetEventExpiryDateFromUCCSData",
                                                                    "Not current event, Expiry will be notified on PF update"));

                }
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : SetRecordExpiryDateInStoredList
 *  Description   : set OPPV expiry date in stored list associated with x-connection
 *  Parameters    : TAG xconnection
 *  Returns       : void
 ******************************************************************************/
static void SetRecordExpiryDateInStoredList(VGSS_RECORD_EXPIRY_DATE rced_expiry_date)
{
    UBYTE exp_date_idx = 0;
    UBYTE free_slot = MAX_NUM_SIMULTANEOUS_RECORDINGS;

    for(exp_date_idx = 0;exp_date_idx<MAX_NUM_SIMULTANEOUS_RECORDINGS;exp_date_idx++)
    {
        if(f_record_expiry_date[exp_date_idx].connection == rced_expiry_date.connection)
        {
            f_record_expiry_date[exp_date_idx].event_id = rced_expiry_date.event_id;
            f_record_expiry_date[exp_date_idx].service_id = rced_expiry_date.service_id;
            f_record_expiry_date[exp_date_idx].rced_expiry_date = rced_expiry_date.rced_expiry_date;
            f_record_expiry_date[exp_date_idx].is_expiry_notified = rced_expiry_date.is_expiry_notified;
            free_slot = MAX_NUM_SIMULTANEOUS_RECORDINGS;
            break;
        }
        else if(CA_XCONNECTION_INVALID == f_record_expiry_date[exp_date_idx].connection)
        {
            free_slot = exp_date_idx;   /*Not breaking here as later it may have existing entry*/
        }
    }
    if(free_slot != MAX_NUM_SIMULTANEOUS_RECORDINGS)
    {
        f_record_expiry_date[free_slot].connection = rced_expiry_date.connection;
        f_record_expiry_date[free_slot].event_id = rced_expiry_date.event_id;
        f_record_expiry_date[free_slot].service_id = rced_expiry_date.service_id;
        f_record_expiry_date[free_slot].rced_expiry_date = rced_expiry_date.rced_expiry_date;
        f_record_expiry_date[free_slot].is_expiry_notified = rced_expiry_date.is_expiry_notified;
    }

}

/*******************************************************************************
 *  Function Name : GetRecordExpiryDateFromStoredList
 *  Description   : get OPPV expiry date from stored list associated with x-connection
 *  Parameters    : TAG xconnection
 *  Returns       : UBYTE index of list and STATUS
 ******************************************************************************/
static STATUS GetRecordExpiryDateFromStoredList(TAG xconnection, UBYTE *stored_exp_date_idx)
{
    UBYTE exp_date_idx = 0;
    STATUS status = NOT_OK;

    for(exp_date_idx=0;exp_date_idx<MAX_NUM_SIMULTANEOUS_RECORDINGS;exp_date_idx++)
    {
        if(f_record_expiry_date[exp_date_idx].connection == xconnection)
        {
            status = OK;
            *stored_exp_date_idx = exp_date_idx;
            break;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : IsRecordExpiryDateNotified
 *  Description   : check if OPPV event expiry date is already notified
 *  Parameters    : DVB_EVENT_REF event_ref
 *  Returns       : BOOLEAN
 ******************************************************************************/
static BOOLEAN IsRecordExpiryDateNotified(DVB_EVENT_REF event_ref)
{
    UBYTE exp_date_idx = 0;
    BOOLEAN notified = FALSE;

    for(exp_date_idx=0;exp_date_idx<MAX_NUM_SIMULTANEOUS_RECORDINGS;exp_date_idx++)
    {
        if( (f_record_expiry_date[exp_date_idx].event_id == event_ref.event_id)&&
            (f_record_expiry_date[exp_date_idx].service_id == event_ref.service_id) &&
            (f_record_expiry_date[exp_date_idx].is_expiry_notified == TRUE))
        {
            notified = TRUE;
            break;
        }
    }
    return notified;
}

/*******************************************************************************
 *  Function Name : VGSS_RemoveRecordExpiryDateFromStoredList
 *  Description   : remove OPPV expiry date from stored list associated with x-connection
 *  Parameters    : TAG xconnection
 *  Returns       : void
 ******************************************************************************/
void VGSS_ClearRecordExpiryDateFromStoredList(TAG xconnection)
{
    UBYTE exp_date_idx = 0;

    for(exp_date_idx=0;exp_date_idx<MAX_NUM_SIMULTANEOUS_RECORDINGS;exp_date_idx++)
    {
        if(f_record_expiry_date[exp_date_idx].connection == xconnection)
        {
            f_record_expiry_date[exp_date_idx].connection = CA_XCONNECTION_INVALID;
            f_record_expiry_date[exp_date_idx].event_id = 0;
            f_record_expiry_date[exp_date_idx].service_id = 0;
            f_record_expiry_date[exp_date_idx].rced_expiry_date = 0xFFFFFFFF;
            f_record_expiry_date[exp_date_idx].is_expiry_notified= FALSE;
            break;
        }
    }
}

/*******************************************************************************
 *  Function Name : VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate
 *  Description   : set OPPV expiry date extracted from RCED field of UCCS on PF update
 *  Parameters    : TAG xconnection
 *  Returns       : void
 ******************************************************************************/
void VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate(TAG xconnection)
{
    CA_STREAM_OPERATION                 x_operation;
    UBYTE                               exp_date_idx = 0;
    STATUS                              status = NOT_OK;
    DVB_EVENT_REF                       present_event_ref = {0};
    PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED pl = {0};
    VGSS_RECORD_EXPIRY_DATE             store_rced_expiry_date = {0};

    status = GetRecordExpiryDateFromStoredList(xconnection,&exp_date_idx);

    x_operation = GetXconnOperation(xconnection);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate",
                                                "EIT PF update for xconnection %u",
                                                (ULONG)xconnection));
    if( (status == OK) &&
        (STREAM_OP_RECORD == x_operation) &&
        (f_record_expiry_date[exp_date_idx].connection == xconnection))
    {
        if(GCA_OK == CaTableGetDvbEventRef(&present_event_ref,xconnection))
        {
            /*
                        Case 1 : Events are on RB and no change of expiry
                        Case 2 : Not notified as current event, expected to be updated on PF update
                    */
            if( FALSE == IsRecordExpiryDateNotified(present_event_ref))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate",
                                                            "Notify expiry 0x%x for xconnection %u event [%u %u %u %u]",
                                                            f_record_expiry_date[exp_date_idx].rced_expiry_date,
                                                            (ULONG)xconnection,
                                                            present_event_ref.event_id,
                                                            present_event_ref.service_id,
                                                            present_event_ref.transport_stream_id,
                                                            present_event_ref.original_network_id));

                store_rced_expiry_date.connection = xconnection;
                store_rced_expiry_date.event_id = present_event_ref.event_id;
                store_rced_expiry_date.service_id = present_event_ref.service_id;
                store_rced_expiry_date.rced_expiry_date = f_record_expiry_date[exp_date_idx].rced_expiry_date;
                store_rced_expiry_date.is_expiry_notified = TRUE;

                SetRecordExpiryDateInStoredList(store_rced_expiry_date);

                pl.event_ref = present_event_ref;
                pl.expiry_date = f_record_expiry_date[exp_date_idx].rced_expiry_date;

                CaOsEventSendToApp(EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED, &pl, sizeof(PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED));
            }
        }
    }
}

#endif

