/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffsflash.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  Flash interface
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:32  $
*
*****************************************************************************/

#ifdef FFS_USED

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_tif.h"

/******************************************
 *
 * Constants/Macros
 *
 ******************************************/

/* Maps the volume sector index to a physical flash sector index. */
#define FFS_GET_MAPPED_SECTOR_INDEX(index)      (((index) + f_ffs_volume_base_flash_sector) % f_flash_descp_p->sectors)


/******************************************
 *
 * Global Variables
 *
 ******************************************/

/******************************************
 *
 * Local Variables
 *
 ******************************************/

/* Pointer to the flash descriptor table */
static FLASH_FILE_DESCP *f_flash_descp_p;

/* The index of the FFS volume base flash sector */
static USHORT f_ffs_volume_base_flash_sector;

/* The size of the FFS volume */
static ULONG f_ffs_volume_size;

/* The write position into the current FFS volume */
static ULONG f_ffs_volume_write_position;

/* The read position into the current FFS volume */
static ULONG f_ffs_volume_read_position;

/* The state of the flash device */
static BOOLEAN f_flash_device_failure = FALSE;


/****************************************************************************
 *
 *  Function Name : ffs_SetFlashDescriptor
 *  Description   : Saves the address of the flash descriptor table for
 *                  future reference.
 *
 *  Arguments In  : flash_descp_p   Pointer to the descriptor table.
 *
 *  Modifies      : f_flash_descp_p file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetFlashDescriptor(FLASH_FILE_DESCP *flash_descp_p)
{
    f_flash_descp_p = flash_descp_p;

#ifdef FFS_TIF_DEBUG
    ffstif_NotifyFlashSectorLayout(flash_descp_p);
#endif /* FFS_TIF_DEBUG */
}

#ifdef FFS_MORE_DEBUGS

/****************************************************************************
 *
 *  Function Name : ffs_MapVolumePositionToRemappedIndex
 *  Description   : To map the position to sector index
 *
 *  Arguments In  : position
 *
 *  Modifies      : 
 *
 *  Returns       :
 *
 ******************************************************************************/

int ffs_MapVolumePositionToRemappedIndex(ULONG position)
{
    int ret = -1;
    USHORT temp_i = 0;
    USHORT remapped_sector_index = 0;

    for (temp_i = 0; temp_i < f_flash_descp_p->sectors; temp_i++)
    {
        /* Get the physical flash sector index from the virtual index */
        remapped_sector_index = FFS_GET_MAPPED_SECTOR_INDEX(temp_i);

        /* Is this position within the sector range? */
        if (position < f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector)
        {
            ret = remapped_sector_index;
            break;
        }

        /* Decrement the position to account for the skipped sector. */
        position -= f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
    }

    return ret;
}

#ifdef FFS_DUMP_ANALYSIS

/****************************************************************************
 *
 *  Function Name : ffs_dump_entire_content
 *  Description   : To dump the FFS data in error case to analyse the issue
 *                        This should be used only in debug mode (FFS_MORE_DEBUGS)
 *
 *  Arguments In  : 
 *
 *  Modifies      : 
 *
 *  Returns       :
 *
 ******************************************************************************/

void ffs_dump_entire_content(void)
{
    FFS_ERROR         ret = (FFS_ERROR)OK;
    HDI_STATUS      status;
    ULONG                 authorisation;
    UBYTE *temp_ptr = NULL;
    UBYTE *ptr_sector_table = NULL; 
    FLASH_FILE_DESCP *flash_descp_p = NULL;
    int temp_i = 0, temp_j = 0, remapped_sector_index = 0;    

    status = HDIGetFlashAuthorisation(&authorisation);

    FFS_LOG(("%d ffsflash.c : ffs_dump_entire_content()- Start, status %d, authorisation 0x%08X", __LINE__, status, authorisation));
    
    if (status == OK)
    {
        flash_descp_p = ffs_GetFlashDescriptor();

        if(NULL != flash_descp_p)
        {
            for (temp_i = 0; temp_i < flash_descp_p->sectors; temp_i++)
            {
                remapped_sector_index = FFS_GET_MAPPED_SECTOR_INDEX(temp_i);
                ptr_sector_table = (unsigned char *)flash_descp_p->sector_table_p[remapped_sector_index].start_sector;

                if(NULL != ptr_sector_table)
                {
                    FFS_LOG(("%d ffsflash.c : ffs_dump_entire_content() Ix %d, RemappedIx %d, sector_size %d, Addr 0x%08X", 
                                                                                __LINE__, 
                                                                                temp_i, 
                                                                                remapped_sector_index, 
                                                                                flash_descp_p->sector_table_p[remapped_sector_index].size_sector, 
                                                                                ptr_sector_table));

                    for(temp_j = 0; temp_j < flash_descp_p->sector_table_p[temp_i].size_sector; temp_j = (temp_j + 16))
                    {
                        FFS_LOG(("0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X", 
                                ptr_sector_table[temp_j], ptr_sector_table[temp_j+1], ptr_sector_table[temp_j+2], ptr_sector_table[temp_j+3], ptr_sector_table[temp_j+4], ptr_sector_table[temp_j+5], ptr_sector_table[temp_j+6], ptr_sector_table[temp_j+7],
                                ptr_sector_table[temp_j+8], ptr_sector_table[temp_j+9], ptr_sector_table[temp_j+10], ptr_sector_table[temp_j+11], ptr_sector_table[temp_j+12], ptr_sector_table[temp_j+13], ptr_sector_table[temp_j+14], ptr_sector_table[temp_j+15]));

                        OSTimeDly(1);
                    }
                }    
            }
         }
    }
    FFS_LOG(("%d ffsflash.c : ffs_dump_entire_content() - End", __LINE__));

    FFS_LOG(("ffsflash.c : ffs_dump_entire_content()-CRASHING THE BOX HERE "));

    *temp_ptr = 5;
    
}

#endif

#endif

/****************************************************************************
 *
 *  Function Name : ffs_SaveFlashDescriptor
 *  Description   : Gets the address of the flash descriptor table for
 *                  future reference.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : Pointer to the descriptor table.
 *
 ******************************************************************************/
FLASH_FILE_DESCP *ffs_GetFlashDescriptor(void)
{
    return f_flash_descp_p;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetFFSVolumeBaseFlashSector
 *  Description   : Sets the base flash sector for the start of the FFS volume.
 *                  Any of the sectors can be used as the start position of
 *                  a FFS volume.
 *
 *  Arguments In  : sector      The sector number (0 based index)
 *
 *  Modifies      : f_ffs_volume_base_flash_sector file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetFFSVolumeBaseFlashSector(USHORT sector)
{
    f_ffs_volume_base_flash_sector = sector;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetFFSVolumeBaseFlashSector
 *  Description   : Gets the base flash sector for the start of the FFS volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The base flash sector index.
 *
 ******************************************************************************/
USHORT ffs_GetFFSVolumeBaseFlashSector(void)
{
    return f_ffs_volume_base_flash_sector;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetFFSVolumeSize
 *  Description   : Sets the FFS volume size.
 *
 *  Arguments In  : size        The byte size of the FFS volume.
 *
 *  Modifies      : f_ffs_volume_size file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetFFSVolumeSize(ULONG size)
{
    f_ffs_volume_size = size;

    FFS_LOG(("ffs_SetFFSVolumeSize() is %d bytes", size));

#ifdef FFS_TIF_DEBUG
    ffstif_NotifyVolumeSize(size);
#endif /* FFS_TIF_DEBUG */
}


/****************************************************************************
 *
 *  Function Name : ffs_GetFFSVolumeSize
 *  Description   : Gets the FFS volume size.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The byte size of the FFS volume.
 *
 ******************************************************************************/
ULONG ffs_GetFFSVolumeSize(void)
{
    return f_ffs_volume_size;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetJournalWritePosition
 *  Description   : Sets the write position inside the FFS volume.
 *                  The write position is a virtual address inside the
 *                  FFS volume starting at 0.
 *
 *  Arguments In  : position        The new write position.
 *
 *  Modifies      : f_ffs_volume_write_position file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetJournalWritePosition(ULONG position)
{
    f_ffs_volume_write_position = position;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetJournalWritePosition
 *  Description   : Gets the write position inside the FFS volume.
 *                  The write position is a virtual address inside the
 *                  FFS volume starting at 0.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The current write position.
 *
 ******************************************************************************/
ULONG ffs_GetJournalWritePosition(void)
{
    return f_ffs_volume_write_position;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetJournalReadPosition
 *  Description   : Gets the currnet journal read position inside the
 *                  FFS volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The journal read position.
 *
 ******************************************************************************/
ULONG ffs_GetJournalReadPosition(void)
{
    return f_ffs_volume_read_position;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetJournalReadPosition
 *  Description   : Sets the current journal read position inside the
 *                  FFS volume.
 *
 *  Arguments In  : position        The new journal read position.
 *
 *  Modifies      : f_ffs_volume_read_position file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetJournalReadPosition(ULONG position)
{
    f_ffs_volume_read_position = position;
}


/****************************************************************************
 *
 *  Function Name : ffs_MapVolumePositionToAddress
 *  Description   : Maps a volume position to a physical flash address.
 *
 *  Arguments In  : position            Volume position (0 based index)
 *
 *  Modifies      :
 *
 *  Returns       : Flash memory pointer
 *                  or NULL if position is out of range.
 *
 ******************************************************************************/
void *ffs_MapVolumePositionToAddress(ULONG position)
{
    void *ret = 0;
    int i;
    int remapped_sector_index;

    for (i = 0; i < f_flash_descp_p->sectors; i++)
    {
        /* Get the physical flash sector index from the virtual index */
        remapped_sector_index = FFS_GET_MAPPED_SECTOR_INDEX(i);

        /* Is this position within the sector range? */
        if (position < f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector)
        {
            ret = ((UBYTE*)f_flash_descp_p->sector_table_p[remapped_sector_index].start_sector) + position;
            break;
        }

        /* Decrement the position to account for the skipped sector. */
        position -= f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetSectorBaseAddress
 *  Description   : Gets the base address of the flash sector that contains
 *                  the specified address.
 *
 *  Arguments In  : position            Volume position (0 based index)
 *
 *  Modifies      :
 *
 *  Returns       : Flash memory pointer
 *                  or NULL if position is out of range.
 *
 ******************************************************************************/
void *ffs_GetSectorBaseAddress(void *address)
{
    void *ret = 0;
    int i;
    UBYTE *start_addr;
    UBYTE *end_addr;

    if (f_flash_descp_p != 0)
    {
        for (i = 0; i < f_flash_descp_p->sectors; i++)
        {
            start_addr = (UBYTE*)f_flash_descp_p->sector_table_p[i].start_sector;
            end_addr = ((UBYTE*)f_flash_descp_p->sector_table_p[i].start_sector) + f_flash_descp_p->sector_table_p[i].size_sector;

            /* Is this address within this sector range? */
            if (((UBYTE*)address >= start_addr) && ((UBYTE*)address < end_addr))
            {
                ret = f_flash_descp_p->sector_table_p[i].start_sector;
                break;
            }
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetBytesToNextSectorWrap
 *  Description   : Gets the number of bytes from the specified position
 *                  to the next flash sector wrap.  Flash sector wraps
 *                  occur at the next sector which is not in contiguous memory
 *                  with the current sector.
 *
 *  Arguments In  : from_position       The position to measure from.
 *
 *  Modifies      :
 *
 *  Returns       : Number of bytes or 0 if no more bytes after the specified
 *                  address.
 *
 ******************************************************************************/
ULONG ffs_GetBytesToNextSectorWrap(ULONG from_position)
{
    ULONG ret = 0;
    int i;
    int remapped_sector_index;
    BOOLEAN found_start_sector = FALSE;
    UBYTE *next_predicted_contiguous_sector_start = NULL;

    for (i = 0; i < f_flash_descp_p->sectors; i++)
    {
        /* Get the physical flash sector index from the virtual index */
        remapped_sector_index = FFS_GET_MAPPED_SECTOR_INDEX(i);

        /* Was the starting sector previously found? */
        if (found_start_sector == TRUE)
        {
            /* Is this sector contiguous with the previous? */
            if (next_predicted_contiguous_sector_start == (UBYTE*)f_flash_descp_p->sector_table_p[remapped_sector_index].start_sector)
            {
                ret += f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
                next_predicted_contiguous_sector_start = ((UBYTE*)f_flash_descp_p->sector_table_p[remapped_sector_index].start_sector) + f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
            }
            else
            {
                /* Uncontiguous - so stop accumulating bytes. */
                break;
            }
        }
        else
        {
            /* Is this position within the sector range? */
            if (from_position < f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector)
            {
                found_start_sector = TRUE;
                ret = f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector - from_position;
                next_predicted_contiguous_sector_start = ((UBYTE*)f_flash_descp_p->sector_table_p[remapped_sector_index].start_sector) + f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
            }
            /* We haven't found the starting sector yet */
            else
            {
                /* Decrement the position to account for the skipped sector. */
                from_position -= f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
            }
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetBytesToNextSector
 *  Description   : Gets the number of bytes from the specified position
 *                  to the next flash sector.  The sector may be or may not be
 *                  contiguous in memory.
 *
 *  Arguments In  : from_position       The position to measure from.
 *
 *  Modifies      :
 *
 *  Returns       : Number of bytes.
 *
 ******************************************************************************/
ULONG ffs_GetBytesToNextSector(ULONG from_position)
{
    ULONG ret = 0;
    int i;
    int remapped_sector_index;

    for (i = 0; i < f_flash_descp_p->sectors; i++)
    {
        /* Get the physical flash sector index from the virtual index */
        remapped_sector_index = FFS_GET_MAPPED_SECTOR_INDEX(i);

        /* Is this position within the sector range? */
        if (from_position < f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector)
        {
            ret = f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector - from_position;
            break;
        }
        /* We haven't found the starting sector yet */
        else
        {
            /* Decrement the position to account for the skipped sector. */
            from_position -= f_flash_descp_p->sector_table_p[remapped_sector_index].size_sector;
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetMappedSectorIndex
 *  Description   : Maps the volume sector index to a physical flash sector
 *                  index.
 *
 *  Arguments In  : sector      Volume sector index.
 *
 *  Modifies      :
 *
 *  Returns       : Physical flash sector index.
 *
 ******************************************************************************/
USHORT ffs_GetMappedSectorIndex(USHORT sector)
{
    return FFS_GET_MAPPED_SECTOR_INDEX(sector);
}


/****************************************************************************
 *
 *  Function Name : ffs_GetSectorSize
 *  Description   : Gets the byte size of a flash sector.
 *
 *  Arguments In  : sector_address      Base address of the flash sector.
 *
 *  Modifies      :
 *
 *  Returns       : Byte size of the sector or 0 on error.
 *
 ******************************************************************************/
ULONG ffs_GetSectorSize(void *sector_address)
{
    ULONG ret = 0;
    int i;

    if (f_flash_descp_p != 0)
    {
        for (i = 0; i < f_flash_descp_p->sectors; i++)
        {
            if (f_flash_descp_p->sector_table_p[i].start_sector == sector_address)
            {
                ret = f_flash_descp_p->sector_table_p[i].size_sector;
                break;
            }
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetFlashFailureFlag
 *  Description   : Sets the flag indicating a flash device failure.
 *                  Once set, this flag can never be reset and the FFS
 *                  volume becomes read-only.
 *
 *  Arguments In  :
 *
 *  Modifies      : f_flash_device_failure file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetFlashDeviceFailureFlag(void)
{
    f_flash_device_failure = TRUE;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetFlashFailureFlag
 *  Description   : Gets the state of the flash device.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : TRUE  - if the flash device is working correctly.
 *                  FALSE - if the flash device has shown a problem with
 *                          programming or erasure.
 *
 ******************************************************************************/
BOOLEAN ffs_GetFlashDeviceFailureFlag(void)
{
    return f_flash_device_failure;
}

#endif /* FFS_USED*/

