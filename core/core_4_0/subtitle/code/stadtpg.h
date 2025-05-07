/*stadtpg.h */  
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
*  Description         :  stadtpg.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   HAYESA  $$Date:   06 Jan 1999 11:44:26  $
*
****************************************************************************/

#ifndef STADTPG_INCLUDED  /* preventing dual inclusion */
#define STADTPG_INCLUDED

typedef struct
{
   PAGE_TIME_OUT           page_time_out;
   PAGE_VERSION_NUMBER     page_version_number;
#ifdef OLD_SEGMENTS
	PAGE_ERASE_FLAG			page_erase_flag;
	LOWER_LEVEL_CHANGE_FLAG	lower_level_change_flag;
#else
	PAGE_STATE    				page_state;
#endif
}PG_HEADER;


typedef struct
{
   HNDRG     							hndrg;
   REGION_ID                     region_id;
#ifdef OLD_SEGMENTS
	REGION_LEVEL_OF_COMPATIBILITY	region_level_of_compatibility;
#endif
   REGION_HORIZONTAL_ADDRESS     region_horizontal_address;
   REGION_VERTICAL_ADDRESS       region_vertical_address;
   AREA_TAG                      area_tag;
   BOOLEAN                       objects_drawn;
}PG_REGION;

typedef struct
{
   REGION_ID region_id;
   AREA_TAG area_tag;
}DISP_RG_LIST;

typedef struct
{
   AREA_TAG                area_tag;
}OBS_RG_LIST;

#ifndef OLD_SEGMENTS
/*
 * page states
 */
#define PGS_NORMAL 		0x00		/* Normal case page segment 		*/
#define PGS_ACQUISITION	0x01		/* Aquisition point page segment */
#define PGS_MODE_CHANGE	0x02		/* Mode change page segment 		*/
#endif

/*
 * function prototypes.
 */
                                                     
STATUS PGCreatePage(PG_HEADER *i_PG_HEADER)  ;


STATUS PGGetRegionList(PG_REGION **io_PG_REGION,
                       USHORT    *o_length_of_list);
                       
STATUS PGGetHeader(PG_HEADER *o_PG_HEADER) ;

STATUS PGSetHeader(PG_HEADER *i_PG_HEADER);

#ifdef OLD_SEGMENTS
STATUS PGAddRegion(PG_REGION *i_PG_REGION,
                   PAGE_ERASE_FLAG page_erase_flag,
                   USHORT *pg_rg_index);
#else
STATUS PGAddRegion(PG_REGION *i_PG_REGION,
                   PAGE_STATE page_state,
                   USHORT *pg_rg_index);
#endif

STATUS PGSetObsoleteRegions(void);

void PGSaveDisplayedRGs(void);

STATUS PGSetRegionAreaTag(REGION_ID region_id,USHORT pg_rg_index,USHORT *saved_rg_idx);

void PGRemoveRGFromSavedRGList(USHORT saved_rg_index);

STATUS PGGetSavedRegionList(AREA_TAG* saved_rg_area_tags);



STATUS PGSetRegionHandle(const REGION_ID i_REGION_ID,
								 const HNDRG i_HNDRG);

STATUS PGGetObsoleteRegionList(OBS_RG_LIST *o_obs_rg_list,
                       			 USHORT    	 *o_length_of_list);

STATUS PGClearObsoleteRegionList(void);

STATUS PGOSDAreaDeleted(AREA_TAG area_tag);

STATUS PGClearPage (void);

STATUS PGDestroyAll(void);

BOOLEAN PGPageExists(void);

BOOLEAN PGPageUsed(void);

/* Teletext Subtitle */
STATUS PGGetTtxtPageSize(USHORT *ttxt_pg_size);
STATUS PGSetTtxtPageSize(USHORT ttxt_pg_size);
STATUS ParseExtraHeader(UBYTE *suppress_header);
STATUS PGGetTtxtRegionAreaTag(AREA_TAG* area_tag);
STATUS PGSetTtxtRegionAreaTag(AREA_TAG  area_tag);
/* ULive01461000 */
STATUS PGGetTtxtPageCordinate(USHORT *Page_Y,USHORT *Page_Height);
STATUS PGSetTtxtPageCordinate(USHORT Page_X,USHORT Page_Height,UBYTE total_pkt_count);
STATUS PGGetTtxtPagePacketCount(UBYTE *displayable_pkt_count);

#endif

