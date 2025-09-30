// IntegrationTrigger.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <windows.h>
#include <WinSock.h> 
#include <conio.h>
#include <process.h>
#include <stdio.h>

using namespace std;
using namespace xArchiver;


/******************************************************
*	STATIC VARIABLES DECLARATION
******************************************************/
static const char REMOTE_ADDR[]="127.0.0.1";
static const char LOCAL_ADDR[]="127.0.0.1";
static const unsigned short REMOTE_PORT = CLIENT_HANDSHAKE_PORT;
static const unsigned short LOCAL_PORT = 0;
static const tSessionID CLIENT_ID = 0x12345678;
static const unsigned short CLIENT_REQ = 0xEEFF;
static const unsigned long NOMINAL_TM = 0x11223344;
static const unsigned short SERVICE_KEY = 0x5566;
static const unsigned short START_GUARD_TIME = 0x7788;
static const unsigned short END_GUARD_TIME = 0x99AA;
static const unsigned char REC_TITLE[]="Matrix";
static const unsigned char LOCAL_FOLDER[]="xxx/yyy";
static const unsigned long CATALOG_HANDLE = 0xAABBCCDD;
static const unsigned short PROGRAM_HANDLE = 0xEEFF;
static const unsigned int MAX_MESSAGE_SIZE = 512;
static const unsigned int SOCKET_COUNT = 8;
static SOCKET sd[SOCKET_COUNT];         /* socket descriptors                  */
static const unsigned short MAX_FILE_SIZE = 300;
static char fileContentStr[MAX_FILE_SIZE];

static const unsigned int MAX_ENTRIES = 100;
static const unsigned int MAX_TITLE_LENGTH = 41;

typedef struct input_data_{
	unsigned char contentId[MAX_TITLE_LENGTH];
	tSessionID clientId;
	unsigned long nominalTime;
	unsigned short serviceKey;
	unsigned char title[MAX_TITLE_LENGTH];
	bool upload;
	bool sharing;
} input_data;

/******************************************************
*	STATIC FUNTIONS DECLARATION
******************************************************/

static int CheckProtocol(input_data);
static void Trigger(input_data in_data, MessageOpCode OpCode);
static void StartSockets();
static int rcvSend(int recvPort, int sendPort, char optCode);


void error(const char* msg) {
	cerr << msg << endl << WSAGetLastError() << endl;
	WSACleanup();
	exit(1);
}

int _tmain(int argc, _TCHAR* argv[])
{
	input_data in_data[MAX_ENTRIES];
	WSADATA wsaData;
	int status=0,index=0,entry_count=0,final_status=0;
	MessageOpCode OpCode;
	
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	//Start all 6 sockets
	StartSockets();


	/***********************************************
	***************    T E S T S    ****************
	***********************************************/

	//get command and data
	in_data[0].upload = true;
	in_data[0].sharing = false;
	in_data[0].clientId = CLIENT_ID;
	in_data[0].nominalTime = NOMINAL_TM;
	in_data[0].serviceKey = SERVICE_KEY;
	strcpy((char*)in_data[0].title,"Matrix");
	strcpy((char*)in_data[0].contentId,"CID_Matrix");

	in_data[1].upload = true;
	in_data[1].sharing = false;
	in_data[1].clientId = CLIENT_ID;
	in_data[1].nominalTime = 222444;
	in_data[1].serviceKey = 11;
	strcpy((char*)in_data[1].title,"The Simpsons");
	strcpy((char*)in_data[1].contentId,"CID_The_Simpsons");

	in_data[2].upload = true;
	in_data[2].sharing = false;
	in_data[2].clientId = CLIENT_ID;
	in_data[2].nominalTime = 111333;
	in_data[2].serviceKey = 834;
	strcpy((char*)in_data[2].title,"Friends");
	strcpy((char*)in_data[2].contentId,"CID_Friends");
	
	/*in_data[1].upload = false;
	in_data[1].sharing = false;
	in_data[1].clientId = CLIENT_ID;
	in_data[1].nominalTime = NOMINAL_TM;
	in_data[1].serviceKey = SERVICE_KEY;
	strcpy((char*)in_data[1].title,"Matrix");*/

	in_data[3].upload = true;
	in_data[3].sharing = true;
	in_data[3].clientId = 9865;
	in_data[3].nominalTime = 111333;
	in_data[3].serviceKey = 834;
	strcpy((char*)in_data[3].title,"Friends");
	strcpy((char*)in_data[3].contentId,"CID_Friends");
	entry_count = 3;

	//entry_count = 0;
	while (index<=entry_count) {
		//execute it
		if (in_data[index].upload) {
			OpCode = MSG_UPLOAD_TRIGGER;
		}
		else {
			OpCode = MSG_DOWNLOAD_TRIGGER;
		}
		Trigger(in_data[index],OpCode);
		//Sleep(1000);
		status = CheckProtocol(in_data[index]);	
		if (0 != status) {
			printf("\n************* Upload %d FAILED!!! *************\n\n",index);
			final_status = 1;
		}
		//Get next line
		index++;
	}

	WSACleanup();

	if (0==final_status) {
		printf("\n\n\n************* ALL TESTS PASSED ****************\n\n\n");
		return 0;
	}
	else {
		return 1;
	}
}


void StartSockets()
{
	int i;
	struct sockaddr_in sad; /* structure to hold server's address  */
	struct sockaddr_in dest_addr;   // will hold the destination addr

	memset((char *)&sad,0,sizeof(sad)); /* clear sockaddr structure */
	sad.sin_family = AF_INET;         /* set family to Internet     */
	sad.sin_addr.s_addr = INADDR_ANY; /* set the local IP address   */	

	dest_addr.sin_family = AF_INET;          // host byte order
	dest_addr.sin_addr.s_addr = inet_addr(LOCAL_ADDR);
	memset(&(dest_addr.sin_zero), '\0', 8);  // zero the rest of the struct

	for(i=0; i<SOCKET_COUNT; i++) {
		sd[i] = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (sd[i] < 0) {
			error("socket creation failed"); 
		}

		if ((i==0) || (i>=5)) {  //Listeners
			sad.sin_port = htons((u_short)(SERVER_PORT+i)); //Starting from 9090 to 9095
			/* Bind a local address to the socket */
			if (bind(sd[i], (struct sockaddr *)&sad, sizeof(sad)) < 0) {
				error("bind failed");
			}
		}
		else {  //Send message destination
			dest_addr.sin_port = htons(SERVER_PORT+i);   // short, network byte order
			if (connect(sd[i], (struct sockaddr*)&dest_addr, sizeof(dest_addr)) < 0) {
				error("connect failed");
			}
		}
	}	
}

//Proxy
static int rcvSend(int recvPort, int sendPort, char optCode)
{
	char buff[MAX_MESSAGE_SIZE];
	int n,length;
	
	printf("Receive from: %d, send to:%d, optCode=%d\n",recvPort,sendPort,optCode);
	length = recv(sd[recvPort], (char*)buff, sizeof(buff), 0);
	if (length <= 0) {
		printf("Receive failed\n");
		return 1;
	}
	if (optCode != buff[0]) {
		printf("Different optCode (%d/%d)",optCode,buff[0]);
		return 1;
	}
	n = send(sd[sendPort], (char*)buff, length, 0);
	if (n <= 0) {
		printf("send failed\n");
		return 1;
	}
	return 0;
}

//Trigger xarchiver client to upload
static void Trigger(input_data in_data, MessageOpCode OpCode)
{
	ConnPoint localCP(LOCAL_ADDR, LOCAL_PORT);
	ConnPoint remoteCP(REMOTE_ADDR, REMOTE_PORT);
	Connection conn(localCP, remoteCP, NULL);

	Message msgUpReq(in_data.clientId, OpCode);
	msgUpReq.setUShortProp(PROP_CLIENT_REQ, CLIENT_REQ);
	msgUpReq.setStringProp(PROP_CONTENT_ID, Message::strDuplicate(in_data.contentId));
	msgUpReq.setULongProp(PROP_NOMINAL_TIME, in_data.nominalTime);	
	msgUpReq.setUShortProp(PROP_SERVICE_KEY, in_data.serviceKey);
	msgUpReq.setUShortProp(PROP_START_GUARD_TIME, START_GUARD_TIME);
	msgUpReq.setUShortProp(PROP_END_GUARD_TIME, END_GUARD_TIME);
	msgUpReq.setStringProp(PROP_REC_TITLE, Message::strDuplicate(in_data.title));
	msgUpReq.setStringProp(PROP_LOCAL_FOLDER, Message::strDuplicate(LOCAL_FOLDER));
	msgUpReq.setULongProp(PROP_CATALOG_HANDLE, CATALOG_HANDLE);
	msgUpReq.setUShortProp(PROP_PROGRAM_HANDLE, PROGRAM_HANDLE);
	if (!conn.sendMessage(msgUpReq)) {
		error("send error"); 
	}
}


#define PORT_COUNT 4
const unsigned short SERVER_PORT_TEST = (SERVER_PORT - SERVER_PORT); //9090
const unsigned short CLIENT_HANDSHAKE_PORT_TEST = (CLIENT_HANDSHAKE_PORT - SERVER_PORT); //9091
const unsigned short CLIENT_UPLOAD_PORT_TEST = (CLIENT_UPLOAD_PORT - SERVER_PORT); //9092
const unsigned short CLIENT_DOWNLOAD_PORT_TEST = (CLIENT_DOWNLOAD_PORT - SERVER_PORT); //9093

const unsigned short SERVER_PROXY = (SERVER_PORT_TEST + PORT_COUNT); //9094
const unsigned short CLIENT_HANDSHAKE_PROXY = CLIENT_HANDSHAKE_PORT_TEST + PORT_COUNT; //9095
const unsigned short CLIENT_UPLOAD_PROXY = CLIENT_UPLOAD_PORT_TEST + PORT_COUNT; //9096
const unsigned short CLIENT_DOWNLOAD_PROXY = (CLIENT_DOWNLOAD_PORT_TEST + PORT_COUNT); //9097

static int CheckProtocol(input_data in_data)
{
	int stat = 0;
	if (in_data.upload) {
		stat = rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_UPLOAD_REQUEST);
		stat |= rcvSend(CLIENT_HANDSHAKE_PROXY, CLIENT_HANDSHAKE_PORT_TEST, MSG_SESSION_START);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		if (false == in_data.sharing) {
			stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_UPLOAD_CHUNK);
			stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
			stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		}
		stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_UPLOAD_METADATA);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_SESSION_COMPLETE);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
	}
	else {
		stat = rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_DOWNLOAD_REQUEST);
		stat |= rcvSend(CLIENT_HANDSHAKE_PROXY, CLIENT_HANDSHAKE_PORT_TEST, MSG_SESSION_START);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_DOWNLOAD_METADATA);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_DOWNLOAD_CHUNK);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
		stat |= rcvSend(CLIENT_UPLOAD_PROXY, CLIENT_UPLOAD_PORT_TEST, MSG_SESSION_COMPLETE);
		stat |= rcvSend(SERVER_PORT_TEST, SERVER_PROXY, MSG_ACK);
	}
	return stat;
}



/*
DWORD WINAPI ThreadFunc( LPVOID lpParam ) 
{ 
	int status=0;

	return status; 
} 

DWORD dwThreadId, dwThrdParam = 1; 
HANDLE hThread; 

hThread = CreateThread( NULL,                        // default security attributes 
	0,                           // use default stack size  
	ThreadFunc,                  // thread function 
	&dwThrdParam,                // argument to thread function 
	0,                           // use default creation flags 
	&dwThreadId);                // returns the thread identifier 

CloseHandle( hThread );

*/