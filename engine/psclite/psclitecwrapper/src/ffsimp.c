/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  ffsimp.c
*  Author              :  ibriskma
*  Originated          :  2005/12/07 11:59:50 GMT
*
******************************************************************************/

/*#include <fcntl.h>
#include <sys/stat.h>*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "xtvtypes.h"
#include "tv_core.h"
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "fm.h" /* File manager */


STATUS APIFMOpen (const UBYTE *file_name, const UBYTE *file_open_mode,
            ULONG *file_size, FM_FILE *file_handle, UBYTE **p_p_obj_data)
{
#if 0
  unsigned char buffer[50000];
  int f_h;
  struct stat s;
  int res;

  memset(buffer,0xFF,*file_size);

  res = stat(file_name, &s);
  f_h = open(file_name, _O_CREAT|_O_BINARY|_O_RDWR , _S_IREAD|_S_IWRITE);
  if (f_h == -1)
    return NOT_OK;
  file_handle->handle_no = (unsigned char)f_h;

  if (res == -1)
    write(f_h, buffer, *file_size);
#endif
  return OK;

}

STATUS APIFMClose (FM_FILE *file_handle)
{
#if 0
  if (!close(file_handle->handle_no))
    return OK;

  return NOT_OK;
#endif
    return OK;
}


STATUS APIFMRead (void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
#if 0
  *length = read(file_handle->handle_no,buffer, size);
  if (*length == -1)
    return NOT_OK;
#endif
  return OK;
}

STATUS APIFMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
#if 0
  *length = write(file_handle->handle_no, buffer, size);
  if (*length == -1)
    return NOT_OK;
#endif
  return OK;
}


STATUS APIFMRemove (const UBYTE *file_name)
{
#if 0
  unlink(file_name);
#endif
  return OK;
}


STATUS APIFMSeek (FM_FILE *file_handle, LONG offset, FM_SEEK_ORIGIN origin)
{
#if 0
  lseek(file_handle->handle_no, offset, (int)origin);
#endif
  return OK;
}


STATUS APIFMInitRomFiles (const FAT *ROMFiles)
{
  return OK;
}
