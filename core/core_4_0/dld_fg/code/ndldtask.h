/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    DLD
*  File Name           :    NDLDTASK.H
*  Author              :    Paul Gallienne
*  Originated          :
*
*  Description         :    Foreground Download Task. Receives and acts on
*                      :    events from CA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   prathimak  $$Date:   Jul 25 2007 10:55:46  $
*
******************************************************************************/

#ifndef NDLDTASK_INCLUDED
#define NDLDTASK_INCLUDED

/* Attributes related to a Third Party Software that will bes
   downloaded by Core */
typedef struct tagThirdPartySwAttributes {
    ULONG new_version;  /* The new version of the software */
    ULONG image_size;   /* Image Size of the software */
    ULONG release_date; /* The release date of the software */
    ULONG tps_id;       /* Identifier of the third party Software
                         * If it is iMLM software, then it is
                         * represented as 0x694D4C4D (IMLM in ASCII)
                         */
    ULONG image_crc;
    UBYTE *pimage_location;
}THIRD_PARTY_SW_ATTRIBUTES;

/* ULive01505101 : Supporting IP multicast software download through OCT */
#define INCLUDE_SOURCE_IP_ADDRESS (1)

void ConvertTerrestrialApiDeliveryToDLDDelivery(DLD_DELIVERY_DESC *dld_delivery, DELIVERY_DESC *delivery);
STATUS ConvertTerrestrialDldDeliveryToApiDelivery(DLD_DELIVERY_DESC *dld_delivery, DELIVERY_DESC *delivery);
BOOLEAN IsTerrestrialTag(UBYTE tag);
UBYTE ConvertFDCATagToApiTag(UBYTE fdca_tag);
STATUS GetApiDeliveryDescriporFromDldDescriptor(DLD_DELIVERY_DESC* dld_delivery, DELIVERY_DESC *api_delivery);

#endif /* #ifdef NDLDTASK_INCLUDED */

