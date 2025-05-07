#ifndef SOCKET_MOCK_H
#define SOCKET_MOCK_H
#if defined(__cplusplus)
extern "C"
{
#endif
#include "SocketClass.h"
#define  MAX_HEDER_CNT  7
#define  MAX_HDR_LEN       256
#define MAX_SOCKETS 32
#define SOCKET_BASE 100
#define STATUS_LINE_LENGTH 256
#define SOCKET_BUFFER_BLOCK_SIZE 2048



typedef struct __Http_Response__
{
	int socket_num;
	BOOLEAN available;
	long recv_buffer_index;
	long rem_recv_buffer_len;
	int resp_len;
	long content_length;
	MEMORY_OBJECT recv_mem;
	MEMORY_OBJECT send_mem;
	ADDR_OBJECT peer_addr;
	//char *send_buffer;
	//char *recv_buffer;
	//long send_buffer_len;
	//long recv_buffer_length;
}HTTP_RESPONSE;

void InitFakeSocketMember();
BOOLEAN GetSocketSession(int *index);
SOCKET_STATUS CreateSocketFake(SOCKET_OBJECT* socket_object);
int DestroySocketFake(SOCKET_OBJECT* socket_object);
int RecvFakeSocket(int sock_num, char* buf, int size, int flag);
SOCKET_STATUS RecvDataFake(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *rx_bytes);
char* AddHeaderEndCrLf(int socket_num);
SOCKET_STATUS SendDataFake(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *send_bytes);
void AddPayLoad(HTTP_RESPONSE *http_resp);
int DestroyResponse(int sock_num);
char * AddStandardHeader();
SOCKET_STATUS ConnectSocketFake(SOCKET_OBJECT* socket_object);
SOCKET_STATUS PrintSocketDetailsFake(SOCKET_OBJECT* socket_object);
SOCKET_STATUS GetLastSocketErrorFake(SOCKET_OBJECT* socket_object);
BOOLEAN IsFakeSocketConnectionInProgress(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS MakeFakeSocketNonBlocking(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS MakeFakeSocketReusable(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetFakeSocketSendBufferSize(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetFakeSocketRecvBufferSize(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetFakeSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetFakeSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetFakeSocketLingerOption(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS GetFakePeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr);
BOOLEAN IsBothFakeAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);
BOOLEAN IsFakeSocketClosedByPeer(SOCKET_OBJECT* socket_obj);
SOCKET_CONNECTION_STATUS GetFAkeSocketConnectionStatus(SOCKET_OBJECT *socket_obj);
SOCKET_ERROR_VALUE GetFakeSocketError(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS InitFakeSocket(SOCKET_OBJECT *socket_obj);
void setSocketClosedByPeer(BOOLEAN value);
void AddRecvSessionBuffer(const char *buffer, int buffer_len, int socket_num);
int getRecentlyAllocatedMemorySize();

#if defined(__cplusplus)
}
#endif

#endif