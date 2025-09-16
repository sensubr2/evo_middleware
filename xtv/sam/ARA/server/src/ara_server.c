/*
** listener.c -- a datagram sockets "server" demo
*/
#ifdef WIN32 
//#include <winsock2.h>
//#include <ws2tcpip.h>
#include <stdlib.h>
#include <io.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
//#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include "ara_defs.h"
#include "xtvfs_2_ara_api.h"
#include "ara_2_xtvfs_api.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "ara_sock_utils.h"
#include "ara_server.h"

#define MAX_STREAMING_CLIENT_COUNT 10;

XDEBUG_DEFINE_FILE("Ara_server.c",ARAS)

#define MAX_CLIENTS_SUPPORTED 10

extern XCHAR *max_buff;

typedef struct _ARA_GROUP_CB_LIST
{
	ara_callback callbackfunction[MAX_CLIENTS_SUPPORTED];
}ARA_GROUP_CB_LIST_STRUCT;

typedef enum _ARA_GROUP_LIST_ENUM
{
	ARA_STREAMING_GROUP,
	ARA_CONTROL_COMPONENT_GROUP,
	ARA_MAX_GROUP_LIST
}ARA_GROUP_LIST_ENUM;


ARA_GROUP_CB_LIST_STRUCT Ara_event_list[ARA_MAX_GROUP_LIST];
XLONG clientList[MAX_CLIENTS_SUPPORTED];


XSTATUS GetAraUserGroup( ARA_GROUP_LIST_ENUM ara_group,XLONG *eventID );
PUBFUNC XLONG checkIsStreamfile(XCHAR *path);
PUBFUNC	XLONG ArasReadRequest(struct _client_t *preq);
PRVFUNC void AraProcessCallbackfunction( ARA_GROUP_LIST_ENUM ara_group,void *msg_payload  );
XLONG ARA_GetClientIndex(void );


PUBFUNC	XLONG ArasReadRequest(struct _client_t *preq)
{
	XDEBUG_DEFINE_FUNC(ArasReadRequest)

	client_request *pcreq;
	client_request creq;
	client_request sreply;
	XLONG retval;
	XLONG bytes_read,bytes_send;
	XLONG sockfd = preq->fd;
	XLONG isStreamDir = 0;
	XLONG	IsStream	= 0,
			ret 		= ARA_OK;

	XDEBUG_APIENTER_1(0u,"ArasReadRequest Req[%d]",preq); 

	XDEBUG_LOW_REPORT_1(0u,"-->araS: sockfd :%d\n", sockfd);

	memset(&creq, 0, sizeof(client_request));

	retval = ReceiveData(sockfd, (XCHAR *)&creq, sizeof(client_request),&bytes_read);

	if ( ARA_OK == retval  )
	{
		pcreq = (client_request *) &creq;

		XDEBUG_LOW_REPORT_3(0u,"-->araS:%d Requset%d sockfd:%d",pcreq->seq_num,pcreq->cmd,sockfd );


		switch(pcreq->cmd)
		{
			case ARA_DISABLE_REQUEST:
			{
				retval = ARA_DISABLE_SERVER_SOCKET;
			}
				break;
			case OPEN_REQUEST:
			{

				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d OPEN_REQUEST %s file, mode 0x%x\n", 
						pcreq->seq_num, pcreq->creq.fdata.file_name, (XLONG)pcreq->creq.fdata.mode);

				IsStream = checkIsStreamfile( creq.creq.fdata.file_name );

				ret = CheckIsStreamDir( creq.creq.fdata.file_name,&isStreamDir);

				if ( ARA_OK == ret )
				{
					
					ret = IsFileAllowed( &preq->addr, isStreamDir);
					
					if (  ret != ARA_OK )
					{
						/*We need to check the req from the same client or not*/
						ret = IsStreamingClient( &preq->addr);
					
					}
				}

				if ( ARA_OK == ret )
				{
					retval = SysOpen(pcreq, &sreply);

					if( -1 != retval )
					{
						/*TODO:Discuss with the error code handling*/
						retval = AddFileInfo(&preq->addr,sreply.creq.fdata.rfd,IsStream,creq.creq.fdata.file_name);

						if ( ( ARA_OK == ret ) && ( 1 == IsStream ) )
						{
							/*send the call back Message from here*/
							ARA_CALLBACK_PAYLOAD_STRUCT stPayload = { 0 };
							
							XDEBUG_LOW_REPORT_0(0u,"Client ID matched");

							stPayload.event = ARA_OPEN_STREAMING_SESSION;

							XDEBUG_LOW_REPORT_0(0u,"CALLBACK Process started");

							GetStreamFileInfo(&preq->addr,sreply.creq.fdata.rfd,&stPayload );

							AraProcessCallbackfunction(ARA_STREAMING_GROUP,&stPayload );

							XDEBUG_LOW_REPORT_0(0u,"CALLBACK Process End");

						}
					}
				}
				else
				{
					/*Report cleint as a server busy error*/
					/*TODO:Discuss the error codes*/
					sreply.cmd = OPEN_REPLY;
					sreply.creq.fdata.retval = ARA_SERVER_BUSY;
					sreply.creq.fdata.ret_errno= ARA_SERVER_BUSY;
					retval = ARA_SERVER_BUSY;
				}
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);

			}

				break;

			case READ_REQUEST:
			{
				XCHAR  *payload;
				client_request *head;

				XDEBUG_LOW_REPORT_6(0u,"-->araS:%d READ_REQUEST %d bytes from %s file, fd :0x%x, offset %s and mode 0x%x\n", 
						pcreq->seq_num, 
						pcreq->creq.fdata.len, 
						pcreq->creq.fdata.file_name,
						pcreq->creq.fdata.rfd, 
						XI64ToChar(&(pcreq->creq.fdata.offset)), 
						(XLONG)pcreq->creq.fdata.mode);

				//retval = SysRead(pcreq, (client_request *)max_buff, max_buff+sizeof(client_request));

				head = (client_request*)( max_buff - sizeof(client_request) );
				payload = max_buff;

				retval = SysRead(pcreq, head, payload);
				
				XDEBUG_LOW_REPORT_2(0u,"-->server read reply :%d and seq_num :%d, retval\n",
					((client_request *)head)->cmd, ((client_request *)head)->seq_num);

				SendData(sockfd, head, sizeof(client_request)+ head->creq.fdata.len,&bytes_send );

				break;
			}
			case WRITE_REQUEST:
			{
				XDEBUG_LOW_REPORT_6(0u,"-->araS:%d WRITE_REQUEST %d bytes to %s file, fd :0x%x, offset %s and mode %d\n", 
						pcreq->seq_num,
						pcreq->creq.fdata.len,
						pcreq->creq.fdata.file_name, 
						pcreq->creq.fdata.rfd, 
						XI64ToChar(&pcreq->creq.fdata.offset), 
						(XLONG)pcreq->creq.fdata.mode);


				if ( MAX_CHUNK_SIZE >= pcreq->creq.fdata.len )
				{
					retval = ReceiveData(sockfd, max_buff, pcreq->creq.fdata.len,&bytes_read);

					if ( ARA_OK == retval )
					{
						retval 	= SysWrite( pcreq, max_buff, pcreq->creq.fdata.len, &sreply);

						//TODO:What if sendto fails???
						retval  = SendData( sockfd, &sreply, sizeof(client_request),&bytes_send);
					}
					else
					{
						XDEBUG_LOW_REPORT_0(0u,"araS2: Error in reading data from client\n");
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_2(0u,"araS:**** CLIENT REQUESTED TO WRITE MORE THAN EXPECTED len :%d, MAX :%d\n", pcreq->creq.fdata.len, MAX_CHUNK_SIZE);
					retval  = -1;/*TODO:Need to Add the err handling case*/
					
#if 1
					sreply.cmd = WRITE_REPLY;
					sreply.creq.fdata.retval = ARA_ERROR;
					retval	= SendData( sockfd, &sreply, sizeof(client_request),&bytes_send);
#endif /* 0 */
				}
				break;
			}
			case DELETE_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d DELETE_REQUEST file :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);
				
				SysDelete(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;
			case RENAME_REQUEST:

				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d RENAME_REQUEST src file :%s, dest_file :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name, pcreq->creq.fdata.new_name);

				SysRename(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;
			case LSEEK_REQUEST:

				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d LSEEK_REQUEST file :%s, fd :0x%x\n", pcreq->seq_num, pcreq->creq.fdata.file_name, pcreq->creq.fdata.rfd);

				retval = SysLseek(pcreq, &sreply);

				XDEBUG_LOW_REPORT_2(0u,"-->server sending lseek reply :%d and seq_num :%d\n", sreply.cmd, sreply.seq_num);

				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;
			case CLOSE_REQUEST:
			{
				
				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d CLOSE_REQUEST file :%s, fd :0x%x\n", pcreq->seq_num, pcreq->creq.fdata.file_name, pcreq->creq.fdata.rfd);
				
				ret = SysClose(pcreq, &sreply);

				if ( ARA_OK == ret )
				{
					/*TODO:Discuss the error handlings */

					/*send the call back Message from here*/
					ARA_CALLBACK_PAYLOAD_STRUCT stPayload = { 0 };
					
					ret = GetStreamFileInfo(&preq->addr,pcreq->creq.fdata.rfd,&stPayload );

					if( ARA_OK == ret )
					{
						XDEBUG_LOW_REPORT_0(0u,"Client ID matched");
						
						stPayload.event = ARA_CLOSE_STREAMING_SESSION;
						
						XDEBUG_LOW_REPORT_0(0u,"CALLBACK Process started");

						AraProcessCallbackfunction(ARA_STREAMING_GROUP,&stPayload );
						
						XDEBUG_LOW_REPORT_0(0u,"CALLBACK Process End");
					}
					
					RemoveFileInfo(&preq->addr,pcreq->creq.fdata.rfd );
				}
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
			}	
				break;
			case GET_SIZE_REQUEST:

				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d GET_SIZE_REQUEST file :%s, fd :0x%x\n", pcreq->seq_num, pcreq->creq.fdata.file_name, pcreq->creq.fdata.rfd);

				SysGetsize(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;
			case FLUSH_REQUEST:
				XDEBUG_LOW_REPORT_3(0u,"-->araS:%d FLUSH_REQUEST file :%s, fd :0x%x\n", pcreq->seq_num, pcreq->creq.fdata.file_name, pcreq->creq.fdata.rfd);

				retval = SysFlush(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;
			case GET_STAT_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_STAT file :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				SysGetStat(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case ISDIR_REQUEST:

				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d ISDIR_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				ret = CheckIsStreamDir( creq.creq.fdata.file_name,&isStreamDir);

				if ( ARA_OK == ret )
				{
					ret = IsFileAllowed( &preq->addr, isStreamDir);

					if (  ret != ARA_OK )
					{
						/*We need to check the req from the same client or not*/
						ret = IsStreamingClient( &preq->addr);
					}
				}
								
				if ( ARA_OK == ret )
				{

					SysIsDir(pcreq, &sreply);
					XDEBUG_LOW_REPORT_1(0u,"-->araS: sockfd :%d before read \n", sockfd);

					if( XTVFS_E_POWER == sreply.creq.fdata.ret_errno )
					{
						SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);

						ret = AraSetDeviceState();/*Make interface from ARA->SAM->SAM_task.c*/

						if ( ARA_OK == ret )
						{
							SysIsDir(pcreq, &sreply);
						}
						else
						{
							XDEBUG_LOW_REPORT_1(0u,"-->araS: AraSetDeviceState failed :%d\n", ret);
						}
					}
				}
				else
				{
					/*Report cleint as a server busy error*/
					/*TODO:Discuss the error codes*/
					sreply.cmd = ISDIR_REPLY;
					sreply.creq.fdata.retval = ARA_SERVER_BUSY;
					sreply.creq.fdata.ret_errno= ARA_SERVER_BUSY;
					retval = ARA_SERVER_BUSY;
					XDEBUG_LOW_REPORT_0(0u,"server.. ISDIR_REQUEST::ARA_SERVER_BUSY");
				}
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case GET_DIR_SIZE_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_DIR_SIZE_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				SysGetDirSize(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case RM_DIR_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d RM_DIR_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				SysRmDir(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case MK_DIR_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d RM_DIR_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				SysMkDir(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case GET_CWD_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d RM_DIR_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				SysGetCwd(pcreq, &sreply);
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case GET_FIRST_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_FIRST_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				/*SysGetFirst(pcreq, &sreply);*/
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case GET_NEXT_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_NEXT_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				/*SysGetNext(pcreq, &sreply);*/
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			case GET_DONE_REQUEST:
				XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_DONE_REQUEST path :%s\n", pcreq->seq_num, pcreq->creq.fdata.file_name);

				/*SysGetDone(pcreq, &sreply);*/
				SendData(sockfd, &sreply, sizeof(client_request),&bytes_send);
				break;

			default:
				XDEBUG_LOW_REPORT_1(0u,"-->araS:***********************INVALID REQUEST ID :%d*********************\n", pcreq->cmd);
				XDEBUG_ASSERT_ZERO("This should  not occur");

				break;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"araS1: Error in reading data from client\n");
	}


	XDEBUG_LOW_REPORT_0(0u,"\n");

	return retval;
}


PUBFUNC XLONG checkIsStreamfile(XCHAR *path)
{
	XCHAR XtvfsFileName[32];
	char *ext;
	XLONG Res;
	
	ConvertAraToXtvfsPath((XSTRING) path,(XSTRING)XtvfsFileName);

	ext = strstr((char*)XtvfsFileName,".str");

	if( NULL != ext )
	{
		Res = 1;
	}
	else
	{
		Res = 0;
	}
	return Res;
}

XLONG ARA_GetClientIndex(void )
{
	XLONG clients = 0;
	
	while( clients  < MAX_CLIENTS_SUPPORTED)	
	{
		if( 0 == clientList[clients] )
		{
			/*Client ID free*/
			clientList[clients] = 1;
			return  clients;
		}
		++clients;
	}
	return -1;
}

PUBFUNC XSTATUS ARA_RegisterClient(XLONG *pclientID, void *callbackfunction,XULONG grouplist )
{
	XDEBUG_DEFINE_FUNC(ARA_RegisterClient)

	XSTATUS Status = ARA_ERROR;

	printf("ARA_RegisterClient");
	
	if ( ( NULL != pclientID )
		&&(NULL != callbackfunction ) ) 
	{
		*pclientID	= ARA_GetClientIndex();

		if( *pclientID != -1 )
		{
			if ( grouplist & ARA_EVENT_GROUP_STREAMING )
			{
				Ara_event_list[ ARA_STREAMING_GROUP ].callbackfunction[ *pclientID ] = callbackfunction;
				Status	= ARA_OK;
			}
			if ( grouplist & ARA_EVENT_GROUP_CONTROL_COMPONENT )
			{
				Ara_event_list[ ARA_CONTROL_COMPONENT_GROUP ].callbackfunction[ *pclientID ] = callbackfunction;
				Status	= ARA_OK;
			}

		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u,"Maximum client index reached");
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid input");
	}

	return Status;
}

PUBFUNC XSTATUS ARA_UnRegisterClient( XLONG clientID )
{
	XLONG MaxGroup = 0,retstatus;
	
	XDEBUG_DEFINE_FUNC(ARA_UnRegisterClient)

	if( ( clientID >= 0)&&
		( clientID < MAX_CLIENTS_SUPPORTED ) )
	{
		while ( MaxGroup < ARA_MAX_GROUP_LIST )
		{
			if( NULL != Ara_event_list[ MaxGroup ].callbackfunction [ clientID ] )
			{
				Ara_event_list[ MaxGroup ].callbackfunction [clientID ] = NULL;
			}
			++MaxGroup;
		}
		clientList[clientID] = 0;
		retstatus = ARA_OK;
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid clientID %d",clientID);
		retstatus = ARA_ERROR;
	}
	
	return retstatus;
}

PRVFUNC void AraProcessCallbackfunction( ARA_GROUP_LIST_ENUM ara_group,void *msg_payload  )
{
	XLONG MaxClients = 0;
	XLONG Status = ARA_ERROR,
			UserGroup;

	XDEBUG_DEFINE_FUNC(AraProcessCallbackfunction)

	Status  = GetAraUserGroup( ara_group,&UserGroup);

	if ( ARA_OK == Status )
	{
		while ( MaxClients < MAX_CLIENTS_SUPPORTED )
		{
			if( NULL != Ara_event_list[ ara_group ].callbackfunction[MaxClients] )
			{ 
				Ara_event_list[ ara_group ].callbackfunction[MaxClients]( UserGroup,msg_payload  );	/*It may gets blocked by the call back function*/
			}
			++MaxClients ; 
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid event");
	}
}

XSTATUS GetAraUserGroup( ARA_GROUP_LIST_ENUM ara_group,XLONG *eventID )
{
	XSTATUS status = ARA_OK;

	XDEBUG_DEFINE_FUNC(GetAraUserGroup)

	if ( NULL != eventID )
	{
		switch( ara_group )
		{
			case ARA_STREAMING_GROUP:
			{
				*eventID = ARA_EVENT_GROUP_STREAMING;
		
			}
				break;
		
			default:
			{
				XDEBUG_LOW_REPORT_0(0u,"Invalid SAM Group");
				status = ARA_ERROR;
			}
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid Input");
		status = ARA_ERROR;
	}
	return status;
}




void AraSendControlCB( ARA_CONTROL_COMPONENT_EVENTS_LIST enEvent)
{
	ARA_CALLBACK_PAYLOAD_STRUCT stPayload = { 0 };

	stPayload.event = enEvent;

	AraProcessCallbackfunction(ARA_CONTROL_COMPONENT_GROUP,&stPayload );
}



