#include "llt-streaming_GW.h"

XDEBUG_DEFINE_FILE(__FILE__, LLT);

#ifdef LLT_MGW

XSTATUS server_init(int num_client);
void client_connection_handler(void *socket_desc);
XSTATUS LLT_GW_LIVE(int sock_fd,int streamtype);
XSTATUS LLT_GW_PLAYBACK(int sock_fd,int streamtype);
XSTATUS PrepareGWInfrastructure(void);
XSTATUS sendDataMessage(int client_fd,char *mesg) ;
XSTATUS sendCommand (int client_fd,int cmd);
XSTATUS sendPMTData (int client_fd,PMT_DATA pmt);
XSTATUS sendDestroyConnection(int client_fd);
XSTATUS sendIdentifierData (int client_fd,IDENTIFIER_DATA ident);




static XBOOL is_GW_Infrastructure_Prepared = XFALSE;

CLIENT_INFO client_info[MAX_CLIENT_SUPPORTED];

int server_socket_fd = -1;
int server_msgQid = -1;


/*
Sending Normal string to the server/client 
*/

XSTATUS sendDataMessage(int client_fd,char *mesg) 
{
    MESSAGE msg;

	XDEBUG_DEFINE_FUNC(sendDataMessage);
		
	if(client_fd <= 0 || mesg == NULL)
    {
		XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
		return XSTATUS_ERROR;		
    }
	
	//creating the Message	
	msg.mgs_type = MESSAGE_TYPE_DATA;
    msg.cmd = DATA_TYPE_MESSAGE;
    msg.payload_length = strlen(mesg);
	strcpy(msg.data.message,mesg);

	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}
	
	return XSTATUS_OK;
}

XSTATUS sendCommand (int client_fd,int cmd)
{
    MESSAGE msg;

	XDEBUG_DEFINE_FUNC(sendCommand);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    } 

    msg.mgs_type = MESSAGE_TYPE_COMMAND;
    msg.cmd = cmd;
    msg.payload_length = 0;
	//msg.data.message = NULL;
	
	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message ");
		return XSTATUS_ERROR;
	}
	
	return XSTATUS_OK;
}


XSTATUS sendDestroyConnection(int client_fd)
{
    MESSAGE msg;
	
	XDEBUG_DEFINE_FUNC(sendDestroyConnection);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    }
    msg.mgs_type = MESSAGE_TYPE_COMMAND;
    msg.cmd = CMD_DESTROY_CONNECTION;
    msg.payload_length = 0;
	//msg.data.message = NULL;
	
	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}	
	return XSTATUS_OK;
}

XSTATUS sendIdentifierData (int client_fd,IDENTIFIER_DATA ident)
{
    MESSAGE msg;
	
	XDEBUG_DEFINE_FUNC(sendIdentifierData);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    }

    msg.mgs_type = MESSAGE_TYPE_IDENTIFIER;
    msg.cmd = COMMAND_NOT_VALID;
    msg.payload_length = 0;
	msg.data.identifer.cm_id= ident.cm_id;
	strcpy(ident.http_request_id,msg.data.identifer.http_request_id);
	msg.data.identifer.udn_id = ident.udn_id;
		
	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}
	
	return XSTATUS_OK;
    
}

XSTATUS sendPMTData (int client_fd,PMT_DATA pmt)
{
    MESSAGE msg;
	
	XDEBUG_DEFINE_FUNC(sendPMTData);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    }

    msg.mgs_type = MESSAGE_TYPE_PMT_DATA;
    msg.cmd = COMMAND_NOT_VALID;
    msg.payload_length = 0;
	msg.data.pmt.video_pid = pmt.video_pid;
	msg.data.pmt.audio_pid = pmt.audio_pid;
	msg.data.pmt.pcr_pid = pmt.pcr_pid;
	msg.data.pmt.video_enc_type = pmt.video_enc_type;
	msg.data.pmt.audio_enc_type = pmt.audio_enc_type;
	
	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}
	
	return XSTATUS_OK;
    
}


void HandleServerMessages(int client_fd,MESSAGE *msg, int streamtype)
{    
	XDEBUG_DEFINE_FUNC(HandleServerMessages);

	if(MESSAGE_TYPE_COMMAND == msg->mgs_type)
	{
			switch(msg->cmd)
			{
				case CMD_START_SIMPLE_LIVE_TEST:
					XDEBUG_MILESTONE_0(0u,"start the LLT Live Test");
					LLT_STR_MGWClientSimpleLive(client_fd, streamtype);
					break;
				case CMD_START_SIMPLE_PLAYBACK_TEST:
					XDEBUG_MILESTONE_0(0u,"start the LLT Playback Test");
					break;
				default:
					XDEBUG_MILESTONE_0(0u,"Not Valid Command");
					break;
			}		
	}
	else
	{
		XDEBUG_MILESTONE_0(0u,"Expecting Some other Message From Server");
	}
}


XSTATUS getPMTData (int client_fd,PMT_DATA * pmt)
{
	MESSAGE client_message;		/* data buffer for sending and receiving */
	int read_size;	
	XDEBUG_DEFINE_FUNC(getPMTData);

	memset(&client_message,0,sizeof(client_message));
	read_size = recv(client_fd,&client_message,sizeof(client_message),MSG_WAITALL);
			
	if(read_size <= 0)		
	{			
		XDEBUG_MILESTONE_0(0u,"Server Disconnected \n");
		return X_ERROR;		
	}		
	if(MESSAGE_TYPE_PMT_DATA != client_message.mgs_type)
	{
		XDEBUG_MILESTONE_0(0u,"expected PMT got something else");
		return X_ERROR; 
	}

	pmt->video_pid= client_message.data.pmt.video_pid;
	pmt->audio_pid = client_message.data.pmt.audio_pid;
	pmt->pcr_pid = client_message.data.pmt.pcr_pid  ;
	pmt->video_enc_type = client_message.data.pmt.video_enc_type  ;
	pmt->audio_enc_type = client_message.data.pmt.audio_enc_type  ;


	return XSTATUS_OK;
    
}

XSTATUS client_init(int streamtype)
{
	int sock_fd; 				/* client socket */
	unsigned short port ; 		/* port number client will connect to */
	struct sockaddr_in server; 	/* server address */
	MESSAGE client_message;		/* data buffer for sending and receiving */
	int read_size;	
	char GatewayIp[32];   /* REVISIT to avod Magic Number */
	XDEBUG_DEFINE_FUNC(client_init);

	/* create stream socket using TCP */	

	sock_fd = socket(AF_INET, SOCK_STREAM, 0);	
	if( sock_fd == -1 ) {
		
		XDEBUG_ERROR_0(0u, "Client Socket creation Failed");
		return XSTATUS_ERROR;	
	}	

	server.sin_family = AF_INET; /* set up the server name */
	server.sin_port = htons(TCP_PORT);	
	server.sin_addr.s_addr = inet_addr(GW_IP);	/* connect to the server */	
	LLT_MGW_GetGWIpFromSac4Cfg(GatewayIp);
	XDEBUG_MILESTONE_1(0u,"Gateway Ip = %s",GatewayIp);

	if( connect(sock_fd, &server, sizeof(server)) < 0) {
		XDEBUG_ERROR_0(0u,"Failed to connect to socket.");
		return XSTATUS_ERROR;	
	}	

	while(1)
	{
		memset(&client_message,0,sizeof(client_message));
		
		XDEBUG_MILESTONE_0(0u,"Waiting for the message from Client.......");
		
		sleep(1);
		
		read_size = recv(sock_fd,&client_message,sizeof(client_message),MSG_WAITALL);
		
		if(read_size == 0)		
		{			
			XDEBUG_MILESTONE_0(0u,"Server Disconnected \n");
			break;		
		}		
		else if(read_size == -1)
		{
			XDEBUG_ERROR_0(0u,"recv failed");
			if(errno == EBADF)
				break;
		}
		else
		{
			HandleServerMessages(sock_fd,&client_message, streamtype);
		}
	}	

	XDEBUG_MILESTONE_0(0u, "Client closed successfully"); /* successfully exit */	
}


XSTATUS server_init(int num_client)
{

	struct sockaddr_in server; 	/* server address information */	
	struct sockaddr_in client; 	/* client address information */	
	int namelen;
	int cli_sock_fd = -1; 			/* client socket */	
	static int num_client_connected = 0;
	int msgflg=IPC_CREAT|0666;	
	key_t key=1234;
	int i=0;
	XSTATUS stat = XSTATUS_ERROR;

	XDEBUG_DEFINE_FUNC(server_init);

	if(MAX_CLIENT_SUPPORTED < num_client || 0 > num_client)
	{
		XDEBUG_ERROR_0(0u, "ERROR : wrong parameter");
		return XSTATUS_ERROR;
	}
	
	server_socket_fd = socket(AF_INET, SOCK_STREAM, 0); 	
	
	if( server_socket_fd == -1 ) 
	{
		XDEBUG_ERROR_0(0u, "Socket creation Failed");
		return stat;	
	}
	else 
	{
		XDEBUG_MILESTONE_0(0u, "Socket created successfully");
	}
	
	server.sin_family = AF_INET; 			/* set up the server name */
	server.sin_port = htons(TCP_PORT);		/* use first available port number */
	server.sin_addr.s_addr = INADDR_ANY;

	/* bind server address to socket */
	if( bind(server_socket_fd, &server, sizeof( server )) < 0 ) 
	{ 
		XDEBUG_ERROR_0(0u, "bind() Error binding server.");
		return stat;	
	}	

	/* listen for a connection */
	if( listen(server_socket_fd, 1) != 0 ) 
	{
		XDEBUG_ERROR_0(0u, "listen() failed for server");		
		return stat;
	}

	while(1)
	{
		if(num_client_connected >= num_client)		
		{
			XDEBUG_MILESTONE_1(0u, "Client connected :%d",num_client_connected);		
			return XSTATUS_OK;			
		}		
		else
		{						
			namelen = sizeof(client); /* accept connection request */

			if( (cli_sock_fd = accept(server_socket_fd, &client, &namelen)) == -1) 
			{				
				XDEBUG_ERROR_0(0u,"accept() failed to accept client connection request");
				return XSTATUS_ERROR ;
			}
			
			XDEBUG_MILESTONE_1(0u,"calling create thread and MSgQ for client %d\n",cli_sock_fd);

			//Mapping for Client id and thread id.			
			for(i =0;i< MAX_CLIENT_SUPPORTED;i++)
			{
				if(client_info[i].is_used != XTRUE)
				{
					client_info[i].is_used = XTRUE;
					client_info[i].client_id = cli_sock_fd;
					client_info[i].msgQid = msgget((key + cli_sock_fd), msgflg);

					if(client_info[i].msgQid == -1)
					{
						XDEBUG_ERROR_0(0u,"msgget((key + cli_sock_fd), msgflg )) failed");
						return XSTATUS_ERROR;
					}

					XDEBUG_MILESTONE_0(0u, "MsgQ creation Successful");
					if( pthread_create( &client_info[i].thread_id, NULL , &client_connection_handler , (void*) &cli_sock_fd) < 0)
					{						
						XDEBUG_ERROR_0(0u,"could not create thread");
						return XSTATUS_ERROR;					
					}
					XDEBUG_MILESTONE_0(0u, "Thread creation Successful");
					break;
				}	
			}
			num_client_connected++;
			sleep(1);
		}
	}

	stat = XSTATUS_OK;
	XDEBUG_MILESTONE_0(0u, "Server Intilization done.");
	return stat;
}


void client_connection_handler(void *socket_desc)
{

	XDEBUG_DEFINE_FUNC(client_connection_handler);

	XSTATUS stat = XSTATUS_ERROR;

	MESSAGE_QUEUE_BUFFER msg_buf;
	int msg_len = 0;
	int i =0;

	/* Get the socket descriptor */
	int socket_fd = *(int*)socket_desc;
	
	int msgQid = -1;
	int read_size;   

	/* Get the msgQid */
	for(i =0;i< MAX_CLIENT_SUPPORTED;i++)	
	{
		if(client_info[i].client_id == socket_fd)
		{
			msgQid = client_info[i].msgQid;
		}
	}

	while(1)
	{
		/* Wait for Message from Server to Start Test */
		memset(&msg_buf,0x0,sizeof(MESSAGE_QUEUE_BUFFER));

		msg_len = sizeof(MESSAGE_QUEUE_BUFFER) - sizeof(msg_buf.msg_type);

		if(msgrcv(msgQid,&msg_buf,msg_len,MESSAGE_TEST_START,0) < 0)
		{
			XDEBUG_ERROR_1(0u,"msgrcv failed with error: %s\n",strerror(errno));
		}
		else
		{
			XDEBUG_MILESTONE_2(0u, "Message Received: Run test %d for stream %d",
				msg_buf.u.test_param.test_to_run,msg_buf.u.test_param.streamtype);

			switch(msg_buf.u.test_param.test_to_run)
			{
				case TEST_SIMPLE_LIVE:
					XDEBUG_MILESTONE_0(0u, "Running TEST_LIVE_CONNECTION");
					sendCommand(socket_fd,CMD_START_SIMPLE_LIVE_TEST);
					stat = LLT_STR_GatewaySimpleLive(msg_buf.u.test_param.streamtype,socket_fd);
					break;

				case TEST_PLAYBACK_CONNECTION:
					XDEBUG_MILESTONE_0(0u, "Running TEST_PLAYBACK_CONNECTION");
					stat = LLT_GW_PLAYBACK(socket_fd,msg_buf.u.test_param.streamtype);
					break;
					
				default:
					XDEBUG_MILESTONE_0(0u, "Something Wrong the test id is not correct");
					break;
			}

			/*Send the Test result to LLT Main thread*/
			memset(&msg_buf,0x0,sizeof(MESSAGE_QUEUE_BUFFER));
				
			msg_buf.msg_type = MESSAGE_TEST_RESULT;
			msg_buf.u.result = stat;

			msg_len = sizeof(MESSAGE_QUEUE_BUFFER) - sizeof(msg_buf.msg_type);

			if (msgsnd(server_msgQid, &msg_buf, msg_len, IPC_NOWAIT) == -1)
			{ 	   
				 XDEBUG_ERROR_1(0u,"msgsnd failed with error: %d\n", errno);
	       		 return XSTATUS_ERROR;
			} 	
			else   
			{   
				XDEBUG_MILESTONE_1(0u, "Test result send to server %d is Suceess",stat);				
			}
		}
	}
}

XSTATUS LLT_GW_LIVE(int sock_fd,int streamtype)
{

	XDEBUG_DEFINE_FUNC(LLT_GW_LIVE);

	XSTATUS stat = XSTATUS_ERROR;

	XDEBUG_MILESTONE_0(0u, "Yahoo I am in LLT_GW_LIVE Function");

	//Start Test to client 
	//Get/Set PMT/cmd_id etc

	return XSTATUS_OK;
	
}

XSTATUS LLT_GW_PLAYBACK(int sock_fd,int streamtype)
{

	XDEBUG_DEFINE_FUNC(LLT_GW_PLAYBACK);

	XSTATUS stat = XSTATUS_ERROR;

	XDEBUG_MILESTONE_0(0u, "Yahoo I am in LLT_GW_PLAYBACK Function");


	//Start Test to client 
	//Get/Set PMT/cmd_id etc
	return XSTATUS_OK;
}

XSTATUS PrepareGWInfrastructure(void)
{

	XDEBUG_DEFINE_FUNC(PrepareGWInfrastructure);

	XSTATUS stat = XSTATUS_ERROR;
	int msgflg=IPC_CREAT|0666;	
	key_t server_key=1596;

	if(is_GW_Infrastructure_Prepared == XTRUE)
		return XSTATUS_OK;

	/*Start the server, if not already started */
	stat = server_init(MAX_CLIENT_SUPPORTED);
	if(stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_0(0u,"server_init Failed.........");
		return XSTATUS_ERROR;
	}

	/*Create Message Q for LLT Thread for communicating to client thread.*/
	server_msgQid = msgget(server_key,msgflg);

    if (server_msgQid == -1) 
	{
       XDEBUG_ERROR_1(0u,"msgget failed with error: %d\n", errno);
        return XSTATUS_ERROR;
    }

	XDEBUG_MILESTONE_0(0u, "Message Q is Created");
	
	is_GW_Infrastructure_Prepared = XTRUE;

	return XSTATUS_OK;

}
XSTATUS LLT_GW_TEST(GW_TEST_PARAM *test_param,int number_of_client)
{

	XDEBUG_DEFINE_FUNC(LLT_GW_LIVE);

	XSTATUS stat = XSTATUS_ERROR;
	int result = XSTATUS_OK;
	int i=0,j=0;
	MESSAGE_QUEUE_BUFFER msg_buf;
	int msg_len;

	ULONG timeTickPerSecond = X_NDS_OS_Time_Tick_Per_Sec();
	ULONG testStartTime = X_NDS_OS_Get_Time_In_Ticks();

	XDEBUG_MILESTONE_0(0u, "==================================================================================" );
	XDEBUG_MILESTONE_0(0u, "Test LLT_GW_TEST starting..."														);
	XDEBUG_MILESTONE_0(0u, "==================================================================================" );

	
	stat = PrepareGWInfrastructure();
	XERR_GO(stat == XSTATUS_OK);

	/*Send message to client thread to start test */
	XDEBUG_MILESTONE_0(0u, "Client are connected now send Message to client thread for starting Test");

	for (i=0,j=0;((i < MAX_CLIENT_SUPPORTED) && (j < number_of_client));i++)
	{	
		if(client_info[i].is_used == XTRUE)
		{
			memset(&msg_buf,0x0,sizeof(MESSAGE_QUEUE_BUFFER));
			
			msg_buf.msg_type = MESSAGE_TEST_START;
			msg_buf.u.test_param.test_to_run = test_param[i].type_of_test;
			msg_buf.u.test_param.streamtype = test_param[i].streamtype;

			msg_len = sizeof(MESSAGE_QUEUE_BUFFER) - sizeof(msg_buf.msg_type);

			if (msgsnd(client_info[i].msgQid, &msg_buf, msg_len, IPC_NOWAIT) == -1)
			{ 	   
				 XDEBUG_ERROR_1(0u,"msgsnd failed with error: %d\n", errno);
       			 return XSTATUS_ERROR;
			} 	
			else   
			{   
				XDEBUG_MILESTONE_3(0u, "Message ***%d***%d** send to client %d is Suceess",
					test_param[i].streamtype,test_param[i].type_of_test,client_info[i].client_id);				
			}
			j++;
		}
	}	
	
	//Wait for Result from Client
	for (j=0;j < number_of_client;j++)
	{
		/*Recieve Message from client */
		memset(&msg_buf,0x0,sizeof(MESSAGE_QUEUE_BUFFER));

		msg_len = sizeof(MESSAGE_QUEUE_BUFFER) - sizeof(msg_buf.msg_type);
		
		if(msgrcv(server_msgQid,&msg_buf,msg_len,MESSAGE_TEST_RESULT,0))
		{
			XDEBUG_ERROR_1(0u,"msgrcv failed with error: %s\n",strerror(errno));
		}
		else
		{
			if(msg_buf.u.result == GW_TEST_FAILED)
			{
				 result = XSTATUS_ERROR;
				 XDEBUG_ERROR_0(0u,"TEST FAIL FOR GW CLIENT");
			}
		}
	}

	if(result == XSTATUS_ERROR){
		stat = XSTATUS_ERROR;
	}
	else {
		stat = XSTATUS_OK;
	}
	
	XDEBUG_EXIT_POINT_N:

	XDEBUG_MILESTONE_0(0u, "==================================================================================" );
	XDEBUG_MILESTONE_2(0u, "Test LLT_GW_TEST run for duration : %u seconds == %d minutes ",( (X_NDS_OS_Get_Time_In_Ticks()- testStartTime) / timeTickPerSecond),(( (X_NDS_OS_Get_Time_In_Ticks()- testStartTime) / timeTickPerSecond) / SEC_PER_MIN) );
	XDEBUG_MILESTONE_0(0u, "==================================================================================" );

	if (stat == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		XDEBUG_MILESTONE_0(0u, "Test LLT_GW_TEST passed successfully");
		XDEBUG_MILESTONE_0(0u, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		return XSTATUS_OK;
	}
	else
	{
		XDEBUG_MILESTONE_0(0u, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		XDEBUG_ERROR_0(0u, "Test LLT_GW_TEST failed! Search log for more details");
		XDEBUG_MILESTONE_0(0u, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		return XSTATUS_ERROR;
	}

}
XSTATUS getSessionId (int client_fd,uint32_t * SesId)
{
	MESSAGE client_message;		/* data buffer for sending and receiving */
	int read_size;	
	XDEBUG_DEFINE_FUNC(getSessionId);

	memset(&client_message,0,sizeof(client_message));
	read_size = recv(client_fd,(char *)&client_message,sizeof(MESSAGE),MSG_WAITALL);
	if(read_size <= 0)		
	{			
		XDEBUG_MILESTONE_0(0u,"Server Disconnected ");
		return X_ERROR;		
	}		
	if(MESSAGE_TYPE_SESSION_ID != client_message.mgs_type)
	{
		XDEBUG_MILESTONE_0(0u,"expected Session ID got something else");
		return X_ERROR; 
	}
	*SesId= client_message.data.sessionId;
	return XSTATUS_OK;
    
}

XSTATUS sendSessionId (int client_fd,uint32_t SesId)
{
    MESSAGE msg;
	int sent_size;
	XDEBUG_DEFINE_FUNC(sendSessionId);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    }

    msg.mgs_type = MESSAGE_TYPE_SESSION_ID;
    msg.cmd = COMMAND_NOT_VALID;
    msg.payload_length = 0;
	msg.data.sessionId = SesId;

	sent_size = send(client_fd,(char *)&msg, sizeof(MESSAGE),0);

	if( sent_size <= 0)
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
    
}
XSTATUS getLicenseData (int client_fd,LLT_DRM_LicenseData * Ldata)
{
	MESSAGE client_message;		/* data buffer for sending and receiving */
	int read_size;	
	XDEBUG_DEFINE_FUNC(getLicenseData);

	memset(&client_message,0,sizeof(client_message));
	read_size = recv(client_fd,&client_message,sizeof(client_message),MSG_WAITALL);
			
	if(read_size <= 0)		
	{			
		XDEBUG_MILESTONE_0(0u,"Server Disconnected \n");
		return X_ERROR;		
	}		
	if(MESSAGE_TYPE_LICENSE_DATA != client_message.mgs_type)
	{
		XDEBUG_MILESTONE_0(0u,"expected License data got something else");
		return X_ERROR; 
	}
	memcpy(Ldata,&client_message.data.LicensData, sizeof(LLT_DRM_LicenseData) );
	return XSTATUS_OK;
}

XSTATUS sendLicenseData (int client_fd,LLT_DRM_LicenseData * Ldata)
{
    MESSAGE msg;
	
	XDEBUG_DEFINE_FUNC(sendLicenseData);
	
    if(client_fd <= 0)
    {
        XDEBUG_ERROR_0(0u,"ERROR : Message is not proper");
        return XSTATUS_ERROR;
    }

    msg.mgs_type = MESSAGE_TYPE_LICENSE_DATA;
    msg.cmd = COMMAND_NOT_VALID;
    msg.payload_length = 0;
	//msg.data.sessionId = SesId;
	memcpy(&msg.data.LicensData,Ldata, sizeof(LLT_DRM_LicenseData) );	
		
	if( -1 == send(client_fd,(char *)&msg, sizeof(msg),0))
	{
		XDEBUG_ERROR_0(0u,"Failed to send Message");
		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
    
}

#endif /* LLT_MGW */
