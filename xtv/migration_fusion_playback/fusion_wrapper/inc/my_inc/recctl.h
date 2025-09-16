#ifndef H_RECCTL
#define H_RECCTL

/************************************************************************/
/* Statuses returned by interfaces                                      */
/************************************************************************/
#define RECCTL_OK                         0
#define RECCTL_FAIL                       1 /*general failure*/
#define RECCTL_INVALID_HANDLE             2
#define RECCTL_INVALID_REQUEST            3

/************************************************************************/
/* FLAGS                                                                */
/************************************************************************/
#define RECCTL_FLAG_RECORD                0x01
#define RECCTL_FLAG_CORRUPT               0x02

/************************************************************************/
/* Property request types                                               */
/************************************************************************/
#define RECCTL_PROP_GET_MAX_NUM_OF_PIDS   1

/************************************************************************/
/* Descriptors tags                                                     */
/************************************************************************/
#define RECCTL_PID_LIST_DESC_TAG          0x01
#define RECCTL_MAX_NUM_PIDS_DESC_TAG      0x02

/************************************************************************/
/*    RECCTL_OpenRecordControl                                          */
/************************************************************************/
/* This interface is used in order to open recording control session    */
/* between the Verifier and recording control engine                    */
/************************************************************************/
NDS_STATUS32 RECCTL_OpenRecordControl(NDS_ULONG x_connection,
                                      NDS_ULONG *handle);

/************************************************************************/
/*    RECCTL_GetProperties                                              */
/************************************************************************/
/* This interface is used in order to retrieve properties of devices    */
/*  associated with recording handle.                                   */
/************************************************************************/
NDS_STATUS32 RECCTL_GetProperties(NDS_ULONG handle,
                                  NDS_ULONG property_id,
                                  NDS_UBYTE *ret_desc_list,
                                  NDS_ULONG *ret_desc_list_len);

/************************************************************************/
/*    RECCTL_SetCorruptionParams                                        */
/************************************************************************/
/* This interface is used in order to configure parameters of           */
/* elementary stream corruption. Parameters affect all elementary       */
/* streams being corrupted                                              */
/************************************************************************/
NDS_STATUS32 RECCTL_SetCorruptionParams(NDS_ULONG handle,
                                        NDS_UBYTE filler_value,
                                        NDS_UBYTE start_position);

/************************************************************************/
/*    RECCTL_SetupPidsForRecord                                         */
/************************************************************************/
/* This interface is used in order to list of streams to be added to    */
/* the list of stream being recorded or/and being corrupted during      */
/* recording                                                            */
/************************************************************************/

NDS_STATUS32 RECCTL_SetupPidsForRecord(NDS_ULONG handle,
                                       NDS_UBYTE *descriptors,
                                       NDS_ULONG descriptors_length);


/************************************************************************/
/*    RECCTL_CloseRecordControl                                         */
/************************************************************************/
/* This interface closes session opened by RECCTL_OpenRecordControl call*/
/************************************************************************/
NDS_STATUS32 RECCTL_CloseRecordControl(NDS_ULONG handle);

#endif /*H_RECCTL*/
