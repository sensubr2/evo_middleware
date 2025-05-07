/* stextern.h*/ 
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
*  Description         :  stextern.h
*                      :
*
*Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|A McDowell    SSL|OBS7529 stream_ variables become global.
* |01/04/96|K Weatherhead SSL|OBS7548 remove segement storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |09/04/96|K Weatherhead SSL|OBS7556 define maximum size of pixel buffer.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   BERRYW  $$Date:   Oct 23 1996 11:14:20  $
*
****************************************************************************/

#ifndef STEXTERN_INCLUDED
#define STEXTERN_INCLUDED


            /*****            File has to be deleted from clearcase.  Nowhere used    ****************/

/* all entries in the following block must be defined twice in exactly the
 * same form. Once as global data and once as extern 
 */
#ifdef GLOBAL_DATA /* must be defined in one source file only :- subtask.c */
PG_LIST  gl_pg_list[GC_MAX_NUM_PAGES];
RG_LIST  gl_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];
CL_LIST  gl_cl_list[GC_MAX_NUM_REGIONS_PER_PAGE];
OB_LIST  gl_ob_list[GC_MAX_NUM_OBJECTS_PER_PAGE];
OBS_RG_LIST gl_obs_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];
CHANGED_OBJECTS gl_changed_obs[GC_MAX_NUM_OBJECTS_PER_PAGE];
/*UBYTE gl_ob_line_buffer[GC_SUB_OB_BUFFER_SIZE];*/
/*CL_HEADER   cl_headers[GC_MAX_NUM_REGIONS_PER_PAGE];*/
/*CL_ENTRY    cl_entries[GC_MAX_NUM_REGIONS_PER_PAGE*256];*/
/*PG_HEADER   pg_headers[2];*/
PG_REGION   pg_regions[2*GC_MAX_NUM_REGIONS_PER_PAGE];
/*RG_HEADER   rg_headers[GC_MAX_NUM_REGIONS_PER_PAGE];*/
/*RG_OBJECT   rg_objects[GC_MAX_NUM_OBJECTS_PER_PAGE];*/
OB_MEM_ARRAY ob_mem_array[GC_MAX_NUM_OBJECTS_PER_PAGE];                        
UBYTE ob_data_block[GC_SUB_SIZE_OF_OBJECT_MEM_BLOCK];
/* global variables for OB ADT data storage */
UBYTE pixel_line_buffer[GC_MAX_LINE_LENGTH];
UBYTE pixel_run_buffer[GC_MAX_LINE_LENGTH];
UBYTE pixel_conversion_buffer[GC_MAX_LINE_LENGTH];
#else
extern PG_LIST  gl_pg_list[GC_MAX_NUM_PAGES];
extern RG_LIST  gl_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];
extern CL_LIST  gl_cl_list[GC_MAX_NUM_REGIONS_PER_PAGE];
extern OB_LIST  gl_ob_list[GC_MAX_NUM_OBJECTS_PER_PAGE];
extern OBS_RG_LIST gl_obs_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];
extern CHANGED_OBJECTS gl_changed_obs[GC_MAX_NUM_OBJECTS_PER_PAGE];
/*extern UBYTE gl_ob_line_buffer[GC_SUB_OB_BUFFER_SIZE];*/
/*extern CL_HEADER   cl_headers[GC_MAX_NUM_REGIONS_PER_PAGE];*/
/*extern CL_ENTRY    cl_entries[GC_MAX_NUM_REGIONS_PER_PAGE*256];*/
/*extern PG_HEADER   pg_headers[2];*/
extern PG_REGION   pg_regions[2*GC_MAX_NUM_REGIONS_PER_PAGE];
/*extern RG_HEADER   rg_headers[GC_MAX_NUM_REGIONS_PER_PAGE];*/
/*extern RG_OBJECT   rg_objects[GC_MAX_NUM_OBJECTS_PER_PAGE];*/
extern OB_MEM_ARRAY ob_mem_array[GC_MAX_NUM_OBJECTS_PER_PAGE];                        
extern UBYTE ob_data_block[GC_SUB_SIZE_OF_OBJECT_MEM_BLOCK];
/* global variables for OB ADT data storage */
extern UBYTE pixel_line_buffer[GC_MAX_LINE_LENGTH];
extern UBYTE pixel_run_buffer[GC_MAX_LINE_LENGTH];
extern UBYTE pixel_conversion_buffer[GC_MAX_LINE_LENGTH];
#endif

/* For globalised version of stream routines */
/*extern UBYTE *raw_data_ptr; */          /* moves along raw_data_buffer */
/*extern UBYTE *start_raw_data_buffer; */ /* address of start raw_data_buffer */
/*extern UBYTE *end_raw_data_buffer;   */ /* address of end of raw_data_buffer */
extern ULONG stream_ptr;
extern ULONG stream_bit;
extern ULONG  stream_processed_length;
extern ULONG  stream_length;
extern UBYTE *storage_buffer;

/* global timer active flags, timer_id values are local to sttimers.c */

extern BOOLEAN PTS_timer_active;
extern BOOLEAN page_timer_active;

#endif

