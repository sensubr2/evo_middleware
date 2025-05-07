#include "SocketClass.h"
typedef enum dhcp_status {
    DHCP_FAILED,
    DHCP_SUCCESS
}DHCP_STATUS;


extern SOCKET_STATUS InitWinSocket(SOCKET_OBJECT *socket_obj);

SOCKET_STATUS InitV4Socket(SOCKET_OBJECT *socket_obj){
	return InitWinSocket(socket_obj);
}

SOCKET_STATUS InitSecureSocket(SOCKET_OBJECT *socket_obj)
{
	return InitWinSocket(socket_obj);
}
SOCKET_STATUS InitV6Socket(SOCKET_OBJECT *socket_obj){return InitWinSocket(socket_obj);}
SOCKET_STATUS InitTreckSocket(SOCKET_OBJECT *socket_obj){return InitWinSocket(socket_obj);}

STATUS ValidateAddressPortForIPV4 (ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
{
	return 0;
}

int GetPeerNameIPV4(int socket_number, ADDR_OBJECT *peer_addr)
{
	return -1;
}

void CreateLinuxSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj)
{
    SOCKET_GROUP_OBJECT *linux_group_obj = (SOCKET_GROUP_OBJECT *)malloc(sizeof(SOCKET_GROUP_OBJECT));
    *socket_group_obj    =   (SOCKET_GROUP_OBJECT *)linux_group_obj; 
}

void DestroyLinuxSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj)
{
      if(socket_group_obj != NULL)
        free(socket_group_obj);    
}

//BOOLEAN IsIpAvailable(void)
//{
//    return TRUE;
//}
 BOOLEAN IsSocketConnected(SOCKET_OBJECT* socket_obj)
{
	return FALSE;
 }

 UBYTE SecGetMaxSocketSessions(void)
{
    /* return (CFG_NSS_Max_Sockets); */
    /* As the NSS layer no longer defines this variable we now return 1 directly. 
       this value was always 1 previously to change this the NSS layer will need to supply this value.*/

return 1;

}

 
 void CreateTreckSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj)
 {

 }
 
 void DestroyTreckSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj)
 {

 }