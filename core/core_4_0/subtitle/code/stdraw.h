/* file: stdraw.h */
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
*  Description         :  stdraw.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |19/03/96|K Weatherhead SSL|OBS7517 remove RebookRegion routine.
* |21/03/96|K Weatherhead SSL|OBS7532 region width div by 64 & <720.
* |09/04/96|K Weatherhead SSL|OBS7557 RGGetObjectList to return array.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   umeshns  $$Date:   Oct 19 2005 15:47:02  $
*
****************************************************************************/

#ifndef STDRAW_INCLUDED
#define STDRAW_INCLUDED

#define REGION_BIT_WIDTH_QUANTISATION   (64) /* Region width must be multiple of this, in bits */
#define BITS_PER_BYTE                   (8)

#define  SIXTEEN_COLOURS_ADJUST         (2)
#define  FOUR_COLOURS_ADJUST            (4)
#define  TWO_FIVE_SIX_COLOURS_ADJUST    (2)
#define  MIN_OSD_Y                      (4)
#define  MIN_OSD_HEIGHT                 (20)
#define  MIN_OSD_HEIGHT_MOD             (2)

/* Structure to store all the active regions in subtitle page */
typedef struct 
{ 
    PG_REGION pg_region[GC_MAX_NUM_REGIONS_PER_PAGE];
    SubtitleObject st_object[GC_MAX_NUM_REGIONS_PER_PAGE];
    USHORT num_regions;
}DISP_PAGE_INFO;

/* function prototypes */

STATUS DrawPage(void);

STATUS ErasePage(BOOLEAN area_timed_out);

STATUS DrawRegion(HNDRG     hndrg,
                  AREA_TAG  *area_tag,
                  PG_REGION *pg_region);

STATUS DrawAllObjects(PG_REGION *i_region_list, USHORT i_num_regions);

STATUS EraseGraphicObjects(void);

/* Teletext Subtitle */
STATUS DrawTtxtPage (void);
STATUS EraseTtxtPage (void);
STATUS CreateTtxtRegion (void);
STATUS DrawTtxtRows (UBYTE ttxt_pkt_no,UBYTE pkt_count);
STATUS CalculateRowCordinate ( USHORT ttxt_pkt_no,
                                    UBYTE packet_count,
                                    USHORT *Row_X,
                                    USHORT *Row_Y,
                                    USHORT *Row_Width,
                                    USHORT *Row_Height);

STATUS OBGetNextRowString (UBYTE ttxt_pkt_no);
STATUS DrawTtxtObjectLine ( AREA_TAG area_tag,
                                UBYTE ttxt_pkt_no,
                                USHORT Row_X,
                                USHORT Row_Y,
                                USHORT Row_width,
                                USHORT Row_Height);

STATUS SetCurrentSubtitleLanguage (ISO639* language, ULONG subtitle_type);
USHORT GetCurrentSubtitleFontHeight (void);
void GetOSDAreaDimensions(USHORT *width, USHORT *height);

void SetCurrentSubtitleType(SUBTITLE_STANDARD subtitle_type);
SUBTITLE_STANDARD GetCurrentSubtitleType(void);
void GetCurrentSubtitlePageInfo(DISP_PAGE_INFO * disp_page_info);
BOOLEAN IsSetAppExclusiveArea(void);
STATUS GetAppExclusiveArea(OSD_WINDOW * app_exclusive_area);
void HandleAppExclusiveArea(void);
BOOLEAN IsCurrentSubtitleAreaIntersectAppExclusiveArea(OSD_WINDOW  curr_subtitle_area, OSD_WINDOW app_exclusive_area);

#ifdef GRAPHICS_DV3_USED
void GetPalette(OSDYUVCOLOUR **clut_palette);
#endif /* GRAPHICS_DV3_USED */

#endif /* endif not defined STDRAW_INCLUDED */

