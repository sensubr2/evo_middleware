#include <cstdio>
#include "socketprog.hpp"
#include <iostream>
#ifdef WIN32
#include "winsock2.h"
#include <windows.h>
// Need to link with Ws2_32.lib
#pragma comment(lib, "Ws2_32.lib")

#else
#include <pthread.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>
#endif

using namespace std;
/* 
* This program receives 3 parameters: 
* 1. number of times one like the application to run.
* 2. the IP to which we should connect
* 3. the port to which the connection should be made.
* notice that their is a delay between send requests. 
*/

SocketAPI::SocketAPI(CONNECTION_CB cb, char *i_port, char *i_ip)
{
#ifdef WIN32
/* Shali's code
// Initialize Winsock */
/* 	WSADATA wsaData; */

/* 	if (WSAStartup(MAKEWORD(2,2), &wsaData)!= NO_ERROR) */
/* 	{ */
/* 		printf("Error at WSAStartup()\n"); */
/* 		return;  */
/* 	} */

/* 	//---------------------- */
/* 	// Create a SOCKET for connecting to server */

/* 	sockaddr_in clientService;  */
/* 	clientService.sin_family = AF_INET; */
/* 	clientService.sin_addr.s_addr = inet_addr(i_ip); */
/* 	clientService.sin_port = htons(atoi(i_port)); */
/* 	m_socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); */

/* 	if (m_socket_fd == INVALID_SOCKET) { */
/* 		printf("Error at socket(%ld): \n", WSAGetLastError()); */
/* 		return; */
/* 	} */


/* 	if (connect(m_socket_fd, (SOCKADDR*) &clientService, sizeof(clientService) ) == SOCKET_ERROR) */
/* 	{ */
/* 		printf( "Failed to connect.\n %d",errno ); */
/* 		return; */
/* 	} */

/* copied code from some msdn site, but never thest it. */
    //----------------------
    // Initialize Winsock.
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != NO_ERROR) {
	wprintf(L"WSAStartup failed with error: %ld\n", iResult);
	return 1;
    }
    //----------------------
    // Create a SOCKET for listening for
    // incoming connection requests.
    SOCKET ListenSocket;
    ListenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (ListenSocket == INVALID_SOCKET) {
	wprintf(L"socket failed with error: %ld\n", WSAGetLastError());
	WSACleanup();
	return 1;
    }
    //----------------------
    // The sockaddr_in structure specifies the address family,
    // IP address, and port for the socket that is being bound.
    sockaddr_in service;
    service.sin_family = AF_INET;
    service.sin_addr.s_addr = inet_addr("127.0.0.1");
    service.sin_port = htons(27015);
    
    if (bind(ListenSocket,
	     (SOCKADDR *) & service, sizeof (service)) == SOCKET_ERROR) {
	wprintf(L"bind failed with error: %ld\n", WSAGetLastError());
	closesocket(ListenSocket);
	WSACleanup();
	return 1;
    }
    //----------------------
    // Listen for incoming connection requests.
    // on the created socket
    if (listen(ListenSocket, 1) == SOCKET_ERROR) {
	wprintf(L"listen failed with error: %ld\n", WSAGetLastError());
	closesocket(ListenSocket);
	WSACleanup();
	return 1;
    }
    //----------------------
    // Create a SOCKET for accepting incoming requests.
    SOCKET AcceptSocket;
    wprintf(L"Waiting for client to connect...\n");

    //----------------------
    // Accept the connection.
    AcceptSocket = accept(ListenSocket, NULL, NULL);
    if (AcceptSocket == INVALID_SOCKET) {
	wprintf(L"accept failed with error: %ld\n", WSAGetLastError());
	closesocket(ListenSocket);
	WSACleanup();
	return 1;
    } else
	wprintf(L"Client connected.\n");
    
    // No longer need server socket
    closesocket(ListenSocket);
    
    WSACleanup();
    return 0;




#else
	struct sockaddr_in my_addr;
	struct sockaddr_storage their_addr;
	socklen_t sin_size;
	pthread_t tid1;
	int client_socket_fd;

	m_listen_sock_fd = socket(PF_INET, SOCK_STREAM, 0);
	my_addr.sin_family = AF_INET;
	my_addr.sin_port = htons(atoi(i_port)); // short, network byte order
	my_addr.sin_addr.s_addr = INADDR_ANY ; /* inet_addr("10.45.5.125"); */
	memset(my_addr.sin_zero, '\0', sizeof my_addr.sin_zero);
	if (bind(m_listen_sock_fd, (struct sockaddr *)&my_addr, sizeof my_addr) == -1)	
	{
		close(m_listen_sock_fd);
		perror("server: bind");
		exit (1);
	}
	if (listen(m_listen_sock_fd, 2) == -1) {
		perror("listen");
		exit(1);
	}
	sin_size = sizeof their_addr;

	while (1)
	{
	    printf("server: waiting for connections...\n");
	    client_socket_fd = accept(m_listen_sock_fd, (struct sockaddr *)&their_addr, &sin_size);
	    if (client_socket_fd == -1) {
		perror("accept");
	    }
	    printf("server: got connection on socket %d\n", client_socket_fd);
	    pthread_create(&tid1, NULL, cb, (void*)client_socket_fd);
	}

#endif

	cout<<"Connected to server.\n";
}

int SocketAPI::sendOverTheNet (int socket_fd, char *i_buf, int i_len) {
	int stat = 0 ; 
	int bytes_counter = 0 ; 	
	
/* 	printf("going to send %d bytes on socket %d \n", i_len, socket_fd); */
	while(bytes_counter < i_len)
	{
		stat = send(socket_fd,i_buf,i_len,0); 

		if((stat < i_len) && stat > 0 )
		{	
			printf("send only %d len \n",stat);
		}
		if(stat < 0 )
		{
			printf("send ended with status %d\n",stat);
			break;	
		}
		bytes_counter+=stat; 
	}
/* 	printf("finished to send %d on socket=%d\n", bytes_counter, socket_fd); */
	return bytes_counter;
}
int SocketAPI::recvFromNet(int socket_fd, char *i_buf , int i_len)
{
	int bytes_counter =0 ; 
	int num_bytes; 
	printf("start recv from socket %d i_len=%d \n", socket_fd, i_len );
	while(bytes_counter < i_len)
	{	
		if ((num_bytes = recv(socket_fd, i_buf + bytes_counter, i_len-bytes_counter, 0)) == -1) 
		{
			perror("recv error");
			break;
		}
		if(num_bytes == 0 )
		{
			printf("received no bytes \n");
			break;
		}
		bytes_counter += num_bytes;
	}
	printf("received %d bytes from socket=%d\n", bytes_counter, socket_fd);
	return bytes_counter;
}
SocketAPI::~SocketAPI()
{
	cout<<"closing the socket \n";
#ifdef WIN32
	closesocket(m_socket_fd);
	WSACleanup();
#else
	close (m_listen_sock_fd);
#endif
}
