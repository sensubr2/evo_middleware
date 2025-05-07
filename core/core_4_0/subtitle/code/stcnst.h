/* File: stcnst.h.c */ 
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
*  Description         :  stcnst.h definitions or all fixed value constants
*                      :  for the subtitles task.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |01/04/96|K Weatherhead SSL|OBS7548 remove segement storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7556 define maximum size of pixel buffer.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   HAYESA  $$Date:   Mar 20 2000 11:56:28  $
*
****************************************************************************/
                                  
#ifndef STCNST_INCLUDED
#define STCNST_INCLUDED

/* Defined for to use old segments else using new segments from ETS 300 743 November 1996 */
#undef OLD_SEGMENTS

#undef TOP_FIELD_ALWAYS_ON_EVEN_LINE /* Whether the bitmap lines should be swapped if the  */
                                     /* bitmap starts on an odd field. Defining this swaps them. */

/* Global Constants */

/* the following is a definition of the number of bits in the IRD      */
#define GC_VALUE_OF_PALETTE     (3) /* level of compatibility  1,  2,  3 */ /* from 2 to 3 for 256 color support (ref: ULive00283317) */
#define GC_XBIT_COLOUR_PALETTE  (8) /* bits per colour         2,  4,  8 */ /* from 4 to 8 for 256 color support (ref: ULive00283317), Need to test this change as this change is for text based subtitle */
#define GC_COLOURS_AVAILABLE    (256) /* colours for these bits  4, 16,256 */ /* from 16 to 256 for 256 color support (ref: ULive00283317) */
#define GC_MAX_LINE_LENGTH      (720) /* max num pixels along a single line */

#define GD_PAGE_SEGMENT    (0x10)
#define GD_REGION_SEGMENT  (0x11)
#define GD_CLUT_SEGMENT    (0x12)
#define GD_OBJECT_SEGMENT  (0x13)
/* Added for HD subtitle support */
#define GD_DISPLAY_SEGMENT (0x14)
#define GD_EOD_SET_SEGMENT (0x80)
#define GD_SYNC_BYTE       (0x0f)

/* Subtitle ADTs use the following global constants:   */

#define GC_MAX_NUM_REGIONS_PER_PAGE    (5)
#define GC_MAX_NUM_CLUTS_PER_PAGE      GC_MAX_NUM_REGIONS_PER_PAGE
#define GC_MAX_NUM_OBJECTS_PER_REGION  (5)
#define GC_MAX_NUM_OBJECTS_PER_PAGE   ((GC_MAX_NUM_REGIONS_PER_PAGE)*(GC_MAX_NUM_OBJECTS_PER_REGION))

/* size of area mapped for storing objects*/
#define GC_SUB_SIZE_OF_OBJECT_MEM_BLOCK (10000)

/* buffers used to manipulate bitmap data            */
#define GC_SUB_OB_BUFFER_SIZE           GC_MAX_LINE_LENGTH
                                                                    
#define NULL_AREA_TAG   (0)
                                                                    
/* All Error Codes in the subtitles are based on this code.  It prevents */
/* code conflicts internally to the module.  If any conflicts occur 		 */
/* externally just change this code to change all error codes  			 */
#define BASE_ERROR_CODE  (0x8000)

/* Error codes for which the global definition ERROR is not descriptive */
/* enough.  EST_?????  Error in SubTitles: ????? = Description				*/
/* Standard abriviations used are */
/* 	PG - Page	*/
/* 	RG - Region	*/
/* 	CL - CLUT	*/
/* 	OB - OBJECT	*/

/* no more data left in the bitstream */ 
#define EST_BIT_STREAM_END 				(BASE_ERROR_CODE+0)
/* Region level of compatability is bigger that the available palette */
#define EST_RG_LOC_BIGGER_THAN_PALETTE	(BASE_ERROR_CODE+1)
/* The subtitle font has not been set (No call to APISetSubtitleFont made) */
#define EST_FONT_NOT_SET         		(BASE_ERROR_CODE+2)
/* The clut adt has been ask for data for an id which does not equate to a */
/* clut in the store */
#define EST_CL_ID_UNKNOWN       			(BASE_ERROR_CODE+3)
/* The clut adt has been ask for clut data when none is stored */
#define EST_NO_CL_IN_ADT       			(BASE_ERROR_CODE+4)
/* There is no room left in the clut store to perform create operation */
#define EST_CL_NO_ROOM_IN_ADT      		(BASE_ERROR_CODE+5)
/* The provided buffer is too small to put the object data in */
#define EST_BUFFER_TOO_SMALL_FOR_OBJ 	(BASE_ERROR_CODE+6)
/* The clut adt has been ask for data for an id which does not equate to a */
/* clut in the store */
#define EST_OB_ID_UNKNOWN       			(BASE_ERROR_CODE+7)
/* An unknow data type was encountered while parsing the pixel data sub block */
#define EST_OB_UNKNOWN_DATA_TYPE       (BASE_ERROR_CODE+8)
/* There is no room left in the object store to perform create operation */
#define EST_OB_NO_ROOM_IN_ADT      		(BASE_ERROR_CODE+9)
/* The end of the object data has been reached */
#define EST_OB_END_OF_DATA        		(BASE_ERROR_CODE+10)
/* No page data has been recieved yet */
#define EST_PG_NOT_CREATED        		(BASE_ERROR_CODE+11)
/* Page data has already been created */
#define EST_PG_ALREADY_EXISTS      		(BASE_ERROR_CODE+12)
/* There is no room left in the page store to perform create operation */
#define EST_PG_NO_ROOM_IN_ADT      		(BASE_ERROR_CODE+13)
/* DrawPage called when there was no page availble to draw  */
#define EST_NO_PG_TO_DRAW   				(BASE_ERROR_CODE+14)
/* Region data was requested from the page data for a region id*/
/* that doesn't exist */
#define EST_RG_ID_NOT_FOUND_IN_PG		(BASE_ERROR_CODE+15)
/* The region handle given does not point to a valid region */
#define EST_RG_HANDLE_INVALID  			(BASE_ERROR_CODE+16)
/* No regions are defined in the store */
#define EST_NO_RG_IN_ADT  					(BASE_ERROR_CODE+17)
/* There is no room in the store to perform create operation */
#define EST_RG_NO_ROOM_IN_ADT      		(BASE_ERROR_CODE+18)
/* The region id given does not equate to a valid region */
#define EST_RG_ID_INVALID  				(BASE_ERROR_CODE+19)
/* The Clut id given is not used in any region  */
#define EST_CL_NOT_USED  				   (BASE_ERROR_CODE+20)
/* We already have a current version of the page we have just received */
#define EST_NOT_NEW_PAGE                   (BASE_ERROR_CODE+21)

/* Teletext Subtitle */
#define EST_TTXT_DATA_COPYING_ERROR                  (BASE_ERROR_CODE+22)
/*Invalid Data Byter */
#define EST_TTXT_DATA_INVALID                		 (BASE_ERROR_CODE+23)
/*Region not in saved list*/
#define EST_RG_ID_NOT_FOUND_IN_SAVED_LIST      		 (BASE_ERROR_CODE+24)

#endif
