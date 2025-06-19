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
*  File Name           :  girgitfontdata.h                                    *
*  Author              :  Venkata G                                           *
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

#ifndef _GIRGIT_FONT_DATA_H_
#define _GIRGIT_FONT_DATA_H_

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
RP_STATUS GIRGITFONTDATA_RegisterFonts(_in_ RESOURCE_SCHEMA* resourceschema);


RP_STATUS GIRGITFONTDATA_UnregisterFonts(_in_ RESOURCE_SCHEMA* resourceschema);

void GIRGITFONTDATA_FreeFontSpecificData(UBYTE font_type,void* font_specific_data);

void* GIRGITFONTDATA_ParsePanoramaProcessedData(UBYTE* data,ULONG *data_offset);
#endif //_GIRGIT_FONT_DATA_H_

