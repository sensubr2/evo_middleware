#include <string.h>
#if !defined(CDI) || defined(CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE)
#include "coresock.h"
#include "SocketClass.h"
#include "TreckSocketGrpObject.h"

void CreateTreckSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj)
{

    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)APIPseudoMalloc(sizeof(TRECK_SOCK_GROUP_OBJ));

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
               "CreateTreckSocketGroupObject",
               "socket_group_obj = [%p]  treck_group_obj = [%p]",
               socket_group_obj,treck_group_obj));


    FD_ZERO(&treck_group_obj->read_fd_set);
    FD_ZERO(&treck_group_obj->write_fd_set);
    FD_ZERO(&treck_group_obj->exception_fd_set);

    treck_group_obj->max_socket_fd         =   0;               
    treck_group_obj->IsAnySocketReadyForIO =   TreckIsAnySocketReadyForIO;

    *socket_group_obj    =   (SOCKET_GROUP_OBJECT *)treck_group_obj; 
}

BOOLEAN TreckIsAnySocketReadyForIO(SOCKET_GROUP_OBJECT* sock_group_obj)
{
    int result = 0;
    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)sock_group_obj;
    struct timeval f_select_timeout = {0, 0}; /* secs, usecs */
    BOOLEAN status = TRUE;                    /* return TRUE if max_fd <= 0 */

    if(treck_group_obj->max_socket_fd > 0)
    {
        result = select(treck_group_obj->max_socket_fd,
                &treck_group_obj->read_fd_set,
                &treck_group_obj->write_fd_set,                    
                NULL,
                &f_select_timeout);

        if(result <= 0)
            status =  FALSE;
    }

    return status;

}


void DestroyTreckSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj)
{
    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)socket_group_obj;    

    if(treck_group_obj != NULL)
        APIPseudoFree(treck_group_obj);    
}
#endif

