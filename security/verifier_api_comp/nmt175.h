/*****************************************************************************
*
*  nmt175.h
*  ---------
*  Header file . IPTV API 
*
*  Created: 11/08/09
*  this file relayes on the pre-including of 
*     ndstypes.h
*     n3t008.h
*     syntypes.h
* 
*
*******************************************************************************/

#ifndef NMT175_H__
#define NMT175_H__

/***************/
/* Definitions */
/***************/

/* NDS_Authenticate return values */
enum {
    AUTH_OK,
    CARD_NOT_INSERTED,
    CARD_NOT_ANSWER,
    CARD_NOT_VALID,
    CARD_NOT_READY_YET,
    GENERAL_FAILURE
};

#define SYN_OOB_EMM_DESC_TAG    0x0E

/****************************************************/
/* Functions implemented by Verifier called by STBSW*/
/****************************************************/

#ifdef __cplusplus
extern "C" {
#endif
    
    
    NDS_STATUS NDS_ChannelChange(
        NDS_ULONG                           x_connection,
        char                                *fname,
        SESSION_TYPE                        type,
        X_APP_ID                            app_id,
        X_SERVICE_REF                       service_ref,
        NDS_ULONG                           data_destination_handle);
    
    NDS_STATUS NDS_SetPMT(
        NDS_ULONG                           x_connection,
        char                                *PMT_data,
        int                                 number_of_components,
        NDS_USHORT                          *PID_list);
    
    NDS_STATUS NDS_SetEMMReception(
        NDS_ULONG                           x_connection,
        char                                *fname);
    
    void NDS_ProcessEMM(
        NDS_ULONG                           x_connection,
        char                                *EMMblob,
        NDS_UBYTE                           *descriptors_blob_input,
        NDS_ULONG                           descriptors_blob_input_length);
    
    
    NDS_STATUS NDS_Authenticate(
        char                                *nonce, 
        char                                *username, 
        char                                *response);
    
    
    
/*********************************************************************/
/* Functions implemented by STB software called by the Verifier      */
/*********************************************************************/

    NDS_STATUS NDS_SendEMMAck(
        NDS_BYTE                            *xml_payload,
        NDS_BYTE                            *input_descriptors_blob,
        NDS_ULONG                           input_descriptors_blob_length,
        NDS_BYTE                            *output_descriptors_blob,
        NDS_ULONG                           *output_descriptors_blob_length);
        

    NDS_STATUS NDS_SendComponentStatus(
        NDS_ULONG                           x_connection,
        NDS_USHORT                          es_pid,
        X_SERVICE_REF                       service_ref,
        NDS_BYTE                            status);
    
    NDS_STATUS NDS_ExSendComponentStatus(
        NDS_ULONG                           x_connection,
        NDS_USHORT                          es_pid,
        X_SERVICE_REF                       service_ref,
        NDS_BYTE                            status,
        NDS_BYTE*                           dec_buf,
        NDS_ULONG                           desc_buf_len);

    
#ifdef __cplusplus
}
#endif



#endif /*NMT175_H__*/

/*EOF*/
