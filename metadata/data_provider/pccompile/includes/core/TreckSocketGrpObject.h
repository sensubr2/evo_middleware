
#ifndef _TRECK_SOCKET_GROUP_OBJ_H_
#define _TRECK_SOCKET_GROUP_OBJ_H_

#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"
#include "coredbg.h"


typedef struct Treck_Sock_g_obj
{
    FP_IS_ANY_SOCKET_READY_FOR_IO   IsAnySocketReadyForIO;

    fd_set                    read_fd_set;
    fd_set                    write_fd_set;
    fd_set                    exception_fd_set;
    ULONG                           max_socket_fd;
}TRECK_SOCK_GROUP_OBJ;

void CreateTreckSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj);
void DestroyTreckSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj);


void TreckSetInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj,FD_TYPE fd_type);
void TreckGetMaxSockFd(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN TreckIsAnySocketReadyForIO(SOCKET_GROUP_OBJECT* sock_group_obj);
BOOLEAN TreckIsSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN TreckIsSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);

#endif


