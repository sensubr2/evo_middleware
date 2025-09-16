/*****************************************************************************\
  Copyright (C) 2007 : NDS Ltd.

  P R O P R I E T A R Y C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG FS Wrapper

  \*****************************************************************************/

#ifndef _XDBG_FS_H_
#define _XDBG_FS_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

	/* Universal file wrapper */
	typedef void * XDBG_FS_HANDLE;
#define XDBG_FS_INVALID_HANDLE ((XDBG_FS_HANDLE) -1)

	typedef enum _XDBG_FS_SEEK_MODE {
		XDBG_FS_SEEK_MODE_SET,
		XDBG_FS_SEEK_MODE_CUR,
		XDBG_FS_SEEK_MODE_END
	} XDBG_FS_SEEK_MODE;

	typedef XULONG XDBG_FS_OPEN_MODE;
#define XDBG_FS_OPEN_MODE_RDWR 0x00000001uL
#define XDBG_FS_OPEN_MODE_READ 0x00000002uL
#define XDBG_FS_OPEN_MODE_WRITE 0x00000004uL
#define XDBG_FS_OPEN_MODE_APPEND 0x00000008uL
#define XDBG_FS_OPEN_MODE_TRUNCATE 0x00000010uL
#define XDBG_FS_OPEN_MODE_CREATE 0x00000020uL



	/*===========================================================================*/
	XSTATUS XDBG_FS_Open(char * filename, XDBG_FS_OPEN_MODE mode, XDBG_FS_HANDLE * handle);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_Close(XDBG_FS_HANDLE handle);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_Delete(char * filename);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_CheckExist(char * filename, XBOOL * exists);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_GetTotalSpace(const char * path, XI64 * disk_size);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_GetFileSize(char * filename, XI64 * file_size);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_Write(XDBG_FS_HANDLE handle, char * p, int bytes, int * bytes_written);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_Read(XDBG_FS_HANDLE handle, char * p, int bytes, int * bytes_read);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS XDBG_FS_Flush(XDBG_FS_HANDLE handle);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/

	/*===========================================================================*/
	XSTATUS XDBG_FS_Seek(XDBG_FS_HANDLE handle, XI64 * offset, XDBG_FS_SEEK_MODE mode, XI64 * new_offset);
	/*!<
	  \Description: Does what the name implies
	  \Parameters:
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/
#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* _XDBG_FS_H_ */

