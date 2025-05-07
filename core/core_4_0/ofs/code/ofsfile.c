/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsFile.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS to File system conversion functions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.10  $$Author:   DuplockP  $$Date:   Nov 15 2002 10:59:22  $
*
******************************************************************************/
/*ANSI includes */

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif

/*Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"
#include "coredbg.h"
#ifdef BFS_USED
#include "bfs.h"
#endif /* BFS_USED */

/*******************************************************************************
 *
 *  Function Name : OfsOpenFromFM
 *  Description   : open a file in the file system and notify client if successful
 *
 *  Parameters    : object_name     the name of the object to open including path
 *                  open_mode       The way to open the file ie read only
 *                  size            the size of the file
 *                  index           index of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsOpenFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG *size, USHORT index, UBYTE **file_base, BOOLEAN sync_post)
{
  STATUS  status;
  ULONG  obj_size = 0;
  UBYTE *obj_ptr = NULL;

  if(size != NULL)
  {
    obj_size = *size;
  }
  /* call into the file system */
  status = OfsConvertFileStatus(FMOpen(object_name, open_mode, &obj_size, &g_ofs_data.object_tag_list[index].file_tag, &obj_ptr));

  if(FALSE == sync_post)
  {
     /*If object found in File System OK*/
     if (OK == status)
     {
       /* Send the client an event to tell it the object has arrived */
       /* Object is now open*/
       OfsOpenSucceeded(index, obj_ptr, obj_size);
     }
     else
     {
       /* Notify application of failed acq */
       OfsOpenFailed(index, ERR_OFS_OBJ_NOT_FOUND);
     }
  }
  else
  {
     /*If object found in File System OK*/
     if ((OK == status) && ((size != NULL) && (file_base != NULL)))
     {
       *size = obj_size;
       *file_base = obj_ptr;
     }
     else
     {
        NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsOpenFromFM", "Error %d", status));
     }
  }
  NSA_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "OfsOpenFromFM", "return status %d", status));

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : OfsOpenSourceArchiveFromFM
 *  Description   : open a file in the file system and notify client if successful
 *
 *  Parameters    : object_name     the name of the object to open including path
 *                  open_mode       The way to open the file ie read only
 *                  size            the size of the file
 *                  index           index of object in object_tag_list
 *                  obj_ptr         object data reference
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsOpenSourceArchiveFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG obj_size, USHORT index, UBYTE **obj_ptr)
{
  STATUS  status;

  /* call into the file system */
  status = OfsConvertFileStatus(FMOpen(object_name, open_mode, &obj_size, &g_ofs_data.object_tag_list[index].file_tag, obj_ptr));

  /*If object found in File System OK*/
  if (status != OK)
  {
    NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OfsOpenSourceArchiveFromFM", "Error %d", status));                   
    /* Notify application of failed acq */
    OfsOpenFailed(index, ERR_OFS_OBJ_NOT_FOUND);
  }
  /*Source is opened, requested file will be opened further*/

  return (status);
}
/******************************************************************************
*
 *
 *  Function Name : OfsCloseSourceArchiveFromFM
 *  Description   : Closes a file in the file system and notify client if 
                    successful
 *
 *  Parameters    : object_name -   the name of the object to open including 
                                    path
 *                  index           index of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 
******************************************************************************/
STATUS OfsCloseSourceArchiveFromFM(const UBYTE *object_name, USHORT indx)
{
  STATUS  status = OK;

  /* call into the file system */
  status = OfsConvertFileStatus(FMClose(&g_ofs_data.object_tag_list[indx].file_tag));
  
  /*If object found in File System OK*/
  if (status != OK)
  {
    /* Notify application of failed acq */
    NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OfsCloseSourceArchiveFromFM", "Error %d", status));                   

  }
  /*Source is closed, requested file is to be opened again if required*/

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : OfsConvertFileStatus
 *  Description   : convert the status returned from the file system into
 *                  one used by the ofs
 *
 *  Parameters    : file_status     The status returned from the file sys
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsConvertFileStatus (STATUS file_status)
{
  STATUS status;

  switch (file_status)
  {
  case ERR_FILE_FILE_IN_USE:
    OfsError(OFS_FILE_OBJECT_OPEN_IN_USE);
    status = ERR_OFS_OBJ_IN_USE;
    break;

  case ERR_FILE_NOT_FOUND:
#ifdef OFS_INFO_DEBUG_STRINGS
    OfsInfo((UBYTE*)"Not found in FS");
#endif /*OFS_INFO_DEBUG_STRINGS*/
    status = ERR_OFS_OBJ_NOT_FOUND;
    break;

  case ERR_FILE_INVALID_REQ:
    OfsError(OFS_FILE_OBJECT_OPEN_INVALID_REQ);
    status = ERR_OFS_INVALID_REQ;
    break;

  case ERR_FILE_HANDLE_INVALID:
    OfsError(OFS_FILE_OBJECT_OPEN_INVALID_HANDLE);
    status = ERR_OFS_INVALID_REQ;
    break;

  case ERR_FILE_PARAMETER:
    OfsError(OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER);
    status = ERR_OFS_INVALID_REQ;
    break;

  case ERR_FILE_NO_WRITE_TO_FLASH:
    OfsError(OFS_FILE_OBJECT_OPEN_FLASH_WRITE);
    status = ERR_OFS_INVALID_REQ;
    break;

  case ERR_FILE_NO_MEMORY:
    OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
    status = ERR_OFS_NO_INTERNAL_RESOURCE;
    break;

  case OK:
    status = OK;
    break;

  case ERROR:
  default:
    OfsError(OFS_FILE_OBJECT_OPEN_ERROR);
    status = ERR_OFS_UNSPECIFIED;
    break;
  }

  return (status);
}



