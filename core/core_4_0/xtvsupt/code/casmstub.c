/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV-Core
*  Task/Module Name    : casmstub.c
*  File Name           :
*  Author              : Anxo Cerqueiro
*  Originated          : 20/02/2002
*
*  Description         : Conditional Access Support Module Stubs.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:56  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "database.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "xt_t048.h"
#include "device.h"
#include "apisvm.h"
#include "database.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "xconn.h"
#include "sienq.h"
#include "ca_core.h"
#include "ndstypes.h"
#include "ca_meta.h"
#include "meta_def.h"
#include "cahdiver.h"


/************************** CASM stubs *****************************************/


int CA_Initialise(ULONG core_version, ULONG *ca_version)
{
	return OK;
}

void   CA_RunVerifier(void)
{
}

void   CA_SetOperatingMode(OPERATING_MODES operating_mode)
{
}

int CA_EnableService(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}

int CA_EnableLiveService(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}

int CA_EnableServicePlayback(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}

int CA_EnableServiceRecord(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}

int CA_DisableService(TAG connection)
{
	return OK;
}

void CA_BitmapRemoved(TAG connection)
{
}

void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT caN3NotifyEvent)
{
}

int CarrierDroped(void)
{
	return OK;
}


/*********************** Metadata-Verifier stubs (XT-T058) **********************/

int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
{
	return(CAMETA_OK);
}

int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length)
{
	return(CAMETA_OK);
}

int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready)
{
	return(CAMETA_OK);
}

int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
							   NDS_BYTE *data, int *data_length)
{
	return(CAMETA_OK);
}

int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length)
{

	return(CAMETA_OK);
}

/********************* Verifier-CA drivers stubs (N3-T082) *****************************/


STATUS XCORECA_CbModuleType(int num_of_modules, CA_MODULE_TYPE *ca_module_type )
{
	STATUS	status = CA_OK;

	return status;
}

STATUS XCORECA_EcmReceived(ULONG x_connection, XECM_MSG * ecm_msg, ULONG hi_counter, ULONG lo_counter)
{
	STATUS	status = CA_OK;

	return status;

}

STATUS XCORECA_EmmReceived(ULONG x_connection, XEMM_MSG * emm_msg)
{
	STATUS	status = CA_OK;

	return status;

}

STATUS CORECA_SmartCardComm( UBYTE smart_card_comm_msg )
{
	STATUS	status = CA_OK;

	return status;
}


