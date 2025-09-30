/****************************************************************************/
/* ndsibip.h                                                                */
/* --------                                                                 */
/* Verifier - Core  API for VOD over IP functionality                       */
/* All functions and data types in this file are intended to support        */
/* interface documented currently on gtt243 between the Verifier            */
/* and the Core.                                                            */
/****************************************************************************/

#ifndef H_NDSIBIP
#define H_NDSIBIP

#include "ibt004.h"

#pragma message ("WARNING!! this file is deprecated please use ibt004.h ") 

#if 0
#include "ndstypes.h"

#define MAX_DESCRIPTORS_BUF_LENGTH      512

#define MAX_VPECM_FILESIZE 10000
#define MAX_VPECM_PAYLOAD_SIZE MAX_VPECM_FILESIZE

/********************************************************************************/
/*                      Function used for PMT Parsing                           */
/********************************************************************************/

NDS_STATUS NDS_SetRecmCasID (NDS_USHORT recm_cas_id);  /* called by Verifier */

/********************************************************************************/
/*                      Metadata Reception & Handling                           */
/********************************************************************************/
#define VOD_CURRENT_POSITION     0xFFFFFFFF

#define NDS_TICKET_BLOB_TAG               0x01
#define NDS_PAS_CONNECTION_INFO_TAG       0x02
#define NDS_CONFIG_PARAMETERS_TAG         0x03
#define NDS_ASSET_ID_STRING_TAG           0x04
#define NDS_FECM_BLOB_TAG                 0x05
#define NDS_3RD_PARTY_TAG				  0x06
#define NDS_PROJECT_TYPE_TAG			  0x07
#define NDS_XML_CP_BLOB_TAG			  0x08


/* MD Status */
#define MD_STATUS_OK                                           0x00
#define MD_STATUS_ERR_INVALID_TICKET_SIGNATURE                 0x01
#define MD_STATUS_ERR_CARD_PURCHASE_NOT_VALIDATED              0x02
#define MD_STATUS_ERR_NDS_HEADEND_PURCHASE_NOT_VALIDATED       0x03
#define MD_STATUS_ERR_NON_NDS_HEADEND_PURCHASE_NOT_VALIDATED   0x04
#define MD_STATUS_ERR_PAS_INTERNAL_ERROR                       0x05
#define MD_STATUS_ERR_PARSE_PROBLEM                            0x06
#define MD_STATUS_ERR_INVALID_SIGNATURE                        0x07
#define MD_STATUS_ERR_FAIL_TO_GET_METADATA                     0x08


NDS_STATUS NDS_IBIP_MDReceptionStart  (NDS_ULONG x_connection ,NDS_BYTE *descriptors_blob_input ,NDS_ULONG descriptors_blob_input_length);
NDS_STATUS NDS_IBIP_MDReceptionEnd    (NDS_ULONG x_connection);
NDS_STATUS NDS_MDStatus          (NDS_ULONG x_connection ,NDS_BYTE status );  /* called by Verifier - status can be one of the values of the
                                                                          * above defines */
NDS_STATUS NDS_IBIP_SetPlayPosition   (NDS_ULONG x_connection ,NDS_ULONG position ,int speed);
void       NDS_ReadyToPlay       (NDS_ULONG x_connection);



/********************************************************************************/
/*                      Ticket  Production & Handling                           */
/********************************************************************************/

NDS_STATUS IBIP_PrepareCaTicket           (NDS_ULONG ticket_handle ,NDS_BYTE *descriptors_blob_input , int descriptors_blob_input_length ,
                                                                   NDS_BYTE *descriptors_blob_output, NDS_USHORT *descriptors_blob_output_length/* input and output to avoid memory corruption*/ ,
                                                                   int blocking_option);/*descriptors_blob_output buffer should be minimum 1024 bytes to avoid memory corruption*/
NDS_STATUS NDS_ResponseToPrepareCaTicket (NDS_ULONG ticket_handle ,NDS_BYTE *response_blob_descriptors ,int response_blob_descriptors_length); /*called by Verifier */
                                        /*response_blob_descriptors buffer should have a minimum size of 1024 bytes to avoid memory corruption */

/********************************************************************************/
/*                      EMMs Reception & Handling (Called by Core)              */
/********************************************************************************/

/*Calling the following function with fname as NULL stops the reception of EMMs through multicast*/
NDS_STATUS NDS_SetEMMReception ( NDS_ULONG xconnection ,NDS_BYTE *fname);

#endif
#endif /*#ifndef H_NDSIBIP*/
