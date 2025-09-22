/***************************************************************************/
/* DIT282.H                                                                */
/*                                                                         */
/* DirecTV STS / DVE  Interface Service Routine Prototypes	               */
/*                    and system wide definitions                          */
/*                                                                         */
/* (C) Copyright 2003 NDS- All Rights Reserved.                            */
/***************************************************************************/
#ifndef H_DIT282
#define H_DIT282

#ifndef H_NDSTYPES
typedef unsigned char               NDS_BYTE;
typedef unsigned char               NDS_BOOLEAN;
typedef unsigned short              NDS_USHORT;
typedef unsigned long               NDS_ULONG;
typedef NDS_USHORT                  NDS_STATUS;
#endif

#ifndef H_HIGHHDI3
typedef enum {
   ODD,
   EVEN
}NDS_ODDEVEN;
#endif

/***********************************/
/* Defines */
/***********************************/

#define DSSX_OK               0
#define DSSX_INVALID_BUFFER_NUMBER   2
#define DSSX_RESOURCE_FAIL    4
#define DSSX_INVALID_SCID     0xffff
#define DSSX_OP_BASE_KEY      0
#define DSSX_OP_READING       1
#define DSSX_OP_WRITING       2

#define DSS_CAM_OK            0
#define DSS_CAM_INSERTED      0
#define DSS_CAM_REMOVED       1
#define DSS_CAM_FAILURE       2
#define DSS_INCORRECT_VALUES  3

#define LOWEST_CLOCK          1
#define MEDIUM_CLOCK          3
#define HIGHEST_CLOCK         5

/* baud rate literals */
#define CAM_BAUD_RATE_9600       1
#define CAM_BAUD_RATE_19200      2
#define CAM_BAUD_RATE_38400      3
#define CAM_BAUD_RATE_76800      4
#define CAM_BAUD_RATE_153600     5

/* 640 MS. Time in units of 10 ms to wait between CAM bytes before declaring a failure. This is the ISO work wait time. */
#define DSS_CAM_TIMEOUT       64

/*  VCC LEVEL  */
#define DSS_CLOCK_3V    0
#define DSS_CLOCK_5V    1

NDS_STATUS DSS_SetVccLevel(NDS_BYTE vcc_level);

/*************************/
/* Driver Initialization */
/*************************/

typedef struct {
    NDS_BYTE    ca_module_type;
    NDS_BYTE    ca_module_version;
    NDS_USHORT  uart_module_version;
    NDS_BYTE    hw_module_id;
    NDS_BYTE    spare[3];
} DSSX_UARTHWINFO;

NDS_STATUS DSSX_SetUartHwInfo(DSSX_UARTHWINFO *uart_hwinfo);

NDS_STATUS DSSX_SetCapHwInfo (int num_cap_buffers);

NDS_STATUS DSSX_SetCwpHwInfo(int num_cwp_buffers);

NDS_STATUS DSS_GetSecurityChipNumber(NDS_BYTE *scn);


/********************/
/* CAM Drivers      */
/********************/

NDS_STATUS DSS_CamInserted (void);

NDS_STATUS DSS_CamRemoved (void);

NDS_STATUS DSS_CamError (void);

NDS_STATUS DSS_CheckCamPresence (void);

NDS_STATUS DSS_ResetCam (NDS_BYTE *atr_data, NDS_BYTE *atr_len);

typedef struct {
    NDS_BYTE cam_clock;
    NDS_BYTE cam_baud_rate;
    NDS_BYTE nak_retries;
    NDS_BYTE parity_retries;
    NDS_BYTE work_wait_time;
    NDS_BYTE guard_time;
    NDS_BYTE convention;
    NDS_BYTE protocol;
    NDS_BYTE spare[4];
}DSS_UARTCONFIGURATION;

NDS_STATUS DSS_SetUartParams (DSS_UARTCONFIGURATION *conf);

NDS_STATUS DSS_GetUartParams (DSS_UARTCONFIGURATION *conf);

NDS_STATUS DSS_CamIoCommand(NDS_BYTE *to_cam,
            int to_cam_len, NDS_BYTE *from_cam, int *from_cam_len,
            NDS_BOOLEAN direction, NDS_USHORT timeout);

/***************/
/* CAP Drivers */
/***************/

typedef struct {
    NDS_USHORT cap_scid;
    NDS_BYTE reserved1[32];
    NDS_BYTE unique_address[4];
    NDS_BYTE reserved2[20];
}DSS_CAP_FILTER;

NDS_STATUS DSSX_RequestCap (NDS_ULONG x_connection, DSS_CAP_FILTER *cap_filter);

NDS_STATUS DSSX_CapArrived(NDS_ULONG x_connection, NDS_BYTE *cap_buf);

NDS_STATUS DSSX_CapProcessingFinished(NDS_ULONG x_connection,
            NDS_BYTE *cap_buf);

NDS_STATUS DSSX_StopCap (NDS_ULONG x_connection);

/*******************/
/* CWP Drivers     */
/*******************/

NDS_STATUS DSSX_RequestCwp(NDS_ULONG x_connection, NDS_USHORT cwp_scid);

NDS_STATUS DSSX_CwpArrived (NDS_ULONG x_connection,
            NDS_USHORT cwp_scid, NDS_BYTE *cwp_buf, NDS_ODDEVEN pack,
            NDS_BYTE *tag, int tag_length);

NDS_STATUS DSSX_CwpProcessingFinished(NDS_ULONG x_connection,
            NDS_USHORT cwp_scid, NDS_BYTE *cwp_buf, NDS_ODDEVEN pack);

NDS_STATUS DSSX_StopCwp (NDS_ULONG x_connection, NDS_USHORT cwp_scid);

/*************************/
/* Descrambler Drivers   */
/*************************/

NDS_STATUS DSSX_SetDescrambler (NDS_ULONG x_connection,
            NDS_USHORT stream_scid, NDS_BYTE *cw_data, NDS_ODDEVEN key, NDS_BYTE av_flags);

NDS_STATUS DSSX_StopDescrambler(NDS_ULONG x_connection,
            NDS_USHORT stream_scid);

/*******************/
/* XTV Drivers     */
/*******************/

NDS_STATUS DSSX_CwpCorruptionSettings (
            NDS_BYTE CorruptDataByte, NDS_BYTE FromByte);

NDS_STATUS DSSX_EnableCwpCorruption (NDS_ULONG x_connection,
            NDS_USHORT cwp_scid, NDS_BYTE enable_corruption);

NDS_STATUS DSSX_SecondaryScramblingKey(NDS_ULONG x_connection,
            NDS_BYTE operation, NDS_BYTE *key_ptr);

#endif


