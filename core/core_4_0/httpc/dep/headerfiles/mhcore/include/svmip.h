/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Service Monitor
*  File Name           :  svmip.h
*  Author              :  Felix J
*  Originated          :  01/Aug/2005
*
*  Description         :  Contains VOD LookUp Table implementation function
*                      :  prototypes.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:09:12  $
*
******************************************************************************/
#ifndef SVMIP_H
#define SVMIP_H

typedef struct
{
    SERVICE_REF service_ref;
    DELIVERY_DESC delivery;
} IP_SERVICE_LOOKUP_TABLE_ENTRY;

STATUS  SetIPServiceLookupTable (USHORT num_of_entries, IP_SERVICE_LOOKUP_TABLE_ENTRY *ip_service_lookup_table);
STATUS  ClearIPServiceLookupTable (void);
STATUS  GetIPServiceDescriptor(const SERVICE_REF *service_ref, DELIVERY_DESC *delivery_desc);
BOOLEAN IsIPStreamingMode(void);
STATUS  SetIPServiceLookupTableEntry(SERVICE_REF serv);

STATUS SVMPlayerReadyToPlay(void *pload);
STATUS SVMPlayerGetPosition(void *session_object, ULONG *position);
HDI_STATUS CORESetIPFrontEndsXt(UBYTE num_devices);

#endif /*!SVMIP_H*/
