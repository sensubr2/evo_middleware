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
*  File Name           :  ffsformt.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS Volume Format.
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
#include "api_ffs.h"
#include "apitype.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_tif.h"
#include "ffsramls.h"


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
 * Local Variables
 *
 ******************************************/


/****************************************************************************
 *
 *  Function Name : ffs_Format
 *  Description   : Formats the FFS volume.  All existing files are lost.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_Format(void)
{
    FFS_ERROR   ret = (FFS_ERROR)OK;
    HDI_STATUS  status;
    ULONG       authorisation;

    FFS_APIENTER(("ffs_Format"));

    status = HDIGetFlashAuthorisation(&authorisation);
    if (status == OK)
    {
        FLASH_FILE_DESCP *flash_descp_p;
        int i;

        flash_descp_p = ffs_GetFlashDescriptor();

        /* Erase all flash sectors */
        for (i = 0; i < flash_descp_p->sectors; i++)
        {
            status = HDIEraseSector(flash_descp_p->sector_table_p[i].start_sector, authorisation);
            if (status != OK)
            {
                ret = FFS_ERR_FLASH_FAILED;
                ffs_SetFlashDeviceFailureFlag();
                break;
            }
            else
            {
#ifdef FFS_TIF_DEBUG
                ffstif_NotifyErase(flash_descp_p->sector_table_p[i].start_sector, flash_descp_p->sector_table_p[i].size_sector);
#endif /* FFS_TIF_DEBUG */
            }
        }

        if (ret == (FFS_ERROR)OK)
        {
            FFS_VOLUME_JOURNAL volume;

            /* Reset the virtual flash mapping to sector 0 */
            ffs_SetFFSVolumeBaseFlashSector(0);

            /* Reset the write position to start of FFS volume */
            ffs_SetJournalWritePosition(0);

            /* Clear the used file_id table */
            ffs_FileIDClearAll(TRUE);

            ffs_ResetConsolidationRequirements();

            /* Initialise the FFS volume by writing a volume payload */
            volume.journal_type = (UBYTE)FFS_JTYPE_VOLUME;
            (void)memcpy(volume.signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH);
            volume.version = FFS_VOLUME_VERSION;
            volume.generation_number = 0;
            volume.size = ffs_GetFFSVolumeSize();
            volume.consolidation_position = ffs_GetJournalLength((FFS_JOURNAL*)&volume);
            volume.validated = 0x00;

            /* Clear the last written file_id. */
            ffs_SetLastWrittenFileID(0, 0);

            /* Write to start of the FFS volume as the first journal */
            ret = ffs_WriteJournal((FFS_JOURNAL*)&volume, NULL);
            if (ret == FFS_ERR_OK)
            {
                ffs_AddConsolidationRequirement(FFS_BARE_SIZEOF_VOLUME_HEADER);

/* Clear the content of active_files_list in RAM */
#ifdef FFS_READ_CACHE_ENABLE
                ffs_FlushActiveList();
#endif/*FFS_READ_CACHE_ENABLE*/

            }
        }
    }
    else
    {
        ret = FFS_ERR_FLASH_FAILED;
    }

    FFS_APIEXIT(("ffs_Format ret=%d", ret));

    return ret;
}

#endif /* FFS_USED */

