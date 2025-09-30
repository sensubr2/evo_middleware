/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Metadata CA Interface
*  Task/Module Name    :    CA metadata reception
*  File Name           :    Metadata.c
*  Author              :    Felix J
*  Originated          :
*
*  Description         :    This file contains the CASM functions for MD 
*                      :    reception.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.2  $$Author:   alexj  $$Date:   Aug 08 2006 15:32:48  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"
#include "ibt004.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#include "ca_core.h"
#include "gca_int.h"
#include "can3app.h"
#include "pmtclass.h"
#include "hdiboot.h"
#include "casm_ev.h"
/* #include "ndsibip.h" - Not supported in Verifier API. Instead using ibt004 */

/* Function to start the metadata reception */
USHORT CA_MDReceptionStart(ULONG x_connection, UBYTE *descriptors_blob_input, ULONG descriptors_blob_input_length)
{
#ifdef NDS_IBIP_SUPPORTED
    return (NDS_MDReceptionStart( x_connection, descriptors_blob_input, descriptors_blob_input_length));
#else
    return GCA_OK;
#endif
}

/* Function to end the metadata reception */
USHORT CA_MDReceptionEnd(ULONG x_connection)
{
#ifdef NDS_IBIP_SUPPORTED
    return (NDS_MDReceptionEnd(x_connection));
#else
    return GCA_OK;
#endif
}

/* Verifier Callback to indicate success or failure for MD reception */
NDS_STATUS NDS_MDStatus(NDS_ULONG x_connection, NDS_BYTE  status)
{
#ifdef NDS_IBIP_SUPPORTED
    return ((USHORT)CORE_MDStatus((ULONG)x_connection, (int)status));
#else
    return GCA_OK;
#endif
}

/* Give position information to Verifier for synchronising OECMs */
USHORT CA_SetPlayPosition(ULONG x_connection, ULONG position, int speed)
{
#ifdef NDS_IBIP_SUPPORTED
    return (NDS_SetPlayPosition(x_connection, position, speed));
#else
    return GCA_OK;
#endif
}

/* Call the verifier to prepare ticket before session creation for the particular asset */
USHORT CA_PrepareTicket (ULONG ticket_handle, UBYTE *descriptors_blob_input, int descriptors_blob_input_length,
                                                                                        UBYTE *descriptors_blob_output, USHORT *descriptors_blob_output_length, int blocking_option)
{
#ifdef NDS_IBIP_SUPPORTED
    return (NDS_PrepareCaTicket(ticket_handle, descriptors_blob_input, descriptors_blob_input_length, descriptors_blob_output, descriptors_blob_output_length, blocking_option));
#else
    return GCA_OK;
#endif
}

/* Verifier callback for Ticket creation */
NDS_STATUS NDS_ResponseToPrepareCaTicket (NDS_ULONG ticket_handle ,NDS_BYTE *response_blob_descriptors ,int response_blob_descriptors_length)
{
#ifdef NDS_IBIP_SUPPORTED
    return(CORE_ResponseToPrepareTicket((ULONG)ticket_handle, (UBYTE *)response_blob_descriptors, &response_blob_descriptors_length));
#else
    return GCA_OK;
#endif
}

void NDS_ReadyToPlay(NDS_ULONG xconnection)
{
#ifdef NDS_IBIP_SUPPORTED
     CORE_ReadyToPlay(xconnection);
#else
    return;
#endif
}

/* Tell Verifier to start EMM reception through IP */
void CA_SetEMMReception(ULONG xconnection, UBYTE *url)
{
#if defined (NDS_IBIP_SUPPORTED) && !defined(CDI)
#if CORE < 40
    NDS_SetEMMReception(xconnection, url);    
#endif
#endif
}

/* Reports the RECM to the verifer */
void CA_RecmArrived(UBYTE *recm_buffer, USHORT recm_buffer_size, UBYTE recm_parity_byte, USHORT recm_pid)
{
    return;
}

