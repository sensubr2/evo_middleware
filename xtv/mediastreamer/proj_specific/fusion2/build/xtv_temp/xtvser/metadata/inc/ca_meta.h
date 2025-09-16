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
   METACA_PREPARE_CW_BOOKMARK,
   CAMETA_CP_BOOKMARK,
   CAMETA_BOOKMARK_WAS_PREPARED,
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
   CAMETA_CONVERT_UNAVAIL
} CAMETA_RetCode;

/*
  Define generic parameter block for xxxxxx_ControlFunction.  Not all fields are
  required for every request_type; unused fields must be set to 0.
 */
typedef struct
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

#endif /*H_CA_META*/

