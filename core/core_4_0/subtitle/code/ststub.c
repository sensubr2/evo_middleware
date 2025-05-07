/* stgetlin.c.c */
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
*  Description         :  stgetlin.c
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |16/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |18/03/96|K Weatherhead SSL|OBS7529 speed up bitmap decoding.
* |21/03/96|K Weatherhead SSL|OBS7535 do not include I186L.h if ucos.h used.
* |25/03/96|K Weatherhead SSL|OBS7539 return number of pixels not no of bits.
* |01/04/96|K Weatherhead SSL|OBS7547 return status through GetLineFromBlock.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |16/04/96|K Weatherhead SSL|OBS7559 Use bitmap data twice if bottom field=0
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:27:42  $
*
****************************************************************************/




  /*****            File has to be deleted from clearcase.  Nowhere used    ****************/



#include <string.h>
#include "type.h"  
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"       

/***************************************************************************
 *
 * Function Name: OBGetLineFromBlock
 * 
 * Description: Gets a line of pixel data from the data store and decodes it
 *              This function is used exclusively by OBGetNextLine 
 *
 ***************************************************************************/

STATUS OBGetLineFromBlock(DATAPTR io_ptr_line_of_data,
                          USHORT  bits_per_pixel,
                          USHORT  *line_number,
                          USHORT  *o_output_length,
                          BOOLEAN *double_line_data,
                          BOOLEAN first_line_flag)
{
	return(EST_OB_END_OF_DATA);
}
