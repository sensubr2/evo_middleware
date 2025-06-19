/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  Parser                                              *
*  File Name           :  girgitresourcepack.h                                    *
*  Author              :  Pranay J                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIRGIT_RESOURCE_PACK_H_
#define _GIRGIT_RESOURCE_PACK_H_

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
RP_STATUS GIRGITRESOURCEPACK_ParseGirgitResourceContent(_in_ UBYTE *girgit_resource_content,
                                                                _in_ ULONG size,
                                                                _in_ RESOURCE_SCHEMA* resourceschema);

RP_STATUS GIRGITRESOURCE_GetResourceData(_in_ RESOURCE_SCHEMA* resourceschema,RESOURCEMAP_ENTRY* resource,RESOURCEDATA* resource_data);

#endif //_GIRGIT_RESOURCE_H_

