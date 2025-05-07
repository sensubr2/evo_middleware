
#ifdef CDI

#include "LinuxSocketGrpObject.h"



void CreateLinuxSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj)
{

    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)APIPseudoMalloc(sizeof(LINUX_SOCK_GROUP_OBJ));

    FD_ZERO(&linux_group_obj->read_fd_set);
    FD_ZERO(&linux_group_obj->write_fd_set);
    FD_ZERO(&linux_group_obj->exception_fd_set);

    linux_group_obj->max_socket_fd         =   0;
    linux_group_obj->IsAnySocketReadyForIO =   LinuxIsAnySocketReadyForIO;

    *socket_group_obj    =   (SOCKET_GROUP_OBJECT *)linux_group_obj; 


}

void SetLinuxSocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type)
{
    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)sock_group_obj;   

    if(fd_type == WRITE_FD)
        FD_SET(socket_obj->socket_number, &linux_group_obj->write_fd_set);
    else if(fd_type == READ_FD)    
        FD_SET(socket_obj->socket_number, &linux_group_obj->read_fd_set);
    else
    {}    

    LinuxGetMaxSocketFd(sock_group_obj,socket_obj);
}

BOOLEAN IsLinuxSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{

    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)sock_group_obj;        
    return (BOOLEAN)(FD_ISSET(socket_obj->socket_number, &linux_group_obj->read_fd_set)); 
}

BOOLEAN IsLinuxSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)sock_group_obj;       
    return (BOOLEAN)(FD_ISSET(socket_obj->socket_number, &linux_group_obj->write_fd_set));     
}

void LinuxGetMaxSocketFd(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)sock_group_obj;     

    if (socket_obj->socket_number >= linux_group_obj->max_socket_fd)
    {
        linux_group_obj->max_socket_fd = socket_obj->socket_number + 1;
    }   
}

BOOLEAN LinuxIsAnySocketReadyForIO(SOCKET_GROUP_OBJECT* sock_group_obj)
{
    int result = 0;
    struct timeval f_select_timeout = {0, 0}; /* secs, usecs */
    BOOLEAN status = TRUE;                    /* return TRUE if max_fd <= 0 */

    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)sock_group_obj;



    if(linux_group_obj->max_socket_fd > 0)
    {
        result = select(linux_group_obj->max_socket_fd,
                &linux_group_obj->read_fd_set,
                &linux_group_obj->write_fd_set,                    
                NULL,
                &f_select_timeout);

        if(result <= 0)
            status =  FALSE;
    }

    return status;

}


void DestroyLinuxSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj)
{
    LINUX_SOCK_GROUP_OBJ *linux_group_obj = (LINUX_SOCK_GROUP_OBJ *)socket_group_obj;


    if(linux_group_obj != NULL)
        APIPseudoFree(linux_group_obj);    
}

#else

#include "type.h"

#endif

