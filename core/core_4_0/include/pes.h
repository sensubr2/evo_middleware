/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  PES processing header file
*  File Name           :  pes.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  30/05/03
*
*  Description         :  Definitions to support the layer that gets the PES
*                         packets from the drivers and pass them onto Subtitles
*                         or Low Speed Data.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   muralidharas  $$Date:   May 03 2005 17:55:38  $
*
******************************************************************************/


#ifndef PES_INCLUDED
#define PES_INCLUDED

/* Functions to emulate HDI3 Interface */

extern STATUS PesAllocateLowSpeedDataFilter (UBYTE pes_data_filter_id);
extern STATUS PesConfigureLowSpeedDataFilter (UBYTE  pes_data_filter_id, 
                                       USHORT filter_qualifier, 
                                       USHORT pid);
extern STATUS PesResetLowSpeedDataFilter(UBYTE  pes_data_filter_id, 
                                       USHORT filter_qualifier, 
                                       USHORT pid,
                                       BOOLEAN ForceDisable);
extern STATUS PesDisableLowSpeedDataFilter (UBYTE pes_data_filter_id);
extern STATUS PesDeallocateLowSpeedDataFilter (UBYTE pes_data_filter_id);
extern STATUS PesAllocateSubtitleFilter (UBYTE pes_data_filter_id);
extern STATUS PesConfigureSubtitleFilter (UBYTE  pes_data_filter_id,
                                        USHORT filter_qualifier,
                                        USHORT pid,
                                        USHORT composition_pg_id,
                                        USHORT ancillary_pg_id);
extern STATUS PesConfigureTTMLSubtitleFifo (UBYTE  pes_data_filter_id,
                                   USHORT filter_qualifier,
                                   USHORT pid,
                                   XCONNECTION xconn);
extern STATUS PesDisableTTMLSubtitleFifo (UBYTE pes_data_filter_id,XCONNECTION xconnection);

extern STATUS PesDisableSubtitleFilter (UBYTE pes_data_filter_id);
extern STATUS PesDeallocateSubtitleFilter (UBYTE pes_data_filter_id);
extern STATUS PesGetPcr (PCR *pcr_p);

HDI_STATUS SdfRequestSubtitleTransfer(UBYTE pes_data_filter_id, 
                                        USHORT filter_qualifier,
                                        USHORT length,
                                        PACKET_TRANSFER_PARAMS *destination);
HDI_STATUS SdfSubtitleTransferred(UBYTE pes_data_filter_id,
                                        USHORT filter_qualifier);

void SubtFilterInit(DEVICE_NO device_no, UBYTE data_filters);
void SubtFilterEnd(void); 

/* Teletext Subtitle */
STATUS PesConfigureTtxtSubtitleFilter (UBYTE  pes_data_filter_id, 
                                                                            USHORT filter_qualifier, 
                                                                            USHORT pid, 
                                                                            USHORT magazine_no, 
                                                                            USHORT page_no);
#ifdef ENABLE_STB_TTXT_SUPPORT
STATUS PesConfigureTtxtMagazineFilter (UBYTE  pes_data_filter_id,
                                                                            USHORT filter_qualifier,
                                                                            USHORT pid);
#endif  /*ENABLE_STB_TTXT_SUPPORT*/

#endif

