/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 2000, NDS-TI ltd.
 * ---------------------------------------------------------------------------
 *
 *     Created by Leonid Sandler, Jerusalem, April, 2000.
 *
 * ----------------------------------------------------------------------------
 * Date: 09/04/2000
 * Revision: 1.0
 * File: o_pltfrm.h
 * ---------------------------------------------------------------------------
 */

#ifndef H_O_PLTFRM
#define H_O_PLTFRM


typedef struct {
    unsigned long CA_identification_number;
    int manufacturer_id;
    int model_type;
    int hardware_version;
} O_stb_serialization_info;

extern int O_sky_check_stream_status(O_SERVICE_REF *svc, NDS_BYTE type, NDS_BYTE track);
extern void O_EPG_SetStandbyMode(int standby_mode);
extern int O_wbox_mcp_read (unsigned short mcp_id, unsigned char *buffer, unsigned short *length);
extern void O_STB_GetSerialNumber(O_stb_serialization_info *info);
extern int O_CLogical2Visual ( const char *lpsLogBuf, const int nLogBufLen, unsigned char bRTL,
							char *lpszVisBuf, int nVisBufMaxLen, int *pnVisBufLen );

#endif /* H_O_PLTFRM */

