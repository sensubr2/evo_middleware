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
#define HD_OK						0
#define HD_RESOURCE_FAIL	   4

#define HD_INCORRECT_VALUES	3

#ifndef OVERRIDE_HD_MAX
   #define HD_MAX_STREAMS	      6 /*20*/
   #define HD_MAX_EMM_STREAMS	   1
   #define HD_MAX_EMM_BUFFERS		10 /*15*/

   #define HD_MAX_ECM_LENGTH		180
   #define HD_MAX_PECM_LENGTH    180 /*256*/
#endif

#ifndef OVERRIDE_CW_LENGTH
#define HD_CONTROL_WORD_LENGTH	8
#endif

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
NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG x_connection,
                                     NDS_USHORT ecm_pid,
                                     NDS_BYTE *ecm_buf,
                                     NDS_ODDEVEN pack);

NDS_STATUS HDX_RequestEmm(NDS_ULONG x_connection, HD_EMM_FILTER emm);
NDS_STATUS HDX_StopEmm(NDS_ULONG x_connection);
NDS_STATUS HDX_EmmArrived(NDS_ULONG x_connection,
                          NDS_BYTE *emm_buf);
NDS_STATUS HDX_EmmProcessingFinished(NDS_ULONG x_connection, NDS_BYTE *emm_buf);

NDS_STATUS HDX_SetDescrambler(NDS_ULONG x_connection,
                              NDS_USHORT stream_pid,
                              NDS_BYTE *cw, NDS_ODDEVEN key);
NDS_STATUS HDX_StopDescrambler(NDS_ULONG x_connection,
                               NDS_USHORT stream_pid);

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

/*  VCC LEVEL  */
#define HD_CLOCK_3V    0
#define HD_CLOCK_5V    1

NDS_STATUS HD_SetVccLevel(NDS_BYTE vcc_level);

#endif
