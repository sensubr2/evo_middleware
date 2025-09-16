#ifndef H_CA_META
#define H_CA_META

#define INVALID_CONTEXT_HANDLE 0
/* operation definition */
#define CAMETA_READ          1
#define CAMETA_WRITE         2
#define CAMETA_READ_WRITE    (CAMETA_READ | CAMETA_WRITE)

/* definition of request types */
typedef enum
{
   CAMETA_GET_FIRST,
   CAMETA_GET_NEXT,
   CAMETA_GET_PREVIOUS,
   CAMETA_GET_BY_TAG,
   CAMETA_GET_BY_INDEX,
   METACA_CONVERT_CP,
   CAMETA_RET_CONVERTED_CP,
   CAMETA_CP_RESEND_ON, /*resend CP when second component added*/
   CAMETA_CP_RESEND_OFF, /*DO NOT resend CP when second component added*/
   METACA_PREPARE_CW_BOOKMARK,
   CAMETA_CP_BOOKMARK, 
	CAMETA_SET_ECM_PID,
	CAMETA_GET_ECM_PID_FIRST,
	CAMETA_GET_ECM_PID_NEXT, /* not well-defined yet */
	CAMETA_GET_ECM_PID_PREVIOUS, /* not well-defined yet */
   CAMETA_STORE_VERIFIER_DATA, /* for request_type in METACA_ExtendedControlFunction */
   METACA_NOTIFY_VERIFIER_DATA, /* for request_type in CAMETA_ExtendedControlFunction */
	METACA_CANCEL_PREPARE_CW,
	METACA_CANCEL_ALL_PREPARE_CW
} CAMETA_ReqType;

/* definition of return codes */
typedef enum
{
   CAMETA_OK,
   CAMETA_INVALID_PARAM,
   CAMETA_NOT_ENOUGH_SPACE,
   CAMETA_PACKET_NOT_FOUND,
   CAMETA_WRONG_INDEX,
   CAMETA_WRONG_TAG,
   CAMETA_BAD_PACKET,
   CAMETA_IN_PROGRESS,
   CAMETA_NO_CW,
   CAMETA_UNRECOG_REQ_TYPE,
   CAMETA_CP_CONVERTED,
   CAMETA_CP_UNCHANGED,
   CAMETA_CONVERT_UNAVAIL,
   CAMETA_RECM_NOT_FOUND
} CAMETA_RetCode;

typedef enum
{
    CAMETA_RECORD,
    CAMETA_PUSH_VOD,
    CAMETA_PULL_VOD,
    CAMETA_PDL
} CAMETA_RecordingType;

typedef enum
{
   CAMETA_POLICY_UNKNOWN,
   CAMETA_POLICY_PACKET,
   CAMETA_POLICY_CURRENT,
   CAMETA_POLICY_MDI_INTERNAL /* I guess its meaning will be per request type */
} CAMETA_Policy;

typedef enum
{
   CAMETA_PCLEAR_STORED_DATA_TYPE
} CAMETA_StoredDataType;

typedef struct _CAMETA_STORED_VERIFIER_DATA_PARAMS
{
   NDS_ULONG  request_id;
   NDS_ULONG  stored_data_type;
   NDS_USHORT ecm_pid;
   int        data_length;
   NDS_BYTE  *data;
   int	     policy; /* for p.clear CAMETA_POLICY_MDI_INTERNAL is used */
   int        tag_length; /* only relevant if policy is CAMETA_POLICY_PACKET */
   NDS_BYTE  *tag; /* only relevant if policy is CAMETA_POLICY_PACKET */
} CAMETA_STORED_VERIFIER_DATA_PARAMS;

/*
  Define generic parameter block for xxxxxx_ControlFunction.  Not all fields are
  required for every request_type; unused fields must be set to 0.
 */
typedef struct _CAMETA_REQUEST_PARAMS
{
   NDS_ULONG  request_id;
   NDS_USHORT ecm_pid;
   NDS_BYTE   ecm_polarity;
   int        control_packet_length;
   NDS_BYTE  *control_packet;
   int        tag_length;
   NDS_BYTE  *tag;
   int        index_info_length;
   NDS_BYTE  *index_info;
   int        request_status;
} CAMETA_REQUEST_PARAMS;

#define T058_LEGACY_CONTROL_FUNCTION_DESCRIPTOR_TAG  0x80
#define T058_RECORDING_TYPE_DESCRIPTOR_TAG           0x81

#define T058_SESSION_ID_DESCRIPTOR_TAG               0x4D
#define T058_CONTROL_PACKET_STATUS_DESCRIPTOR_TAG    0x82

/* The control_packet attribute in CAMETA_REQUEST_PARAMS struct is a general buffer, which its
	content defined by a tag given. 
	Below are the possible types of data that can be sent */
#define META_DESC_TYPE_ES_PID	0x1


int CAMETA_GetIndexingScheme (int *MaxTagLen,
                              int *MaxIndexLength);

int CAMETA_ReqCaComponentHandle (NDS_ULONG x_connection, NDS_ULONG operation,
                                 NDS_USHORT ecm_pid,
                                 NDS_ULONG *context_handle);
int CAMETA_AddCaComponent (NDS_ULONG context_handle,
                           NDS_ULONG operation,
                           NDS_USHORT ecm_pid);
int CAMETA_AddStreamComponent (NDS_ULONG context_handle, NDS_USHORT es_pid,
                               NDS_USHORT ecm_pid);
int CAMETA_RemoveStreamComponent (NDS_ULONG context_handle, NDS_USHORT es_pid,
                                  NDS_USHORT ecm_pid);
int CAMETA_RemoveCaComponent (NDS_ULONG context_handle, NDS_USHORT ecm_pid);

int CAMETA_ControlFunction (NDS_ULONG context_handle,
                            NDS_ULONG request_type,
                            const CAMETA_REQUEST_PARAMS *request_params);
int METACA_ControlFunction (NDS_ULONG context_handle,
                            NDS_ULONG request_type,
                            const CAMETA_REQUEST_PARAMS *request_params);

/* obsolete functions, to be superceded by xxxxxx_ControlFunction above */
int CAMETA_StoreControlPacket (NDS_ULONG context_handle,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length);
int CAMETA_GetControlPacket (NDS_ULONG context_handle, NDS_ULONG request_id,
                             NDS_USHORT ecm_pid,
                             NDS_BYTE *tag, int tag_length,
                             NDS_BYTE *index_info, int index_info_length,
                             int request_type);
int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length);
int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length);
int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready);
int CAMETA_ControlPacketProcessed (NDS_ULONG context_handle,
                                   NDS_USHORT ecm_pid,
                                   NDS_BYTE ecm_polarity,
                                   NDS_BYTE *tag, int tag_length,
                                   NDS_BYTE *index_info, int index_info_length,
                                   int cw_status);
/* end of obsolete functions */

int CAMETA_SendControlPackets (NDS_ULONG context_handle);

int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
							   NDS_BYTE *data, int *data_length);
int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length);

/*******************************************************************
*	METACA_ExtendedControlFunction
*	Called By: Native Component
*	Description:A native component calls this function to get PECM for a specific RECM.
*				Read document XT-T058 for more reference.
*	In Parameter:
*		context_handle - Unique handle of metadata context.
*		request_type - Identifies the nature of the request. Possible values are:
*			METACA_CONVERT_CP
*			CAMETA_REQUEST_PARAMS
*		additional_descriptors - Progressive download will include the session_id descriptor
*		additional_descriptors_length - The length of additional_descriptors
*	Out Parameter:
*		None.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int METACA_ExtendedControlFunction(NDS_ULONG 	context_handle, 
								   NDS_ULONG	request_type,
								   void			*request_params,
								   NDS_ULONG	request_params_length,
								   NDS_BYTE		*additional_descriptors,
								   NDS_ULONG	additional_descriptors_length);

/*******************************************************************
*	CAMETA_ExtendedControlFunction
*	Called By: Verifier
*	Description: A response to METACA_ExtendedControlFunction, returning the PECM.
*	In Parameter:
*		context_handle - Unique handle of metadata context.
*		request_type - Identifies the nature of the request. Possible values are:
*			METACA_CONVERT_CP
*			CAMETA_REQUEST_PARAMS
*		additional_descriptors - Progressive download will include the session_id descriptor
*		additional_descriptors_length - The length of additional_descriptors
*	Out Parameter:
*		None.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int CAMETA_ExtendedControlFunction(NDS_ULONG	context_handle, 
								   NDS_ULONG	request_type,
								   void			*request_params,
								   NDS_ULONG	request_params_length,
								   NDS_BYTE		*additional_descriptors,
								   NDS_ULONG	additional_descriptors_length);

#endif /*H_CA_META*/

