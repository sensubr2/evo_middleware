/* File: ststore.h */
/****************************************************************************                                                                                                                                                                              
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  ststore.h
*                      :
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WALTOND  $$Date:   Oct 15 1996 12:37:58  $
*
****************************************************************************/
  
                                                                                          
#ifndef STSTORE_INCLUDED
#define STSTORE_INCLUDED


/*
 * function - prototypes for store.c
 */
void StInit(void);

/* functions in ststopg.c */

STATUS StoreSegment(SUB_PL_SEGMENT_READY *payload);                             

STATUS CopySegmentToBuffer(SEGMENT_LENGTH *segment_length);

STATUS StorePageData(PTS_VALUE PTStimeout);

STATUS ParsePageHeader(PG_HEADER *pg_header);

STATUS ParsePageRegion(PG_REGION *pg_region);

/* functions in ststorg.c */

STATUS StoreRegionData(void);

STATUS ParseRegionHeader(RG_HEADER *rg_header);


STATUS ParseRegionObject(RG_OBJECT *rg_object);

/* functions in ststocl.c */

STATUS StoreCLUTData(void);

STATUS ParseCLUTHeader(CL_HEADER *cl_header);       

STATUS ParseCLUTUpdate(CL_ENTRY *cl_entry);

/* functions in ststoob.c */
                                   
STATUS StoreObjectData(SEGMENT_LENGTH  segment_length); 

STATUS ParseObjectData(OB_HEADER *ob_header,
                       ULONG     *ob_data_length);
                       
/* functions in ststodp.c */
STATUS StoreDisplayData(void);
STATUS ParseDDSHeader(DDS_HEADER *dp_header);
STATUS ParseDDSWindowPosition(DDS_WINDOW_POSITION *dp_window_position);

/* Teletext Subtitle */
STATUS StoreTtxtPacket (SUB_PL_TTXT_PAGE_READY *payload);  					   
STATUS CopyTtxtPacketToBuffer (USHORT * ttxt_pg_size);
STATUS ParseTtxtPacketNumber (UBYTE *ttxt_Packet_No);

#endif

