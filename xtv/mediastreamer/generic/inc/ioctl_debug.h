/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Ioctl debug header file

  ===========================================================================
  VSS file:    $Workfile:  $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef IOCTL_DEBUG_H
#define IOCTL_DEBUG_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_cdi_proxy.h"

#ifdef ENABLE_SECINDARY_SCRAMBLING
#include "cdi_sim.h"
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

int MS_PrintOpen(const char *pathname,
		 int flags, 
		 char *file_name,
		 unsigned int line_number,
		 ...);

int MS_PrintClose(int fd,
		  char *file_name,
		  unsigned int line_number);

int MS_PrintIoctl(int fd, 
		  char *file_name,
		  unsigned int line_number,
		  char *ioctl_name,
		  long unsigned int request,
		  ...);  

int MS_PrintCDIProxyOpen(const char 	*pathname,
			 int 		 flags,
			 char 		*file_name,
			 unsigned int 	 line_number);

int MS_PrintCDIProxyClose(int fd,
		       char *file_name,
		       unsigned int line_number);

int MS_PrintCDIProxyIoctlWait(XCONNECTION        connection_handle,
			      int 		 fd,
			      char 		*file_name,
			      unsigned int 	 line_number,
			      char 		*ioctl_name, 
			      int 		 request,
			      ...);


int PrintES_FILTER_PROXY_StartVideo(XCONNECTION connection,
				       char *file_name,
				       unsigned int line_number);

int PrintES_FILTER_PROXY_StopVideo(XCONNECTION connection,
				      char *file_name,
				      unsigned int line_number);

int PrintES_FILTER_PROXY_StartAudio(XCONNECTION connection,
				       char *file_name,
				       unsigned int line_number);

int PrintES_FILTER_PROXY_StopAudio(XCONNECTION connection,
				      char *file_name,
				      unsigned int line_number);



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef MS_IOCTL_DEBUG
#define MS_open(pathname, flags, ...)         	   MS_PrintOpen(pathname, flags, __FILE__, __LINE__, ##__VA_ARGS__)
#define MS_close(fd) 		              	   MS_PrintClose(fd, __FILE__, __LINE__)
#define MS_ioctl(fd, req, ...)                	   MS_PrintIoctl(fd, __FILE__, __LINE__, #req, req, ##__VA_ARGS__)
#define MS_CDI_PROXY_open(pathname, flags)         MS_PrintCDIProxyOpen(pathname, flags, __FILE__, __LINE__)
#define MS_CDI_PROXY_close(fd) 	              	   MS_PrintCDIProxyClose(fd, __FILE__, __LINE__)
#define MS_CDI_PROXY_ioctl_wait(conn_hndl,fd, req, ...)  MS_PrintCDIProxyIoctlWait(conn_hndl,fd, __FILE__, __LINE__, #req, req, ##__VA_ARGS__)

#elif defined(ENABLE_DRM_SUPPORT_SIM)
#define MS_open         CDI_SIM_open
#define MS_close        CDI_SIM_close
#define MS_ioctl        CDI_SIM_ioctl
#define MS_sync         CDI_SIM_sync
#define MS_mmap         CDI_SIM_mmap
#define MS_munmap       CDI_SIM_munmap
#define MS_CDI_PROXY_open   MS_CDI_PROXY_Open
#define MS_CDI_PROXY_close  MS_CDI_PROXY_Close
#define MS_CDI_PROXY_ioctl_wait MS_CDI_PROXY_IoctlWait

#elif defined(PC_COMPILATION)
#define MS_open         MS_PC_open
#define MS_close        close
#define MS_ioctl        MS_PC_ioctl
#define MS_sync         sync
#define MS_mmap         mmap
#define MS_munmap       munmap
#define MS_CDI_PROXY_open     MS_CDI_PROXY_Open
#define MS_CDI_PROXY_close    MS_CDI_PROXY_Close
#define MS_CDI_PROXY_ioctl_wait MS_CDI_PROXY_IoctlWait

#else
#define MS_open 		open
#define MS_close 		close
#define MS_ioctl 		ioctl
#define MS_sync         sync
#define MS_mmap         mmap
#define MS_munmap       munmap
#define MS_CDI_PROXY_open 	MS_CDI_PROXY_Open
#define MS_CDI_PROXY_close 	MS_CDI_PROXY_Close
#define MS_CDI_PROXY_ioctl_wait MS_CDI_PROXY_IoctlWait
#endif


#endif /* IOCTL_DEBUG_H */
