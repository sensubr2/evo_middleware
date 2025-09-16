#include <stdio.h>
#include "errno.h"
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#ifdef WIN32 
#include <winsock2.h>
//#include <ws2tcpip.h>
#include <errno.h>
/*#include "posix_to_win_err.h"*/
#include "../../test/cunit/inc/stubs.h"
#include "xtvfs_2_ara_api.h"
#else
#include "xtvfs_2_ara_api.h"
#ifdef _POSIX
#include "../../test/cunit/inc/stubs.h"
#else
#include <sys/socket.h>
#endif
#include <arpa/inet.h>
#include "unistd.h"
#endif
#include "xporting.h"
#include "ara_sock_utils.h"
XDEBUG_DEFINE_FILE("Ara_sock_utils.c",ARAC)

XULONG xtvfs_read_data = 0;
XULONG xtvfs_write_data = 0;

static void *ara_critical_sem = NULL;
sock_descriptor sockDesc[MAX_TASKS_LIMIT];

/*PRVFUNC XLONG ReadIpFromConfigFile(XSTRING ip);*/

PUBFUNC XLONG SockFdDbInit(void)
{
	XDEBUG_DEFINE_FUNC(SockFdDbInit)

	XLONG retVal,i;

	XDEBUG_APIENTER_0(0u,"SockFdDbInit"); 

	retVal = X_NDS_OS_CreateSemaphore(&ara_critical_sem,1);

	XDEBUG_LOW_REPORT_1(0u,"Semaphore create retvalue:%d",retVal);

	for (i = 0; i < MAX_TASKS_LIMIT; i++)
		
		sockDesc[i].threadId = -1;

	return i;
}

PUBFUNC XLONG StoreSfdById(XLONG sfd, XLONG thread_id, XSTRING Ip)
{
	XDEBUG_DEFINE_FUNC(StoreSfdById)

	XLONG i = 0,retVal = -1,ret;

	XDEBUG_APIENTER_2(0u,"StoreSfdById sfd:%d threadID:%d",sfd,thread_id ); 

	ret = X_NDS_OS_RequestSemaphore(ara_critical_sem);

	if( ret == ARA_OK )
	{
		for (i = 0; i < MAX_TASKS_LIMIT; i++)
		{
			if (sockDesc[i].threadId  == -1)
			{
				sockDesc[i].threadId = thread_id; 
				sockDesc[i].sockFd= sfd;
				strcpy((char*)sockDesc[i].Ip,(char*)Ip);
				XDEBUG_LOW_REPORT_3(0u,"found sfd: %d for thread :%d index :%d",sockDesc[i].sockFd, sockDesc[i].threadId, i);

				retVal= sockDesc[i].sockFd; 
				break;
			}
		}
		
		X_NDS_OS_ReleaseSemaphore(ara_critical_sem); 	
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"Request Semaphore %d failed sfd: %d for thread :%d",ret,sfd,thread_id);
	}
	return retVal;
}
PUBFUNC XLONG GetFdByThread(XLONG thread_id)
{
	XDEBUG_DEFINE_FUNC(GetFdByThread)

	XLONG i = 0,retVal = -1,ret;

	XDEBUG_APIENTER_1(0u,"GetFdByThread threadID:%d",thread_id ); 
	
	ret = X_NDS_OS_RequestSemaphore(ara_critical_sem);

	if( ret == ARA_OK )
	{
		for (i = 0; i < MAX_TASKS_LIMIT; i++)
		{
			if (sockDesc[i].threadId == thread_id)
			{
				XDEBUG_LOW_REPORT_3(0u,"found sfd %d for thread :%d index :%d",sockDesc[i].sockFd, sockDesc[i].threadId, i);
				
				retVal = sockDesc[i].sockFd; 
				break;
			}
		}
		X_NDS_OS_ReleaseSemaphore(ara_critical_sem); 
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"Request Semaphore %d failed thread :%d",ret,thread_id );
	}
	
	return retVal;
}

PUBFUNC XLONG RemoveFdByThread(XLONG thread_id)
{
	XDEBUG_DEFINE_FUNC(RemoveFdByThread)

	XLONG i = 0,
		return_status = ARA_ERROR,ret;

	XDEBUG_APIENTER_1(0u,"RemoveFdByThread threadID:%d",thread_id ); 

	ret = X_NDS_OS_RequestSemaphore(ara_critical_sem);

	if( ret == ARA_OK )
	{
		for (i = 0; i < MAX_TASKS_LIMIT; i++)
		{
			if( ( sockDesc[i].sockFd != 0)
				&& (sockDesc[i].sockFd != -1 ))
			{
				XDEBUG_LOW_REPORT_3(0u,"found sfd %d for thread :%d index :%d",sockDesc[i].sockFd, sockDesc[i].threadId, i);
				
				close(sockDesc[i].sockFd);
				sockDesc[i].threadId = -1;
				sockDesc[i].sockFd = -1;

				return_status =  ARA_OK; 
			}
		}

		X_NDS_OS_ReleaseSemaphore(ara_critical_sem); 
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"Request Semaphore %d failed thread :%d",ret,thread_id );
	}
	return return_status;
}

PUBFUNC XLONG GetFdByThreadNPath(XLONG thread_id, XSTRING Ip)
{
	XDEBUG_DEFINE_FUNC(GetFdByThreadNPath)

	XLONG i = 0,j=0,retVal = -1,ret;

	XDEBUG_APIENTER_1(0u,"GetFdByThreadNPath threadID:%d",thread_id ); 

	
	ret = X_NDS_OS_RequestSemaphore(ara_critical_sem);

	if( ret == ARA_OK )
	{
		for (i = 0; i < MAX_TASKS_LIMIT; i++)
		{
	        if (sockDesc[i].threadId == thread_id)
			{
				XDEBUG_LOW_REPORT_3(0u,"found sfd %d for thread :%d index :%d",sockDesc[i].sockFd, sockDesc[i].threadId, i);

				if((strcmp((char*)sockDesc[i].Ip,(char*)Ip))!= 0)
				{
#if 0
					close(sockDesc[i].sockFd);/* TODO : remove this */
					sockDesc[i].threadId = -1;
#else
					for (j = 0; j < MAX_TASKS_LIMIT; j++)
					{
						if( ( sockDesc[j].sockFd != 0)
							&& (sockDesc[j].sockFd != -1 ))
						{
							XDEBUG_LOW_REPORT_3(0u,"found sfd %d for thread :%d index :%d",sockDesc[j].sockFd, sockDesc[j].threadId, j);
							
							close(sockDesc[j].sockFd);
							sockDesc[j].threadId = -1;
							sockDesc[j].sockFd = -1;
						}
					}
#endif /* 0 */
					break;
					/*TODO: Close the Socket and return an error*/
				}
				retVal = sockDesc[i].sockFd; 
				break;
			}
		}

		X_NDS_OS_ReleaseSemaphore(ara_critical_sem); 
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"Request Semaphore %d failed thread :%d",ret,thread_id );
	}
	return retVal;
}

PUBFUNC XLONG AracSockInit(XCHAR *ip_addr, XLONG port,XLONG *sockfd )
	
{
	XDEBUG_DEFINE_FUNC(AracSockInit)

	struct sockaddr_in stSockAddr;
	XLONG Res = ARA_CONNECT_REQ_FAILED;
	XLONG tcp_window_size = MAX_TCP_WINDOW_SIZE;

	if ( ( NULL != sockfd )
		&&( NULL != ip_addr ))
	{
		XLONG sfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

		XDEBUG_APIENTER_2(0u,"AracSockInit ip:%s port:%d",ip_addr,port ); 

		
		if (-1 == sfd)
		{
			XDEBUG_LOW_REPORT_0(0u,"cannot create socket");

			/*TODO:Check the assert was required*/
			XDEBUG_ASSERT_ZERO("This should  not occur");
		}
		else
		{
			memset(&stSockAddr, 0, sizeof(stSockAddr));
			
			stSockAddr.sin_family = AF_INET;
			stSockAddr.sin_port = htons(port);

			Res = inet_pton(AF_INET, (char*)ip_addr, &stSockAddr.sin_addr);

			if ( 0 < Res )
			{
				struct timeval tv;
				
				tv.tv_sec = TCP_CLIENT_TIMEOUT_SECS;
				tv.tv_usec = TCP_CLIENT_TIMEOUT_MSECS;
				
				setsockopt(sfd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
				setsockopt(sfd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));

				setsockopt(sfd, SOL_SOCKET, SO_SNDBUF, (XCHAR *) &tcp_window_size, sizeof(tcp_window_size));
				setsockopt(sfd, SOL_SOCKET, SO_RCVBUF, (XCHAR *) &tcp_window_size, sizeof(tcp_window_size));
				

				if (-1 == connect(sfd, (struct sockaddr *)&stSockAddr, sizeof(stSockAddr)))
				{
					XDEBUG_LOW_REPORT_1(0u,"connect failed errno:%d",errno);
					close(sfd);

					Res = ARA_CONNECT_REQ_FAILED;
				}
				else
				{

					Res = ARA_OK;

					*sockfd = sfd;
				}
			}
			else
			{
				/*TODO:Currently return a invalid sfd check need to modify*/
			 	if ( 0 == Res )
			 	{
					XDEBUG_LOW_REPORT_0(0u,"XCHAR string (second parameter does not contain valid ipaddress)");
			 	}
				else
				{
					XDEBUG_LOW_REPORT_0(0u,"error: first parameter is not a valid address family");
				}
				/*TODO:Need to assign the valid error codes*/
				close(sfd);
				sfd = -1;
				Res = ARA_CONNECT_REQ_FAILED;

			}
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"Invalid Input ip_addr:%d sockfd:%d",ip_addr,sockfd);
	}
	
	return Res;
}

PUBFUNC XLONG ReadIpNPortFromPath(XSTRING Path,XSTRING Ip, XULONG * Port)
{
	char *a,*b;
	XCHAR CharPort[6];

	a = strstr((char*)Path,"//");
        if (a==NULL) 
        { 
                return ARA_INVALID_PATH; 
        } 
	a=a+2;

	b = strchr(a,':');
        if (b==NULL) 
        { 
                return ARA_INVALID_PATH; 
        }
	strncpy((char*)Ip, (a), (b-a));
	Ip[b-a] = '\0';
	b++;
	a = strchr(b,'/');
        if (a==NULL) 
        { 
                return ARA_INVALID_PATH; 
        }
	strncpy((char*)CharPort, b, (a-b));
	
	CharPort[a-b] = '\0';

	*Port = atoi((char*)CharPort);

	return 0;
}

PUBFUNC XLONG GetSockFdByPath(XSTRING Path,XLONG thread_id,XLONG *sockfd )
{
	XDEBUG_DEFINE_FUNC(GetSockFdByPath)

    XLONG retval = ARA_OK;
    XCHAR AraServerIp[16] = "\0"; 
    XULONG AraPort = 0; 

    memset(AraServerIp,'\0',16);

	XDEBUG_APIENTER_1(0u,"GetSockFdByPath threadID:%d",thread_id ); 


	if ( NULL != sockfd )
	{
		retval = ReadIpNPortFromPath( Path, (XSTRING)AraServerIp,&AraPort );

		if ( ARA_OK == retval )
		{
			*sockfd = GetFdByThreadNPath(thread_id,(XSTRING)AraServerIp);

			if ( -1 == *sockfd )
			{
				/*retval  = ReadIpFromConfigFile( AraServerIp );read ip from Path*/	 

	            retval	= AracSockInit(AraServerIp, AraPort,sockfd );
					
				if ( ARA_OK == retval )
				{
					if ((retval = StoreSfdById(*sockfd, thread_id, (XSTRING)AraServerIp)) < 0)
					{
						retval =  ARA_CONNECT_REQ_FAILED;

						close(*sockfd);/*Close the socket*/

						XDEBUG_LOW_REPORT_0(0u,"araC: ***ERROR IN STORING FD ***");
						/*TODO:NEED to check the assert was correct*/
						XDEBUG_ASSERT_ZERO("This should  not occur");
					}
					else
					{
						retval =  ARA_OK;
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_1(0u,"ARAC SOck Init failed SERVER IP[%d]",AraServerIp );
					
				}
				return retval;
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u,"GetFDByThread Thread exists :%d", thread_id);
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u,"ReadIpNPortFromPath failed");
		}

	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Input%d", sockfd);
		retval = ARA_ERROR;
	}
    return retval;
}

#if 0

PUBFUNC void PrintThroughput(void)
{
	XDEBUG_DEFINE_FUNC(PrintThroughput)


	XDEBUG_LOW_REPORT_1(0u,"-->throughput: sent_data        :%20lu\n", sent_data);
	XDEBUG_LOW_REPORT_1(0u,"-->throughput: read_data        :%20lu\n", read_data);
	XDEBUG_LOW_REPORT_1(0u,"-->throughput: xtvfs_read_data  :%20lu\n", xtvfs_read_data);
	XDEBUG_LOW_REPORT_1(0u,"-->throughput: xtvfs_write_data :%20lu\n", xtvfs_write_data);
/*
	printf("-->throughput: sent_data        :%20lu\n", sent_data);
	printf("-->throughput: read_data        :%20lu\n", read_data);
	printf("-->throughput: xtvfs_read_data  :%20lu\n", xtvfs_read_data);
	printf("-->throughput: xtvfs_write_data :%20lu\n", xtvfs_write_data);
*/


	sent_data = 0;
	read_data = 0;
	xtvfs_read_data = 0;
	xtvfs_write_data = 0;
	return;
}


static unsigned long timevaldiff(struct timeval * end, struct timeval * start) 
{

	unsigned long t_sec = 0;
	unsigned long t_usec = 0;

	if(end->tv_sec >= start->tv_sec )
	{

    	if(end->tv_sec > start->tv_sec || end->tv_usec >= start->tv_usec)
		{
			t_sec  = end->tv_sec - start->tv_sec;
			if(end->tv_usec < start->tv_usec)
			{
				t_sec--;
				/*Calcuation in micro seconds*/
				t_usec = 1000*1000 - (start->tv_usec-end->tv_usec);
			}
			else
				t_usec = end->tv_usec - start->tv_usec;
		}
		else
		{
			/*wrap around ?! */
			//XDEBUG_LOW_REPORT_0(0u,"PROFILE_DISK_ACCESS: how did we get here?!");
		}	
	}
	else
	{
		/*wrap around ?! */	
		//XDEBUG_LOW_REPORT_0(0u,"PROFILE_DISK_ACCESS: how did we get here?!");

	}
	/* FIXME : DIFF of moer than 2500 seconds can not be returned. But if u want to return more than 2500 seconds here, you have a bigger problem.*/
    return (t_sec*1000*1000 + t_usec);

}
#endif /* 0 */

PUBFUNC XLONG SendData(XLONG sockfd, void *ptr, XLONG req_len,XLONG *bytesSend)
{
	XDEBUG_DEFINE_FUNC(SendData)

	XLONG 	retval = 0;
	
	XDEBUG_APIENTER_3(0u,"SendData sockfd:%d ptr:%d Len:%d",sockfd,ptr,req_len ); 

	if ( ( NULL != ptr )
			&&( NULL != bytesSend )
			&&( 0 < req_len ) )
	{
		*bytesSend = send( sockfd,ptr, req_len, 0 );

		if ( 0 <  *bytesSend )
		{
			retval = ARA_OK;
		}
		else
		{
			retval = ARA_ERROR;
			*bytesSend = 0;

			XDEBUG_LOW_REPORT_2(0u,"<SendData>ERRNO:%d RetVal:%d",errno,retval );

			if ( ( errno == ENOTCONN ) || ( errno ==  ECONNREFUSED ) )
			{
				/*TODO:Need to check wheteher the err was return at the time of shutdown cases*/
				retval = ARA_ERROR;
			}
			else if( ( errno == EBADF ) || ( errno == EFAULT ))
			{
				/*Invalid params*/
				retval = ARA_ERROR;
				XDEBUG_LOW_REPORT_0(0u,"EBADF or EFAULT Error" );
			}
			else if ( errno == EAGAIN )
			{
				retval = ARA_REQUEST_TIMEOUT;
				XDEBUG_LOW_REPORT_0(0u,"REQUEST TIMEDOUT RESOURCE TEMP UNAVAILABLE" );
			}
			else if ( ( errno == ETIMEDOUT ) ||( errno == EIO )|| ( errno == EPIPE )|| ( errno == ECONNRESET ) )
			{
				retval = ARA_NETWORK_DOWN;
				XDEBUG_LOW_REPORT_0(0u,"LOST NW CONNECTION" );
			}
			else if ( errno == 0 )
			{
				retval = ARA_PEER_SOCKET_CLOSED;
				XDEBUG_LOW_REPORT_0(0u,"PEER SYSTEM CLOSED" );
			}
			
			XDEBUG_LOW_REPORT_3(0u,"sockutils:Write failure wrote only :%d byte from %d bytes, sfd :%d",
													retval, req_len, sockfd);
		}
	}	
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"<SendData>Invalid Input ptr:%d bytsSend:%d len:%d",ptr,bytesSend, req_len );
		retval = ARA_ERROR;
	}

	return	retval;
}

PRVFUNC XLONG checkServerState(XLONG sockfd)
{
	XDEBUG_DEFINE_FUNC(checkServerState)
	XCHAR buff;

	struct timeval tv;
	XLONG 	read_retval = 0;
	tv.tv_sec = 0;
	tv.tv_usec = 100000;
	
	setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
	setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
	read_retval = recv(sockfd, &buff, 1, MSG_WAITALL);

	tv.tv_sec = TCP_CLIENT_TIMEOUT_SECS;
	tv.tv_usec = TCP_CLIENT_TIMEOUT_MSECS;

	setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
	setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));

	if (read_retval < 0)
	{
        XDEBUG_LOW_REPORT_2(0u,"RECV failed. retval = %d, error = %d", read_retval, errno);
		return 1;
	}
	return 0;
}

PUBFUNC XLONG ReceiveData(XLONG sockfd, XCHAR *ptr, XLONG req_len, XLONG * bytes_recv)
{
	XDEBUG_DEFINE_FUNC(ReceiveData)

	XLONG 	read_retval = 0,
			read_len = req_len,
			total = 0,
			retry_count = 0,
			eagain_retry_count = 0,
			ret_status = ARA_OK;
		
	
	XDEBUG_APIENTER_3(0u,"ReceiveData sockfd:%d ptr:%d Len:%d",sockfd,ptr,req_len);

	if ( ( NULL != ptr )
			&&( NULL != bytes_recv)
			&&( 0 < req_len ) )
	{
		while( read_len > 0 )	
		{
			read_retval = recv(sockfd, ptr+total, read_len, MSG_WAITALL);
			if ( 0 < read_retval  ) 
			{
				total = total + read_retval;
				read_len -= read_retval;
			}
			else if(0 == read_retval )
			{
				XDEBUG_LOW_REPORT_0(0u,"Orderly shutdown by peer" );
				ret_status  = ARA_PEER_SOCKET_CLOSED;
				break;
			}
			else
			{
				XDEBUG_LOW_REPORT_2(0u,"<ReceiveData> ERRNO:%d RetVal:%d",errno,read_retval );
				

				if ( ( errno == ENOTCONN ) || ( errno ==  ECONNREFUSED ) )
				{
					/*Server was not get connected*/
					ret_status = ARA_ERROR;/*TODO: change this*/
				}
				else if ( ( errno == ETIMEDOUT ) ||( errno == EIO )|| ( errno == EPIPE )|| ( errno == ECONNRESET  ) )
				{
					ret_status = ARA_NETWORK_DOWN;
					XDEBUG_LOW_REPORT_0(0u,"LOST NW CONNECTION" );
				}
				else if ( errno == EAGAIN )
				{
					eagain_retry_count++;

					XDEBUG_LOW_REPORT_2(0u,"recv returns EAGAIN, retrying on sfd = %d retry count = %d", sockfd, eagain_retry_count);

					if(eagain_retry_count <= MAX_RETRY_ON_EAGAIN)
					{
						continue;
					}
					else
					{
						ret_status = ARA_REQUEST_TIMEOUT;
						if(checkServerState(sockfd))
						{
							ret_status = ARA_NETWORK_DOWN;
							XDEBUG_LOW_REPORT_0(0u,"Read 1 byte : SERVER DOWN" );
						}
						else
						{
							XDEBUG_LOW_REPORT_0(0u,"NETWORK TIMEDOUT" );
						}
					}
				}
				else if(errno == EINTR)
				{
					retry_count++;
					XDEBUG_LOW_REPORT_2(0u,"recv returns EINTR, retrying on sfd = %d retry count = %d", sockfd, retry_count);
					if(retry_count <= MAX_RETRY_ON_ERROR)
					{
						continue;
					}
					else
					{
						ret_status = ARA_ERROR;
					}
				}
				else if ( errno == 0 )
				{
					ret_status  = ARA_PEER_SOCKET_CLOSED;
					XDEBUG_LOW_REPORT_0(0u,"PEER SYSTEM CLOSED" );
				}
				else 
				{
					ret_status = ARA_ERROR;/*TODO: change this*/
				}
				*bytes_recv = 0;
				break;
			}

			XDEBUG_LOW_REPORT_2(0u,"sockutils: read_retval :%d, total_read :%d", read_retval, total);
		}

		*bytes_recv = total;
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"<ReceiveData>Invalid Input ptr:%d bytsRec:%d len:%d",ptr,bytes_recv, req_len );
		ret_status = ARA_ERROR;
	}
	return	ret_status;
}

