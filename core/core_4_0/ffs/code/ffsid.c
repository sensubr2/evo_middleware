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
*  File Name           :  ffsid.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  25/08/2005
*
*  Description         :  FFS file identifier management
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:32  $
*
*****************************************************************************/

#ifdef FFS_USED

/* ANSI includes */
#include <string.h>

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
#include "ffs_cfg.h"

/******************************************
 *
 * Constants
 *
 ******************************************/

/* The number of double-words the bitmap contains. */
#define FFS_DWORDS_PER_PAGE             (FFS_SIZE_FILE_ID_BITMAP / 4)

/* The total number of pages */
#define FFS_NUM_BITMAP_PAGES            (FFS_MAX_NUM_FILE_IDS / 8 / FFS_SIZE_FILE_ID_BITMAP)

/* The high and low file_id values supported in the current page. */
#define FFS_BITMAP_LOW_FILE_ID          ((USHORT)(f_bitmap_page * FFS_SIZE_FILE_ID_BITMAP * 8))
#define FFS_BITMAP_HIGH_FILE_ID         ((USHORT)(((f_bitmap_page + 1) * FFS_SIZE_FILE_ID_BITMAP * 8) - 1))

/* DWORD/UBYTE constants */
#define FFS_DWORD_ALL_BITS_SET          0xFFFFFFFF
#define FFS_DWORD_LSB_MASK              0x00000001
#define FFS_DWORD_MSB_MASK              0x80000000
#define FFS_DWORD_BITS                  32
#define FFS_UBYTE_ALL_BITS_SET          0xFF
#define FFS_UBYTE_ALL_BITS_CLEAR        0x00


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

/* Bitmap that holds information on which file_ids have been used.
 * May only holds information on a range of file_ids.
 * A ULONG (DWORD) is used instead of bytes to allow for a faster search. */
static ULONG f_file_id_used_bitmap[FFS_DWORDS_PER_PAGE];

/* Holds the page number for the current bitmap.  A page covers a range of
 * file_ids. */
static USHORT f_bitmap_page = 0;


/******************************************
 *
 * Local Functions
 *
 ******************************************/



/****************************************************************************
 *
 *  Function Name : ffs_FileIDClearAll
 *  Description   : Clears the bitmap table of used file IDs.  This is called
 *                  on initialisation and during a volume format.
 *
 *  Arguments In  : reset_page      If TRUE then the 'page' that the file_id
 *                                  bitmap is reset to page 0.  Typically
 *                                  called by the ffs_Format() function.
 *
 *  Modifies      : f_file_id_used_bitmap file scope array.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_FileIDClearAll(BOOLEAN reset_page)
{
    /* Set all unused */
    (void)memset(f_file_id_used_bitmap, 0, sizeof(f_file_id_used_bitmap));

    if (reset_page == TRUE)
    {
        /* Switch to page 0 (used after a format) */
        f_bitmap_page = 0;
    }

    /* file_id 0x0000 is reserved */
    if (f_bitmap_page == 0)
    {
        f_file_id_used_bitmap[0] = FFS_DWORD_LSB_MASK;
    }

    /* file_id 0xFFFF is reserved */
    if ((f_bitmap_page + 1) == FFS_NUM_BITMAP_PAGES)
    {
        f_file_id_used_bitmap[FFS_DWORDS_PER_PAGE - 1] = FFS_DWORD_MSB_MASK;
    }
}


/****************************************************************************
 *
 *  Function Name : ffs_FileIDSetState
 *  Description   : Sets the used state of a file_id.
 *
 *  Arguments In  : file_id         File identifier.
 *                  is_used         The used state.
 *
 *  Modifies      : f_file_id_used_bitmap file scope array.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_FileIDSetState(USHORT file_id, BOOLEAN is_used)
{
    /* Is this file_id within the current bitmap range? */
    if ((file_id >= FFS_BITMAP_LOW_FILE_ID)
        && (file_id <= FFS_BITMAP_HIGH_FILE_ID))
    {
        ULONG dword_index;
        ULONG dword_mask;
        USHORT page_file_id = (file_id - FFS_BITMAP_LOW_FILE_ID);
        LONG bit_num = (page_file_id % FFS_DWORD_BITS);

        dword_index = page_file_id / FFS_DWORD_BITS;
        dword_mask = FFS_DWORD_LSB_MASK << bit_num;

        if (is_used == TRUE)
        {
            f_file_id_used_bitmap[dword_index] |= dword_mask;
        }
        else
        {
            f_file_id_used_bitmap[dword_index] &= ~dword_mask;
        }
    }
}


/****************************************************************************
 *
 *  Function Name : ffs_FileIDGetFree
 *  Description   : Gets the next free file ID.
 *                  Called from ffs_CreateFile() when assigning a new file_id.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : File indentifier or 0 if none available.
 *
 ******************************************************************************/
USHORT ffs_FileIDGetFree(void)
{
    USHORT file_id = 0;
    USHORT starting_page = f_bitmap_page;
    USHORT i;
    FFS_JOURNAL *header;

    for (;;)
    {
        /****************************************/
        /* Check all dwords in this page for an used file_id */
        for (i = 0; i < FFS_DWORDS_PER_PAGE; i++)
        {
            /* Any bits unused in this dword? */
            if (f_file_id_used_bitmap[i] != FFS_DWORD_ALL_BITS_SET)
            {
                ULONG dword_mask;
                USHORT bit = 0;

                /* Locate the bit, starting with the LSB bit and looping
                 * with a mask shift left at each iteration. */
                for (dword_mask = FFS_DWORD_LSB_MASK;
                        (f_file_id_used_bitmap[i] & dword_mask) != 0;
                            dword_mask <<= 1)
                {
                    bit++;
                }

                file_id = (USHORT)(FFS_BITMAP_LOW_FILE_ID + (FFS_DWORD_BITS * i) + bit);
                ffs_FileIDSetState(file_id, TRUE);
                break;
            }
        }

        /* If an unused file_id was located, break and return */
        if (file_id != 0)
        {
            break;
        }

        /* Advance the page counter */
        f_bitmap_page = (f_bitmap_page + 1) % FFS_NUM_BITMAP_PAGES;


        /****************************************/
        /* If we have looped all the way around to the original starting page
         * then all file_ids have been allocated. */
        if (f_bitmap_page == starting_page)
        {
            /* Set all file_ids in this page to used before returning. */
            (void)memset(f_file_id_used_bitmap, FFS_UBYTE_ALL_BITS_SET, sizeof(f_file_id_used_bitmap));
            break;
        }


        /****************************************/
        /* Start with all bits clear (except for reserved bits). */
        (void)memset(f_file_id_used_bitmap, FFS_UBYTE_ALL_BITS_CLEAR, sizeof(f_file_id_used_bitmap));

        /* file_id 0x0000 is reserved */
        if (f_bitmap_page == 0)
        {
            f_file_id_used_bitmap[0] = FFS_DWORD_LSB_MASK;
        }

        /* file_id 0xFFFF is reserved */
        if (f_bitmap_page + 1 == FFS_NUM_BITMAP_PAGES)
        {
            f_file_id_used_bitmap[FFS_DWORDS_PER_PAGE - 1] = FFS_DWORD_MSB_MASK;
        }

        /****************************************/
        /* Scan the volume from start to end to populate the used bitmap. */
        header = ffs_ReadJournal(TRUE);
        while (header != 0)
        {
            /* A valid file journal? */
            if ((header->journal_type == (UBYTE)FFS_JTYPE_FILE)
                && (ffs_VerifyChecksum(header) == TRUE))
            {
                ffs_FileIDSetState(header->file.file_id, TRUE);
            }

            header = ffs_ReadJournal(FALSE);
        }
    }

    return file_id;
}

#endif /* FFS_USED*/

