/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Playback
*  File Name           :  recpsc.c
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Record interface for PSC
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:07:26  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include "tv_core.h"
#include "recevent.h"
#include "xt_t048.h"
#include "xtvmaapi.h"
#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif
#include "apixdbg.h"
#include "coredbg.h"

#ifdef SAM_API_SUPPORT
#define XMW_SAM_CLIENT_ID (1)
#endif
/*****************************************************************************
 * Function Name : XMW_PROGRAM_Delete
 *
 * Description   : Deletes file from the disk
 *
 * Parameters    : IN: XDATA *fname  - ptr to the filename to be deleted
 *
 * Returns       :
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ERROR          otherwise
 *
 *****************************************************************************/
XSTATUS XMW_PROGRAM_Delete(const XLOCATOR_FILE *fname)
{
    XSTATUS status = NOT_OK;
#ifdef SAM_API_SUPPORT
    status = SAM_RmDir(XMW_SAM_CLIENT_ID, (XCHAR *)fname->file_name);
#else
    status = XTVMA_DeleteRec((char*)fname->file_name);
#endif
    return (status);
}

/*****************************************************************************
 * Function Name : XMW_PROGRAM_GetSize
 *
 * Description   : get the size of a program on the disk
 *
 * Parameters    : IN:  pFile : the file locator
 *               : OUT: pSize : length of the program (in kilobytes)
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ERROR          otherwise
 *
 *****************************************************************************/
XSTATUS XMW_PROGRAM_GetSize (const XLOCATOR_FILE *pFile, XULONG *pSize)
{
    XSTATUS status;
    XI64    size;
    XLONG   phigh;

    if ((pFile == NULL) || (pSize == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }
#ifdef SAM_API_SUPPORT
    status = SAM_GetDirSize(XMW_SAM_CLIENT_ID,(XCHAR *)pFile->file_name,&size);
#else
    status = XTVMA_GetRecSize((char*)pFile->file_name, &size);
#endif
    if (status == X_OK)
    {
        XI64ShiftR(&size, &size, 10); /* for size in kilobytes */
        XI64GetLong(&size, &phigh, pSize);
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_PROGRAM_GetDuration                                 */
/*                                                                   */
/* Description: get the duration of a program on the disk            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_FILE*  IN     the file locator                         */
/*   XDURATION*      OUT    duration of the program (in milliseconds)*/
/*********************************************************************/
XSTATUS XMW_PROGRAM_GetDuration(const XLOCATOR_FILE *pFile,
                                      XDURATION     *pDuration)
{
    if ((pFile == NULL) || (pDuration == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }
#ifdef SAM_API_SUPPORT
    return (SAM_GetRecDuration(XMW_SAM_CLIENT_ID,(char*)pFile->file_name, (XULONG *)pDuration));
#else
    return (XTVMA_GetRecDuration((char*)pFile->file_name, (XULONG *)pDuration));
#endif    
}

/*********************************************************************/
/* Function: XMW_PROGRAM_Cut                                         */
/*                                                                   */
/* Description: cut a part of the program                            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_FILE*    IN   the file locator                         */
/*   XPOSITION_OFFSET* IN   where the cut position is relative to    */
/*   XDURATION*        IN   the cut position (in milliseconds)       */
/*   XDURATION*        OUT  duration of the cut program              */
/*                          (in milliseconds)                        */
/*********************************************************************/
XSTATUS XMW_PROGRAM_Cut(const XLOCATOR_FILE    *pFile,
                              XPOSITION_OFFSET from_where,
                              XDURATION        cut_position,
                              XDURATION        *pReal_cut_position)
{
    enum XTVMA_OFFSET_ORIGIN offset;

    if ((pFile == NULL) ||
        (pReal_cut_position == NULL) ||
        ((from_where != XPOSITION_OFFSET_START) &&
         (from_where != XPOSITION_OFFSET_END)))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    if (from_where == XPOSITION_OFFSET_START)
    {
        offset = XTVMA_FromStart;
    }
    else
    {
        offset = XTVMA_FromEnd;
    }

#ifndef XTVSER_DISABLE_XTVFS
    return (XTVMA_CutRec((char*)pFile->file_name,
                         cut_position,
                         offset,
                         (XULONG *)pReal_cut_position));
#else
    CORE_DBG(( CORE_SEVERITY_WARNING, INS_FILE_LINE,"XMW_PROGRAM_Cut", 
                       "XTVFS not supported"));
    return XSTATUS_ERROR;
#endif    

}

/*********************************************************************/
/* Function: XMW_PROGRAM_CutAndSave                                  */
/*                                                                   */
/* Description: cut a part of the program and save it in another file*/
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_FILE*    IN   the cut file locator                     */
/*   XLOCATOR_FILE*    IN   the save file locator                    */
/*   XPOSITION_OFFSET* IN   where the cut position is relative to    */
/*   XDURATION*        IN   the cut position (in milliseconds)       */
/*   XDURATION*        OUT  offset position, where the file was      */
/*                          actually cut (in milliseconds)           */
/*********************************************************************/
XSTATUS XMW_PROGRAM_CutAndSave(const XLOCATOR_FILE    *pFile,
                               const XLOCATOR_FILE    *pSave_file,
                                     XPOSITION_OFFSET from_where,
                                     XDURATION        cut_position,
                                     XDURATION        *pReal_cut_position)
{
    enum XTVMA_OFFSET_ORIGIN offset;

    if ((pFile == NULL) ||
        (pSave_file == NULL) ||
        (pReal_cut_position == NULL) ||
        ((from_where != XPOSITION_OFFSET_START) &&
         (from_where != XPOSITION_OFFSET_END)))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    if (from_where == XPOSITION_OFFSET_START)
    {
        offset = XTVMA_FromStart;
    }
    else
    {
        offset = XTVMA_FromEnd;
    }

#ifndef XTVSER_DISABLE_XTVFS
    return (XTVMA_DivideRec((char*)pFile->file_name,
                            cut_position,
                            offset,
                            (char*)pSave_file->file_name,
                            (XULONG *)pReal_cut_position));
#else
    CORE_DBG(( CORE_SEVERITY_WARNING, INS_FILE_LINE,"XMW_PROGRAM_CutAndSave", 
                       "XTVFS not supported"));
    return XSTATUS_ERROR;
#endif    
}

/*********************************************************************/
/* Function: XMW_PROGRAM_IsExist                                     */
/*                                                                   */
/* Description: Calls XTVFS function to check if a  given file       */
/*              exists on the disk                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK                                                      */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_FILE*    IN    the file locator                        */
/*   XBOOL*                  OUT pIs_exist                           */
/*********************************************************************/

XSTATUS XMW_PROGRAM_IsExist (_in_ const XLOCATOR_FILE *pFile, _out_ XBOOL *pIs_exist)
{
   XTVFSSTATUS file_stat = XTVFS_SUCCEED;
#ifdef SAM_API_SUPPORT
   SAMXTVFSFileStatus   file_info;
#else
   XTVFSFileStatus file_info = {0};
#endif
   if((pFile != NULL) && (pIs_exist != NULL))
   {
#ifdef SAM_API_SUPPORT
	   file_stat = SAM_Stat(XMW_SAM_CLIENT_ID,(XCHAR *)pFile->file_name, &file_info);
#else
	   file_stat = XTVFS_stat((char *)pFile->file_name, &file_info);
#endif
	   if(XTVFS_SUCCEED == file_stat)
	   {
		*pIs_exist = (XBOOL)TRUE;
	   }
	   else
	   {
		*pIs_exist= (XBOOL)FALSE;
	   }

	   return XSTATUS_OK;
   }
   else
   {
	   return XSTATUS_PARAM_ERROR;

   }
}

/*********************************************************************/
/* Function: XMW_PROGRAM_Create                                       */
/*                                                                    */
/* Description: Creates a program on the disk, using the given file   */
/*              locator                                               */
/*                                                                    */
/* Returns:                                                           */
/*   XSTATUS_OK                                                       */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.   */
/*   XSTATUS_ALREADY_EXIST  If such a directory already exists        */
/*                                                                    */
/* Parameters:                                                        */
/*   XLOCATOR_FILE*    IN    the file locator                         */
/*********************************************************************/
XSTATUS XMW_PROGRAM_Create (_in_ const XLOCATOR_FILE *pFile)
{
    XSTATUS xstatus = XSTATUS_OK;
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
    Nboolean b_dir = (Nboolean)FALSE;
    XTVFSSTATUS  xtvfs_status;

    if(NULL == pFile)
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {
#ifdef SAM_API_SUPPORT
        xtvfs_status = SAM_IsDir(XMW_SAM_CLIENT_ID,(XCHAR *)pFile->file_name, (XBOOL *)&b_dir);
#else
        xtvfs_status = XTVFS_IsDir((char *)pFile->file_name, &b_dir);
#endif
        if((XTVFS_SUCCEED == xtvfs_status) && ((Nboolean)TRUE == b_dir))
        {
            /* Directory already exists */
            xstatus = XSTATUS_ALREADY_EXIST;
        }
        else
        {
            /* Create Directory */
#ifdef SAM_API_SUPPORT
            xtvfs_status = SAM_MkDir(XMW_SAM_CLIENT_ID,(XCHAR *)pFile->file_name);
#else
            xtvfs_status = XTVFS_MkDir((char *)pFile->file_name);
#endif
            xstatus = ((XTVFS_SUCCEED == xtvfs_status) ? XSTATUS_OK : XSTATUS_ERROR);
        }
    }
#else
	xstatus	= XSTATUS_ERROR;
#endif /* !XTVSER_SUPPORT_OLD_IP_NAMES */
    return xstatus;
}

