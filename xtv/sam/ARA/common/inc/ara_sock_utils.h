
typedef struct _sock_descriptor{
	XLONG 	threadId;
	XLONG	sockFd;
	XCHAR 	Ip[16];
	XCHAR 	Unused[16];
} sock_descriptor;


PUBFUNC XLONG SendData(XLONG sockfd, void *ptr, XLONG req_len,XLONG *bytes_send);
PUBFUNC XLONG ReceiveData(XLONG sockfd, XCHAR *ptr, XLONG req_len, XLONG * bytes_recv);
PUBFUNC void PrintThroughput(void);
PUBFUNC XLONG SockFdDbInit(void);
/*XLONG StoreSfdById(XLONG sfd, XLONG thread_id);*/
PUBFUNC XLONG GetSockFdByThreadId(XLONG thread_id);
PUBFUNC XLONG GetFdByThread(XLONG thread_id);
PUBFUNC XLONG GetFdByThreadNPath(XLONG thread_id, XSTRING Ip);
PUBFUNC XLONG GetSockFdByPath(XSTRING Path,XLONG thread_id,XLONG *sockfd );
PUBFUNC XLONG RemoveFdByThread(XLONG thread_id);
PUBFUNC XLONG ReadIpNPortFromPath(XSTRING Path,XSTRING Ip, XULONG * Port);
PUBFUNC XLONG StoreSfdById(XLONG sfd, XLONG thread_id, XSTRING Ip);
PUBFUNC XLONG AracSockInit(XCHAR *ip_addr, XLONG port,XLONG *sockfd );

