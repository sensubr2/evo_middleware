/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    A3
*  Task/Module Name    :    Flash Filing System
*  File Name           :    ffs_tif.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    18 August 2005
*
*  Description         :    Flashing Filing System Test Interface API
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*    $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
******************************************************************************/

#ifdef FFS_USED

#ifndef FFS_TIF_H_INCLUDED
#define FFS_TIF_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif


#ifdef FFS_TIF_DEBUG


/******************************************
 *
 * Constants
 *
 ******************************************/


/******************************************
 *
 * Global Variables
 *
 ******************************************/



/******************************************
 *
 * API
 *
 ******************************************/

/**********/
/* Upward */
/**********/

/****************************************************************************
 *
 *  Function Name : ffstif_NotifyFlashSectorLayout
 *  Description   : Notifies the FFS test program of the flash sector
 *                  layout.  This includes the number of sectors and
 *                  their base address and byte length.
 *                  The flash sectors can be of varying size and may not
 *                  form a contiguous block of memory.
 *
 *                  Called only once from inside FFS_Init().
 *
 *  Arguments In  : flash_descp_p   Pointer to the flash description list.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ffstif_NotifyFlashSectorLayout(FLASH_FILE_DESCP *flash_descp_p);


/****************************************************************************
 *
 *  Function Name : ffstif_NotifyVolumeSize
 *  Description   : Notifies the FFS test program of the volume size.
 *                  This function is called only once during FFS_Init()
 *                  execution.
 *
 *                  Called only once from inside FFS_Init().
 *
 *  Arguments In  : size            Byte size of the volume.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ffstif_NotifyVolumeSize(ULONG size);


/****************************************************************************
 *
 *  Function Name : ffstif_NotifyJournal
 *  Description   : Notifies the FFS test program of a new journal instance.
 *                  This function is called duing initialisation when the FFS
 *                  volume is first parsed and also on each new journal
 *                  written.
 *
 *  Arguments In  : journal_type    One of the FFS_JTYPE_... enum types.
 *                  length          Byte length of the journal stored
 *                                  in flash.
 *                  offset          The 0-based byte offset into the FFS
 *                                  volume.
 *                  address         The physical address in flash of the 
 *                                  journal.
 *                  file_id         The file_id of the journal.  This is
 *                                  only valid for file, deleted file, 
 *                                  file data and compact file data journals.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ffstif_NotifyJournal(UBYTE journal_type, ULONG length, ULONG offset, void *address, USHORT file_id);


/****************************************************************************
 *
 *  Function Name : ffstif_NotifyErase
 *  Description   : Notifies the FFS test program of a flash erasure.
 *                  Note: After a sector erase, the sector automatically 
 *                        becomes unreserved.
 *
 *  Arguments In  : address         The address of the flash sector.
 *                  length          Byte length of the erased block.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ffstif_NotifyErase(void *address, ULONG length);


/****************************************************************************
 *
 *  Function Name : ffstif_NotifyReservedSector
 *  Description   : Notifies the FFS test program of the consolidation process 
 *                  reserved state for a sector.
 *                  Note: After a sector erase, the sector automatically 
 *                        becomes unreserved.
 *
 *  Arguments In  : address         The address of the flash sector.
 *                  reserved        TRUE if the sector is reserved.
 *                                  FALSE if the sector is unreserved.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ffstif_NotifyReservedSector(void *address, BOOLEAN reserved);


/************/
/* Downward */
/************/

/****************************************************************************
 *
 *  Function Name : ffstif_GetJournalFromOffset
 *  Description   : Requests a pointer to the journal stored at the specified
 *                  volume offset.
 *
 *  Arguments In  : offset          Byte offset into the FFS volume.
 *                   
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
extern FFS_JOURNAL *ffstif_GetJournalFromOffset(ULONG offset);



#endif /* FFS_TIF_DEBUG */


#ifdef __cplusplus
};
#endif

#endif /* FFS_TIF_H_INCLUDED */

#endif /*FFS_USED*/
