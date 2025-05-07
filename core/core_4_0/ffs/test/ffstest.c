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
*  File Name           :  ffsdbg.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS debugging support functions.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
*****************************************************************************/

#if defined (FFS_USED) && defined (FFS_CUNIT_TEST_ENABLE)

/* ANSI includes */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "api_ffs.h"
#include "apixdbg.h"
#include "apitype.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "ffs.h"

#if defined (FFS_READ_CACHE_ENABLE)
#include "cmi_cmm.h"
#endif /*defined (FFS_READ_CACHE_ENABLE)*/

#include "Automated.h"
#include "Basic.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffsramls.h"

/******************************************
 *
 * Constants
 *
 ******************************************/

#define CUT_TEST_BUFFER_SIZE    (64*1024)


/******************************************
 *
 * Global Variables
 *
 ******************************************/

#if defined (FFS_READ_CACHE_ENABLE)
 UBYTE test_file_name255[] = "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz\
 abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz\
 abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz";
#endif /*defined (FFS_READ_CACHE_ENABLE)*/


/******************************************
 *
 * Local Variables
 *
 ******************************************/

#if defined (FFS_READ_CACHE_ENABLE)
void CUT_ffs_ParamValid_ActiveFileListLink(void);
void CUT_ffs_ParamValid_ActiveFileListAppend(void);
void CUT_ffs_ParamValid_ActiveFileListFind(void);
void CUT_ffs_ParamValid_ActiveFileListDelete(void);
void CUT_ffs_ParamValid_ActiveFileListFlush(void);
void CUT_ffs_ParamValid_ActiveFileListSetDataOffset(void);
#endif /*defined (FFS_READ_CACHE_ENABLE)*/


void CUT_ffs_FunCall_CreateFile(void);
void CUT_ffs_FunCall_OpenFile(void);
void CUT_ffs_FunCall_WriteFile(void);
void CUT_ffs_FunCall_ReadFile(void);
void CUT_ffs_FunCall_DeleteFile(void);
void CUT_ffs_FunCall_Format(void);
void CUT_ffs_FunCall_GetFileInfo(void);
void CUT_ffs_FunCall_CloseFile(void);
void CUT_ffs_FunCall_GetFlashCapability(void);
void CUT_ffs_Scenario_OpenNonExistFile(void);
void CUT_ffs_Scenario_GetInfoNonExistFile(void);
void CUT_ffs_Scenario_DeleteNonExistFile(void);
void CUT_ffs_Scenario_CreateReadWOWrite(void);
void CUT_ffs_Scenario_CreateExistFile(void);
void CUT_ffs_Scenario_WriteReadCloseFile(void);
void CUT_ffs_Scenario_WriteFileNotInOpen(void);
void CUT_ffs_Scenario_ReadFileNotInOpen(void);
void CUT_ffs_Scenario_DeleteFileNotInOpen(void);
void CUT_ffs_Scenario_OpenExistCloseDelete(void);
void CUT_ffs_Scenario_CreateWriteReadDelete(void);
void CUT_ffs_Scenario_CreateConsequtiveFiles(void);
void CUT_ffs_Scenario_WriteConsequtiveFileRandom(void);
void CUT_ffs_Scenario_ReadConsequtiveFileRandom(void);
void CUT_ffs_Scenario_DeleteConsequtiveFileRandom(void);
void CUT_ffs_PrintResult(UBYTE* Msg1, UBYTE* Msg2);



/******************************************
 *
 * Local Functions
 *
 ******************************************/


#if defined (FFS_READ_CACHE_ENABLE)


/*===================================================================================
                           FUNCTION PARAMETER VALIDATION
=====================================================================================*/


/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListLink
 *  Description   : to validate ActiveFileListLink input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListLink(void)
{
    STATUS                      cut_status = NOT_OK;
    UBYTE                       *Msg1, *Msg2;
    FFS_ACTIVE_FILES_RAM_LIST   cut_new_file = {0};
    MEMORY_TAG                  cut_new_tag = (MEMORY_TAG) 0x11111111;

    /*new_file_in & new_tag_in both are NULL*/
    Msg1 = (UBYTE*) "new_file_in & new_tag_in both are NULL";
    cut_status = ffs_ActiveFileListLink (NULL, NULL);
    Msg2 = (UBYTE*) (UBYTE*)((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

     /*new_file_in  NULL & new_tag_in != NULL*/
    Msg1 = (UBYTE*) "new_file_in  NULL & new_tag_in != NULL";
    cut_status = ffs_ActiveFileListLink (NULL, cut_new_tag);
    Msg2 = (UBYTE*) ((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

     /*new_file_in  != NULL & new_tag_in == NULL*/
     Msg1 = (UBYTE*) "new_file_in  != NULL & new_tag_in == NULL";
    cut_status = ffs_ActiveFileListLink (&cut_new_file, NULL);
    Msg2 = (UBYTE*) ((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

     /* both new_file_in  & new_tag_in are valid*/
    Msg1 = (UBYTE*) "both new_file_in  & new_tag_in are valid";
    cut_status = CMIMemoryRequest(&cut_new_tag, NO_DISCARD, sizeof(FFS_ACTIVE_FILES_RAM_LIST)); /*support function*/
    cut_status = ffs_ActiveFileListLink (&cut_new_file, cut_new_tag); /*function to be tested*/
    cut_status = CMIMemoryRelease(&cut_new_tag); /*support function*/
    Msg2 = (UBYTE*) ((cut_status == OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListAppend
 *  Description   : to validate ActiveFileListAppend input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListAppend(void)
{
    STATUS              cut_status = NOT_OK;
    FFS_FILE_JOURNAL    cut_file_jour = {0};
    UBYTE               *Msg1, *Msg2;

    /*All argu are null*/
    Msg1 = (UBYTE*) "All argu are null";
    cut_status = ffs_AppendFileInActiveList(NULL, NULL, 0);
    Msg2 = (UBYTE*) ((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*empty string*/
    Msg1 = (UBYTE*) "empty string";
    cut_status = ffs_AppendFileInActiveList(&cut_file_jour, (UBYTE*) "", 0);
    Msg2 = (UBYTE*) ((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*filename length > 255*/
    Msg1 = (UBYTE*) "filename length > 255";
    cut_status = ffs_AppendFileInActiveList(&cut_file_jour, test_file_name255, 0);
    Msg2 = (UBYTE*) ((cut_status != OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*All argu are valid*/
    Msg1 = (UBYTE*) "All argu are valid";
    cut_status = ffs_AppendFileInActiveList(&cut_file_jour, (UBYTE*) "Test1.bin", 0);
    Msg2 = (UBYTE*) ((cut_status == OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListFind
 *  Description   : to validate ActiveFileListFind input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListFind(void)
{
    FFS_ERROR                   cut_error = FFS_ERR_FILE;
    FFS_ACTIVE_FILES_RAM_LIST   cut_file_Info;
    MEMORY_TAG                  cut_tag_found;
    UBYTE                       *Msg1, *Msg2;

    /*All argu are null*/
    Msg1 = (UBYTE*) "All argu are null";
    cut_error = ffs_FindFileFromActiveList(0, NULL, NULL, NULL);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*output receive buffer are null*/
    Msg1 = (UBYTE*) "output receive buffer are null";
    cut_error = ffs_FindFileFromActiveList(0, (UBYTE*) "Test1.bin", NULL, NULL);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_PARAMETER)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*empty string as file name with invalid file id*/
    Msg1 = (UBYTE*) "empty string as file name with invalid file id";
    cut_error = ffs_FindFileFromActiveList(0, (UBYTE*) "", &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*filename > 255*/
    Msg1 = (UBYTE*) "filename > 255";
    cut_error = ffs_FindFileFromActiveList(0, test_file_name255, &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_PARAMETER)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*invalid file id others argu are valid*/
    Msg1 = (UBYTE*) "invalid file id others argu are valid";
    cut_error = ffs_FindFileFromActiveList(0xFFFF, (UBYTE*) "Test1.bin", &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*find file which is not there*/
    Msg1 = (UBYTE*) "find file which is not there";
    cut_error = ffs_FindFileFromActiveList(1, (UBYTE*) "Nofile.bin", &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*valid file id but with empty string*/
    Msg1 = (UBYTE*) "valid file id but with empty string";
    cut_error = ffs_FindFileFromActiveList(1, (UBYTE*) "", &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*all are valid*/
    Msg1 = (UBYTE*) "all are valid";
    cut_error = ffs_FindFileFromActiveList(1, (UBYTE*) "Test1.bin", &cut_file_Info, &cut_tag_found);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListDelete
 *  Description   : to validate ActiveFileListDelete input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListDelete(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       file_offset_out;
    UBYTE       *Msg1, *Msg2;

    /*all are invalid*/
    Msg1 = (UBYTE*) "all are invalid";
    cut_error = ffs_DeleteFileFromActiveList(NULL, NULL);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_PARAMETER)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*Empty string*/
    Msg1 = (UBYTE*) "Empty string";
    cut_error = ffs_DeleteFileFromActiveList((UBYTE*) "", &file_offset_out);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_PARAMETER)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*filename length > 255*/
    Msg1 = (UBYTE*) "filename length > 255";
    cut_error = ffs_DeleteFileFromActiveList(test_file_name255, &file_offset_out);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_PARAMETER)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*delete file which is not there*/
    Msg1 = (UBYTE*) "delete file which is not there";
    cut_error = ffs_DeleteFileFromActiveList((UBYTE*) "Nofile.bin", &file_offset_out);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*all are valid*/
    Msg1 = (UBYTE*) "all are valid";
    cut_error = ffs_DeleteFileFromActiveList((UBYTE*) "Test1.bin", &file_offset_out);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListFlush
 *  Description   : to validate ActiveFileListFlush input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListFlush(void)
{
    STATUS  cut_status = NOT_OK;
    UBYTE   *Msg1, *Msg2;

    /*no param to validate. just validate return value to ensure the functionality*/
    Msg1 = (UBYTE*) "no param to validate";
    cut_status = ffs_FlushActiveList();
    Msg2 = (UBYTE*) ((cut_status == OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_ParamValid_ActiveFileListSetDataOffset
 *  Description   : to validate ActiveFileListSetDataOffset input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_ParamValid_ActiveFileListSetDataOffset(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Msg1, *Msg2;

    /*invalid file id & offset*/
    Msg1 = (UBYTE*) "invalid file id & offset";
    cut_error = ffs_SetDataOffsetInActiveList(0, FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*valid file id & invalid offset*/
    Msg1 = (UBYTE*) "valid file id & invalid offset";
    cut_error = ffs_SetDataOffsetInActiveList(1, FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    /*both are valid*/
    Msg1 = (UBYTE*) "both are valid";
    cut_error = ffs_SetDataOffsetInActiveList(1, 72);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}
#endif /*defined (FFS_READ_CACHE_ENABLE)*/


/*===================================================================================
                       FUNCTION CALL VALIDATION
=====================================================================================*/



/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_CreateFile
 *  Description   : to validate file create operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_CreateFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_CreateFile() started create[%d]", TRUE));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_CreateFile";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, TRUE, &fileid, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_CreateFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_OpenFile
 *  Description   : to validate file open operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_OpenFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_OpenFile() started create[%d]", FALSE));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_OpenFile";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, FALSE, &fileid, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_OpenFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_WriteFile
 *  Description   : to validate file write operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_WriteFile(void)
{
    ULONG       i, j=0;
    ULONG       fileid = 0, filesize = 0;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_WriteFile() started"));
    cut_error = APIFFS_GetFileInfo((UBYTE*)"Test1.bin", &fileid, &filesize);

    Buffer = (UBYTE*)APIMalloc(filesize);
    for ( i = 0; i < filesize; i++)
    {
        Buffer[i] = (UBYTE) j++;
    }

    Msg1 = (UBYTE*) "CUT_ffs_FunCall_WriteFile";
    cut_error = APIFFS_Write(fileid, 0, Buffer, filesize, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    APIFree(Buffer);
    FFS_CUT_LOG(("CUT_ffs_FunCall_WriteFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_ReadFile
 *  Description   : to validate file read operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_ReadFile(void)
{
    ULONG       i;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0, filesize = 0, length = 0;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_ReadFile() started"));
    cut_error = APIFFS_GetFileInfo((UBYTE*) "Test1.bin", &fileid, &filesize);
    Buffer = (UBYTE*)APIMalloc(filesize);
    memset(Buffer, 0x00, filesize);
    length = filesize;

    Msg1 = (UBYTE*) "CUT_ffs_FunCall_ReadFile";
    cut_error = APIFFS_Read(fileid, 0, Buffer, &length);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

#if 1
    for ( i=0; i<5; i++)
    {
        FFS_CUT_LOG(("%d\n", Buffer[i]));
    }
#endif /*#if 0*/

   APIFree(Buffer);
   FFS_CUT_LOG(("CUT_ffs_FunCall_ReadFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_DeleteFile
 *  Description   : to validate file delete operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_DeleteFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_DeleteFile() started"));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_DeleteFile";
    cut_error = APIFFS_Delete((UBYTE*) "Test1.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_DeleteFile() completed filename[%s] cut_error[%u]", "Test1.bin", cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_Format
 *  Description   : to validate flash format operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_Format(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_Format() started"));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_Format";
    cut_error = FFS_Format();
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_Format() completed cut_error[%u]", cut_error));
}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_GetFileInfo
 *  Description   : to validate get file info operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_GetFileInfo(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0, filesize = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_GetFileInfo() started"));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_GetFileInfo";
    cut_error = APIFFS_GetFileInfo((UBYTE*) "Test1.bin", &fileid, &filesize);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_GetFileInfo() completed cut_error[%d] fileid[%u] filesize[%u]", cut_error, fileid, filesize));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_CloseFile
 *  Description   : to validate file close operation by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_CloseFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0, filesize = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_CloseFile() started"));
    cut_error = APIFFS_GetFileInfo((UBYTE*) "Test1.bin", &fileid, &filesize);
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_CloseFile";
    cut_error = APIFFS_Close(fileid);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_FunCall_CloseFile() completed cut_error[%d] fileid[%u]", cut_error, fileid));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_FunCall_GetFlashCapability
 *  Description   : to read & print flash capability by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_FunCall_GetFlashCapability(void)
{
    FLASH_FILE_DESCP*   flash_descp_p = 0;
    HDI_STATUS          status = NOT_OK;
    ULONG               i;
    UBYTE               *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_FunCall_GetFlashCapability() started"));
    Msg1 = (UBYTE*) "CUT_ffs_FunCall_GetFlashCapability";
    status = HDIGetFlashFilingDescp((void**)&flash_descp_p);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    if ((status == OK) && (flash_descp_p != 0))
    {
        for (i = 0; i < flash_descp_p->sectors; i++)
        {
            FFS_CUT_LOG(("FFS SectorBase[0x%X]", flash_descp_p->sector_table_p[i].start_sector));
            FFS_CUT_LOG(("FFS SectorSize[0x%X]", flash_descp_p->sector_table_p[i].size_sector));

        }
    }
    FFS_CUT_LOG(("CUT_ffs_FunCall_GetFlashCapability() completed Error[%d]", status));
}

/*===================================================================================
                              SCENAREIO VALIDATION
=====================================================================================*/


/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_OpenNonExistFile
 *  Description   : to evaluvate OpenNonExistFile sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_OpenNonExistFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_OpenNonExistFile() started create[%d]", FALSE));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_OpenNonExistFile";
    cut_error = APIFFS_Open((UBYTE*) "NoFile.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, FALSE, &fileid, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_OpenNonExistFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_GetInfoNonExistFile
 *  Description   : to evaluvate GetInfoNonExistFile sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_GetInfoNonExistFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0, filesize = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_GetInfoNonExistFile() started"));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_GetInfoNonExistFile";
    cut_error = APIFFS_GetFileInfo((UBYTE*) "NoFile.bin", &fileid, &filesize);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_GetInfoNonExistFile() completed cut_error[%d] fileid[%u] filesize[%u]", cut_error, fileid, filesize));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_DeleteNonExistFile
 *  Description   : to evaluvate DeleteNonExistFile sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_DeleteNonExistFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_DeleteNonExistFile() started"));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteNonExistFile";
    cut_error = APIFFS_Delete((UBYTE*) "NoFile.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_DeleteNonExistFile() completed filename[%s] cut_error[%u]", "NoFile.bin", cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_CreateReadWOWrite
 *  Description   : to evaluvate CreateReadWOWrite sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_CreateReadWOWrite(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0, length = 10;
    UBYTE       Buffer[10];
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateReadWOWrite() started create[%d]", TRUE));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_CreateReadWOWrite";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, TRUE, &fileid, 1);
    if (cut_error == FFS_ERR_OK)
    {
        cut_error = APIFFS_Read(fileid, 0, Buffer, &length);
    }

    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_END_OF_FILE)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateReadWOWrite() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_CreateExistFile
 *  Description   : to evaluvate CreateExistFile sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_CreateExistFile(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateExistFile() started create[%d]", TRUE));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_CreateExistFile";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, TRUE, &fileid, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_EXISTS)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateExistFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_WriteReadCloseFile
 *  Description   : to evaluvate WriteReadCloseFile sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_WriteReadCloseFile(void)
{
    ULONG       i, j=0;
    ULONG       fileid = 0, filesize = 0, length = 0;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_WriteReadCloseFile() started"));
    cut_error = APIFFS_GetFileInfo((UBYTE*) "Test1.bin", &fileid, &filesize);

    Buffer = (UBYTE*)APIMalloc(filesize);
    for ( i = 0; i < filesize; i++)
    {
        Buffer[i] = (UBYTE) j++;
    }

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteReadCloseFile";
    cut_error = APIFFS_Write(fileid, 0, Buffer, filesize, 1);
    if (cut_error == FFS_ERR_OK)
    {
        memset(Buffer, 0x00, filesize);
        length = filesize;
        cut_error = APIFFS_Read(fileid, 0, Buffer, &length);
        if (cut_error == FFS_ERR_OK)
        {
            cut_error = APIFFS_Close(fileid);
        }
    }

    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

#if 1
        for ( i=0; i<5; i++)
        {
            FFS_CUT_LOG(("%d\n", Buffer[i]));
        }
#endif /*#if 0*/

    APIFree(Buffer);
    FFS_CUT_LOG(("CUT_ffs_Scenario_WriteReadCloseFile() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_WriteFileNotInOpen
 *  Description   : to evaluvate WriteFileNotInOpen sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_WriteFileNotInOpen(void)
{
    ULONG       i, j=0;
    ULONG       fileid = 1, filesize = CUT_TEST_BUFFER_SIZE;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_WriteFileNotInOpen() started"));

    Buffer = (UBYTE*)APIMalloc(filesize);
    for ( i=0; i<filesize; i++)
    {
        Buffer[i] = (UBYTE) j++;
    }

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteFileNotInOpen";
    cut_error = APIFFS_Write(fileid, 0, Buffer, filesize, 1);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    APIFree(Buffer);
    FFS_CUT_LOG(("CUT_ffs_Scenario_WriteFileNotInOpen() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_ReadFileNotInOpen
 *  Description   : to evaluvate ReadFileNotInOpen sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_ReadFileNotInOpen(void)
{
    ULONG       i;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 1, filesize = CUT_TEST_BUFFER_SIZE, length = 0;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_ReadFileNotInOpen() started"));

    Buffer = (UBYTE*)APIMalloc(filesize);
    memset(Buffer, 0x00, filesize);
    length = filesize;

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadFileNotInOpen";
    cut_error = APIFFS_Read(fileid, 0, Buffer, &length);
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

#if 1
    for ( i=0; i<5; i++)
    {
        FFS_CUT_LOG(("%d\n", Buffer[i]));
    }
#endif /*#if 0*/

   APIFree(Buffer);
   FFS_CUT_LOG(("CUT_ffs_Scenario_ReadFileNotInOpen() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_DeleteFileNotInOpen
 *  Description   : to evaluvate DeleteFileNotInOpen sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_DeleteFileNotInOpen(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_DeleteFileNotInOpen() started"));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteFileNotInOpen";
    cut_error = APIFFS_Delete((UBYTE*) "Test1.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_FILE_NOT_FOUND)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_DeleteFileNotInOpen() completed filename[%s] cut_error[%u]", "Test1.bin", cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_OpenExistCloseDelete
 *  Description   : to evaluvate OpenExistCloseDelete sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_OpenExistCloseDelete(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    ULONG       fileid = 0;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_OpenExistCloseDelete() started create[%d]", FALSE));
    Msg1 = (UBYTE*) "CUT_ffs_Scenario_OpenExistCloseDelete";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, CUT_TEST_BUFFER_SIZE, FALSE, &fileid, 1);
    if (cut_error == FFS_ERR_OK)
    {
        cut_error = APIFFS_Close(fileid);
        if (cut_error == FFS_ERR_OK)
        {
            cut_error = APIFFS_Delete((UBYTE*) "Test1.bin");
        }

    }

    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    FFS_CUT_LOG(("CUT_ffs_Scenario_OpenExistCloseDelete() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_CreateWriteReadDelete
 *  Description   : to evaluvate CreateWriteReadDelete sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_CreateWriteReadDelete(void)
{
    ULONG       i, j=0;
    ULONG       fileid = 0, filesize = CUT_TEST_BUFFER_SIZE, length = 0;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE       *Buffer = NULL;
    UBYTE       *Msg1, *Msg2;

    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateWriteReadDelete() started"));

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_CreateWriteReadDelete";
    cut_error = APIFFS_Open((UBYTE*) "Test1.bin", O_RDWR, filesize, TRUE, &fileid, 1);
    if (cut_error == FFS_ERR_OK)
    {
        Buffer = (UBYTE*)APIMalloc(filesize);
        if (Buffer != NULL)
        {
            for ( i=0; i<filesize; i++)
            {
                Buffer[i] = (UBYTE) j++;
            }

            cut_error = APIFFS_Write(fileid, 0, Buffer, filesize, 1);
            if (cut_error == FFS_ERR_OK)
            {
                memset(Buffer, 0x00, filesize);
                length = filesize;
                cut_error = APIFFS_Read(fileid, 0, Buffer, &length);
                if (cut_error == FFS_ERR_OK)
                {
                    cut_error = APIFFS_Delete((UBYTE*) "Test1.bin");
                }

             }
        }
    }

    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    if (Buffer != NULL)
    {

#if 1
        for (i = 0; i < 5; i++)
        {
            FFS_CUT_LOG(("%d\n", Buffer[i]));
        }
#endif /*#if 0*/

        APIFree(Buffer);
    }
    FFS_CUT_LOG(("CUT_ffs_Scenario_CreateWriteReadDelete() completed file_id[%u] cut_error[%d]", fileid, cut_error));

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_CreateConsequtiveFiles
 *  Description   : to evaluvate CreateConsequtiveFiles sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

ULONG       fdAa1_ = 0;
ULONG       fdaA1_ = 0;
ULONG       fd1aA_ = 0;
ULONG       fd_1aA = 0;
ULONG       fdA1a_ = 0;

void CUT_ffs_Scenario_CreateConsequtiveFiles(void)
{
    ULONG           filesize = CUT_TEST_BUFFER_SIZE;
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE           *Msg1, *Msg2;

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_CreateConsequtiveFiles";
    cut_error = APIFFS_Open((UBYTE*) "Aa1_.bin", O_RDWR, filesize, TRUE, &fdAa1_, 1);
    if (cut_error == FFS_ERR_OK)
    {
            cut_error = APIFFS_Open((UBYTE*) "aA1_.bin", O_RDWR, filesize, TRUE, &fdaA1_, 1);
            if (cut_error == FFS_ERR_OK)
            {
                    cut_error = APIFFS_Open((UBYTE*) "1aA_.bin", O_RDWR, filesize, TRUE, &fd1aA_, 1);
                    if (cut_error == FFS_ERR_OK)
                    {
                            cut_error = APIFFS_Open((UBYTE*) "_1aA.bin", O_RDWR, filesize, TRUE, &fd_1aA, 1);
                            if (cut_error == FFS_ERR_OK)
                            {
                                    cut_error = APIFFS_Open((UBYTE*) "A1a_.bin", O_RDWR, filesize, TRUE, &fdA1a_, 1);
                            }
                    }
            }
    }
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_WriteConsequtiveFileRandom
 *  Description   : to evaluvate WriteConsequtiveFileRandom sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_WriteConsequtiveFileRandom(void)
{
        UBYTE           *Buffer = NULL;
        ULONG           filesize = CUT_TEST_BUFFER_SIZE;
        ULONG           i, size_to_write;
        FFS_ERROR    cut_error = FFS_ERR_FILE;
        UBYTE           *Msg1, *Msg2;
        BOOLEAN passthrough=TRUE;

        size_to_write = strlen("ABCDEFGHIJKLMNOPQRSTUVWXYZabcedefghijklmnopqrstuvwxyz1234567890~!@#$%^&*()-_+=[]{};:|<>,.?/") + 1;
        Buffer = (UBYTE*)APIMalloc(filesize);
        if (Buffer != NULL)
        {
            if (passthrough) /*Aa1_.bin*/
            {
                for ( i=0; i<filesize; i += size_to_write)
                {
                    strcpy((char *)Buffer, (const char*)"ABCDEFGHIJKLMNOPQRSTUVWXYZabcedefghijklmnopqrstuvwxyz1234567890~!@#$%^&*()-_+=[]{};:|<>,.?/");
                }
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteConsequtiveFileRandom-Aa1_.bin";
                cut_error = APIFFS_Write(fdAa1_, 0, Buffer, filesize, 1);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);

            }

            if (passthrough) /*aA1_.bin*/
            {
                for ( i=0; i<filesize; i += size_to_write)
                {
                    strcpy((char *)Buffer, (const char *)"abcedefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890~!@#$%^&*()-_+=[]{};:|<>,.?/");
                }
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteConsequtiveFileRandom-aA1_.bin";
                cut_error = APIFFS_Write(fdaA1_, 0, Buffer, filesize, 1);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);

            }

            if (passthrough) /*1aA_.bin*/
            {
                for ( i=0; i<filesize; i += size_to_write)
                {
                    strcpy((char *)Buffer, (const char *)"1234567890abcedefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ~!@#$%^&*()-_+=[]{};:|<>,.?/");
                }
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteConsequtiveFileRandom-1aA_.bin";
                cut_error = APIFFS_Write(fd1aA_, 0, Buffer, filesize, 1);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);

            }

            if (passthrough) /*_1aA.bin*/
            {
                for ( i=0; i<filesize; i += size_to_write)
                {
                    strcpy((char *)Buffer, (const char *)"~!@#$%^&*()-_+=[]{};:|<>,.?/1234567890abcedefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
                }
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteConsequtiveFileRandom-_1aA.bin";
                cut_error = APIFFS_Write(fd_1aA, 0, Buffer, filesize, 1);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);

            }

            if (passthrough) /*A1a_.bin*/
            {
                for ( i=0; i<filesize; i += size_to_write)
                {
                    strcpy((char *)Buffer, (const char*)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890abcedefghijklmnopqrstuvwxyz~!@#$%^&*()-_+=[]{};:|<>,.?/");
                }
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_WriteConsequtiveFileRandom-A1a_.bin";
                cut_error = APIFFS_Write(fdA1a_, 0, Buffer, filesize, 1);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);

            }
            APIFree(Buffer);
        }
}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_ReadConsequtiveFileRandom
 *  Description   : to evaluvate ReadConsequtiveFileRandom sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_ReadConsequtiveFileRandom(void)
{
        UBYTE           *Buffer = NULL;
        ULONG           filesize = CUT_TEST_BUFFER_SIZE;
        ULONG           i;
        FFS_ERROR    cut_error = FFS_ERR_FILE;
        UBYTE           *Msg1, *Msg2;
        BOOLEAN passthrough=TRUE;

        Buffer = (UBYTE*)APIMalloc(filesize);
        if (Buffer != NULL)
        {
            if (passthrough) /*Aa1_.bin*/
            {
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadConsequtiveFileRandom-Aa1_.bin";
                cut_error = APIFFS_Read(fdAa1_, 0, Buffer, &filesize);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);
                for ( i=0; i<5; i++)
                {
                        FFS_CUT_LOG(("%d\n", Buffer[i]));
                }

            }

            if (passthrough) /*aA1_.bin*/
            {
                filesize = (10*1024);
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadConsequtiveFileRandom-aA1_.bin";
                cut_error = APIFFS_Read(fdaA1_, 2000, Buffer, &filesize);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);
                for ( i=0; i<5; i++)
                {
                        FFS_CUT_LOG(("%d\n", Buffer[i]));
                }

            }

            if (passthrough) /*1aA_.bin*/
            {
                filesize = (10*1024);
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadConsequtiveFileRandom-1aA_.bin";
                cut_error = APIFFS_Read(fd1aA_, 100, Buffer, &filesize);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);
                for ( i=0; i<5; i++)
                {
                        FFS_CUT_LOG(("%d\n", Buffer[i]));
                }

            }

            if (passthrough) /*_1aA.bin*/
            {
                filesize = 100;
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadConsequtiveFileRandom-_1aA.bin";
                cut_error = APIFFS_Read(fd_1aA, (10*1024), Buffer, &filesize);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);
                for ( i=0; i<5; i++)
                {
                        FFS_CUT_LOG(("%d\n", Buffer[i]));
                }

            }

            if (passthrough) /*A1a_.bin*/
            {
                filesize = 100;
                Msg1 = (UBYTE*) "CUT_ffs_Scenario_ReadConsequtiveFileRandom-A1a_.bin";
                cut_error = APIFFS_Read(fdA1a_, (40*1024), Buffer, &filesize);
                Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
                CUT_ffs_PrintResult(Msg1, Msg2);
                for ( i=0; i<5; i++)
                {
                        FFS_CUT_LOG(("%d\n", Buffer[i]));
                }

            }
            APIFree(Buffer);
        }
}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_Scenario_DeleteConsequtiveFileRandom
 *  Description   : to evaluvate DeleteConsequtiveFileRandom sequence by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUT_ffs_Scenario_DeleteConsequtiveFileRandom(void)
{
    FFS_ERROR   cut_error = FFS_ERR_FILE;
    UBYTE           *Msg1, *Msg2;

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteConsequtiveFileRandom-1aA_.bin";
    cut_error = APIFFS_Delete((UBYTE*) "1aA_.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteConsequtiveFileRandom-1aA_.bin";
    cut_error = APIFFS_Delete((UBYTE*) "1aA_.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteConsequtiveFileRandom-1aA_.bin";
    cut_error = APIFFS_Delete((UBYTE*) "1aA_.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteConsequtiveFileRandom-1aA_.bin";
    cut_error = APIFFS_Delete((UBYTE*) "1aA_.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_ffs_Scenario_DeleteConsequtiveFileRandom-1aA_.bin";
    cut_error = APIFFS_Delete((UBYTE*) "1aA_.bin");
    Msg2 = (UBYTE*) ((cut_error == FFS_ERR_OK)? "PASSED" : "FAILED");
    CUT_ffs_PrintResult(Msg1, Msg2);

}

/****************************************************************************
 *
 *  Function Name : CUT_ffs_PrintResult
 *  Description   : Prints C-unit test case result.
 *
 *  Arguments In  : Msg1 => carries name of the test executed.
 *                              Msg2 => carries result either pass or fail.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
  ******************************************************************************/
void CUT_ffs_PrintResult(UBYTE* Msg1, UBYTE* Msg2)
{
    FFS_CUT_LOG(("%s %s", Msg1, Msg2));
}

/*===================================================================================
                   C-UNIT FUNCTION CALL
=====================================================================================*/

/****************************************************************************
 *
 *  Function Name : init_suite
 *  Description   : Initialization function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  Zero.
 *
  ******************************************************************************/

int Cunit_ffs_init_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : clean_suite
 *  Description   : Cleanup function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  Zero.
 *
  ******************************************************************************/

int Cunit_ffs_clean_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : Cunit_ffs_test_suite_ParamValidate
 *  Description   : To register all param validate test case under a unique test suite name.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void Cunit_ffs_test_suite_ParamValidate( void )
{
#if defined (FFS_READ_CACHE_ENABLE)
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    FFS_CUT_LOG(("Test Suite:FuncParamValidation Register started"));
    suite_handle = CU_add_suite( "FuncParamValidation", Cunit_ffs_init_suite, Cunit_ffs_clean_suite );
    test_handle  = CU_add_test(suite_handle, "PVlink", CUT_ffs_ParamValid_ActiveFileListLink);
    test_handle  = CU_add_test(suite_handle, "PVappend", CUT_ffs_ParamValid_ActiveFileListAppend);
    test_handle  = CU_add_test(suite_handle, "PVfind", CUT_ffs_ParamValid_ActiveFileListFind);
    test_handle  = CU_add_test(suite_handle, "PVdelete", CUT_ffs_ParamValid_ActiveFileListDelete);
    test_handle  = CU_add_test(suite_handle, "PVflush", CUT_ffs_ParamValid_ActiveFileListFlush);
    test_handle  = CU_add_test(suite_handle, "PVsetdataoffset", CUT_ffs_ParamValid_ActiveFileListSetDataOffset);
    FFS_CUT_LOG(("Test Suite:FuncParamValidation Register Completed suite_handle[0x%X]", suite_handle));
#endif /*defined (FFS_READ_CACHE_ENABLE)*/
}

/****************************************************************************
 *
 *  Function Name : Cunit_ffs_test_suite_FunCall
 *  Description   : To register all Func call test case under a unique test suite name.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void Cunit_ffs_test_suite_FunCall( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    FFS_CUT_LOG(("Test Suite:FunctionCall Register started"));
    suite_handle = CU_add_suite( "FunctionCall", Cunit_ffs_init_suite, Cunit_ffs_clean_suite );
    test_handle  = CU_add_test(suite_handle, "Create", CUT_ffs_FunCall_CreateFile);
    test_handle  = CU_add_test(suite_handle, "Open", CUT_ffs_FunCall_OpenFile);
    test_handle  = CU_add_test(suite_handle, "Write", CUT_ffs_FunCall_WriteFile);
    test_handle  = CU_add_test(suite_handle, "Read", CUT_ffs_FunCall_ReadFile);
    test_handle  = CU_add_test(suite_handle, "Delete", CUT_ffs_FunCall_DeleteFile);
    test_handle  = CU_add_test(suite_handle, "Format", CUT_ffs_FunCall_Format);
    test_handle  = CU_add_test(suite_handle, "GetInfo", CUT_ffs_FunCall_GetFileInfo);
    test_handle  = CU_add_test(suite_handle, "Close", CUT_ffs_FunCall_CloseFile);
    /* test_handle  = CU_add_test(suite_handle, "2.8 GetFlashCapability", CUT_ffs_FunCall_GetFlashCapability); */
    FFS_CUT_LOG(("Test Suite:FunctionCall Register Completed suite_handle[0x%X]", suite_handle));
}

/****************************************************************************
 *
 *  Function Name : Cunit_ffs_test_suite_Scenario
 *  Description   : To register all scenario validate test case under a unique test suite name.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void Cunit_ffs_test_suite_Scenario( void )
{

    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    FFS_CUT_LOG(("Test Suite:ScenarioValidate Register started"));
    suite_handle = CU_add_suite( "ScenarioValidate", Cunit_ffs_init_suite, Cunit_ffs_clean_suite );
    test_handle  = CU_add_test(suite_handle, "OpenNonExistFile", CUT_ffs_Scenario_OpenNonExistFile);
    test_handle  = CU_add_test(suite_handle, "GetInfoNonExistFile", CUT_ffs_Scenario_GetInfoNonExistFile);
    test_handle  = CU_add_test(suite_handle, "DeleteNonExistFile", CUT_ffs_Scenario_DeleteNonExistFile);
    test_handle  = CU_add_test(suite_handle, "CreateReadWOWrite", CUT_ffs_Scenario_CreateReadWOWrite);
    test_handle  = CU_add_test(suite_handle, "CreateExistFile", CUT_ffs_Scenario_CreateExistFile);
    test_handle  = CU_add_test(suite_handle, "WriteReadCloseFile", CUT_ffs_Scenario_WriteReadCloseFile);
    test_handle  = CU_add_test(suite_handle, "WriteFileNotInOpen", CUT_ffs_Scenario_WriteFileNotInOpen);
    test_handle  = CU_add_test(suite_handle, "ReadFileNotInOpen", CUT_ffs_Scenario_ReadFileNotInOpen);
    test_handle  = CU_add_test(suite_handle, "DeleteFileNotInOpen", CUT_ffs_Scenario_DeleteFileNotInOpen);
    test_handle  = CU_add_test(suite_handle, "OpenExistCloseDelete", CUT_ffs_Scenario_OpenExistCloseDelete);
    test_handle  = CU_add_test(suite_handle, "CreateWriteReadDelete", CUT_ffs_Scenario_CreateWriteReadDelete);

    test_handle  = CU_add_test(suite_handle, "CreateConsequtiveFiles", CUT_ffs_Scenario_CreateConsequtiveFiles);
    test_handle  = CU_add_test(suite_handle, "WriteConsequtiveFileRandom", CUT_ffs_Scenario_WriteConsequtiveFileRandom);
    test_handle  = CU_add_test(suite_handle, "ReadConsequtiveFileRandom", CUT_ffs_Scenario_ReadConsequtiveFileRandom);
    test_handle  = CU_add_test(suite_handle, "DeleteConsequtiveFileRandom", CUT_ffs_Scenario_DeleteConsequtiveFileRandom);
    FFS_CUT_LOG(("Test Suite:ScenarioValidate Register Completed suite_handle[0x%X]", suite_handle));

}

/****************************************************************************
 *
 *  Function Name : CUNIT_Test_FFS
 *  Description   : To Initialize C-unit and configure run mode & output type.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
  ******************************************************************************/

void CUNIT_Test_FFS( void )
{
#if 1
    /*for console mode*/
    CU_initialize_registry();
    Cunit_ffs_test_suite_ParamValidate();
    Cunit_ffs_test_suite_FunCall();
    Cunit_ffs_test_suite_Scenario();
    CU_console_run_tests();
    /*CU_cleanup_registry();*/
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    Cunit_ffs_test_suite_FunCall();
    CU_basic_run_tests();
#endif /*#if 0*/
}

#endif /* defined (FFS_USED) && defined (FFS_CUNIT_TEST_ENABLE) */

