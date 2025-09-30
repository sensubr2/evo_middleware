/*****************************************************************************
*
*  ibt004.h
*  --------
*  Header file. Synamedia VOD functions
*
*  Created: 01/11/05 by David Sayada
*
*******************************************************************************/

#ifndef IBT004_H
#define IBT004_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ndstypes.h"

#define MAX_VPECM_FILESIZE          10000
#define MAX_ECM_PAYLOAD_SIZE        MAX_VPECM_FILESIZE

/********************************************************************************/
/*                      Metadata Reception & Handling                           */
/********************************************************************************/
#define VOD_CURRENT_POSITION     0xFFFFFFFF

/* MD Status */
enum {
    MD_STATUS_OK                                          = 0x00,
    MD_STATUS_ERR_INVALID_TICKET_SIGNATURE                = 0x01,
    MD_STATUS_ERR_CARD_PURCHASE_NOT_VALIDATED             = 0x02,
    MD_STATUS_ERR_NDS_HEADEND_PURCHASE_NOT_VALIDATED      = 0x03,
    MD_STATUS_ERR_NON_NDS_HEADEND_PURCHASE_NOT_VALIDATED  = 0x04,
    MD_STATUS_ERR_PAS_INTERNAL_ERROR                      = 0x05,
    MD_STATUS_ERR_PARSE_PROBLEM                           = 0x06,
    MD_STATUS_ERR_INVALID_SIGNATURE                       = 0x07,
    MD_STATUS_ERR_FAIL_TO_GET_METADATA                    = 0x08
};

/* Descriptor tags. */
enum
{
    NDS_TICKET_BLOB_TAG             = 0x01,
    NDS_PAS_CONNECTION_INFO_TAG     = 0x02,
    NDS_CONFIG_PARAMETERS_TAG       = 0x03,
    NDS_ASSET_ID_STRING_TAG         = 0x04,
    NDS_FECM_BLOB_TAG               = 0x05,
    NDS_3RD_PARTY_TAG               = 0x06,
    NDS_PROJECT_TYPE_TAG            = 0x07,
    NDS_CP_BLOB_TAG                 = 0x08,
    NDS_EVENT_DESC_TAG              = 0x09,
    NDS_SESSION_TYPE_TAG            = 0x0A,
    NDS_FILE_SAVE_TAG               = 0x0B,
    NDS_OFFER_ID_TAG                = 0x0C
}; 

#define NDS_STU_SECONDS             0x00
#define NDS_STU_MILLISECONDS        0x01

#define NDS_SESSION_VOD             0x01
#define NDS_SESSION_NPVR            0x02

/* functions called by M/W or VOD client */

NDS_STATUS NDS_MDReceptionStart(
    NDS_ULONG    x_connection,
    NDS_UBYTE    *descriptors_blob_input,
    NDS_ULONG    descriptors_blob_input_length);

NDS_STATUS NDS_MDReceptionEnd(
    NDS_ULONG    x_connection);

NDS_STATUS NDS_PrepareCaTicket( 
    NDS_ULONG    ticket_handle,
    NDS_UBYTE    *descriptors_blob_input,
    int          descriptors_blob_input_length,
    NDS_UBYTE    *descriptors_blob_output,
    NDS_USHORT   *descriptors_blob_output_length,
    int          blocking_option);

NDS_STATUS NDS_SetPlayPosition(
    NDS_ULONG    x_connection,
    NDS_ULONG    position,
    int          speed);

NDS_STATUS NDS_StartCaRecordPacket(
    NDS_ULONG    x_connection,
    NDS_BYTE    *descriptors_blob_input,
    NDS_ULONG    descriptors_blob_input_length);

NDS_STATUS NDS_StopCaRecordPacket(
    NDS_ULONG    x_connection,
    NDS_BYTE    *descriptors_blob_input,
    NDS_ULONG    descriptors_blob_input_length);

/* functions called by Verifier */

/* Function used for PMT Parsing */
NDS_STATUS NDS_SetRecmCasID( 
    NDS_USHORT   recm_cas_id);

/* response_blob_descriptors buffer should have a minimum size of 1024 bytes to avoid memory corruption */
NDS_STATUS NDS_ResponseToPrepareCaTicket(
    NDS_ULONG    ticket_handle,
    NDS_BYTE     *response_blob_descriptors,
    int          response_blob_descriptors_length);

void NDS_ReadyToPlay(
    NDS_ULONG    x_connection);

NDS_STATUS NDS_MDStatus(
    NDS_ULONG    x_connection,
    NDS_BYTE     md_status);

#ifdef __cplusplus
}
#endif


#endif
/*EOF*/
