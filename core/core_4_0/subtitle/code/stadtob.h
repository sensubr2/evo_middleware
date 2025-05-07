/* stadtob.h */  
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
*  Description         :  stadtob.c
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |18/03/96|K Weatherhead SSL|OBS7529 renamed and added parameters
* |        |                 |        to three routines.
* |01/04/96|K Weatherhead SSL|OBS7547 return status through GetLineFromBlock.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |02/04/96|P Lewis       SSL|OBS7551 change #define HNDOB to typedef.
* |03/04/96|A.G. McDowell SSL|OBS7553 Change OBDestroyObject to take OBJECT_IDs
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |16/04/96|K Weatherhead SSL|OBS7559 Use bitmap data twice if bottom field=0
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:26:34  $
*
****************************************************************************/

#ifndef STADTOB_INCLUDED
#define STADTOB_INCLUDED

#define COB_CHARACTERS     0x01
#define COB_PIXELS         0x00


#define NULL_MEM_INDEX (MEM_INDEX) 0xffff
#define GC_MAX_NUM_MEM_BLOCKS          25
#define GC_MAX_SIZE_MEM_BLOCK         200
#define EMEM_SUCCESS OK   /* operation was successful */
#define E_END_OF_CODE_STRING     199

extern UBYTE pixel_line_buffer[GC_MAX_LINE_LENGTH];
extern UBYTE pixel_run_buffer[GC_MAX_LINE_LENGTH];
extern UBYTE pixel_conversion_buffer[GC_MAX_LINE_LENGTH];

extern USHORT pixel_line_buffer_offset;
extern USHORT pixel_line_buffer_odd_bits;

extern USHORT pixel_run_buffer_offset;
extern USHORT pixel_run_buffer_odd_bits;

extern USHORT pixel_conversion_buffer_offset;
extern USHORT pixel_conversion_buffer_odd_bits;


typedef struct
{
   OBJECT_ID             object_id;
   OBJECT_VERSION_NUMBER object_version_number;
   OBJECT_CODING_METHOD  object_coding_method;
}OB_HEADER;

/* functions in stadtob.c */

STATUS OBRegisterId(OBJECT_ID object_id);
STATUS OBReceivedId(OBJECT_ID object_id);
STATUS OBInquireReceivedAll(BOOLEAN *yes);
STATUS OBClearList(void);

STATUS OBGetNextLine(const OBJECT_CODING_METHOD coding_method,
                     DATAPTR        io_ptr_line_of_data,
                     USHORT         *o_output_length,
                     USHORT         i_block_length,
                     USHORT         i_bits_per_pixel,
                     USHORT         *line_number,
                     BOOLEAN        first_line_flag,
                     BOOLEAN        *double_line_data);


STATUS OBGetLineFromBlock(DATAPTR io_ptr_line_of_data,
                          USHORT  bits_per_pixel,
                          USHORT  *line_number,
                          USHORT  *o_output_length,
                          BOOLEAN *double_line_data,
                          BOOLEAN first_line_flag);
/* functions in stobjutl.c */

void OBBitCopy( UBYTE  *input_buffer,
                    USHORT *input_buffer_offset,
                    USHORT *input_buffer_odd_bits,
                    UBYTE  *output_buffer,
                    USHORT *output_buffer_offset,
                    USHORT *output_buffer_odd_bits);

void   OBNewConversion2Bit(USHORT bits_per_pixel,
                           const UBYTE *ptr_2TO4MAP,
                           const UBYTE *ptr_2TO8MAP);

void   OBNewConversion4Bit(USHORT bits_per_pixel,
                           const UBYTE  *ptr_4TO8MAP);

void   OBNewConversion8Bit(USHORT bits_per_pixel);

STATUS OBExtractMap(UBYTE *map, USHORT size);

#endif /* endif for STADTOB_INCLUDED */



