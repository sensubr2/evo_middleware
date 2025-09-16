/******************************************************************************
 *
 * vers_wpc.c -- Verifier stub source file for Windows PC
 *
 * This file provides a stub Verifier, for use in running XTV code
 * on a PC under Windows 95/NT.
 *
 * Although it is platform-specific, this file is designed to use standard ANSI
 * C services, except in situations where no such services are available.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *  last modified by David Salis
 *                   $Date: 1/16/02 3:42p $
 *                   $Revision: 4 $
 *
 ******************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ndstypes.h"
#include "ca_meta.h"
#include "vers_wpc.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "n3t008.h"


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

char       *FixedData = "Can we fix it?";

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * VerifierStubInit -- initialize the stub
 *
 * This function is called, at system initialization time, to initialize the
 * stub.
 *
 * INPUTS
 *      none
 *
 * OUTPUTS
 *      returns         CAMETA_OK if initialization successful,
 *                      failure status if not
 *
 ******************************************************************************/

int VerifierStubInit    (void)
{

    return(CAMETA_OK);
}

/******************** GLOBAL RASP LOW STUB FUNCTIONS **************************/

int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
{
    printf("METACA_ControlPacketReady(context %ld, request %ld, status %ld)\n",
           context_handle,
           request_id,
           request_status);
    return(CAMETA_OK);
}

int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length)
{
    int                 caStatus;
    META_PACKET_NUM     packetNumber;
    META_HEX64          hex64Buffer;

    XI64SetLong(&packetNumber, 0, 0);
    memcpy(&packetNumber, tag, tag_length);
    printf("METACA_PrepareCW(context %ld, ECM %d, polarity %d, packet %s)\n",
           context_handle,
           ecm_pid,
           (ecm_polarity & 1),
           MetaUtlXi64ToHex(packetNumber, hex64Buffer));

    if ((caStatus = CAMETA_ControlPacketProcessed(context_handle,
                    ecm_pid,
                    ecm_polarity,
                    tag,
                    tag_length,
                    index_info,
                    index_info_length,
                    0xFF)) != CAMETA_OK)
    {
        printf("CAMETA_ControlPacketProcessed returned status %d!\n",
               caStatus);
    }

    return(CAMETA_OK);
}

int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready)
{
    META_PACKET_NUM     packetNumber;
    META_HEX64          hex64Buffer;

    XI64SetLong(&packetNumber, 0, 0);
    memcpy(&packetNumber, tag, tag_length);
    printf("METACA_ApplyCW(context %ld, ECM %d, polarity %d, packet %s, process %d)\n",
           context_handle,
           ecm_pid,
           (ecm_polarity & 1),
           MetaUtlXi64ToHex(packetNumber, hex64Buffer),
           process_if_not_ready);
    if (process_if_not_ready)
    {
        METACA_PrepareCW(context_handle,
                         control_packet,
                         control_packet_length,
                         ecm_pid,
                         ecm_polarity,
                         tag,
                         tag_length,
                         index_info,
                         index_info_length);
        return(CAMETA_IN_PROGRESS);
    }
    else
    {
        return(CAMETA_OK);
    }
}

int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
                               NDS_BYTE *data, int *data_length)
{
    /*  printf("METACA_RecordGetFixedData(xcon %d, con %d)\n",
               x_connection,
               context_handle);            */

    strcpy(data, FixedData);
    *data_length = strlen(FixedData);

    return(CAMETA_OK);
}

int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
                              NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length)
{
    char    dataString[1000];

    memcpy(dataString, data, data_length);
    dataString[data_length] = '\0';

    /*  printf("\nMETACA_PlayGiveFixedData(xcon %d, con %d, data <%s>, tag 0x%04x)\n",
               x_connection,
               context_handle,
               dataString,
               *((NDS_ULONG *) tag));    */ // gmoshitc@nds

    return(CAMETA_OK);
}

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

int METACA_ControlFunction(NDS_ULONG context_handle,
                           NDS_ULONG request_type,
                           const CAMETA_REQUEST_PARAMS *request_params)
{
    return CAMETA_OK;
}
/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * VerifierStubStat -- print information about a context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *      context             Context number
 *
 * OUTPUTS
 *      returns         NSTATUS
 *
 ******************************************************************************/

int VerifierStubStat    (int                fullStat)
{

    return(0);
}


NDS_STATUS X_InitVerifier (NDS_USHORT ird_software_version, NDS_ULONG *ver_version)
{
    return 0;
}

NDS_STATUS X_RunVerifier (void)
{
    return 0;
}


NDS_STATUS X_ServiceComponentInfo (NDS_ULONG x_connection, NDS_ULONG data_destination_handle,
                                   X_APP_ID app, X_SERVICE_REF service,
                                   NDS_ULONG stream_number, NDS_ULONG stream_type,
                                   STREAM_OPERATION operation,
                                   STREAM_ACTION action,
                                   X_ES_DESCRIPTOR *es_description)
{
    return 0;
}

/* function from the verifier glue */
void CDI_Init(void)
{
    return;
}
