/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic DRM Interface
*  Task/Module Name         :    VG parental module
*  File Name                :    vgc_parental.c
*  Author                   :    Kunal Kishor
*  Originated               :
*
*  Description              :  This file contains logic to extract the parental
*                                from  VGC interface
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VGC_PARENTAL_H
#define VGC_PARENTAL_H

STATUS VGC_GetParentalRating( UBYTE *desc_data,
                              ULONG desc_list_length, 
                              ULONG ca_condition_identifier,
                              UBYTE *p_rating);

#endif /*VGC_PARENTAL_H*/

