/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

/* Description : simple simulator of a HTTP server */

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdarg.h>
#include <pthread.h>
//#include <errno.h>
#include <fcntl.h>

#define HTTP_LOCAL_PORT 17000

#define RCV_BUFFER_LEN	2048U
#define SND_BUFFER_LEN  4096U

#define PATH_PREFIX     "/tmp/"
#define FILE_PATH_LEN   128U

/********************************************************************************************************/

#define TAG_OK  \
        "HTTP/1.1 200 OK\r\n"

#define TAG_INTERNAL_SERVER_ERROR  \
        "HTTP/1.1 500 Internal Server Error\r\n"

#define TAG_BAD_REQUEST  \
        "HTTP/1.1 400 Bad Request\r\n"

#define TAG_NOT_AUTHORIZED  \
        "HTTP/1.1 401 Not Authorized \r\n"

#define TAG_FORBIDDEN  \
        "HTTP/1.1 403 Forbidden \r\n"

#define TAG_NOT_FOUND  \
        "HTTP/1.1 404 Not Found \r\n"

#define TAG_NOT_ALLOWED \
        "HTTP/1.1 405 Method Not Allowed \r\n"

#define TAG_OK  \
        "HTTP/1.1 200 OK\r\n"

#define CONTENT_TYPE_HEADER  \
        "CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n"

#define SERVER_HEADER  \
        "SERVER: UPnP test server UPnP/1.1 1/0\r\n"

#define SID_HEADER \
		"SID: uuid:88e26db4-1dd2-11b2-9cea-8b001d4dcc3a\r\n"

#define TIMEOUT_HEADER \
		"TIMEOUT: Second-45\r\n"

#define TAG_NOTIFY_MCAST "NOTIFY * HTTP/1.1\r\n"
#define TAG_NOTIFY "NOTIFY / HTTP/1.1\r\n"
#define HEADER_MULTICAST_HOST "HOST: 239.255.255.250:1900\r\n"
#define CACHE_CONTROL_HEADER "CACHE-CONTROL: max-age=1800\r\n"
#define LOCATION_HEADER "LOCATION: http://172.21.136.140:49153/devicedesc3.xml\r\n"
#define OPT_HEADER "OPT: \"http://schemas.upnp.org/upnp/1/0/\"; ns=01\r\n"
#define NLS_HEADER "01-NLS: d420e3d8-1dd1-11b2-a740-ae1b8541dd2b\r\n"

#define NT_HEADER "NT: upnp:event\r\n"
#define NTS_HEADER_PROPCHANGE "NTS: upnp:propchange\r\n"
//#define NT_HEADER "NT: urn:schemas-upnp-org:service:servicecontrol:1\r\n"
#define NTS_HEADER_ALIVE "NTS: ssdp:alive\r\n"
//#define USERAGENT_HEADER "USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n"
#define USN_HEADER "USN: uuid:Upnp-ServiceDevice-1_0-1234567890001::urn:schemas-upnp-org:service:servicecontrol:1\r\n"
#define SEQ_HEADER "SEQ: 0\r\n"

#define SUBSCRIBE_RESPONSE_OK \
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				SID_HEADER \
				TIMEOUT_HEADER \
				"\r\n"

#define SUBSCRIBE_RESPONSE_NO_SID \
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				TIMEOUT_HEADER \
				"\r\n"

#define SUBSCRIBE_RESPONSE_EMPTY_SID \
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				"SID:\r\n" \
				TIMEOUT_HEADER \
				"\r\n"

#define SUBSCRIBE_RESPONSE_NO_TIMEOUT\
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				SID_HEADER \
				"\r\n"

#define SUBSCRIBE_RESPONSE_EMPTY_TIMEOUT \
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				SID_HEADER \
				"TIMEOUT:\r\n" \
				"\r\n"

#define SUBSCRIBE_RESPONSE_WRONG_TIMEOUT \
				TAG_OK \
				CONTENT_TYPE_HEADER \
				SERVER_HEADER \
				SID_HEADER \
				"TIMEOUT: AAAAAAAAA-45\r\n" \
				"\r\n"

#define SSDP_MSG \
	TAG_NOTIFY_MCAST \
	HEADER_MULTICAST_HOST \
	CACHE_CONTROL_HEADER \
	LOCATION_HEADER \
	OPT_HEADER \
	NLS_HEADER \
	NT_HEADER \
	NTS_HEADER_ALIVE \
	USN_HEADER \
	"\r\n"

#define TAG_NOTIFY_MCAST "NOTIFY * HTTP/1.1\r\n"
#define HEADER_MULTICAST_HOST "HOST: 239.255.255.250:1900\r\n"
#define CACHE_CONTROL_HEADER "CACHE-CONTROL: max-age=1800\r\n"
#define LOCATION_HEADER "LOCATION: http://172.21.136.140:49153/devicedesc3.xml\r\n"
#define OPT_HEADER "OPT: \"http://schemas.upnp.org/upnp/1/0/\"; ns=01\r\n"
#define NLS_HEADER "01-NLS: d420e3d8-1dd1-11b2-a740-ae1b8541dd2b\r\n"
#define NT_HEADER "NT: upnp:event\r\n"
#define NTS_HEADER_PROPCHANGE "NTS: upnp:propchange\r\n"
//#define NT_HEADER "NT: urn:schemas-upnp-org:service:servicecontrol:1\r\n"
#define NTS_HEADER_ALIVE "NTS: ssdp:alive\r\n"
//#define USERAGENT_HEADER "USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n"
#define USN_HEADER "USN: uuid:Upnp-ServiceDevice-1_0-1234567890001::urn:schemas-upnp-org:service:servicecontrol:1\r\n"
#define SEQ_HEADER "SEQ: 0\r\n"

#define CONTINUE_PACKET \
            "HTTP/1.1 100 Continue\r\n" \
            "Date: Wed, 21 Sep 2011 08:32:03 GMT\r\n\r\n"

#define GENA_NOTIFY_OK  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			NT_HEADER \
			SID_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_NO_SID  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			NT_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"


#define GENA_NOTIFY_EMPTY_SID  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			NT_HEADER \
			"SID:\r\n" \
			SEQ_HEADER \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_EMPTY_SEQ  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			NT_HEADER \
			SID_HEADER \
			"SEQ:\r\n" \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_EMPTY_NT  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			"NT:\r\n" \
			SID_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_EMPTY_NTS  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			"NTS:\r\n" \
			NT_HEADER \
			SID_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"


#define GENA_NOTIFY_NO_SEQ  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			NT_HEADER \
			SID_HEADER \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_NO_NT  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NTS_HEADER_PROPCHANGE \
			SID_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"

#define GENA_NOTIFY_NO_NTS  \
			TAG_NOTIFY \
			"HOST: 172.21.136.140:49153\r\n" \
			CONTENT_TYPE_HEADER \
			"CONTENT-LENGTH: %d\r\n" \
			NT_HEADER \
			SID_HEADER \
			SEQ_HEADER \
			"\r\n"  \
			"%s"

#define SOAP_RESPONSE_NO_ENVELOPPE \
		TAG_OK \
	    CONTENT_TYPE_HEADER \
	    SERVER_HEADER \
	    "\r\n"

#define SOAP_RESPONSE_METHOD_NOT_ALLOWED \
		TAG_NOT_ALLOWED \
	    CONTENT_TYPE_HEADER \
	    SERVER_HEADER \
	    "\r\n"

#define SOAP_RESPONSE_INTERNAL_ERROR \
		TAG_INTERNAL_SERVER_ERROR \
		CONTENT_TYPE_HEADER \
		SERVER_HEADER \
		"Date: Tue, 19 Jun 2012 12:58:12 GMT\r\n" \
		"Content-Length: 557\r\n\r\n" \
		"<s:Envelope\r\n" \
		"   xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\"\r\n" \
		"   s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"   <s:Body>\r\n" \
		"      <s:Fault>\r\n" \
		"         <faultcode>s:Client</faultcode>\r\n" \
		"         <faultstring>UPnPError</faultstring>\r\n" \
		"            <detail>\r\n" \
		"               <UPnPError xmlns=\"urn:schemas-upnp-org:control-1-0\">\r\n" \
		"                  <errorCode>501</errorCode>\r\n" \
		"                  <errorDescription>Action Failed</errorDescription>\r\n" \
		"               </UPnPError>\r\n" \
		"            </detail>\r\n" \
		"      </s:Fault>\r\n" \
		"   </s:Body>\r\n" \
		"</s:Envelope>"

static char gena_notification_propertyset[] = "<e:propertyset xmlns:e=\"urn:schemas-upnp-org:event-1-0\"><e:property>\r\n" \
		 "<Picture>0</Picture>\r\n"  \
		 "</e:property>\r\n" \
		 "<e:property>\r\n"   \
		 "<Tint>5</Tint>\r\n" \
		 "</e:property>\r\n"   \
		 "<e:property>\r\n"   \
		 "<Contrast>5</Contrast>\r\n" \
		 "</e:property>\r\n"   \
		 "</e:propertyset>";

static char action_response_body_ok[] = {
	"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n"  \
	"<s:Body>\r\n"  \
	"<u:PowerOnResponse xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\">\r\n"  \
	"<Power>1</Power>\r\n"  \
	"</u:PowerOnResponse>\r\n"  \
	"</s:Body>\r\n" \
	"</s:Envelope>"};

static char action_response_null_root_node[] = {
	"\r\n"};

static char action_response_no_action[] = {
	"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n"  \
	"<s:Body>\r\n"  \
	"</s:Body>\r\n" \
	"</s:Envelope>"};

typedef void (*process_funct)(int newsockfd, char *buffer, unsigned int bufferSize, void* private_data);

typedef struct
{
    char            *uri;
    process_funct    process;
    void            *private_data;
} HTTP_Process;

typedef struct
{
    char tag[256];
    char msg [1024];
} HTTP_Error;

typedef struct
{
	uint32_t total_size;
	uint32_t chunk_size;
} HTTP_Chunk;

static int running = 1;

static HTTP_Process *getElemFromURI(char *buffer, HTTP_Process *table);

static int read_request( int sockt, uint8_t **buffer, size_t *buf_size);
/* static int send_body( int sockt, void *buffer, size_t len, size_t body_len); */

void* server_thread(void* arg);

void end_generic_server       				    (int , char * , unsigned int , void *);
void send_error                     			(int , char * , unsigned int , void *);
void process_nominal_POST_enveloppe             (int , char * , unsigned int , void *);
void process_nominal_POST_timeout             	(int , char * , unsigned int , void *);
void process_nominal_POST_full_msg              (int , char * , unsigned int , void *);
void send_NOTIFY								(int , char * , unsigned int , void *);
void process_nominal_SUBSCRIBE       			(int , char * , unsigned int , void *);
void process_get_with_chunks                    (int , char * , unsigned int , void *);
void process_get_with_invalid_chunks            (int , char * , unsigned int , void *);
int send_data									(int sockt, void *buffer, size_t len);
int send_xml_file_chunk_mode                    (int sockt, void *buffer, size_t len);
int send_xml_file_invalid_chunk_mode            (int sockt, void *buffer, size_t len);

#define HALFMB      524288U
#define HALFMB_1    524289U

#define URI_END_SERVER                   	"/generic/end_server/"

#define URI_CHUNKED_RESPONSE_SERVER          "/chunk_mode_transfer_xml_file"
#define URI_TRICKY_CHUNKED_RESPONSE_SERVER   "/tricky_chunk_mode_transfer_xml_file"
#define URI_INVALID_CHUNKED_RESPONSE_SERVER  "/invalid_chunk_mode_transfer_xml_file"

#define URI_NOTIFICATION_OK 			 	"/notification_ok"
#define URI_NOTIFICATION_NO_SID 		 	"/notification_no_sid"
#define URI_NOTIFICATION_EMPTY_SID 		 	"/notification_empty_sid"
#define URI_NOTIFICATION_EMPTY_SEQ  	 	"/notification_empty_seq"
#define URI_NOTIFICATION_EMPTY_NT 		 	"/notification_empty_nts"
#define URI_NOTIFICATION_EMPTY_NTS  	 	"/notification_empty-nt"
#define URI_NOTIFICATION_NO_SEQ  		 	"/notification_no_seq"
#define URI_NOTIFICATION_NO_NT 			 	"/notification_no_nts"
#define URI_NOTIFICATION_NO_NTS  		 	"/notification_no-nt"

#define URI_SERVICE_PICTURE  				"/upnp/event/servicepicture1"
#define URI_SERVICE_CONTROL  				"/upnp/event/servicecontrol1"
#define URI_SERVICE_CONTROL_NO_SID 			"/upnp/event/no_sid_servicecontrol1"
#define URI_SERVICE_CONTROL_EMPTY_SID   	"/upnp/event/empty_sid_servicecontrol1"
#define URI_SERVICE_CONTROL_NO_TIMEOUT		"/upnp/event/no_timeout_servicecontrol1"
#define URI_SERVICE_CONTROL_EMPTY_TIMEOUT	"/upnp/event/empty_timeout_servicecontrol1"
#define URI_SERVICE_CONTROL_WRONG_TIMEOUT	"/upnp/event/wrong_timeout_servicecontrol1"

#define URI_SOAP_SERVICE_OK 				"/service_ok"
#define URI_SOAP_SERVICE_NO_ENVELOPPE       "/service_no_enveloppe"
#define URI_SOAP_SERVICE_TIMEOUTED			"/service_no_response"
#define URI_SOAP_SERVICE_NULL_ROOT_NODE     "/service_null_root_node"
#define URI_SOAP_SERVICE_NO_ACTION			"/service_no_action"
#define URI_SOAP_SERVICE_INTERNAL_ERROR		"/service_internal_error"
#define URI_SOAP_METHOD_NOT_ALLOWED			"/http_method_not_allowed"

HTTP_Process GET_table [] =
{
        { URI_END_SERVER,                       end_generic_server,        			NULL},
        { URI_CHUNKED_RESPONSE_SERVER,          process_get_with_chunks,   			NULL},
        { URI_TRICKY_CHUNKED_RESPONSE_SERVER,   process_get_with_chunks,   			CONTINUE_PACKET},
        { URI_INVALID_CHUNKED_RESPONSE_SERVER,  process_get_with_invalid_chunks,	NULL},
        { URI_NOTIFICATION_OK,                  send_NOTIFY,      		   			GENA_NOTIFY_OK},
        { URI_NOTIFICATION_NO_SID,              send_NOTIFY,               			GENA_NOTIFY_NO_SID},
        { URI_NOTIFICATION_EMPTY_SID,           send_NOTIFY,               			GENA_NOTIFY_EMPTY_SID},
        { URI_NOTIFICATION_EMPTY_SEQ,           send_NOTIFY,               			GENA_NOTIFY_EMPTY_SEQ},
        { URI_NOTIFICATION_EMPTY_NT,            send_NOTIFY,               			GENA_NOTIFY_EMPTY_NT},
        { URI_NOTIFICATION_EMPTY_NTS,           send_NOTIFY,               			GENA_NOTIFY_EMPTY_NTS},
        { URI_NOTIFICATION_NO_SEQ, 	  	        send_NOTIFY,               			GENA_NOTIFY_NO_SEQ},
        { URI_NOTIFICATION_NO_NT,  		        send_NOTIFY,               			GENA_NOTIFY_NO_NT},
        { URI_NOTIFICATION_NO_NTS, 		        send_NOTIFY,               			GENA_NOTIFY_NO_NTS},
        { NULL,                                 NULL,                      			NULL}
};

HTTP_Process POST_table [] = {
        { URI_SOAP_SERVICE_OK,         		    process_nominal_POST_enveloppe,      		action_response_body_ok},
        { URI_SOAP_SERVICE_NO_ENVELOPPE,        process_nominal_POST_full_msg,      		SOAP_RESPONSE_NO_ENVELOPPE},
        { URI_SOAP_SERVICE_TIMEOUTED,        	process_nominal_POST_timeout,      			action_response_body_ok},
        { URI_SOAP_SERVICE_NULL_ROOT_NODE,      process_nominal_POST_enveloppe,      		action_response_null_root_node},
        { URI_SOAP_SERVICE_NO_ACTION,     		process_nominal_POST_enveloppe,      		action_response_no_action},
        { URI_SOAP_SERVICE_INTERNAL_ERROR,     	process_nominal_POST_full_msg,      		SOAP_RESPONSE_INTERNAL_ERROR},
        { URI_SOAP_METHOD_NOT_ALLOWED,			process_nominal_POST_full_msg,				SOAP_RESPONSE_METHOD_NOT_ALLOWED },
        { NULL,                         		NULL,                      					NULL}
};

HTTP_Process HEAD_table [] = {{0}};

HTTP_Process PUT_table [] ={{0}};

HTTP_Process SUBSCRIBE_table [] = {
        { URI_SERVICE_PICTURE,         		 	process_nominal_SUBSCRIBE,   	 		 (void *) SUBSCRIBE_RESPONSE_OK},
        { URI_SERVICE_CONTROL,         		 	process_nominal_SUBSCRIBE,   	 		 (void *) SUBSCRIBE_RESPONSE_OK},
        { URI_SERVICE_CONTROL_NO_SID,        	process_nominal_SUBSCRIBE,    			 (void *) SUBSCRIBE_RESPONSE_NO_SID},
        { URI_SERVICE_CONTROL_EMPTY_SID,     	process_nominal_SUBSCRIBE,  	  		 (void *) SUBSCRIBE_RESPONSE_EMPTY_SID},
        { URI_SERVICE_CONTROL_NO_TIMEOUT,    	process_nominal_SUBSCRIBE,    			 (void *) SUBSCRIBE_RESPONSE_NO_TIMEOUT},
        { URI_SERVICE_CONTROL_EMPTY_TIMEOUT,    process_nominal_SUBSCRIBE,    	 		 (void *) SUBSCRIBE_RESPONSE_EMPTY_TIMEOUT},
        { URI_SERVICE_CONTROL_WRONG_TIMEOUT,    process_nominal_SUBSCRIBE,    	 		 (void *) SUBSCRIBE_RESPONSE_WRONG_TIMEOUT},
        { NULL,                      		    NULL,                          			  NULL                        }
};

HTTP_Process DELETE_table [] = {{0}};

/* static pthread_attr_t attr; */

static HTTP_Process *getElemFromURI(char *buffer, HTTP_Process *table)
{
    HTTP_Process *b = NULL;
    HTTP_Process *found = NULL;
    if (table != NULL)
    {
        for (b = table; b->uri != NULL; ++b)
        {
            if (!strncmp(buffer, b->uri, strlen(b->uri)))
            {
                found = b;
                break;
            }
        }
    }
    return found;
}

int main(void)
{
	struct sockaddr_in svr_addr;
	struct sockaddr cli_addr;
	int sockfd = 0;
	int newsockfd = 0;
	int *p_newsockfd = NULL;
	int cli_addr_len = 0;
	int flag = 1;
	pthread_t thread_id;
	/* SYSTEMUTIL_THR_Thread_t Thread_Id; */

	/*pthread_attr_init(&attr); */

	/* Create socket */
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0)
	{
#ifdef DEBUG
		printf("ERROR occured when creating socket\n");
#endif
		return -1;
	}
	else
	{
#ifdef DEBUG
		printf("Socket creation ok\n");
#endif
	}

	if (setsockopt (sockfd, SOL_SOCKET, SO_REUSEADDR, (void *)&flag, sizeof flag) < 0)
	{
#ifdef DEBUG
		printf("ERROR occured when setting socket option\n");
#endif
		return -1;
	}

	/* Bind */
	(void)memset(&svr_addr, 0, sizeof(svr_addr));
	svr_addr.sin_family = (sa_family_t)AF_INET;
	svr_addr.sin_port = (in_port_t)htons(HTTP_LOCAL_PORT);
	svr_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(sockfd, (struct sockaddr *) &svr_addr, sizeof(svr_addr)) < 0)
	{
#ifdef DEBUG
		printf("ERROR occured when binding to socket\n");
#endif
		return -1;
	}

	/* Listen */
	if (listen(sockfd, 5) < 0)
	{
#ifdef DEBUG
		printf("ERROR occured when listening into the socket\n");
#endif
		return -1;
	}

	cli_addr_len = (int)sizeof(cli_addr);

	while(running == 1)
	{
		/* Accept */
		newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, (socklen_t *) &cli_addr_len);

		if (newsockfd < 0)
		{
#ifdef DEBUG
			printf("ERROR occured when accepting connection\n");
#endif
		}
		else
		{
			fflush(stdout);

			p_newsockfd = malloc(sizeof(int));
			*p_newsockfd = newsockfd;

			if(pthread_create(&thread_id, NULL, server_thread, (void*)p_newsockfd) != 0)
			{
				char buffer[512];
				HTTP_Error error = {TAG_INTERNAL_SERVER_ERROR, "Could not create thread to tread the request."};

				printf("ERROR occured when creating thread\n");

				fflush(stdout);

				send_error(newsockfd, buffer, 512, (void *)&error);

				close(newsockfd);
				free(p_newsockfd);
			}
		}
	}

	close(sockfd);

	/* pthread_attr_destroy (&attr); */
#ifdef DEBUG
	printf("Exit SAC server\n");
#endif
	exit(0);
}

void* server_thread(void* arg)
{
    int len;
    int newsockfd = *((int*)arg);
    char *rcv_buffer = NULL;
    /* uint32_t rcv_buffer_size = 0U; */
    size_t rcv_buffer_size;
    HTTP_Process *elem = NULL;

    len = read_request( newsockfd, (uint8_t **)&rcv_buffer, &rcv_buffer_size);

    if (len > 0)
    {
        if (!strncmp(rcv_buffer, "POST ", 5))
        {
            elem = getElemFromURI(rcv_buffer + strlen("POST "), &POST_table[0]);
        }
        else if (!strncmp(rcv_buffer, "GET ", 4))
        {
            elem = getElemFromURI(rcv_buffer + strlen("GET "), &GET_table[0]);
        }
        else if (!strncmp(rcv_buffer, "HEAD ", 5))
        {
            elem = getElemFromURI(rcv_buffer + strlen("HEAD "), &HEAD_table[0]);
        }
        else if (!strncmp(rcv_buffer, "PUT ", 4))
        {
            elem = getElemFromURI(rcv_buffer + strlen("PUT "), &PUT_table[0]);
        }
        else if (!strncmp(rcv_buffer, "DELETE ", 7))
        {
            elem = getElemFromURI(rcv_buffer + strlen("DELETE "), &DELETE_table[0]);
        }
        else if (!strncmp(rcv_buffer, "SUBSCRIBE ", 10))
		{
			elem = getElemFromURI(rcv_buffer + strlen("SUBSCRIBE "), &SUBSCRIBE_table[0]);
		}
        else
        {
#ifdef DEBUG
            printf("Bad request!\n");
        	fflush(stdout);
#endif
        }
    }
    else
    {
#ifdef DEBUG
        printf("Error while receiving from socket.\n");
    	fflush(stdout);
#endif
        elem = NULL;
    }

    if (elem != NULL)
    {
       (*elem->process)(newsockfd, rcv_buffer, rcv_buffer_size, elem->private_data);
    }
    else
    {
        char error_buffer[1024];
        HTTP_Error error = {TAG_NOT_FOUND, "The element does not exist"};
        send_error(newsockfd, error_buffer, 1024, (void *)&error);
    }

    close(newsockfd);
    free(arg);
    if (rcv_buffer)
    {
        free(rcv_buffer);
    }

    pthread_exit(NULL);
}

/* Read request in a 0 terminated buffer */
/* The problem of this function is that it can't know when to stop reading so it stops if there is 1 second of inactivity in the receive socket */
static int read_request( int sockt, uint8_t **buffer, size_t *buf_size)
{
    struct timeval l_timeout;
    fd_set l_fdRr;
    size_t offset = 0U;
    int retval = 1;
    uint8_t *rcv_buffer = (uint8_t *)calloc (RCV_BUFFER_LEN, 1U);
    uint32_t buffsize =  RCV_BUFFER_LEN;

    while ((retval > 0) && (rcv_buffer != NULL))
    {
        FD_ZERO(&l_fdRr);
        FD_SET(sockt, &l_fdRr);
        l_timeout.tv_sec  = 1;
        l_timeout.tv_usec = 0;
        retval = select(sockt+1, &l_fdRr, NULL, NULL, &l_timeout);
        if (retval > 0)
        {
            if (buffsize < (uint32_t)(offset + RCV_BUFFER_LEN -1U) )
            {
                rcv_buffer = realloc((void *)rcv_buffer, offset + RCV_BUFFER_LEN);
                if (rcv_buffer == NULL)
                {
#ifdef DEBUG
                    printf("<-- ERROR: Could not allocate %u bytes!\n", offset + RCV_BUFFER_LEN);
                	fflush(stdout);
#endif
                    buffsize = 0U;
                    break; /* Exit loop */
                }
                else
                {
                    buffsize = offset + RCV_BUFFER_LEN;
                    memset(rcv_buffer + offset, 0, RCV_BUFFER_LEN);
                }
            }
            /* Read */
            retval = recv(sockt, rcv_buffer + offset, RCV_BUFFER_LEN - 1, 0);
            if (retval == -1)
            {
#ifdef DEBUG

                printf("<-- ERROR: Message could not be read!\n");
            	fflush(stdout);
#endif
            }
            else
            {
                offset += retval;
            }
        }
        else if (retval == 0)
        {
#ifdef DEBUG
            printf("<-- Select TIMEOUT: No more data to receive. Exit loop.\n");
        	fflush(stdout);
#endif
        }
        else
        {
            if (rcv_buffer)
            {
                free(rcv_buffer);
                rcv_buffer = NULL;
            }
            buffsize = 0U;
        }
    }

    *buf_size = buffsize;
    *buffer = rcv_buffer;

    return  offset;
}

void send_error(int newsockfd,
                char *buffer,
                unsigned int buffer_size,
                void *private_data)
{
    HTTP_Error *error = (HTTP_Error *)private_data;

    (void)memset(buffer, 0, buffer_size);
    if (buffer_size > (strlen(error->msg) + 512)) /* 512 is a rough value for the header's size */
    {
        (void)sprintf(buffer, "%s"
                      "Content-Length: %d\r\n"
                      "Content-Type: text/plain\r\n"
                      "\r\n"
                      "%s",
                      error->tag,
                      strlen(error->msg),
                      error->msg);

        (void)send(newsockfd, (void *)buffer, strlen(buffer),0);
    }
    else
    {
#ifdef DEBUG
        printf("ERROR: Not enough place to create a message!\n");
#endif
    }
    return;
}

void end_generic_server (int newsockfd,
                         char *buffer,
                         unsigned int buffer_size,
                         void* private_data)
{
    running = 0;

    (void)newsockfd;
    (void)buffer;
    (void)buffer_size;
    (void)private_data;

    return;
}

/**************************************************************
 * process_nominal_POST_full_msg
 **************************************************************/
void process_nominal_POST_full_msg( int newsockfd,
        							char *rcv_buffer,
        							unsigned int rcv_buffer_size,
        							void *private_data)
{
	/* Create and send the response */
	(void)memset(rcv_buffer,0, rcv_buffer_size);
	(void)snprintf(rcv_buffer, rcv_buffer_size, private_data);

	(void)send_data (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

    return;
}

/**************************************************************
 * process_nominal_POST_enveloppe
 **************************************************************/
void process_nominal_POST_enveloppe(int newsockfd,
        							char *rcv_buffer,
        							unsigned int rcv_buffer_size,
        							void *private_data)
{
	char * enveloppe = (char *) private_data;
	/* Create and send thce response */
	(void)memset(rcv_buffer,0, rcv_buffer_size);
	(void)snprintf(	rcv_buffer,
					rcv_buffer_size,
					TAG_OK
					CONTENT_TYPE_HEADER
					SERVER_HEADER
					"CONTENT-LENGTH: %d\r\n"
					"\r\n"
					"%s",
					strlen(enveloppe),
					enveloppe);

	(void)send_data (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

    return;
}

void process_nominal_POST_timeout(int newsockfd,
        						  char *rcv_buffer,
        						  unsigned int rcv_buffer_size,
        						  void *private_data)
{
    printf("ade: recv socket = %s\n", rcv_buffer);

    /* connection pending  */
    (void)sleep(20U);

	/* Create and send the response */
	(void)memset(rcv_buffer,0, rcv_buffer_size);
	(void)snprintf(rcv_buffer,
			rcv_buffer_size,
				   TAG_OK
				   CONTENT_TYPE_HEADER
				   SERVER_HEADER
				   "CONTENT-LENGTH: %d\r\n"
				   "\r\n"
				   "%s",
				   strlen(private_data),
				   (char *)private_data);

	(void)send_data (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

#ifdef DEBUG
	printf("\n%s\n", rcv_buffer);    fflush(stdout);
#endif

    return;
}

/**************************************************************
 * process_nominal_SUBSCRIBE
 *
 * processes a Subscribe request and send the answer
 *
 * private_data contains the text data of the response
 *
 **************************************************************/
void process_nominal_SUBSCRIBE( int newsockfd,
        						char *rcv_buffer,
        						unsigned int rcv_buffer_size,
        						void *private_data)
{
	/* Create and send the response */
	(void)memset(rcv_buffer,0, rcv_buffer_size);
	(void)snprintf(rcv_buffer, rcv_buffer_size, private_data);

	(void)send_data (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

    return;
}

/**************************************************************
 * send responses to GET
 *
 * it will send XML file using chunk mode.
 * private data is used if there is a "100-continue packet" to insert before
 * sending the XML file.
 *
 **************************************************************/
void process_get_with_chunks(int newsockfd,
        					 char *rcv_buffer,
        					 unsigned int rcv_buffer_size,
        					 void *private_data)
{
    /* Create and send the response */
    (void)memset(rcv_buffer,0, rcv_buffer_size);

    /* copy the "100-Continue" packet packet if any */
    if(private_data != NULL)
    {
        (void)snprintf(rcv_buffer, rcv_buffer_size, private_data);
    }

    (void)send_xml_file_chunk_mode (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

    return;
}

/**************************************************************
 * send responses to GET
 *
 * it will send XML file using chunk mode.
 * private data is used if there is a "100-continue packet" to insert before
 * sending the XML file.
 *
 **************************************************************/
void process_get_with_invalid_chunks(int newsockfd,
        							 char *rcv_buffer,
        							 unsigned int rcv_buffer_size,
        							 void *private_data)
{
    /* Create and send the response */
    (void)memset(rcv_buffer,0, rcv_buffer_size);

    /* copy the "100-Continue" packet packet if any */
    if(private_data != NULL)
    {
        (void)snprintf(rcv_buffer, rcv_buffer_size, private_data);
    }

    (void)send_xml_file_invalid_chunk_mode (newsockfd, (void *)rcv_buffer, strlen(rcv_buffer));

    return;

}

/**************************************************************
 * send_NOTIFY
 *
 * Sends the chosen notify message
 *
 * private_data contains the text data of the following notify
 *
 **************************************************************/
void send_NOTIFY(int newsockfd,
        		 char *rcv_buffer,
        		 unsigned int rcv_buffer_size,
        		 void *private_data)
{

    struct sockaddr_in gena_addr;
    int sockfd = 0;
    int nread;
    int rc = 1;

    char * notification_message = (char *) private_data;
    char reception_buffer[512U];
    (void)memset(&gena_addr, 0, sizeof(gena_addr));
    gena_addr.sin_family = (sa_family_t)AF_INET;
    gena_addr.sin_port = (in_port_t)htons(49153U);
    gena_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(-1 == sockfd)
	{
		printf("Failed to create socket");
		return;
	}

	rc = connect(sockfd, (struct sockaddr *)((void *)&gena_addr),(socklen_t)sizeof(struct sockaddr_in));
	if(rc != 0)
	{
		printf("Failed to connect to client: %d", rc);
		return;
	}

	/* Create and send the response */
	(void)memset(rcv_buffer,0, rcv_buffer_size);

	(void)snprintf(rcv_buffer,
					rcv_buffer_size,
					notification_message,
					strlen(gena_notification_propertyset),
					gena_notification_propertyset);

	(void)send_data (sockfd, (void *)rcv_buffer, strlen(rcv_buffer));

	/* Get the data from UPnP */
	nread = recv(sockfd,(void *)reception_buffer,512U,0);
    reception_buffer[nread] = '\0';

	/* Send the result of the request to the client so  that Result Assertion can be done in the test class*/
	(void)send_data (newsockfd, (void *)reception_buffer, strlen(reception_buffer));

	close(sockfd);

    return;
}

int send_data(int sockt, void *buffer, size_t len)
{
    struct timeval l_timeout;
    fd_set l_fdWr;
    size_t bytes_sent = 0U;
    ssize_t retval = -1;

    do
    {
        FD_ZERO(&l_fdWr);
        FD_SET(sockt, &l_fdWr);

        l_timeout.tv_sec  = 1;
        l_timeout.tv_usec = 0;

        retval = select(sockt+1, NULL, &l_fdWr, NULL, &l_timeout);

        if (retval > 0)
        {
            retval = send(sockt, (void *)((uint8_t *)buffer + bytes_sent),  len - bytes_sent, 0);
            if (retval == -1)
            {
#ifdef DEBUG
                printf("<-- ERROR: Message could not be sent! \n");fflush(stdout);
#endif
            }
            else
            {
                bytes_sent += (size_t)retval;
            }
        }
        else
        {
#ifdef DEBUG
            printf("<-- ERROR: File descriptor not ready!\n");fflush(stdout);
#endif
        }

    } while ((retval > 0) && (bytes_sent < len));

    return bytes_sent;
}

int send_xml_file_chunk_mode(  int sockt, void *buffer, size_t len)
{
	struct timeval l_timeout;
	fd_set l_fdWr;
	size_t bytes_sent = 0U;
	ssize_t retval = -1;
	char utf8_codes[5] = "";

	/* No break space utf-8 code */
	utf8_codes[0]=194;
	utf8_codes[1]=160;

	/* C cédille utf-8 code */
	utf8_codes[2]=195;
	utf8_codes[3]=167;

	do
	{
		FD_ZERO(&l_fdWr);
		FD_SET(sockt, &l_fdWr);

		l_timeout.tv_sec  = 1;
		l_timeout.tv_usec = 0;

		retval = select(sockt+1, NULL, &l_fdWr, NULL, &l_timeout);
		if (retval > 0)
		{
			/* send the "100-Continue" packet */
			if(strlen(buffer) != 0)
			{
				retval = send(sockt, (void *)buffer, strlen(buffer), 0);
				if (retval == -1)
				{
#ifdef DEBUG
printf("<-- ERROR: Message could not be sent! \n");fflush(stdout);
#endif
				}
				else
				{
					bytes_sent += (size_t)retval;
				}
			}

			/* adding utf-8 codes in the string */
			sprintf( buffer,"HTTP/1.1 200 OK\r\nCONTENT-TYPE: text/xml; charset=\"utf-8\"\r\nTransfer-Encoding: chunked\r\nUser-Agent: NDS_MHF_%s\r\n\r\n",utf8_codes);

			printf("\n sent buffer = -%s-\n",buffer);fflush(stdout);

			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			strcpy( buffer,"13b\r\n");
			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			printf("\nsent buffer = -%s-\n",buffer);fflush(stdout);

			strcpy( buffer,"<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\" xmlns:dlna=\"urn:schemas-dlna-org:device-1-0\">\r\n"
					"  <specVersion>\r\n"
					"    <major>1</major>\r\n"
					"    <minor>0</minor>\r\n"
					"  </specVersion>\r\n"
					"     <device>\r\n"
					"       <dlna:X_DLNADOC>DMS-1.50</dlna:X_DLNADOC>\r\n"
					"       <deviceType>urn:schemas-upnp-o");

			retval = send(sockt, (void *)((uint8_t *)buffer + bytes_sent),  len - bytes_sent, 0);

			printf("\nsent buffer = -%s-\n",buffer);


			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			strcpy( buffer, "\r\n13b\r\n"
					"rg:device:MediaServer:1</deviceType>\r\n"
					"       <friendlyName>7.2.7.3 </friendlyName>\r\n"
					"       <manufacturer>DLNA</manufacturer>\r\n"
					"       <modelName>ACME SPECIAL</modelName>\r\n"
					"       <UDN>uuid:eaab680f-b2d3-4715-a288-12e30b141f38</UDN>\r\n"
					"    <serviceList>\r\n"
					"      <service>\r\n"
					"        <serviceType>urn:schemas-upnp-org:servic\r\n"
					"13b\r\n"
					"e:ContentDirectory:1</serviceType>\r\n"
					"        <serviceId>urn:upnp-org:serviceId:ContentDirectory</serviceId>\r\n"
					"        <controlURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_Control/</controlURL>\r\n"
					"        <eventSubURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_Subscribe/</eventSubURL>\r\n"
					"       \r\n13b\r\n"
					" <SCPDURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_SCPD.xml</SCPDURL>\r\n"
					"      </service>\r\n"
					"      <service>\r\n"
					"        <serviceType>urn:schemas-upnp-org:service:ConnectionManager:1</serviceType>\r\n"
					"        <serviceId>urn:upnp-org:serviceId:ConnectionManager</serviceId>\r\n"
					"        <controlURL>/eaab680f-b2d3-47\r\n"
					"13b\r\n"
					"15-a288-12e30b141f38/ConnectionManager_Control/</controlURL>\r\n"
					"        <eventSubURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ConnectionManager_Subscribe/</eventSubURL>\r\n"
					"        <SCPDURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ConnectionManager_SCPD.xml</SCPDURL>\r\n"
					"      </service>\r\n"
					"    </serviceList>\r\n"
					"     </device>\r\n"
					"</r\r\n"
					"4\r\n"
					"oot>\r\n"
					"0\r\n\r\n");

			printf("\nsent buffer = -%s-\n",buffer);

			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			if (retval == -1)
			{
#ifdef DEBUG
				printf("<-- ERROR: Message could not be sent! \n");
#endif
			}
			else
			{
				bytes_sent += (size_t)retval;
			}
		}
		else
		{
#ifdef DEBUG
			printf("<-- ERROR: File descriptor not ready!\n");
#endif
		}

	} while ((retval > 0) && (bytes_sent < len));

	return bytes_sent;
}

int send_xml_file_invalid_chunk_mode (int sockt, void *buffer, size_t len)
{
	struct timeval l_timeout;
	fd_set l_fdWr;
	size_t bytes_sent = 0U;
	ssize_t retval = -1;

	do
	{
		FD_ZERO(&l_fdWr);
		FD_SET(sockt, &l_fdWr);

		l_timeout.tv_sec  = 1;
		l_timeout.tv_usec = 0;

		retval = select(sockt+1, NULL, &l_fdWr, NULL, &l_timeout);

		if (retval > 0)
		{
			/* send the "100-Continue" packet */
			if(strlen(buffer) != 0)
			{
				retval = send(sockt, (void *)buffer, strlen(buffer), 0);
				if (retval == -1)
				{
#ifdef DEBUG
printf("<-- ERROR: Message could not be sent! \n");
#endif
				}
				else
				{
					bytes_sent += (size_t)retval;
				}
			}

			strcpy( buffer,"HTTP/1.1 200 OK\r\n"
					"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n"
					"Transfer-Encoding: chunked\r\n\r\n");

			printf("\nsent buffer = -%s-\n",buffer);fflush(stdout);

			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			strcpy( buffer,"13b\r\n");
			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			printf("\nsent buffer = -%s-\n",buffer);

			strcpy( buffer,"<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\" xmlns:dlna=\"urn:schemas-dlna-org:device-1-0\">\r\n"
					"  <specVersion>\r\n"
					"    <major>1</major>\r\n"
					"    <minor>0</minor>\r\n"
					"  </specVersion>\r\n"
					"     <device>\r\n"
					"       <dlna:X_DLNADOC>DMS-1.50</dlna:X_DLNADOC>\r\n"
					"       <deviceType>urn:schemas-upnp-o");

			retval = send(sockt, (void *)((uint8_t *)buffer + bytes_sent),  len - bytes_sent, 0);

			printf("\nsent buffer = -%s-\n",buffer);fflush(stdout);


			(void)send(sockt, (void *)buffer, strlen(buffer), 0);

			strcpy( buffer, "\r\n13b\r\n"
					"rg:device:MediaServer:1</deviceType>\r\n"
					"       <friendlyName>7.2.7.3 </friendlyName>\r\n"
					"       <manufacturer>DLNA</manufacturer>\r\n"
					"       <modelName>ACME SPECIAL</modelName>\r\n"
					"       <UDN>uuid:eaab680f-b2d3-4715-a288-12e30b141f38</UDN>\r\n"
					"    <serviceList>\r\n"
					"      <service>\r\n"
					"        <serviceType>urn:schemas-upnp-org:servic\r\n"
					"13a\r\n"
					"e:ContentDirectory:1</serviceType>\r\n"
					"        <serviceId>urn:upnp-org:serviceId:ContentDirectory</serviceId>\r\n"
					"        <controlURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_Control/</controlURL>\r\n"
					"        <eventSubURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_Subscribe/</eventSubURL>\r\n"
					"       \r\n13b\r\n"
					" <SCPDURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ContentDirectory_SCPD.xml</SCPDURL>\r\n"
					"      </service>\r\n"
					"      <service>\r\n"
					"        <serviceType>urn:schemas-upnp-org:service:ConnectionManager:1</serviceType>\r\n"
					"        <serviceId>urn:upnp-org:serviceId:ConnectionManager</serviceId>\r\n"
					"        <controlURL>/eaab680f-b2d3-47\r\n"
					"13a\r\n"
					"15-a288-12e30b141f38/ConnectionManager_Control/</controlURL>\r\n"
					"        <eventSubURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ConnectionManager_Subscribe/</eventSubURL>\r\n"
					"        <SCPDURL>/eaab680f-b2d3-4715-a288-12e30b141f38/ConnectionManager_SCPD.xml</SCPDURL>\r\n"
					"      </service>\r\n"
					"    </serviceList>\r\n"
					"     </device>\r\n"
					"</r\r\n"
					"4\r\n"
					"oot>\r\n"
					"0\r\n\r\n");

			printf("\nsent buffer = -%s-\n",buffer);

			(void)send(sockt, (void *)buffer, strlen(buffer), 0);


			if (retval == -1)
			{
#ifdef DEBUG
				printf("<-- ERROR: Message could not be sent! \n");
#endif
			}
			else
			{
				bytes_sent += (size_t)retval;
			}
		}
		else
		{
#ifdef DEBUG
			printf("<-- ERROR: File descriptor not ready!\n");
#endif
		}

	} while ((retval > 0) && (bytes_sent < len));

	return bytes_sent;
}

#ifdef __cplusplus
}
#endif

