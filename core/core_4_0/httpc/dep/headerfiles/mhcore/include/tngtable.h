/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    stepscan
*  Task/Module Name    :    stepscan
*  File Name           :    tngtable.h
*  Author              :    M.R. Watson
*  Creation Date       :	22/10/2002
*
*  Description         :    This header file provides a lookuptable for the transport
*                           streams identified by the stepscan module
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:29:16  $
*
******************************************************************************/


BOOLEAN TuningTable_Create(USHORT num_of_entries);
void TuningTable_UpdateComplete(void);
BOOLEAN TuningTable_AddEntry(USHORT ts_id, USHORT orig_network_id);
BOOLEAN TuningTable_LookupEntry(USHORT ts_id, USHORT orig_network_id, DELIVERY_DESC *delivery_desc);
BOOLEAN TuningTable_UpdateEntry(USHORT ts_id, USHORT orig_network_id, DELIVERY_DESC *delivery_desc);
void TuningTable_DestroyTable(void);

STATUS TuningTableEx_SetTuningTable(const USHORT table_entries, const CHANNEL_DEF * tuning_table);
BOOLEAN TuningTableEx_GetDeliveryDesc(SERVICE_REF * service_reference, DELIVERY_DESC *delivery_desc);
STATUS TuningTableEx_NumServices(UBYTE service_type, USHORT *service_count);
STATUS TuningTableEx_ServiceId(UBYTE service_type, USHORT service_number, SERVICE_REF * service_reference, USHORT *services_found);
STATUS TuningTableEx_ServiceType(SERVICE_REF * service_reference, UBYTE *service_type);
STATUS TuningTableEx_GetVirtualChannelName(SERVICE_REF * service_reference, UBYTE *text, UBYTE max_size);



