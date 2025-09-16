#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/poll.h>
#include <sys/types.h>   /* for recvmsg */
#include <sys/socket.h>  /* for recvmsg */
#include <netinet/in.h>  /* htons */
#include <arpa/inet.h>   /* inet_pton() */
#include <sys/stat.h> /* for open */
#include <fcntl.h>   /* for open */
#include <stdlib.h> /* for free */
#include <unistd.h> /* for pipe */
#include <errno.h>
#include <assert.h>
#include <stdarg.h>
#include "ipfrontend.h"
#include "ipdatagramreader.h"
#include "buffer_mgr.h"
#include "llist.h"
#include "ms_port.h"

/* definitions */
#define UDP_HEADER_SIZE (8)
#define IP_HEADER_SIZE  (20)
#define PAYLOAD_SIZE    (MTU-IP_HEADER_SIZE)
#define MAX_QUEUE_SIZE 	(50*MTU)
#define PORT 		(2300)
/* declerations */
static void BgThread(void *arg);
static int HandleGetCapsExVersions(uint32_t *p_version);
static int HandleGetCapsEx(IPDatagramReaderCapsEx *p_caps_ex);
static int HandleConfigure(IPDatagramReaderConfiguration *p_configuration);
static int HandleSubscribeEvents(int events);
static int HandleGetEvents(int *p_events);
static int HandleCommand(void);
static int HandleRead(void);
static int ReadFromSocket(void);
static void SendPollIn(void);
static void SendPollPri(void);
static void EmptyQueue(void);



/* variables */
static int 	 ipfrontend_fd;
static int 	 ipdgcommand_pipe[2];
static int 	 ipdgread_pipe[2];
static int 	 sd; 		/* socket descriptor */
static int 	 is_reading = 0;
static char 	*p_buffer;
static int 	 threshold;
static int 	 revents    = 0;
static int 	 events     = 0;
static int 	 max_queue_size = 0;
static int 	 num_bytes_in_queue = 0;
static LLIST 	 head;

typedef struct _QUEUE_NODE
{
    char 	buff[MTU];
    int  	len;
    LLIST 	llist;
} QUEUE_NODE;

/* public functions */
int IPDGS_open(char *path, int flags, ...)
{
    int 		res, fd;
    int 		pipefds[2];
    struct sockaddr_in 	address;
    pthread_t   	thread_handle;    
    
    if (strstr(path, "/dev/nds/ipfrontend"))
    {
	/* user will get a dummy fd */
	ipfrontend_fd = fd = open("/tmp/ipfrontend", O_CREAT|O_RDWR|O_TRUNC);
    }
    else if (strstr(path, "/dev/nds/ipdatagramreader"))
    {
	res = pipe(ipdgcommand_pipe);
	if (res == -1)
	{
	    return res;
	}
	res = pipe(ipdgread_pipe);
	if (res == -1)
	{
	    return -1;
	}
/* user will keep the read pipe fd, it's used for polling and reading */
	fd = ipdgread_pipe[0];
	
	/* create socket */
	sd=socket(AF_INET, SOCK_DGRAM, 0);
	if (sd < 0)
	{
	    printf("IPDGS: failed to create socket\n");
	    return -1;
	}
	printf("created socket %d\n", sd);

	/* setup address */
	address.sin_family = (sa_family_t) AF_INET;
	address.sin_port = htons(PORT);
 	address.sin_addr.s_addr = htonl(INADDR_ANY);
	
	/* bind socket */
	if (bind(sd, (struct sockaddr*)&address, sizeof(address)) < 0)
	{
	    printf("IPDGS: failed to bind socket %d to port %d\n",
		   sd, PORT);
	    return -1;
	}
	printf("IPDGS: bound socket %d to port %d\n", sd, PORT);

	/* initialize linked list for reading */
	LLIST_Init(&head);

	/* create background thread */
	pthread_create(&thread_handle, NULL, BgThread, NULL);
    }
    
    return fd;
}

int IPDGS_ioctl(int fd, int command, ...)
{    
    int len, res=0;
    void *p_arg;
    int  i_arg;
    va_list ap;
    
    /* start with 'command' argument */
    va_start(ap, command);
    
    switch(command)
    {
	case IP_FRONT_END_START:
	case IP_FRONT_END_STOP:
	    /* these commands are sent to bg thread */
	    len = write(ipdgcommand_pipe[1], &command, sizeof(command));
	    if (len != sizeof(command))
	    {
		res = -1;
	    }
	    break;

	case IP_DATAGRAM_READER_GET_CAPS_EX_VERSIONS:
	    p_arg = va_arg(ap, void*);
	    res = HandleGetCapsExVersions((uint32_t*)p_arg);
	    va_end(ap);
	    break;
	    
	case IP_DATAGRAM_READER_GET_CAPS_EX:
	    p_arg = va_arg(ap, void*);
	    res = HandleGetCapsEx((IPDatagramReaderCapsEx*)p_arg);
	    break;

	case IP_DATAGRAM_READER_CONFIGURE:
	    p_arg = va_arg(ap, void*);
	    res = HandleConfigure((IPDatagramReaderConfiguration*)p_arg);
	    break;
	    
	case IP_DATAGRAM_READER_SUBSCRIBE_EVENTS:
	    i_arg = va_arg(ap, int);
	    res = HandleSubscribeEvents(i_arg);
	    break;

	case IP_DATAGRAM_READER_GET_EVENTS:
	    p_arg = va_arg(ap, void*);
	    res = HandleGetEvents((int*)p_arg);
	    break;
	    
	default:
	    printf("command %d, is unsupported\n", command);
	    res = -1;
	    break;
    }

    /* release variable */
    va_end(ap);
  
    return res;
}


int HandleGetCapsExVersions(uint32_t *p_version)
{	    
    *p_version = (uint32_t)IP_DATAGRAM_READER_CAP_V0; 
    return 0;
}

int HandleGetCapsEx(IPDatagramReaderCapsEx *p_caps_ex)
{
    IPDatagramReaderCapsV0 *p_caps_v0 = p_caps_ex->capability;
    if (p_caps_ex->version != IP_DATAGRAM_READER_CAP_V0)
    {
	printf("IPDGS: only supports capsV0, and not %d\n",
	       p_caps_ex->version);
	return -1;    
    }
    if (p_caps_ex->capabilitySize != sizeof(*p_caps_v0))
    {
	printf("IPDGS: size %s is not right for capsV0\n",
	       p_caps_ex->capabilitySize);
	return -1;
    }
    
    p_caps_v0->queueSizeMax = MAX_QUEUE_SIZE;
    return 0;
}          
    
int HandleConfigure(IPDatagramReaderConfiguration *p_configuration)
{
    int res = 0;
    int queue_size_in_bytes = 0;
    
    printf("IPDGS: connecting to ipfrontend id %d\n",
	   p_configuration->ipFrontEndId);
    
    if (p_configuration->headerSize != 20)
    {
	printf("IPDGS: only supports discarding header size of 20\n");
	return -1;
    }    
    /* keep threshold */
    threshold = p_configuration->dataReadThreshold;
    /* keep queue size */
    queue_size_in_bytes = p_configuration->queueSize;
    if (queue_size_in_bytes < threshold ||
	queue_size_in_bytes > MAX_QUEUE_SIZE)
    {
	printf("IPDGS: queue size %d, is smaller than threshold %d or larger"
	       " that queue max size %d\n", queue_size_in_bytes, threshold,
	       MAX_QUEUE_SIZE);
	return -1;
    }
    /* keep actuall queue size */
    max_queue_size = queue_size_in_bytes;
    
    printf("IPDGS: configured for threshold %d, max_queue_size %d\n", threshold,
	   max_queue_size);
    return 0;
}

int HandleSubscribeEvents(int events)
{
    revents = events;
    printf("IPDGS: subscribed to events %d\n", revents);
    return 0;
}
	    
int HandleGetEvents(int *p_events)
{
    *p_events = events;
    events = 0;
    return 0;
}

int IPDGS_read(int fd, void *p_dest, int num_bytes)
{
    LLIST *p_iter;
    QUEUE_NODE *p_node;
    int num_bytes_read = 0;
    int i, len;
    
/*     printf("IPDGS: client requesting to read %d bytes, num_bytes in queue %d\n", */
/* 	   num_bytes, num_bytes_in_queue); */
    for (p_iter = (&head)->p_next; p_iter != &head; p_iter = (&head)->p_next)
    {
	p_node = P_OBJECT_FROM_P_LLIST(QUEUE_NODE, llist, p_iter);
	if (p_node->len <= (num_bytes-num_bytes_read))
	{
/* 	    printf("IPDGS: num_bytes in node %d\n", p_node->len); */

	    memcpy(p_dest+num_bytes_read, p_node->buff, p_node->len);
	    num_bytes_read     += p_node->len;
	    num_bytes_in_queue -= p_node->len;
	    LLIST_Remove(p_iter);
	    free(p_node);
	}
	else
	{
	    break;
	}
    }
    
/*     printf("IPDGS: client read %d bytes altogether\n", num_bytes_read); */

    /* clean read pipe, so pollin can be re-triggered */
    if (read(ipdgread_pipe[0], &i, sizeof(i)) <= 0)
    {
	printf("IPDGS: read from pipe failed\n");
	return -1;
    }

    return num_bytes_read;
}

int IPDGS_close(int fd)
{
    int len;
    int command = -1;
    
    if (fd == ipfrontend_fd)
    {
	return close(fd);
    }
    if (fd == ipdgcommand_pipe[0])
    {
	/* close server */
	len = write(ipdgcommand_pipe[1], &command, sizeof(command));
	if (len != sizeof(command))
	{
	    printf("IPDGS: failed to send close command to bg thread\n");
	}	
	close(ipdgcommand_pipe[0]);	
	return close(ipdgcommand_pipe[1]);
    }
    return 0;
}

static void BgThread(void *arg)
{
    int 		nevents;
    struct pollfd  	fds[2];
    int nfds = 1;
    
    while(1)
    {
	/* setup command fds */
	fds[0].fd = ipdgcommand_pipe[0];
	fds[0].events = 0;
	fds[0].events = POLLIN;
	/* if is reading setup socket fds too */
	if (is_reading == 1)
	{	    
	    fds[1].fd = sd;
	    fds[1].events = 0;
	    fds[1].events = POLLIN;
	    nfds = 2;
	}
	
	/* poll with infinite  timeout */
	nevents = poll(fds, nfds, -1);
	if (nevents < 0)
	{
	    if (errno == EINTR)
	    {
		continue;
	    }
	    else
	    {
		printf("IPDGS: poll failed!   exiting...\n");
		exit(1);
	    }
	}      
	assert(nevents != 0);
	
	if (fds[0].revents == POLLIN)
	{
	    if (HandleCommand() == -1)
	    {
		printf("IPDGS: recieved command to exit bg thread\n");
		break;
	    }
	}	
	if ((fds[1].revents == POLLIN) && is_reading)
	{
	    HandleRead();
	}
    } /* while */

    printf("IPDGS: bg thread exited\n");
}

static int HandleCommand()
{
    int 	 command;
    int 	 len = read(ipdgcommand_pipe[0], &command, sizeof(command));
    
    if (len != sizeof(command))
    {
	return -1;
    }
    
    switch(command)
    {
	case IP_FRONT_END_START:
	    is_reading = 1;
	    printf("IPDGS: ipfrontend started\n");
	    break;
	    
	case IP_FRONT_END_STOP:
	    is_reading = 0;
	    /* empty queue */
	    EmptyQueue();
	    printf("IPDGS: ipfrontend stopped\n");
	    break;
	    
	default:  /* unrecognized command or command to exit thread */
	    return -1;
	    break;
    }
}

static void EmptyQueue(void)
{
    LLIST 	*p_iter;
    QUEUE_NODE 	*p_node;

    while (!LLIST_IsEmpty(&head))
    {
	p_iter = (&head)->p_next;
	LLIST_Remove(p_iter);
	p_node = P_OBJECT_FROM_P_LLIST(QUEUE_NODE, llist, p_iter);
	free(p_node);
    }

    /* init num bytes in queue */
    num_bytes_in_queue = 0;
}

static int HandleRead()
{
    int num_bytes_before_read;
    
    if ((revents & IP_DATAGRAM_READER_EVENT_DATA_DISCARDED) &&
	(!(events & IP_DATAGRAM_READER_EVENT_DATA_DISCARDED)) &&
	((num_bytes_in_queue + MTU) > max_queue_size))
	
    {
	/* there is no more room */
	events = IP_DATAGRAM_READER_EVENT_DATA_DISCARDED;
	printf("IPDGS: Data Discarded event raised!!!");
	SendPollPri();
	/* empty queue so we have a fresh start */
	EmptyQueue();
    }
    else
    {
	num_bytes_before_read = num_bytes_in_queue;
	if (ReadFromSocket() == -1)
	{
	    printf("failed to read from socket\n");
	    return -1;
	}
	/* check if threshold was crossed */
	if (num_bytes_before_read < threshold &&
	    num_bytes_in_queue >= threshold)
	{
	    SendPollIn();
	}
    }
    
    return 0;
}


static int ReadFromSocket()
{
    XULONG num_bytes, num_bytes_aux;
    char *p_dest, *p_dest_aux;
    int len = 0;
    static char datagram_buffer[MTU];
    QUEUE_NODE *p_new_node;
    uint16_t *p_udp_fields;
    
    /* read from socket */
    len = recvfrom(sd, datagram_buffer, MTU, 0, NULL, 0);
    if (len == -1)
    {
	printf("IPDGS: read from socket failed\n");
	return -1;
    }
    
    p_new_node = (QUEUE_NODE*)malloc(sizeof(QUEUE_NODE));
    if (p_new_node == NULL)
    {
	printf("IPDGS: failed to allocate queue node\n");
	return -1;
    }
    /* create a new udp header, to replace the one removed by Linux IP stack */
    p_udp_fields = (uint16_t*)p_new_node->buff;
    p_udp_fields[0] = htons(0); /* don't care about source */
    p_udp_fields[1] = htons(0); /* or about dest */
    p_udp_fields[2] = htons(UDP_HEADER_SIZE+len); /* set datagram length */
    p_udp_fields[3] = htons(0); /* don't care about checksum either */
   
    /* copy rest of datagram */
    memcpy(p_new_node->buff + UDP_HEADER_SIZE, datagram_buffer, len);
    /* set length of datagram */
    p_new_node->len = UDP_HEADER_SIZE+len;
    /* add node to queue */
    LLIST_AddBefore(&head, &p_new_node->llist);
    /* update num bytes in queue */
    num_bytes_in_queue += p_new_node->len;

/*     printf("IPDGS: read %d bytes, num bytes in queue %d\n", len, */
/* 	   num_bytes_in_queue); */

    return 0;
}


void SendPollIn()
{
    int i = 0;
    
/*     printf("IPDG: writing an int to the pipe, so client will get POLLIN\n"); */
    write(ipdgread_pipe[1], &i, sizeof(i));
}

void SendPollPri()
{
    printf("IPDGS: Don't know how to send a POLLPRI event!!!\n");
}
