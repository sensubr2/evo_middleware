/* YB: highcard.c:
   stubs some function declared in highcard.h and in highhdi3_xtv.h in verifier glue */

/* ***** HIGHHDI.H - High level driver interface definitions ***** */

#include "ndstypes.h"
#include "highcard.h"
#include "highhdi3_xtv.h"


NDS_STATUS HD_CardInserted ( void )
{
    return ((NDS_STATUS)HD_CARD_OK);
}

NDS_STATUS HD_CardRemoved ( void )
{
    return ((NDS_STATUS)HD_CARD_OK);
}

NDS_STATUS HDX_SetUartHwInfo (HDX_UARTHWINFO *uart_hwinfo)
{
    return ((NDS_STATUS)HD_CARD_OK);
}


NDS_STATUS HDX_SetEcmHwInfo (int num_ecm_buffers)
{
    return ((NDS_STATUS)HD_CARD_OK);
}
NDS_STATUS HDX_SetEmmHwInfo (int num_emm_buffers)
{
    return ((NDS_STATUS)HD_CARD_OK);
}

NDS_STATUS HDX_EcmArrived (NDS_ULONG x_connection,
                           NDS_USHORT ecm_pid,
                           NDS_BYTE *ecm_buf,
                           NDS_ODDEVEN pack,
                           NDS_BYTE *tag,
                           int tag_length)
{
    return ((NDS_STATUS)HD_CARD_OK);
}

NDS_STATUS HDX_EmmArrived(NDS_ULONG x_connection,
                          NDS_BYTE *emm_buf)
{
    return ((NDS_STATUS)HD_CARD_OK);
}


/* Requests the CA Event Payload Data Length. */
NDS_STATUS  CaApi_GetCaEventPayloadLength (unsigned long event_id, unsigned long payload_handle,
                                           int *data_length)
{
    return ((NDS_STATUS)HD_CARD_OK);
}
/* Requests the CA Event Payload Data. */
NDS_STATUS  CaApi_GetCaEventPayload (unsigned long event_id, unsigned long payload_handle,
                                     int buf_size, int *data_length, unsigned char *data_buffer)
{
    return ((NDS_STATUS)HD_CARD_OK);
}
