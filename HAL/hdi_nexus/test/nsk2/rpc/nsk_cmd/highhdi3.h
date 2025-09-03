/* ***** HIGHHDI.H - High level driver interface definitions ***** */
#ifndef H_HIGHHDI3
#define H_HIGHHDI3

#ifndef H_NDSTYPES
typedef unsigned char               NDS_BYTE;
typedef unsigned char               NDS_BOOLEAN;
typedef unsigned short              NDS_USHORT;
typedef unsigned long               NDS_ULONG;
typedef NDS_USHORT                  NDS_STATUS;
#endif

/* ***** Defines ***** */
#define HD_OK						                    0
#define HD_INCORRECT_VALUES                             3
#define HD_RESOURCE_FAIL	                            4
#define HD_INSUFFICIENT_BUFFER                          5
#define HD_NOT_RELEVANT                                 6
#define HD_SCHEME_NOT_SUPPORTED                         7
#define HD_FUNCTIONALITY_NOT_AVAILABLE_UNTIL_RESTART    8
#define HD_FUNCTIONALITY_PERMANENTLY_NOT_AVAILABLE      9
#define HD_INFO_NOT_AVAILABLE                           10

#ifndef OVERRIDE_HD_MAX
   #define HD_MAX_STREAMS	      6 /*20*/
   #define HD_MAX_EMM_STREAMS	   1
   #define HD_MAX_EMM_BUFFERS		10 /*15*/

   #define HD_MAX_ECM_LENGTH		180
   #define HD_MAX_PECM_LENGTH    180 /*256*/
#endif

#ifdef CAPRJ_MAX_CW_PACK_SIZE
#   define MAX_CW_PACK_SIZE  CAPRJ_MAX_CW_PACK_SIZE
#else
#   if HD_MAX_PECM_LENGTH > HD_MAX_ECM_LENGTH
#      define MAX_CW_PACK_SIZE HD_MAX_PECM_LENGTH
#   else
#      define MAX_CW_PACK_SIZE HD_MAX_ECM_LENGTH
#   endif
#endif
 
#ifndef OVERRIDE_CW_LENGTH
#define HD_CONTROL_WORD_LENGTH	8
#endif

#ifndef OVERRIDE_RECM_LENGTH
#define HD_MAX_RECM_LENGTH	12
#endif

#define HD_STANDARD_CSA_CW_LENGTH	   8
#define HD_STANDARD_NSA_CW_LENGTH	   16
#define HD_MAX_STANDARD_CW_LENGTH      HD_STANDARD_NSA_CW_LENGTH

#define HD_INVALID_PID					0xFFFF
#define HD_INVALID_CONNECTION			0xFFFFFFFFL
#define HD_INVALID_BUFFER_NUMBER		2

typedef enum {
   ODD,
   EVEN
}NDS_ODDEVEN;

/* Following structure defines EMM filtering parameters given by the verifier to the EMM delivery software.
The emm_pid field is taken from the CAT table.
The table_id array has 16 possible table_id used for the EMM filtering. It's applicatable in
DVB systems.
The table_id_flag has three possible values: HD_ENABLE_TID, HD_DISABLE_TID, HD_ENABLE_TID_NDC. There is one
flag per each table_id.
The four types of addresses may be used for the EMM filtering. Each one defined by the address and
the mask. All these parameters are usually defined in the smart card.
*/

#define HD_DISABLE_TID           0x00
#define HD_ENABLE_TID				0x01
#define HD_ENABLE_TID_NDC        0x02

typedef struct {
   NDS_USHORT emm_pid;
   NDS_BYTE table_id[16];
   NDS_BYTE table_id_flag[16];
   NDS_BYTE unique_address[4];
   NDS_BYTE unique_address_mask[4];
   NDS_BYTE group_address[4];
   NDS_BYTE group_address_mask[4];
   NDS_BYTE bitmap_address[4];
   NDS_BYTE bitmap_address_mask[4];
}HD_EMM_FILTER;

/* ****** Function Prototypes ***** */

NDS_STATUS HDX_SetEcmHwInfo (int num_ecm_buffers);
NDS_STATUS HDX_SetEmmHwInfo (int num_emm_buffers);

NDS_STATUS HDX_RequestEcm(NDS_ULONG x_connection, NDS_USHORT pid);
NDS_STATUS HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT pid);
/*NDS_STATUS HDX_EcmArrived(NDS_USHORT pid, NDS_BYTE buf_pair, NDS_ODDEVEN pack);*/
NDS_STATUS HDX_EcmArrived (NDS_ULONG x_connection,
                           NDS_USHORT ecm_pid,
                           NDS_BYTE *ecm_buf,
                           NDS_ODDEVEN pack,
                           NDS_BYTE *tag,
                           int tag_length);
NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG obsolete,
                                     NDS_USHORT ecm_pid,
                                     NDS_BYTE *ecm_buf,
                                     NDS_ODDEVEN pack);

NDS_STATUS HDX_RequestEmm(NDS_ULONG x_connection, HD_EMM_FILTER emm);
NDS_STATUS HDX_StopEmm(NDS_ULONG x_connection);
NDS_STATUS HDX_EmmArrived(NDS_ULONG x_connection,
                          NDS_BYTE *emm_buf);
NDS_STATUS HDX_EmmProcessingFinished(NDS_ULONG obsolete, NDS_BYTE *emm_buf);

NDS_STATUS HDX_SetDescrambler(NDS_ULONG x_connection,
                              NDS_USHORT stream_pid,
                              NDS_BYTE *cw, NDS_ODDEVEN key);
NDS_STATUS HDX_StopDescrambler(NDS_ULONG x_connection,
                               NDS_USHORT stream_pid);

NDS_STATUS HDX_SetCaValue (NDS_ULONG x_connection, NDS_BYTE ca_value);

#if 0
#define HD_DVB_CSA_2           0	
#define HD_NSA				   1
#define HD_DES				   2
#define HD_AES_LEGACY          3   /* will not be supported ; only for old projects as KT */
#define HD_SYN_AES		       4
#define HD_DVB_CSA_CONFORMANCE 5
#define HD_AES		           6  /* used for Sky Mexico */
#define HD_AV_AES              7
#define HD_DVB_CSA_3           8
#else
typedef enum {

	HD_DVB_CSA_2,
	HD_NSA,
	HD_DES,
	HD_SYN_AES,
	HD_DVB_CSA_CONFORMANCE,
	HD_DVB_CSA_3,
	HD_AV_AES

} ENCYPTION_TYPE;
#endif


NDS_STATUS HDX_DefineDescramblerType(NDS_ULONG x_connection, NDS_BYTE descrambler_type);

NDS_STATUS HD_SetCaValue (NDS_BYTE ca_value); 
NDS_STATUS HD_SetCardId(NDS_ULONG card_id);
NDS_STATUS HD_SetIrdId(NDS_ULONG ird_id);

NDS_STATUS HDX_ECMCorruptionSettings (NDS_BYTE CorruptDataByte,
                                     NDS_BYTE FromByte);
NDS_STATUS HDX_EnableECMCorruption (NDS_ULONG x_connection,
                                   NDS_USHORT pid,
                                   NDS_BYTE enable_corruption);

#define HD_OP_BASE_KEY  0x00
#define HD_OP_READING   0x01
#define HD_OP_WRITING   0x02

NDS_STATUS HDX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                       NDS_BYTE operation,
                                       NDS_BYTE *key_ptr);

#define HD_OP_SCRAMBLE      HD_OP_WRITING   
#define HD_OP_DESCRAMBLE    HD_OP_READING


#define HDX_SECONDARY_SCRAM_SCRAMBLING_BLOCK_SIZE_TAG         0x01
#define HDX_SECONDARY_SCRAM_CRYPTO_BLOCK_SIZE_TAG             0x02
#define HDX_SECONDARY_SCRAM_ALGORITHM_TYPE_TAG                0x03
#define HDX_SECONDARY_SCRAM_TERMINATION_TYPE_TAG              0x04
#define HDX_SECONDARY_SCRAM_PACKET_MODE_TAG                   0x05

#define HD_SECONDARY_SCRAMBLING_ALGORITHM_AES_ECB 1

#define HD_SECONDARY_SCRAMBLING_ALIGNMENT_PACKET    (0x01U)
#define HD_SECONDARY_SCRAMBLING_ALIGNMENT_BLOCK     (0x02U)

#define HD_SECONDARY_SCRAMBLING_TERMINATION_CLEAR                   (0x01U)
#define HD_SECONDARY_SCRAMBLING_TERMINATION_CYPHER_TEXT_STEALING    (0x02U)
#define HD_SECONDARY_SCRAMBLING_TERMINATION_XOR                     (0x03U)

#define HD_SECONDARY_SCRAMBLING_PACKET_MODE_ADAPTIVE           (0x01U)
#define HD_SECONDARY_SCRAMBLING_PACKET_MODE_FIXED_PARTITION    (0x02U)





NDS_STATUS HDX_ExtendedSecondaryScramblingKey(
                                              NDS_ULONG	x_connection,
                                              NDS_BYTE		operation,
                                              NDS_BYTE		*operation_desc,
                                              NDS_ULONG 	operation_desc_len,
                                              NDS_BYTE		*key_desc,
                                              NDS_ULONG 	key_desc_length);

/* info_type values for HDX_GetSerializationInfo */
#define HD_SER_KEY_IN_BOX   0   /* same as nmt107.h KEY_IN_BOX, for compatibility */
#define HD_SER_FLASH_ID     1
#define HD_SER_GET_SPECIAL_SERIALZATION_INFO 3


NDS_STATUS HDX_GetSerializationInfo (unsigned int info_type,
                                     unsigned int serialization_data_len,
                                     unsigned int *actual_serialization_data_len,
                                     NDS_BYTE *serialization_data);

#define HDX_CLEAR_CW_DESC_TAG          0x01
#define HDX_ENCRYPTED_CW_DSCR_TAG      0x02
#define HDX_ENCRYPTED_KEY_DSCR_TAG     0x03
#define HDX_ENCRYPTION_SCHEME_DSCR_TAG 0x04

NDS_STATUS HDX_ExtendedSetDescrambler(NDS_ULONG x_connection,
                                      NDS_USHORT stream_pid,
                                      int descrambling_key_length,
                                      NDS_BYTE *descrambling_key_descrip,
                                      NDS_ODDEVEN key);

NDS_STATUS  HDX_ExtendedSecondaryScramblingKeyRelease(
   NDS_ULONG	x_connection,
   NDS_BYTE	operation);


NDS_STATUS HDX_EncryptData (unsigned int input_data_len,
                            const NDS_BYTE *input_data,
                            unsigned int output_buffer_len,
                            unsigned int *actual_output_len,
                            NDS_BYTE *output_buffer);

/******************************************************************************/
/* function HDX_GetNumHwModules                                               */
/* Parameters:                                                                */
/*  unsigned int *num_hw_modules - (out) receives actual number of HW modules */
/******************************************************************************/
/* Return values:                                                             */
/*   HD_OK                                                                    */
/*   HD_RESOURCE_FAIL - function not supported                                */
/*                                                                            */
/******************************************************************************/
unsigned int HDX_GetNumHwModules(unsigned int *num_hw_modules,
                                 unsigned int *hw_configuration_id);

/******************************************************************************/
/* function HDX_GetHwModuleId                                                 */
/* Parameters:                                                                */
/*  unsigned int   module_index,                                              */
/*  unsigned int   hw_configuration_id,                                       */
/*  unsigned int  *hw_module_id                                               */
/******************************************************************************/
/* Return values:                                                             */
/*   HD_OK                                                                    */
/*   HD_CONFIGURATION_CHANGED                                                 */
/*   HD_NOT_RELEVANT        -                                                 */
/*   HD_RESOURCE_FAIL       - function not supported                          */
/******************************************************************************/
unsigned int HDX_GetHwModuleId(unsigned int   module_index,
                               unsigned int   hw_configuration_id,
                               unsigned int  *hw_module_id);

#define HDX_PROP_ECM_FILTERS              0x01
#define HDX_PROP_EMM_BUFFERS              0x02
#define HDX_PROP_DESCRAMBLERS             0x03
#define HDX_PROP_DESC_PROPERTIES_INFO     0x04
#define HDX_PROP_UART_MODULE              0x05

#define HDX_PROP_ECM_FILTERS_TAG          0x01
#define HDX_PROP_EMM_BUFFERS_TAG          0x02
#define HDX_PROP_DESCRAMBLERS_TAG         0x03
#define HDX_PROP_CHIP_TYPE_TAG            0x04
#define HDX_PROP_HASH_KEY_TAG             0x05
#define HDX_PROP_CHIP_ID_TAG              0x06
#define HDX_PROP_KEY_LADDER_DEPTH_TAG     0x07
#define HDX_PROP_ENABLE_FLAGS_TAG         0x08
#define HDX_PROP_UART_MODULE_TAG          0x09

unsigned int HDX_GetConnectionHwModuleId(unsigned int   x_connection,
                                         unsigned int   property_id,
                                         unsigned int  *hw_module_id);
/******************************************************************************/
/* function HDX_GetHwModuleProperties                                         */
/* Parameters:                                                                */
/*  unsigned int   hw_module_id                                               */
/*  unsigned int   property_id                                                */
/*  unsigned int   prop_buffer_length                                         */
/*  unsigned int  *actual_prop_length                                         */
/*  unsigned char *property_buffer                                            */
/******************************************************************************/
/* Return values:                                                             */
/*   HD_OK                                                                    */
/*   HD_CONFIGURATION_CHANGED                                                 */
/*   HD_NOT_RELEVANT        -                                                 */
/*   HD_INSUFFICIENT_BUFFER - allocated buffer too small to receive all data. */
/*   HD_RESOURCE_FAIL       - function not supported                          */
/******************************************************************************/
unsigned int HDX_GetHwModuleProperties(unsigned int   hw_module_id,
                                       unsigned int   property_id,
                                       unsigned int   prop_buffer_length,
                                       unsigned int  *actual_prop_length,
                                       unsigned char *property_buffer);


NDS_STATUS HDX_GetResponseToChallenge (NDS_BYTE * nonce,
                                       NDS_BYTE nonce_length,
                                       int descrambling_key_length,
                                       NDS_BYTE *descrambling_key_descrip,
                                       NDS_BYTE * response ,
                                       NDS_BYTE * response_length);

unsigned int HDX_GetConnectionHwModuleId(unsigned int   x_connection,
                                         unsigned int   property_id,
                                         unsigned int  *hw_module_id);

NDS_STATUS HDX_VerifyChipSecurityFeatures 
(	NDS_ULONG hw_module_id,
 unsigned int  RequestType,
 unsigned int secDataLength,
 void *secData ,
 unsigned int *errDataLength,
 NDS_BYTE *errData);


#endif
