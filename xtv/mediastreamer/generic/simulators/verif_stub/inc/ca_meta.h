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
   CAMETA_GET_BY_INDEX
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
   CAMETA_NO_CW
} CAMETA_RetCode;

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
int CAMETA_SendControlPackets (NDS_ULONG context_handle);

int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
							   NDS_BYTE *data, int *data_length);
int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length);

#endif /*H_CA_META*/

