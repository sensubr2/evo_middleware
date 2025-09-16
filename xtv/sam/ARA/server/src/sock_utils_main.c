#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "xtvfs_2_ara_api.h"

#include <fcntl.h>
#include <ctype.h>
#include "ara_defs.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "ara_version.h"
#include "ara_2_xtvfs_api.h"
#ifdef WIN32 
//#include <winsock2.h>
//#include <ws2tcpip.h>
#include <winsock.h>
#include <stdlib.h>
#include <io.h>
#include "../../test/cunit/inc/stubs.h"
#else
#ifdef _POSIX
#include "../../test/cunit/inc/stubs.h"
#else
#include <sys/socket.h>
#endif
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include "xporting.h"
#endif
#include "ara_server.h"
#include "ara_sock_utils.h"



#define ARAS_TASK_NAME 					"aras"
#define ARAS_TASK_PRIORITY 				X_NDS_OS_PRIORITY_102 /*X_NDS_OS_PRIORITY_LEVEL_102*/
#define ARAS_TASK_STACK_SIZE			4096
#define ARAS_TASK_MAX_MSGS_IN_QUEUE   	10
#define ARAS_TASK_MSG_SIZE            	sizeof(XMSG)
#define MAX_CLIENTS 					40 
#define MAX_FILES_PER_CLIENT 			10
#define INVALID_FILE_HANDLE 			0xFFFFFFFF
#define CLIENT_REQ_STRUCT_SIZE 			sizeof(client_request)
#define BUFFER_ALIGNMENT	 			512

#ifndef XTVSER_MAX_STREAMING_CLIENTS
#define MAX_STREAMING_CLIENT 			1
#else
/*Added to support MRDVR multiple stream outs*/
#define MAX_STREAMING_CLIENT 			XTVSER_MAX_STREAMING_CLIENTS
#endif

static XCHAR arabuffer[ MAX_CHUNK_SIZE + CLIENT_REQ_STRUCT_SIZE + BUFFER_ALIGNMENT];

XULONG	process_handle;
XLONG m_current_state;


typedef enum _ARA_FSM_STATE
{
    ARA_FSM_STATE_INVALID=0,
    ARA_FSM_STATE_SERVER_ENABLED,
	ARA_FSM_STATE_SERVER_ENABLE_INPROGRESS,
    ARA_FSM_STATE_SERVER_DISABLED,
	ARA_FSM_STATE_SERVER_DISABLE_INPROGRESS,
	ARA_FSM_STATE_LAST
} ARA_FSM_STATE;

typedef enum _ARA_FSM_EVENT
{
    ARA_FSM_EVENT_INVALID=0,
    ARA_FSM_EVENT_SERVER_ENABLE,
 ARA_FSM_EVENT_SERVER_ENABLED,	
    ARA_FSM_EVENT_SERVER_DISABLE,	
    ARA_FSM_EVENT_SERVER_DISABLED,	
    ARA_FSM_EVENT_LAST
} ARA_FSM_EVENT;


typedef struct _FILE_DETAILS
{
	XULONG fd;
}FILE_DETAILS;

typedef struct _CLIENT_DETAILS
{
	struct 	sockaddr_in serv_addr;
	XLONG 	FdCount;

	FILE_DETAILS 	OpenedFileList[ MAX_FILES_PER_CLIENT ];
	XLONG 			StreamFD;/*It stores only the streaming sessions*/

	XCHAR 			Streamfoldername[9];
	XCHAR  			Reserved[3];
		
	XSHORT			Valid;
	XSHORT			Unused[3];
}CLIENT_DETAILS;

CLIENT_DETAILS ConnectedClients[MAX_CLIENTS];
static XULONG StreamingClientCount = 0;

XDEBUG_DEFINE_VAR(ARAS)
XDEBUG_DEFINE_FILE("Sock_utils_main.c",ARAS)


struct _client_t clients[MAX_CLIENTS];
static XLONG serv_sock_fd = -1;
static XLONG done = 0;
/* static XLONG num_clients  = 0; */

extern XLONG ArasReadRequest(struct _client_t *preq);

PRVFUNC void InitClientInfo(void);
PRVFUNC XLONG CloseClientAtIdx(XLONG idx);
PRVFUNC XLONG InitClientSlots(void);
PRVFUNC void ArasStartTask(void *);
PRVFUNC XLONG ArasTaskCreate(void);
PRVFUNC void AraGetFolderName(_in_ XCHAR * filename,_out_  XCHAR * folderName);
PRVFUNC XLONG CloseAllClientSockets(void);
PRVFUNC void FsmSetState( _in_ ARA_FSM_STATE new_state);
PRVFUNC XLONG StartServerEnableProcess(void );
PRVFUNC XLONG StartServerDisableProcess(void );
PRVFUNC XSTATUS Fsm(_in_ ARA_FSM_EVENT  event);



#if 0/*These are the not used functions prototype and need to remove*/
PRVFUNC XLONG CountClients(void);
PRVFUNC XLONG FindIdxByFd(XLONG fd);
PRVFUNC XLONG CloseAllClients(void);
PRVFUNC XLONG DebugFds(XCHAR *s, fd_set *fds, XLONG cur_max);
PRVFUNC XLONG DoClientRead(XLONG idx);
#endif /* 0 */



/*TODO:The below function was not called from anywhere( Need to check)*/
#if 0
PRVFUNC XLONG CountClients(void)
{
	XDEBUG_DEFINE_FUNC( CountClients )

	XLONG i;
	XLONG count = 0;

	XDEBUG_APIENTER_0(0u,"CountClients" );

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd != -1)
			count ++;
	}
	return count;
}
#endif /* 0 */

PRVFUNC XLONG CloseClientAtIdx(XLONG idx)
{
	XDEBUG_DEFINE_FUNC(CloseClientAtIdx)

	XDEBUG_APIENTER_1(0u,"CloseClientAtIdx IDX[%d]",idx );

	close(clients[idx].fd);
	clients[idx].fd = -1;
	return 0;
}

/*TODO:The below function was not called from anywhere( Need to check)*/
#if 0
PRVFUNC XLONG FindIdxByFd(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(FindIdxByFd)

	XLONG i;

	XDEBUG_APIENTER_1(0u,"FindIdxByFd FD[%d]",fd );

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd == fd)
			break;
	}
	if (i == MAX_CLIENTS)
		return -1;
	return i;
}
#endif /* 0 */

PRVFUNC XLONG InitClientSlots(void)
{
	XDEBUG_DEFINE_FUNC(InitClientSlots)

	XLONG i;
	
	XDEBUG_APIENTER_0(0u,"InitClientSlots");

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		clients[i].fd = -1;
		memset(&(clients[i].addr), 0, sizeof(clients[i].addr));
	}
	return 0;
}

PRVFUNC XLONG FindFreeSlot(void)
{
	XDEBUG_DEFINE_FUNC(FindFreeSlot)

	XLONG i;
	
	XDEBUG_APIENTER_0(0u,"FindFreeSlot");

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd == -1)
			return i;
	}
	return -1;
}

PRVFUNC XLONG CloseAllClientSockets(void)
{
	XDEBUG_DEFINE_FUNC(CloseAllClientSockets)

	XLONG i,ClientFd;
	
	XDEBUG_APIENTER_0(0u,"CloseAllClientSockets");

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd != -1)
		{
			ClientFd = clients[i].fd;
			DeleteClientInfo( &clients[i].addr );
			CloseClientAtIdx(i);
			/*close( ClientFd); Closed in above call */
		}		
	}
	return ARA_OK;
}


/*TODO:The below function was not called from anywhere( Need to check)*/
#if 0
PRVFUNC XLONG CloseAllClients(void)
{
	XDEBUG_DEFINE_FUNC(CloseAllClients)

	XLONG i;

	XDEBUG_APIENTER_0(0u,"CloseAllClients");

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd != -1)
			CloseClientAtIdx(i);
	}
	return 0;
}
#endif /* 0 */

PUBFUNC XLONG SetClientFds(fd_set *fds, XLONG cur_max)
{
	XDEBUG_DEFINE_FUNC(SetClientFds)

	XLONG i;

	XDEBUG_APIENTER_2(0u,"SetClientFds FD[%d] Max[%d]",fds,cur_max );

	for (i = 0; i<MAX_CLIENTS; i++)
	{
		if (clients[i].fd == -1)
			continue;

		FD_SET(clients[i].fd, fds);
		if (clients[i].fd > cur_max)
			cur_max = clients[i].fd;
	}
	return cur_max;
}

/*TODO:The below function was not called from anywhere( Need to check)*/
#if 0
PRVFUNC XLONG DebugFds(XCHAR *s, fd_set *fds, XLONG cur_max)
{
	XDEBUG_DEFINE_FUNC(DebugFds)

	XLONG i;
	
	XDEBUG_APIENTER_3(0u,"DebugFds s[%d] FD[%d] Max[%d]",s,fds,cur_max );

	XDEBUG_LOW_REPORT_1(0u,"%s is [ ", s);

	for(i=0;i<cur_max;i++)
	{
		if (FD_ISSET(i, fds))
			XDEBUG_LOW_REPORT_1(0u,"%d, ", i);
	}
	XDEBUG_LOW_REPORT_0(0u,"]\n");

	return 0;
}
#endif /* 0 */

PUBFUNC XLONG SetSockOptBool(XLONG fd, XLONG option, XLONG value)
{
	XDEBUG_DEFINE_FUNC(SetSockOptBool)

	XDEBUG_APIENTER_3(0u,"SetSockOptBool FD[%d] Opt[%d] Val[%d]",fd,option,value );

	return setsockopt(fd, SOL_SOCKET, option, (const void *)&value, sizeof(value));
}

PUBFUNC XLONG SrvOpen(void)
{
	XDEBUG_DEFINE_FUNC(SrvOpen)

	struct sockaddr_in serv_addr;
/*	XLONG tcp_window_size = MAX_TCP_WINDOW_SIZE;*/
	struct timeval tv;

	tv.tv_sec = 1;
		
	//XLONG clamp = 1024; 

	XDEBUG_APIENTER_0(0u,"SrvOpen" );

	/* Clear fds to -1, allocator uses it */
	InitClientSlots();

	InitClientInfo();

	serv_sock_fd = socket(AF_INET, SOCK_STREAM, 0);

	if (serv_sock_fd == -1)
	{
		XDEBUG_LOW_REPORT_0(0u,"socket");
		goto ErrorNoSock;
	}

	if (SetSockOptBool(serv_sock_fd, SO_REUSEADDR, 1) == -1)
	{
		XDEBUG_LOW_REPORT_0(0u,"setsockopt");
		goto Error;
	}

	serv_addr.sin_family = PF_INET;
	serv_addr.sin_port = htons(NDS_ARA_SRVR_TCP_PORT);
	serv_addr.sin_addr.s_addr = INADDR_ANY;

	if (bind(serv_sock_fd, (struct sockaddr*) (&serv_addr),
				sizeof(struct sockaddr_in)) == -1)
	{
		XDEBUG_LOW_REPORT_0(0u,"bind");

		goto Error;
	}

#if 0
	setsockopt(serv_sock_fd, SOL_SOCKET, SO_SNDBUF, (XCHAR *) &tcp_window_size, sizeof(tcp_window_size));
	setsockopt(serv_sock_fd, SOL_SOCKET, SO_RCVBUF, (XCHAR *) &tcp_window_size, sizeof(tcp_window_size));
#endif /* 0 */
/*	setsockopt(serv_sock_fd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
	setsockopt(serv_sock_fd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
*/
		
	//setsockopt(sock, SOL_SOCKET, TCP_WINDOW_CLAMP, (XCHAR *)&clamp, sizeof(clamp)); 
	if (listen(serv_sock_fd, 10) == -1)
	{
		XDEBUG_LOW_REPORT_0(0u,"listen");
		goto Error;
	}
#ifndef WIN32 /*Windows does not confirm to POSIX here :-(. Hence, commented out for CUNIT  compilation*/
	{
		XLONG non_block = O_NONBLOCK;
		if (fcntl(serv_sock_fd, F_SETFL, non_block) == -1)
		{
			XDEBUG_LOW_REPORT_0(0u,"fcntl(F_SETFL, O_NONBLOCK)");
			goto Error;
		}
	}
#endif
	return 0;

Error:
	close(serv_sock_fd);
	serv_sock_fd = -1;
ErrorNoSock:
	return -1;
}

/*TODO:The below function was not called from anywhere( Need to check)*/

PUBFUNC void StopSrv(void)
{
	XDEBUG_DEFINE_FUNC(StopSrv)

	XDEBUG_APIENTER_0(0u,"StopSrv" );

	done = 0;
}

PUBFUNC XLONG SrvDoAccept(void)
{
	XDEBUG_DEFINE_FUNC(SrvDoAccept)

	struct sockaddr_in client_addr;
#if 0
	XULONG client_sockaddr_len = sizeof(client_addr);
#else
	socklen_t client_sockaddr_len = sizeof(client_addr);	
#endif /* 0 */
	XLONG client_fd;
	XLONG idx;
	XLONG keepAliveCount, keepAliveIdle, keepAliveInterval;
	keepAliveCount = TCP_KEEPALIVE_PROBES;
	keepAliveIdle = TCP_KEEPALIVE_IDLE;
	keepAliveInterval = TCP_KEEPALIVE_INTERVAL;

	XDEBUG_APIENTER_0(0u,"SrvDoAccept" );

	if ((client_fd = accept(serv_sock_fd, (struct sockaddr*) &client_addr,&client_sockaddr_len)) == -1)
	{
		XDEBUG_LOW_REPORT_0(0u,"accept");
		goto Error;
	}
	
	SetSockOptBool(client_fd, SO_KEEPALIVE, 1);

#ifndef WIN32
	/*Causes compilation errors in WINDOWS. We do not really need this to run unit tests. 
	This should not be tested on a PC*/
	setsockopt(client_fd, IPPROTO_TCP, TCP_KEEPCNT,&keepAliveCount, sizeof(XLONG));
	setsockopt(client_fd, IPPROTO_TCP, TCP_KEEPIDLE,&keepAliveIdle, sizeof(XLONG));
	setsockopt(client_fd, IPPROTO_TCP, TCP_KEEPINTVL,&keepAliveInterval, sizeof(XLONG));

	XDEBUG_LOW_REPORT_2(0u,"Incoming connection from %s:%d",
			inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
#endif


	idx = FindFreeSlot();

	XDEBUG_LOW_REPORT_2(0u,"Allocated %d, client_fd = %d", idx, client_fd);

	if ( idx >= 0 )
	{
		/*Add the client info*/
		AddClientInfo(&client_addr);

		clients[idx].fd = client_fd;
		clients[idx].addr = client_addr;
	}
	return 0;

Error:
	return -1;
}

/*TODO:The below function was not called from anywhere( Need to check)*/
#if 0
PRVFUNC XLONG DoClientRead(XLONG idx)
{
	XDEBUG_DEFINE_FUNC(DoClientRead)

	XLONG bytes;
	XCHAR buff[514];

	XDEBUG_APIENTER_1(0u,"DoClientRead IDX[%d]",idx );

	if (clients[idx].fd == -1)
		return -1;

	memset(buff, 0, 514);
	bytes = recv(clients[idx].fd, buff, 512, 0);
	if (bytes == -1)
		XDEBUG_LOW_REPORT_0(0u,"recv");
	else if (bytes > 0) 
	{
		XDEBUG_LOW_REPORT_4(0u,"Recvd %d bytes from (%s:%d): %s\n",
				bytes,
				inet_ntoa(clients[idx].addr.sin_addr), 
				ntohs(clients[idx].addr.sin_port),
				buff);

	}
	else
	{
		XDEBUG_LOW_REPORT_4(0u,"Client closed (idx=%d, fd=%d, From %s:%d\n",
				idx, clients[idx].fd,
				inet_ntoa(clients[idx].addr.sin_addr),
				ntohs(clients[idx].addr.sin_port));
		
		CloseClientAtIdx(idx);
	}
	return 0;
}
#endif /* 0 */

PUBFUNC XLONG SrvDoSocketActivity(XLONG num_fds, fd_set *rfds, fd_set *wfds)
{
	XDEBUG_DEFINE_FUNC(SrvDoSocketActivity)

	XLONG i,retval = ARA_ERROR;

	XDEBUG_APIENTER_3(0u,"SrvDoSocketActivity Num[%d] Rfd[%d] Wfd[%d]",num_fds,rfds,wfds );

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if ((clients[i].fd != -1) && FD_ISSET(clients[i].fd, rfds))
		{
			retval = ArasReadRequest(&clients[i]);

			/*Clean up the client informations*/
			if ( ARA_OK  != retval  )
			{
				if ( ( ARA_NETWORK_DOWN == retval )
					||( ARA_REQUEST_TIMEOUT == retval  )||( ARA_ERROR == retval  ) )
				{
					/*The client is not responding properly Before that the connection gets closed*/
					DeleteClientInfo( &clients[i].addr );

					CloseSockFd( &clients[i].addr );

				}
				if ( ARA_PEER_SOCKET_CLOSED == retval )
				{
					DeleteClientInfo( &clients[i].addr );
					CloseSockFd( &clients[i].addr );
				}
			}
		}
	}
	if (FD_ISSET(serv_sock_fd, rfds))
	{
		SrvDoAccept();
	}

	return retval;
}


PUBFUNC XLONG SrvLoop(void)
{
	XDEBUG_DEFINE_FUNC(SrvLoop)

	XLONG retVal = ARA_ERROR;
	
	XDEBUG_APIENTER_0(0u,"SrvLoop" );

	while (done)
	{
		fd_set rfds, wfds;
		XLONG max_fds = serv_sock_fd;
		XLONG num_fds;

		FD_ZERO(&rfds);
		FD_ZERO(&wfds);

		FD_SET(serv_sock_fd, &rfds);

		max_fds = SetClientFds(&rfds, max_fds);

		num_fds = select(max_fds+1, &rfds, &wfds, 0, 0);

		if (num_fds == -1)
		{
			XDEBUG_LOW_REPORT_0(0u,"select failed");
		}
		else if (num_fds > 0)
		{
			/* 	       DebugFds("Read rfds", &rfds, max_fds+1); */
			retVal = SrvDoSocketActivity(num_fds, &rfds, &wfds);

			if( retVal == ARA_DISABLE_SERVER_SOCKET )
			{
				/*Close all the client sockets and ermove the entrys*/
				CloseAllClientSockets();

				/*Close the server socket*/
				retVal = close(serv_sock_fd);

				/*TODO:error chcking is really needed*/
				if( retVal != 0 )
				{
					XDEBUG_LOW_REPORT_1(0u,"failed to clsoe server socket %d",retVal);
				}
				else
				{
					retVal = ARA_DISABLE_SERVER_SOCKET; 

					/*Server socket closed terminate the loop*/
					XDEBUG_LOW_REPORT_0(0u,"Server socket closed successfully");
					break;
				}
			}
		}

#if defined (WIN32) ||  defined (_POSIX)
		done = 0;/*For testing*/
#endif
	}
	return retVal;
}



PRVFUNC XLONG ArasMessageLoop( )
{
	XDEBUG_DEFINE_FUNC(ArasMessageLoop)

	ARA_SERVER_TASK_MESSAGE message;
	XLONG	retVal;

	retVal = X_NDS_OS_Get_MessageEx(process_handle,&message, sizeof(ARA_SERVER_TASK_MESSAGE));

	XDEBUG_LOW_REPORT_1(0u,"X_NDS_OS_Get_MessageEx stat = %d ",retVal );

	if(!retVal)
	{
		XDEBUG_LOW_REPORT_1(0u,"Success to GetMessageFromTaskMessageQueue %d",retVal);
		SrvOpen( );
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"failed to GetMessageFromTaskMessageQueue %d",retVal);
	}

	return retVal;
}


XCHAR *max_buff = NULL;

PRVFUNC void ArasStartTask(void *p)
{
	XDEBUG_DEFINE_FUNC(ArasStartTask)
	XLONG retval = ARA_OK;

	XDEBUG_APIENTER_1(0u,"ArasStartTask IO[%d]",p );

	/* make the buffer starting address sector aligned ie 512(0x200) bytes . XTVFS expects	this */
	max_buff = (arabuffer+(sizeof(client_request))) + (BUFFER_ALIGNMENT - (((unsigned long)(arabuffer + sizeof(client_request)) % BUFFER_ALIGNMENT)));

	if ( SrvOpen( ) != -1 )
	{
		while( ARA_SERVER_EXIT != retval )
		{
			Fsm(ARA_FSM_EVENT_SERVER_ENABLED);
			AraSendControlCB( ARA_SERVER_ENABLED );

			if( ARA_DISABLE_SERVER_SOCKET == SrvLoop())
			{
				/*send the call back Message from here*/
				Fsm(ARA_FSM_EVENT_SERVER_DISABLED);
				AraSendControlCB( ARA_SERVER_DISABLED );

				if( ARA_OK == ArasMessageLoop())
				{
					retval = ARA_OK;
				}
				else
				{
					retval = ARA_SERVER_EXIT; 
				}
			}
			else
			{
				retval = ARA_SERVER_EXIT; 
			}
		}
	}

	return;
}

PRVFUNC XLONG ArasTaskCreate(void)
{
	XDEBUG_DEFINE_FUNC(ArasTaskCreate)

    XLONG     task_state = X_NDS_OS_STATUS_OK;


	XDEBUG_APIENTER_0(0u,"ArasTaskCreate" );
	

	task_state = X_NDS_OS_CreateProcess(ARAS_TASK_NAME,
										ArasStartTask,
										ARAS_TASK_PRIORITY,
										ARAS_TASK_STACK_SIZE,
										ARAS_TASK_MAX_MSGS_IN_QUEUE,
										ARAS_TASK_MSG_SIZE,
										&process_handle);
	XDEBUG_LOW_REPORT_2(0u,"-->ARAS: X_NDS_OS_CreateProcess, status = %d, task handle = %d", task_state, (XLONG)process_handle);
	
	if(task_state != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araS: Error in creating task %s", ARAS_TASK_NAME);
		return -1;
	}
	XDEBUG_LOW_REPORT_1(0u,"-->araS:Success creating task %s", ARAS_TASK_NAME);
	return task_state;
}

/*TODO:The below function was not called from anywhere( Need to check)*/
PUBFUNC XLONG ArasInit(void)
{
	XLONG ret_stat; 
	XDEBUG_DEFINE_FUNC(ArasInit)

#ifdef RUNTIME_XDEBUG_SUPPORT
	XDEBUG_REGISTER( ARAS,XFALSE,FULL_DEBUG,ARA_VERSION,XDEBUG_UNIT_TEST_NONE);
#else
	XDEBUG_REGISTER( ARAS,XTRUE,FULL_DEBUG,ARA_VERSION,XDEBUG_UNIT_TEST_NONE);
#endif


	XDEBUG_APIENTER_0(0u,"ArasInit" );
	
	if( 0 == done )
	{
		done = 1;
		ret_stat = ArasTaskCreate();
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"ARAS already initialized" );
		ret_stat = ARA_ERROR;
	}
	return ret_stat; 
}


PRVFUNC XLONG FindFreeClientIndex(void)
{
	XDEBUG_DEFINE_FUNC(FindFreeClientIndex)

	XLONG ClientIdx;
	
	XDEBUG_APIENTER_0(0u,"FindFreeClientIndex");

	for ( ClientIdx = 0; ClientIdx < MAX_CLIENTS; ClientIdx++ )
	{
		if ( 0 == ConnectedClients[ClientIdx].Valid )
			return ClientIdx;
	}
	return -1;
}

PUBFUNC XLONG FindClientIndex( struct sockaddr_in *serv_addr)
{
	XDEBUG_DEFINE_FUNC(FindClientIndex)

	XLONG ClientIdx;
	
	XDEBUG_APIENTER_0(0u,"FindClientIndex");

	if ( NULL != serv_addr)
	{
		for (ClientIdx = 0; ClientIdx < MAX_CLIENTS; ClientIdx++)
		{
			if ( 1 == ConnectedClients[ClientIdx].Valid )
			{
				if (  ConnectedClients[ClientIdx].serv_addr . sin_addr . s_addr == serv_addr -> sin_addr . s_addr  )
				{
					return ClientIdx;
				}
			}
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid serv_addr %d", serv_addr );
	}
	return -1;
}

PRVFUNC XLONG FindFreeFileIndex( XLONG ClientIdx)
{
	XDEBUG_DEFINE_FUNC(FindFreeFileIndex)

	XLONG FileIdx;
	
	XDEBUG_APIENTER_0(0u,"FindFreeFileIndex");

	
	for (FileIdx = 0; FileIdx < MAX_FILES_PER_CLIENT; FileIdx++)
	{
		if ( INVALID_FILE_HANDLE == ConnectedClients[ ClientIdx ].OpenedFileList[FileIdx].fd )
			return FileIdx;
	}
	return -1;
}

PRVFUNC XLONG FindFileIndex( XLONG ClientIdx ,XLONG fd)
{
	XDEBUG_DEFINE_FUNC(FindFileIndex)

	XLONG FileIdx;
	
	XDEBUG_APIENTER_0(0u,"FindFileIndex");

	for (FileIdx = 0; FileIdx < MAX_FILES_PER_CLIENT; FileIdx++)
	{
		if ( fd == ConnectedClients[ ClientIdx ].OpenedFileList[FileIdx].fd )
			return FileIdx;
	}
	return -1;
}



PRVFUNC void InitClientInfo(void)
{
	XLONG ClientCount,FileCount;
	
	for (ClientCount = 0; ClientCount < MAX_CLIENTS; ClientCount++)
	{
		ConnectedClients[ ClientCount ] . Valid = 0;
		ConnectedClients[ ClientCount ] . FdCount = 0;
		ConnectedClients[ ClientCount ] . serv_addr . sin_family = 0;
		ConnectedClients[ ClientCount ] . serv_addr . sin_port	= 0;
		ConnectedClients[ ClientCount ] . serv_addr . sin_addr . s_addr = 0;
		

		for (FileCount = 0; FileCount < MAX_FILES_PER_CLIENT; FileCount++)
		{
			ConnectedClients[ ClientCount ] . OpenedFileList[FileCount].fd 	= INVALID_FILE_HANDLE;
			ConnectedClients[ ClientCount ] . StreamFD 						= INVALID_FILE_HANDLE;

		}
	}

}


PUBFUNC XLONG AddClientInfo(struct sockaddr_in *serv_addr )
{
	XDEBUG_DEFINE_FUNC(AddClientInfo)

	XLONG RetStatus = 0;
	XLONG ClientIdx;
	
	XDEBUG_APIENTER_0(0u,"AddClientInfo");

	if ( NULL != serv_addr  )
	{
		if(FindClientIndex(serv_addr) == -1)
		{
		ClientIdx = FindFreeClientIndex( );

		if ( -1 != ClientIdx  )
		{
			ConnectedClients[ ClientIdx ] . Valid 							= 1;
			ConnectedClients[ ClientIdx ] . serv_addr . sin_family 			= serv_addr -> sin_family;
			ConnectedClients[ ClientIdx ] . serv_addr . sin_port  			= serv_addr -> sin_port;
			ConnectedClients[ ClientIdx ] . serv_addr . sin_addr . s_addr 	= serv_addr -> sin_addr . s_addr;

			RetStatus = 0;

		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u,"Invalid Index %d", ClientIdx );
			RetStatus = ARA_ERROR;
		}
	}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Input %d", serv_addr );
		RetStatus = ARA_ERROR;
	}
	return RetStatus;

}

PUBFUNC XLONG DeleteClientInfo( struct sockaddr_in *serv_addr )
{
	XDEBUG_DEFINE_FUNC(DeleteClientInfo)
	XLONG RetStatus,ClientIdx;

	XDEBUG_APIENTER_0(0u,"DeleteClientInfo");

	if ( NULL != serv_addr)
	{
		ClientIdx = FindClientIndex( serv_addr );

		if ( -1 != ClientIdx  )
		{
			XLONG i;
			
			RetStatus = 0;

			/*close the stream files for the corresponding client*/
			
			if ( INVALID_FILE_HANDLE != ConnectedClients[ ClientIdx ] . StreamFD )
			{
				client_request creq;
				client_request	sreply;
				
				creq.creq.fdata.rfd = ConnectedClients[ ClientIdx ] . StreamFD;
				
				/*No need to check the return status*/
				RetStatus  = SysClose( &creq, &sreply);
				
				if ( 0 != RetStatus )
				{
					XDEBUG_LOW_REPORT_1(0u,"SYSCLOSE gets failed %d", RetStatus );
				}	
				
				RetStatus = RemoveFileInfo( &ConnectedClients[ ClientIdx ].serv_addr, ConnectedClients[ ClientIdx ] . StreamFD  );
				
#if 1
				if ( 0 != RetStatus )
				{
					XDEBUG_LOW_REPORT_1(0u,"File Removal gets failed %d", RetStatus );

				}
#endif /* 0 */
			}
			
			/*close the data files */
			for (i = 0; i < MAX_FILES_PER_CLIENT; i++)
			{
				if( INVALID_FILE_HANDLE != ConnectedClients[ ClientIdx ] .OpenedFileList[ i ]. fd )
				{
					client_request creq;
					client_request 	sreply;

					creq.creq.fdata.rfd = ConnectedClients[ ClientIdx ] .OpenedFileList[ i ]. fd;

					/*No need to check the return status*/
					RetStatus  = SysClose( &creq, &sreply);
			
					if ( 0 != RetStatus )
					{
						XDEBUG_LOW_REPORT_1(0u,"SYSCLOSE gets failed %d", RetStatus );
					}	

					RetStatus = RemoveFileInfo( &ConnectedClients[ ClientIdx ].serv_addr, ConnectedClients[ ClientIdx ] .OpenedFileList[ i ]. fd );

#if 1
					if ( 0 != RetStatus )
					{
						XDEBUG_LOW_REPORT_1(0u,"File Removal gets failed %d", RetStatus );

						/*File not get removed*/
						//	break;
					}
#endif /* 0 */

				}
			}

			/*TODO:Discuss the err code checking*/
			if ( 0 == RetStatus )
			{
				ConnectedClients[ ClientIdx ] . Valid = 0;
				ConnectedClients[ ClientIdx ] . FdCount = 0;
				ConnectedClients[ ClientIdx ] . serv_addr . sin_family = 0;
				ConnectedClients[ ClientIdx ] . serv_addr . sin_port	= 0;
				ConnectedClients[ ClientIdx ] . serv_addr . sin_addr . s_addr = 0;

			}

		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u,"Invalid Index %d", ClientIdx );
			RetStatus = ARA_ERROR;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Input %d", serv_addr );
		RetStatus = ARA_ERROR;
	}
	return RetStatus;

}

PUBFUNC XLONG IsFileAllowed( struct sockaddr_in *serv_addr,XLONG IsStream)
{
XDEBUG_DEFINE_FUNC(IsFileAllowed)
	XLONG RetStatus = ARA_ERROR;
	XLONG ClientIdx;
	XDEBUG_APIENTER_0(0u,"IsFileAllowed");

	ClientIdx = FindClientIndex( serv_addr );

	if( -1 != ClientIdx  )
	{	
		/*Check whether the stream file already opend*/

		if ( 1 == IsStream )
		{
			/*Stream File*/
			if ( StreamingClientCount < MAX_STREAMING_CLIENT )
			{
				if ( INVALID_FILE_HANDLE == ConnectedClients[ ClientIdx ] . StreamFD )
				{
					RetStatus = ARA_OK;
				}
				else
				{
				/*Already connected with one streaming client*/
					RetStatus =  ARA_ERROR;
					XDEBUG_LOW_REPORT_0(0u,"Maximum Stream Files Reached");	
				}
			}
			else
			{
				/*Server reached the maximum streaming sessions*/
				/*TODO:Need to discuss the err code*/
				XDEBUG_LOW_REPORT_0(0u,"Maximum Stream Clients Reached");
				RetStatus =  ARA_ERROR;
			}
		}	
		else
		{
			/*Data file*/
			if( ConnectedClients[ ClientIdx ] .FdCount < MAX_FILES_PER_CLIENT )
			{
				RetStatus = ARA_OK;
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"Maximum Data Files Reached");
				RetStatus = ARA_ERROR;
			}
		}
	}
	else
	{
		/*Invalid client addr*/
		XDEBUG_LOW_REPORT_0(0u,"Invalid client Addr");
		RetStatus = ARA_ERROR;
	}
	return RetStatus;
}


PUBFUNC XLONG IsStreamingClient( struct sockaddr_in *serv_addr)
{
	XDEBUG_DEFINE_FUNC(IsStreamingClient)
	XLONG RetStatus;
	XLONG ClientIdx;
	XDEBUG_APIENTER_0(0u,"IsStreamingClient");

	ClientIdx = FindClientIndex( serv_addr );

	if( -1 != ClientIdx  )
	{	
		/*Check whether the stream file already opend*/

		if ( INVALID_FILE_HANDLE == ConnectedClients[ ClientIdx ] . StreamFD )
		{
			/*There is no streaming sessions going on for that client*/
			RetStatus = ARA_ERROR;
		}
		else
		{
			/*Request from the same client*/
			RetStatus = ARA_OK;
		}
	}
	else
	{
		/*Invalid client addr*/
		XDEBUG_LOW_REPORT_0(0u,"Invalid client Addr");
		RetStatus = ARA_ERROR;
	}
	return RetStatus;
}



PUBFUNC XLONG AddFileInfo( struct sockaddr_in *serv_addr,XLONG fd,XLONG IsStreamFile,XCHAR *filePath)
{
	XDEBUG_DEFINE_FUNC(AddFileInfo)

	XLONG RetStatus = ARA_ERROR;
	XLONG ClientIdx;
	XDEBUG_APIENTER_0(0u,"AddFileInfo");


	ClientIdx = FindClientIndex( serv_addr );

	if( -1 != ClientIdx  )
	{	
		XLONG FileIdx;

		if ( 1== IsStreamFile )
		{
			ConnectedClients[ ClientIdx ] . StreamFD = fd;

			memset(ConnectedClients[ ClientIdx ] . Streamfoldername,0,9);
			
			AraGetFolderName(filePath,ConnectedClients[ ClientIdx ] . Streamfoldername);
			
			++StreamingClientCount;
			RetStatus = 0;

		}
		else
		{
			FileIdx = FindFreeFileIndex(ClientIdx);

			if ( -1 != FileIdx)
			{
				ConnectedClients[ ClientIdx ] . OpenedFileList[ FileIdx ]. fd = fd;
				++ConnectedClients[ ClientIdx ] . FdCount;
				RetStatus = ARA_OK;
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u,"Invalid FileIndex %d",FileIdx );
			RetStatus = ARA_ERROR;
			}
		}
	}
	else
	{
		/*Invalid client addr*/
		XDEBUG_LOW_REPORT_0(0u,"Invalid client Addr" );
		RetStatus = ARA_ERROR;
	}
	return RetStatus;

}

PUBFUNC XLONG GetStreamFileInfo( struct sockaddr_in *serv_addr,XLONG fd,ARA_CALLBACK_PAYLOAD_STRUCT *pstPayload  )
{
	XDEBUG_DEFINE_FUNC(GetStreamFileInfo)

	XLONG RetStatus = ARA_ERROR;
	XLONG ClientIdx;

	XDEBUG_APIENTER_2(0u,"GetStreamFileInfo %d,%d",serv_addr,fd);

	ClientIdx = FindClientIndex( serv_addr );

	if( -1 != ClientIdx  )
	{
		if ( ( INVALID_FILE_HANDLE != ConnectedClients[ ClientIdx ] . StreamFD )
				&&( ConnectedClients[ ClientIdx ] . StreamFD == fd ) )
		{
			strcpy( (char*)pstPayload ->stStreamingSessionInfo.folderName,(char*)ConnectedClients[ ClientIdx ].Streamfoldername);
			pstPayload->stStreamingSessionInfo.IpAddress = ConnectedClients[ ClientIdx ] . serv_addr . sin_addr . s_addr;
			RetStatus = ARA_OK;
		}
			
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid client addr" );
		RetStatus = ARA_ERROR;
	}
	return RetStatus;

}


PUBFUNC XLONG RemoveFileInfo( struct sockaddr_in *serv_addr,XLONG fd )
{
	XDEBUG_DEFINE_FUNC(RemoveFileInfo)

	XLONG RetStatus = ARA_ERROR;
	XLONG ClientIdx;

	XDEBUG_APIENTER_2(0u,"RemoveFileInfo %d,%d",serv_addr,fd);

	ClientIdx = FindClientIndex( serv_addr );

	if( -1 != ClientIdx  )
	{
		XLONG FileIdx;

		if ( ( INVALID_FILE_HANDLE != ConnectedClients[ ClientIdx ] . StreamFD )
				&&( ConnectedClients[ ClientIdx ] . StreamFD == fd ) )
		{
			--StreamingClientCount;
			ConnectedClients[ ClientIdx ] . StreamFD  = INVALID_FILE_HANDLE;
		
			RetStatus = ARA_OK;
		}
		else
		{
			FileIdx = FindFileIndex(ClientIdx,fd);

			if ( -1 != FileIdx)
			{
			/*Need to close the files*/

				ConnectedClients[ ClientIdx ] . OpenedFileList[ FileIdx ]. fd = INVALID_FILE_HANDLE;
				--ConnectedClients[ ClientIdx ] . FdCount;
				RetStatus = 0;
			}
			else
			{
				RetStatus = ARA_ERROR;
			}
		}	
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid client addr" );
		RetStatus = ARA_ERROR;
	}
	return RetStatus;

}


PUBFUNC void CloseSockFd( struct sockaddr_in *serv_addr )
{
	XLONG Index;
	
	for( Index = 0;Index < MAX_CLIENTS;Index++ )
	{
		if (  clients[Index].addr . sin_addr . s_addr == serv_addr -> sin_addr . s_addr  )						
		{
			CloseClientAtIdx( Index );
		}
	}
}


PRVFUNC void AraGetFolderName(_in_ XCHAR * filename,_out_  XCHAR * folderName)
{
	XDEBUG_DEFINE_FUNC(AraGetFolderName)

	char *dirPtr = NULL,
		*charPtr = NULL,
   		*tempPtr = NULL,
   		*SrcPtr  = NULL;

	if ( ( NULL != filename )
			&&(NULL != folderName ) )
	{
		charPtr = strstr((char*)filename,"//");
		charPtr += 2;

		tempPtr = (char*)charPtr;
		charPtr = strstr(charPtr,"/pvr");

		if(NULL != charPtr)
		{
			charPtr += strlen("/pvr");
		}
		else
		{
			charPtr = strchr(tempPtr,'/');
		}

		tempPtr = (char*)charPtr;

		SrcPtr = strchr((char*)tempPtr,'\\');

		if( NULL != SrcPtr )
		{
			while( 1 )
			{
				charPtr = strchr((char*)tempPtr,'/');
			
				if( NULL == charPtr )
				{
					break;
				}
				else
				{ 
					dirPtr = charPtr;
					tempPtr = ( charPtr + 1);
				}
			}
		}

		if( NULL !=dirPtr )
		{
			dirPtr +=1;
			strncpy( (char*)folderName,dirPtr,( SrcPtr-dirPtr ) );			
		}
		else
		{
			strcpy( (char*)folderName,"/");			
		}
		
		XDEBUG_LOW_REPORT_2(0u,"filename:%s folder:%s",filename,folderName );
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"filename:%d folder:%d",filename,folderName );
	}
}


PUBFUNC XSTATUS ARA_GetRemoteStreamingClients(  ARA_STREAMING_SESSION_INFO *pstreaming_sessions,XULONG *psessions_count )
{
	XULONG 					ValidClients = 0,
							ClientIdx;
	XSTATUS					RetStatus = ARA_ERROR;
		
	XDEBUG_DEFINE_FUNC(ARA_GetRemoteStreamingClients)

	if ( ( NULL != pstreaming_sessions )
			&&( NULL != psessions_count ) )
	{
		for (ClientIdx = 0; ClientIdx < MAX_CLIENTS; ClientIdx++)
		{
			if ( 1 == ConnectedClients[ClientIdx].Valid )
			{
				/*Client was connected*/
				if ( INVALID_FILE_HANDLE != ConnectedClients[ClientIdx].StreamFD )
				{
					/*Valid Stream file FD*/
					if( ValidClients < *psessions_count )
					{
						strcpy( (char*)pstreaming_sessions->folderName,(char*)ConnectedClients[ ClientIdx ].Streamfoldername);
						pstreaming_sessions->IpAddress = ConnectedClients[ ClientIdx ] . serv_addr . sin_addr . s_addr;
						
						++pstreaming_sessions;
						++ValidClients;

						RetStatus = ARA_OK;
					}
					else
					{
						RetStatus = ARA_OVER_SIZE;
						break;
					}
				}
			}
		}
		*psessions_count = ValidClients; 
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"buffer:%d ValidClients:%d",pstreaming_sessions,ValidClients  );
	}
	return RetStatus;
}

PUBFUNC XSTATUS ARA_ControlComponent( ARA_CONTROL_COMP_ENUM enUserControl )
{
	XSTATUS					RetStatus = ARA_ERROR;

	XDEBUG_DEFINE_FUNC(ARA_ControlComponent)

	switch(enUserControl)
	{
		case ARA_DISABLE_SERVER:
		{
			RetStatus = Fsm(ARA_FSM_EVENT_SERVER_DISABLE);
		}
			break;

		case ARA_ENABLE_SERVER:
		{
			RetStatus= Fsm(ARA_FSM_EVENT_SERVER_ENABLE);
		}
			break;
			
		default:
		XDEBUG_LOW_REPORT_0(0u,"Invalid value");			
	}

	return RetStatus;
}


PRVFUNC XSTATUS Fsm(_in_ ARA_FSM_EVENT  event)
{
	XSTATUS	RetStatus = ARA_ERROR;

    XDEBUG_DEFINE_FUNC(Fsm)
	switch(m_current_state)
	{
	case ARA_FSM_STATE_INVALID:
		switch(event)
		{
			case ARA_FSM_EVENT_SERVER_ENABLED:
				FsmSetState(ARA_FSM_STATE_SERVER_ENABLED);
				break;
			case ARA_FSM_EVENT_SERVER_DISABLE:
			case ARA_FSM_EVENT_SERVER_DISABLED: 
			case ARA_FSM_EVENT_SERVER_ENABLE:
			case ARA_FSM_EVENT_INVALID:
			case ARA_FSM_EVENT_LAST:
			default:
				XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
				XDEBUG_ASSERT_ZERO("This should not occur");
				return X_ERROR;
		}
	break;
	case ARA_FSM_STATE_SERVER_DISABLED: 	
					switch(event)
					{
						case ARA_FSM_EVENT_SERVER_ENABLE:
							FsmSetState(ARA_FSM_STATE_SERVER_ENABLE_INPROGRESS);
							RetStatus  = StartServerEnableProcess( );
						break;
						case ARA_FSM_EVENT_SERVER_DISABLE:
							/*call registered callback*/
							return XSTATUS_OK;
						break;
						case ARA_FSM_EVENT_SERVER_DISABLED: 
						case ARA_FSM_EVENT_SERVER_ENABLED:
						case ARA_FSM_EVENT_INVALID:
						case ARA_FSM_EVENT_LAST:
						default:
								XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
								XDEBUG_ASSERT_ZERO("This should not occur");

								return X_ERROR;
					}
		break;
	case ARA_FSM_STATE_SERVER_DISABLE_INPROGRESS :
		switch(event)
			{
				case ARA_FSM_EVENT_SERVER_DISABLED: 
					FsmSetState(ARA_FSM_STATE_SERVER_DISABLED);
				break;
				case ARA_FSM_EVENT_SERVER_DISABLE:
					return XSTATUS_OK; /*As disabling is in progress*/
					break;
				case ARA_FSM_EVENT_SERVER_ENABLE:
					return ARA_DISABLE_IN_PROGRESS;
				case ARA_FSM_EVENT_SERVER_ENABLED:
				case ARA_FSM_EVENT_INVALID:
				case ARA_FSM_EVENT_LAST:
				default:
						XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
						XDEBUG_ASSERT_ZERO("This should not occur");

						return X_ERROR;
			}
		break;
	case ARA_FSM_STATE_SERVER_ENABLE_INPROGRESS:
		switch(event)
			{
				case ARA_FSM_EVENT_SERVER_ENABLED: 
					FsmSetState(ARA_FSM_STATE_SERVER_ENABLED);
				break;
				case ARA_FSM_EVENT_SERVER_ENABLE:
					return XSTATUS_OK; /*As disabling is in progress*/
					break;
				case ARA_FSM_EVENT_SERVER_DISABLE:
					return ARA_ENABLE_IN_PROGRESS;
				case ARA_FSM_EVENT_SERVER_DISABLED:
				case ARA_FSM_EVENT_INVALID:
				case ARA_FSM_EVENT_LAST:
				default:
						XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
						XDEBUG_ASSERT_ZERO("This should not occur");

						return X_ERROR;
			}
		break;
	case ARA_FSM_STATE_SERVER_ENABLED: 
		switch(event)
		{
			case ARA_FSM_EVENT_SERVER_DISABLE:
					FsmSetState(ARA_FSM_STATE_SERVER_DISABLE_INPROGRESS);
					RetStatus  = StartServerDisableProcess( );
				break;
				case ARA_FSM_EVENT_SERVER_ENABLE:
					/*call registered callback*/
					return XSTATUS_OK;
				break;
				case ARA_FSM_EVENT_SERVER_DISABLED: 
				case ARA_FSM_EVENT_SERVER_ENABLED:
				case ARA_FSM_EVENT_INVALID:
				case ARA_FSM_EVENT_LAST:
				default:
						XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
						XDEBUG_ASSERT_ZERO("This should not occur");

						return X_ERROR;
		}
	break;
	default : XDEBUG_LOW_REPORT_1(0u,"event no. %d, was not expected", event);
			XDEBUG_ASSERT_ZERO("This should not occur");
						return X_ERROR;
	}

	return RetStatus;
}


PRVFUNC XLONG StartServerDisableProcess(void )
{
    XDEBUG_DEFINE_FUNC(StartServerDisableProcess)

	XULONG 					bytes_send,
							port = 38767;
	XSTATUS					RetStatus = ARA_ERROR;
    XCHAR 					ip_addr[16]; 
	struct 	sockaddr_in 	stSockAddr;
	XLONG 					Clientsfd; 
	client_request 			cdata;

	Clientsfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if ( Clientsfd != -1)
	{
		memset(&stSockAddr, 0, sizeof(stSockAddr));
		
		stSockAddr.sin_family = AF_INET;
		stSockAddr.sin_port = htons(port);

		strcpy( (char*)ip_addr,(char*)"127.0.0.1");

		RetStatus = inet_pton(AF_INET, (char*)ip_addr, &stSockAddr.sin_addr);
		
		if ( 0 < RetStatus )
		{
			if (-1 == connect(Clientsfd,(struct sockaddr *)&stSockAddr, sizeof(stSockAddr)))
			{
				XDEBUG_LOW_REPORT_0(0u,"Connect failed");
				RetStatus = ARA_CONNECT_REQ_FAILED;
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"Ara loopback connect succeed");
				RetStatus = ARA_OK;
			}

		}
		else
		{
			if ( 0 == RetStatus )
		 	{
				XDEBUG_LOW_REPORT_0(0u,"XCHAR string (second parameter does not contain valid ipaddress)");
		 	}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"error: first parameter is not a valid address family");
			}
		}	
	
		cdata.cmd = ARA_DISABLE_REQUEST;
		RetStatus = SendData(Clientsfd, &cdata, sizeof(client_request),(XLONG*)&bytes_send); 
		close(Clientsfd);

	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Failed to create the socket");
	}
	return RetStatus;
}

	

PRVFUNC XLONG StartServerEnableProcess(void )
{
    XDEBUG_DEFINE_FUNC(StartServerEnableProcess)

	XSTATUS					RetStatus;
	ARA_SERVER_TASK_MESSAGE message;
	message.type=ARA_SERVER_TASK_REQUEST_ENABLE_SOCKET;
	RetStatus = X_NDS_OS_Send_MessageEx (process_handle, &message, sizeof(ARA_SERVER_TASK_MESSAGE));

	XDEBUG_LOW_REPORT_1(0u,"ARA_InitX_NDS_OS_Send_MessageEx %d",RetStatus );
	return RetStatus;
}

PRVFUNC void FsmSetState( _in_ ARA_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC(FsmSetState);
    m_current_state = new_state;
}




