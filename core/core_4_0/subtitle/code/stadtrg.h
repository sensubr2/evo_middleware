/* stadtrg.h */   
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
*  Description         :  stadtrg.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |09/04/96|K Weatherhead SSL|OBS7557 RGGetObjectList to return array.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   ROSSB  $$Date:   Jun 17 1997 16:31:46  $
*
****************************************************************************/

#ifndef STADTRG_INCLUDED
#define STADTRG_INCLUDED

#define NULL_HNDRG      99 /* default value when field not in use */

typedef struct
{
   BOOLEAN                       region_used;
   REGION_ID               		region_id;
   REGION_VERSION_NUMBER   		region_version_number;
#ifdef OLD_SEGMENTS
	REGION_ERASE_FLAG					region_erase_flag;
	LOWER_LEVEL_CHANGE_FLAG			lower_level_change_flag;
#else
	REGION_FILL_FLAG					region_fill_flag;
#endif
   REGION_WIDTH            		region_width;
   REGION_HEIGHT           		region_height;
#ifndef OLD_SEGMENTS
	REGION_LEVEL_OF_COMPATIBILITY	region_level_of_compatibility;
	REGION_DEPTH						region_depth;
#endif
   CLUT_ID                 		CLUT_id;
   REGION_PIXEL_CODE       		region_pixel_code;
   REGION_8BIT_PIXEL_CODE  		region_8bit_pixel_code;
   REGION_4BIT_PIXEL_CODE  		region_4bit_pixel_code;
   REGION_2BIT_PIXEL_CODE  		region_2bit_pixel_code;
}RG_HEADER;

typedef struct
{
   BOOLEAN                    object_used;
   OBJECT_ID                  object_id;
   OBJECT_TYPE                object_type;
   OBJECT_PROVIDER_FLAG       object_provider_flag;
   OBJECT_HORIZONTAL_POSITION object_horizontal_position;
   OBJECT_VERTICAL_POSITION   object_vertical_position;
   FOREGROUND_PIXEL_CODE      foreground_pixel_code;
   BACKGROUND_PIXEL_CODE      background_pixel_code;
}RG_OBJECT;


/*
 * function declarations.
 */
                         
STATUS RGCreateRegion(HNDRG      *o_HNDRG,
                      RG_HEADER  *i_RG_HEADER);
                         
STATUS RGAddObject(const HNDRG i_HNDRG,
                   RG_OBJECT   *i_RG_OBJECT);
                                                
STATUS RGGetObjectListPointer(const HNDRG   i_HNDRG,
                              RG_OBJECT   **io_RG_OBJECT);

STATUS RGGetHeader(const HNDRG i_HNDRG,
                   RG_HEADER   *io_RG_HEADER);
                   
STATUS RGSetHeader(const HNDRG i_HNDRG,
                   RG_HEADER   *io_RG_HEADER);                                    
                                                
STATUS RGCLUTUsed(CLUT_ID CLUT_id);

STATUS RGDestroyAll(void);

STATUS RGGetRegionHandle(const REGION_ID i_REGION_ID, HNDRG *io_HNDRG);

#endif /* endif defined STADTRG_INCLUDED */


