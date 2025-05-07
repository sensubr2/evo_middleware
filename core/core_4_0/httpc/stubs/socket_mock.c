#include <string.h>
#include <stdio.h>
#include <malloc.h>

#include "socket_mock.h"
#include "SocketClass.h"
#include "mem_obj.h"


 //"HTTP/1.1 200 OK\r\n",

 char g_HTTP_Resp_hdr[MAX_HEDER_CNT][MAX_HDR_LEN] =
 {
 "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n",
 "Server: Apache/2.2.11 (Win32)\r\n",
 "Content-Length: 255\r\n",
 "Keep-Alive: timeout=5, max=100\r\n",
 "Connection: Keep-Alive\r\n",
 "\r\n",
 0
 };


HTTP_RESPONSE http_resp_list[MAX_SOCKETS];


/*
char * InitResponse()
{
     http_resp_list = (HTTP_RESPONSE *) malloc (sizeof(HTTP_RESPONSE));
}
*/

void FreeAllSessionBuffer(void)
{
	int index;
	STATUS status;
	for (index = 0; index < MAX_SOCKETS ; index++)
	{
		status = ReleaseMemory(&(http_resp_list[index].recv_mem));
		status = ReleaseMemory(&(http_resp_list[index].send_mem));
	}
}

void InitFakeSocketMember()
{
    int index;
	FreeAllSessionBuffer();
	memset(&http_resp_list, 0, sizeof(http_resp_list));
    for(index = 0; index < MAX_SOCKETS; index++)
    {
        http_resp_list[index].available = TRUE;
    }
}

//AddRecvSessionBuffer should
/*
1) if buffer is already availble, 
	a) realloc with current buff len + new length 
	b) copy from 
	c) buffer index
2) Allocate buffer for given length
	a) Copy
	
*/
void AddRecvSessionBuffer(const char *buffer, int buffer_len, int socket_num)
{
	int index = socket_num - SOCKET_BASE;
	STATUS memory_status;
	HTTP_RESPONSE *fake_sock_sess = &http_resp_list[index];
	
	memory_status = AppendMemory(&(fake_sock_sess->recv_mem), buffer, buffer_len);	
    	
	http_resp_list[index].resp_len = fake_sock_sess->recv_mem.size;
	http_resp_list[index].rem_recv_buffer_len += buffer_len;
}

BOOLEAN GetSocketSession(int *index)
{
	BOOLEAN found = FALSE;
	for (*index = 0; *index < MAX_SOCKETS; (*index)++)
    {
             if(http_resp_list[*index].available == TRUE)
             {
                found = TRUE;
		        break;
             }
    }

	return found;
}

SOCKET_STATUS CreateSocketFake(SOCKET_OBJECT* socket_object)
{
    int index, sock = -1;

    if(GetSocketSession(&index) == TRUE)
    {
		sock = http_resp_list[index].socket_num = index + SOCKET_BASE;
		http_resp_list[index].available = FALSE;
    }

	socket_object->socket_number = sock;
    return OK;
}

int DestroySocketFake(SOCKET_OBJECT* socket_object)
{
	int index = socket_object->socket_number - SOCKET_BASE;
	STATUS status;

	if(NULL != http_resp_list[index].recv_mem.ptr)
		status = ReleaseMemory(&(http_resp_list[index].recv_mem));
	   
	if(NULL != http_resp_list[index].send_mem.ptr)
		status = ReleaseMemory(&(http_resp_list[index].send_mem));

	memset(&http_resp_list[index], 0, sizeof(http_resp_list[index]));
	http_resp_list[index].available = TRUE;
}


int RecvFakeSocket(int sock_num, char* buf, int size, int flag)
{
     int response_index = sock_num - SOCKET_BASE;
     int byte_to_read, len;
     HTTP_RESPONSE *socket_session = &http_resp_list[response_index];
	 MEMORY_OBJECT *mem_obj = &(socket_session->recv_mem);

     len = (socket_session->resp_len - socket_session->recv_buffer_index);

     byte_to_read = (len > size ? size : len);
     if ( MAX_SOCKETS > response_index )
     {
		 memcpy(buf, (char *)mem_obj->ptr + socket_session->recv_buffer_index, 
			  byte_to_read);
         socket_session->recv_buffer_index += byte_to_read;
     }
     return byte_to_read;
}

SOCKET_STATUS RecvDataFake(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *rx_bytes)
{
	SOCKET_STATUS status = OK;
    int flags = 0;      /*TBD*/

    if(NULL != mem_object->ptr &&  0 < mem_object->size
            && INVALID_SOCKET != socket_object->socket_number)
    {
        *rx_bytes = RecvFakeSocket(socket_object->socket_number,
                    (char *)mem_object->ptr,
                    mem_object->size,
                    flags);
    }
    if(0 > *rx_bytes)
    {
        status = NOT_OK;
    }

    return status;
}

int SendFakeSocket(int socket_number, char *src_ptr,LONG memory_size, int flag)
{
	int response_index = socket_number - SOCKET_BASE;
	HTTP_RESPONSE *facke_sock_sess = &http_resp_list[response_index];
	STATUS memory_status;
	
	memory_status = AppendMemory(&(facke_sock_sess->send_mem), src_ptr, memory_size);
	if(NOT_OK == memory_status)
		memory_size = -1;
	
	return memory_size;
}

SOCKET_STATUS SendDataFake(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *send_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;

    if(NULL != mem_object->ptr &&  0 < mem_object->size 
      && INVALID_SOCKET != socket_object->socket_number)
    {

        *send_bytes = SendFakeSocket(socket_object->socket_number,
                    (char *)mem_object->ptr,
                    mem_object->size,
                    flags);

    }
    if(0 > *send_bytes)
    {
        status = NOT_OK;
    }

    return status;
}

int DestroyResponse(int sock_num)
{
	STATUS status;

	status = ReleaseMemory(&(http_resp_list[sock_num - SOCKET_BASE].recv_mem));
	status = ReleaseMemory(&(http_resp_list[sock_num - SOCKET_BASE].send_mem));

	return status;
}

SOCKET_STATUS ConnectSocketFake(SOCKET_OBJECT* socket_object)
{
	int socket_index = socket_object->socket_number - SOCKET_BASE;
	
	memcpy(&(http_resp_list[socket_index].peer_addr), &(socket_object->address), sizeof (ADDR_OBJECT));
	
	return OK;
}


SOCKET_STATUS PrintSocketDetailsFake(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    return status;
}

SOCKET_STATUS GetLastSocketErrorFake(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;

	return status;
}

BOOLEAN IsFakeSocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS MakeFakeSocketNonBlocking(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS MakeFakeSocketReusable(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS SetFakeSocketSendBufferSize(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS SetFakeSocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS SetFakeSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS SetFakeSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS SetFakeSocketLingerOption(SOCKET_OBJECT *socket_obj)
{
	return OK;
}

SOCKET_STATUS GetFakePeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
	int socket_index = socket_obj->socket_number - SOCKET_BASE;
    
	memcpy(peer_addr, &(http_resp_list[socket_index].peer_addr), sizeof (ADDR_OBJECT));

	return OK;
}


BOOLEAN IsBothFakeAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
{
	return TRUE;
}

BOOLEAN Socket_Closed_By_Peer = TRUE;

void setSocketClosedByPeer(BOOLEAN value)
{
	Socket_Closed_By_Peer = value;
}

 BOOLEAN IsFakeSocketClosedByPeer(SOCKET_OBJECT* socket_obj)
{
	return Socket_Closed_By_Peer;
}

SOCKET_CONNECTION_STATUS GetFAkeSocketConnectionStatus(SOCKET_OBJECT *socket_obj)
{
	return CONNECTED;
}

SOCKET_ERROR_VALUE GetFakeSocketError(SOCKET_OBJECT *socket_obj)
{
	return INTERNAL_ERROR;
}



/******************************************************************************
 *
 *  Function Name : InitV4Socket
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS InitFakeSocket(SOCKET_OBJECT *socket_obj)
{   
	socket_obj->CreateSocket            =   CreateSocketFake;
    socket_obj->ConnectSocket           =   ConnectSocketFake;
    socket_obj->RecvData                =   RecvDataFake;
    socket_obj->SendData                =   SendDataFake;
    socket_obj->DestroySocket           =   DestroySocketFake;
    socket_obj->PrintSocketDetails      =   PrintSocketDetailsFake;
    socket_obj->GetLastSocketError      =   GetLastSocketErrorFake;
    socket_obj->IsSocketConnectionInProgress    =   IsFakeSocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeFakeSocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeFakeSocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetFakeSocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetFakeSocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetFakeSocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetFakeSocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetFakeSocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothFakeAddressesSame;
    socket_obj->GetPeerAddress                  =   GetFakePeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsFakeSocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetFakeSocketError;
//    socket_obj->GetSocketConnectionStatus       =   GetFakeSocketConnectionStatus;

    return  (socket_obj->CreateSocket(socket_obj));      
    
}

#if 0
void fake_main_test(void)
{
     int sock_FD;

     InitFakeSocket();
     sock_FD = Hack_WindowsSocket();
     printf("Sockt: %d\n", sock_FD);
     printf("\n\nResponse : %s\n\n", CreateResponse(sock_FD));
	 getch();
}
#endif


#if 0

void AddPayLoad(HTTP_RESPONSE *http_resp)
{
     memset((http_resp->recv_buffer + http_resp->recv_buffer_index), 
		 0xff, http_resp->rem_recv_buffer_len);
}


char* AddHeaderEndCrLf(int socket_num)
{
       int  response_index = socket_num - SOCKET_BASE;
	   char *dest_ptr = 
		   http_resp_list[response_index].recv_buffer + 
		   http_resp_list[response_index].recv_buffer_index;

       if (http_resp_list[response_index].rem_recv_buffer_len > 2)
       {
           memcpy (&dest_ptr, "\r\n", 2);
           http_resp_list[response_index].recv_buffer_index += 2;
           http_resp_list[response_index].rem_recv_buffer_len -= 2;
       }
}


char *AddStatusLine(int version_major, int version_minor, int status_code, 
	char *status_str, HTTP_RESPONSE *http_resp)
{
    char statusline[STATUS_LINE_LENGTH];
    int status_len;
    int response_index = http_resp->socket_num - SOCKET_BASE;
    sprintf(statusline, "HTTP/%d.%d %d %s\r\n", version_major, version_minor, status_code, status_str);

    status_len = strlen(statusline) - 1;
    if(http_resp[response_index].rem_recv_buffer_len 
		&& (status_len <= http_resp[response_index].rem_recv_buffer_len))
    {
        http_resp[response_index].rem_recv_buffer_len -= status_len;
        http_resp[response_index].resp_len += status_len;
        memcpy ((http_resp[response_index].recv_buffer), statusline, status_len);
        http_resp_list[response_index].recv_buffer_index += (status_len);
    }

    return (http_resp[response_index].recv_buffer);
}

char * AddHeader(char *hdr, int socket_num)
{
      int response_index = socket_num - SOCKET_BASE;
      int new_size;
      int hdr_len = strlen(hdr) - 1;
      char *temp_buf = http_resp_list[response_index].recv_buffer;

	  
      if (http_resp_list[response_index].rem_recv_buffer_len > hdr_len)
      {
	     http_resp_list[response_index].resp_len += hdr_len;
      }
      else
      {
            http_resp_list[response_index].resp_len += hdr_len;
			http_resp_list[response_index].recv_buffer_length += (SOCKET_BUFFER_BLOCK_SIZE);
            new_size = http_resp_list[response_index].recv_buffer_length;
            http_resp_list[response_index].recv_buffer = (char *) malloc (new_size);
            memcpy(http_resp_list[response_index].recv_buffer, temp_buf, 
				http_resp_list[response_index].recv_buffer_index);
            free(temp_buf);
      }

      printf("hdr_len: %d, index: %d\n", hdr_len, http_resp_list[response_index].recv_buffer_index);
      memcpy((http_resp_list[response_index].recv_buffer + http_resp_list[response_index].recv_buffer_index), 
	  	hdr, (hdr_len - 1));
      http_resp_list[response_index].recv_buffer_index += hdr_len;
      http_resp_list[response_index].rem_recv_buffer_len = 
                               http_resp_list[response_index].recv_buffer_length 
							   - http_resp_list[response_index].recv_buffer_index;


     return (http_resp_list[response_index].recv_buffer);
}

char *CreateResponse(int socket_num)
{

	int index = socket_num - SOCKET_BASE;
	BOOLEAN header_end = FALSE;
	int i = 0;
	
    http_resp_list[index].recv_buffer = (char *) malloc(SOCKET_BUFFER_BLOCK_SIZE);
    http_resp_list[index].rem_recv_buffer_len = SOCKET_BUFFER_BLOCK_SIZE;

    AddStatusLine(1, 1, 200, "OK\r\n", &http_resp_list[index]);

	while(TRUE)
	{
           AddHeader(g_HTTP_Resp_hdr[i], socket_num);
           if (!strcmp(g_HTTP_Resp_hdr[i++], "\r\n"))
               break;
	}

	AddPayLoad(&http_resp_list[index]);
	return (http_resp_list[index].recv_buffer);
}

#endif