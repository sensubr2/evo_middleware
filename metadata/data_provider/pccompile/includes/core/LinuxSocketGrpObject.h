
#ifndef _LINUX_SOCKET_GROUP_OBJ_H_
#define _LINUX_SOCKET_GROUP_OBJ_H_

#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>


/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"
#include "SocketClass.h"

/* Intermodule includes */
#include "coretask.h"

/* Intermodule includes */
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */

typedef struct Linux_Sock_g_obj
{
    FP_IS_ANY_SOCKET_READY_FOR_IO   IsAnySocketReadyForIO;

    fd_set      read_fd_set;
    fd_set      write_fd_set;
    fd_set      exception_fd_set;
    LONG        max_socket_fd;
}LINUX_SOCK_GROUP_OBJ;

void SetLinuxSocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj,FD_TYPE fd_type);
void LinuxGetMaxSocketFd(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
void CreateLinuxSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj);
void DestroyLinuxSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj);
BOOLEAN LinuxIsAnySocketReadyForIO(SOCKET_GROUP_OBJECT* sock_group_obj);
BOOLEAN IsLinuxSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN IsLinuxSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);

#endif

