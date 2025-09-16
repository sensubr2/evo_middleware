/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdarg.h>    /* for va_arg(), va_start() */
#include <string.h>    /* for strncpy(), memset() */
#include <sys/types.h> /* for open() */
#include <sys/stat.h>  /* for open() */
#include <fcntl.h>     /* for open() */

#if !defined(EXCLUDE_WELL_KNOWN_LINT)
#include <stdio.h>     /* for printf() */
#endif

#if (!defined SPINTO_PROBLEMS && !defined SYSTEM_TYPE_MHA)
#include <stropts.h> /* for ioctl() */
#else
#include <sys/ioctl.h> /* for ioctl() */
#endif

/* the ADD_XDEBUG_TRACES flag enables XDEBUG TRACES on each ioctl.
   It is used when a synchronization between the rest of the output,
   which uses XDEBUG, is needed */
/* #define ADD_XDEBUG_TRACES */


/* project include files */
#include "ms_port.h"
#include "ioctl_debug.h"
#include "ms_es_filter_proxy.h"
#include "ms_clocksync_proxy.h"
#ifdef ADD_XDEBUG_TRACES
#include "ms_xdebug.h" /* only use when ADD_XDEBUG_TRACES is enabled */
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define MAX_HANDLE_ENTRIES 50
#define MAX_FILE_NAME 40

typedef struct MS_HandleEntryTag
{
    int in_use;
    int fd;
    char name[MAX_FILE_NAME + 1];
} MS_HandleEntry;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
#ifdef ADD_XDEBUG_TRACES
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_IOCTL_DEBUG_FILE_ID, "IOCTL_DEBUG");
#endif


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MS_HandleEntry MS_HandleArray[MAX_HANDLE_ENTRIES];
static int Once = 1;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void InitHandles(void);

static void AddHandle(int fd, const char *name);

static void RemoveHandle(int fd);

#ifdef ADD_XDEBUG_TRACES
static const char *GetPathName(int fd);
#endif /* ADD_XDEBUG_TRACES */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void InitHandles(void)
{
    memset(MS_HandleArray, 0, sizeof(MS_HandleArray));
    return;
}

static void AddHandle(int fd, const char *name)
{
    int i = 0;
    for (i=0; i< MAX_HANDLE_ENTRIES; i++)
    {
	if (!MS_HandleArray[i].in_use)
	{
	    MS_HandleArray[i].in_use = 1;
	    MS_HandleArray[i].fd = fd;
	    strncpy(MS_HandleArray[i].name, name, MAX_FILE_NAME);
	    return;
	}
    }
    MS_PRINT(("ioctl debug name db full\n"));
    return;
}

static void RemoveHandle(int fd)
{
    int i=0;
    for (i=0; i< MAX_HANDLE_ENTRIES; i++)
    {
	if (MS_HandleArray[i].in_use && (MS_HandleArray[i].fd==fd))
	{
	    MS_HandleArray[i].in_use = 0;
	    return;
	}
    }
    return;
}

#ifdef ADD_XDEBUG_TRACES
static const char * GetPathName(int fd)
{
    int i=0;
    for (i=0; i< MAX_HANDLE_ENTRIES; i++)
    {
	if (MS_HandleArray[i].in_use && (MS_HandleArray[i].fd==fd))
	{
	    return MS_HandleArray[i].name;
	}
    }
    return "???????";
}
#endif /* ADD_XDEBUG_TRACES */


int MS_PrintOpen(const char *pathname,
		 int flags,
		 char *file_name,
		 unsigned int line_number,
		 ...)
{
    int fd;
    va_list mode;

    if (Once)
    {
	InitHandles();
	Once = 0;
    }

    MS_PRINT(("********* Performing open(pathname=%s, flags = %d) at:\n\tsrc = %s\n\tline = %d\n",
	   pathname, flags, file_name, line_number));
    /* if 'mode' exists it's after 'line_number' argument */
    va_start(mode, line_number);
    fd = open(pathname, flags, mode);
    if (fd != -1)
    {
	AddHandle(fd, pathname);
    }
    va_end(mode);


    MS_PRINT(("********* open(pathname=%s, flags = %d) at:\n\tsrc = %s\n\tline = %d  --> retval=%d\n",
	   pathname, flags, file_name, line_number, fd));

    return fd;
}

int MS_PrintClose(int fd,
		  char *file_name,
		  unsigned int line_number)
{
    int retval;
    MS_PRINT(("********* Performing close(fd = %d, path=%s) at:\n\tsrc = %s\n\tline = %d\n",
	   fd, GetPathName(fd), file_name, line_number));

    RemoveHandle(fd);
    retval = close(fd);

    MS_PRINT(("********* close(fd = %d, path=%s) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	   fd, GetPathName(fd), file_name, line_number, retval));
    return retval;
}

int MS_PrintIoctl(int fd,
		  char *file_name,
		  unsigned int line_number,
		  char *ioctl_name,
		  long unsigned int request,
		  ...)
{
#ifdef ADD_XDEBUG_TRACES
   XDEBUG_DEFINE_FUNC_INFO("MS_PrintIoctl");
#endif
    int retval;
    va_list args;
    void *params;

    va_start(args, request);
    params = va_arg(args, void*);

    MS_PRINT(("********* Performing ioctl(fd = %d, path=%s, cmd = %s) at:\n\tsrc = %s\n\tline = %d\n",
	   fd, GetPathName(fd), ioctl_name, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** Performing MS_ioctl(%s) at:\n\tsrc = %s\n\tline = %d\n",
		    ioctl_name, file_name, line_number);
#endif

    retval = ioctl(fd, request, params);
    MS_PRINT(("********* ioctl(fd = %d, path=%s, cmd = %s) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	   fd, GetPathName(fd), ioctl_name, file_name, line_number, retval));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_4("*IOCTL*** MS_ioctl(%s) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	   ioctl_name, file_name, line_number, retval);
#endif

    return retval;
}

int MS_PrintCDIProxyOpen(const char *pathname,
			 int flags,
			 char *file_name,
			 unsigned int line_number)
{
    int fd;

    if (Once)
    {
	InitHandles();
	Once = 0;
    }

    MS_PRINT(("********* Performing MS_CDI_PROXY_Open(pathname=%s, flags = %d)"
	     " at:\n\tsrc = %s\n\tline = %d\n",
	   pathname, flags, file_name, line_number));
    fd = MS_CDI_PROXY_Open(pathname, flags);
    if (fd != -1)
    {
	AddHandle(fd, pathname);
    }
    MS_PRINT(("********* MS_CDI_PROXY_Open(pathname=%s, flags = %d)"
	     " at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	     pathname, flags, file_name, line_number, fd));

    return fd;
}

int MS_PrintCDIProxyClose(int fd,
		       char *file_name,
		       unsigned int line_number)
{
    int retval;

    MS_PRINT(("********* Performing MS_CDI_PROXY_Close(fd = %d, path=%s) at:\n\tsrc = %s\n\tline = %d\n",
	   fd, GetPathName(fd), file_name, line_number));

    RemoveHandle(fd);
    retval = MS_CDI_PROXY_Close(fd);
    MS_PRINT(("********* MS_CDI_PROXY_Close(fd = %d, path=%s) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	   fd, GetPathName(fd), file_name, line_number, retval));

    return retval;
}

int MS_PrintCDIProxyIoctlWait(XCONNECTION connection_handle,
			      int fd,
			      char *file_name,
			      unsigned int line_number,
			      char *ioctl_name,
			      int request,
			      ...)
{
#ifdef ADD_XDEBUG_TRACES
    XDEBUG_DEFINE_FUNC_INFO("MS_PrintCDIProxyIoctlWait");
#endif

    int retval;
    va_list args;
    void *params;

    va_start(args, request);
    params = va_arg(args, void*);

    MS_PRINT(("********* Performing MS_CDI_PROXY_IoctlWait(fd = %d, path=%s, cmd = %s)"
	   " at:\n\tsrc = %s\n\tline = %d\n",
	   fd, GetPathName(fd), ioctl_name, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** Performing MS_CDI_PROXY_IoctlWait(%s) at:\n\tsrc = %s\n\tline = %d\n",
		    ioctl_name, file_name, line_number);
#endif
    retval = MS_CDI_PROXY_IoctlWait(connection_handle,
				    fd,
				    request,
				    params);

    MS_PRINT(("********* MS_CDI_PROXY_IoctlWait(fd = %d, path=%s, cmd = %s)"
	   " at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
	   fd, GetPathName(fd), ioctl_name, file_name, line_number, retval));
#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_4("*IOCTL*** MS_CDI_PROXY_IoctlWait(%s) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
		    ioctl_name, file_name, line_number, retval);
#endif
    return retval;
}



int PrintES_FILTER_PROXY_StartVideo(XCONNECTION connection,
		  char *file_name,
		  unsigned int line_number)
{
    int retval;
#ifdef ADD_XDEBUG_TRACES
   XDEBUG_DEFINE_FUNC_INFO("MS_PrintES_FILTER_PROXY_StartVideo");
#endif

    MS_PRINT(("********* Performing MS_ES_FILTER_PROXY_StartVideo(xconnection = %lu)"
              " (calling ioctl DEMUX_START) at:\n\tsrc = %s\n\tline = %d\n",
              connection, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_2("*IOCTL*** Performing MS_ES_FILTER_PROXY_StartVideo(DEMUX_START) at:\n\tsrc = %s\n\tline = %d\n",
		     file_name, line_number);
#endif


    retval = ES_FILTER_PROXY_StartVideo(connection);

    MS_PRINT(("********* MS_ES_FILTER_PROXY_StartVideo (xconnection = %lu) "
              "(calling ioctl DEMUX_START) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
              connection, file_name, line_number, retval));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** MS_ES_FILTER_PROXY_StartVideo(DEMUX_START) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
		    file_name, line_number, retval);
#endif

    return retval;
}



int PrintES_FILTER_PROXY_StopVideo(XCONNECTION connection,
		  char *file_name,
		  unsigned int line_number)
{
    int retval;

#ifdef ADD_XDEBUG_TRACES
   XDEBUG_DEFINE_FUNC_INFO("MS_PrintES_FILTER_PROXY_StopVideo");
#endif

    MS_PRINT(("********* Performing MS_ES_FILTER_PROXY_StopVideo(xconnection = %lu)"
              " (calling ioctl DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d\n",
              connection, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_2("*IOCTL*** Performing MS_ES_FILTER_PROXY_StopVideo(DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d\n",
		     file_name, line_number);
#endif


    retval = ES_FILTER_PROXY_StopVideo(connection);

    MS_PRINT(("********* MS_ES_FILTER_PROXY_StopVideo (xconnection = %lu) "
              "(calling ioctl DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
              connection, file_name, line_number, retval));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** MS_ES_FILTER_PROXY_StopVideo(DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
		    file_name, line_number, retval);
#endif

    return retval;
}


int PrintES_FILTER_PROXY_StartAudio(XCONNECTION connection,
		  char *file_name,
		  unsigned int line_number)
{
    int retval;
#ifdef ADD_XDEBUG_TRACES
   XDEBUG_DEFINE_FUNC_INFO("MS_PrintES_FILTER_PROXY_StartAudio");
#endif

   MS_PRINT(("********* Performing MS_ES_FILTER_PROXY_StartAudio(xconnection = %lu)"
             " (calling ioctl DEMUX_START) at:\n\tsrc = %s\n\tline = %d\n",
             connection, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_2("*IOCTL*** Performing MS_ES_FILTER_PROXY_StartAudio(DEMUX_START) at:\n\tsrc = %s\n\tline = %d\n",
		     file_name, line_number);
#endif


    retval = ES_FILTER_PROXY_StartAudio(connection);

    MS_PRINT(("********* MS_ES_FILTER_PROXY_StartAudio (xconnection = %lu) "
              "(calling ioctl DEMUX_START) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
              connection, file_name, line_number, retval));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** MS_ES_FILTER_PROXY_StartAudio(DEMUX_START) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
		    file_name, line_number, retval);
#endif


    return retval;
}


int PrintES_FILTER_PROXY_StopAudio(XCONNECTION connection,
		  char *file_name,
		  unsigned int line_number)
{
    int retval;
#ifdef ADD_XDEBUG_TRACES
   XDEBUG_DEFINE_FUNC_INFO("MS_PrintES_FILTER_PROXY_StopAudio");
#endif

   MS_PRINT(("********* Performing MS_ES_FILTER_PROXY_StopAudio(xconnection = %lu)"
             " (calling ioctl DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d\n",
             connection, file_name, line_number));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_2("*IOCTL*** Performing MS_ES_FILTER_PROXY_StopAudio(DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d\n",
		     file_name, line_number);
#endif


    retval = ES_FILTER_PROXY_StopAudio(connection);

    MS_PRINT(("********* MS_ES_FILTER_PROXY_StopAudio (xconnection = %lu) "
              "(calling ioctl DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
              connection, file_name, line_number, retval));

#ifdef ADD_XDEBUG_TRACES
    XDEBUG_TRACE1_3("*IOCTL*** MS_ES_FILTER_PROXY_StopAudio(DEMUX_STOP) at:\n\tsrc = %s\n\tline = %d --> retval=%d\n",
		    file_name, line_number, retval);
#endif


    return retval;
}