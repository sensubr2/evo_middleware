/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: implements the net_recv_server api
  (see net_recv_server.h) for use over UDP.
  The server reads continuously into it's buffer, with the aid of a buffer_mgr
  object and keeps a count of the 'unreported' data. When the amount of
  unreported data crossed the threshold level a header describing the data is
  created and it is sent in the CHUNK_READY event, then the unreported data
  is decremented appropriately.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 6 */




/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>  /* for memset */
#include <stddef.h>  /* for offsetof */
#include <stdlib.h>  /* for atoi */
#include <errno.h>   /* obvious */
#include <limits.h>  /* for UINT_MAX */
#include <sys/types.h>   /* for recvmsg */
#include <sys/socket.h>  /* for recvmsg */
#ifndef STBS_PROBLEMS
#include <sys/uio.h>     /* for recvmsg */
#endif
#include <netinet/in.h>  /* htons */
#include <arpa/inet.h>   /* inet_pton() */

/* project include files */
#include "ms_types.h"
#include "ms_common.h" /* For MS_StatusToString() */
#include "item.h"
#include "ms_xdebug.h"
#include "event_mgr.h"
#include "xporting.h"
#include "config_mgr.h"
#include "ms_port.h"  /* for gettid() */
#include "memory_mgr.h"
#include "initerm.h"
#include "ms_error.h"
#include "net_recv_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UDP_RX_SRV_FILE_ID, "UDP_RX_SRV");

/* States of a udp_rx_srv input (socket) */
typedef enum _UDP_INPUT_STATE
{
    E_UDP_INPUT_STATE_INVALID = 0,
    E_UDP_INPUT_STATE_UNLOCKED,
    E_UDP_INPUT_STATE_LOCKED,
    E_UDP_INPUT_STATE_ORPHANED,
    E_UDP_INPUT_STATE_LAST
} UDP_INPUT_STATE;

/* Events of a udp_rx_srv input (socket) */
typedef enum _UDP_INPUT_EVENT
{
    E_UDP_INPUT_EVENT_INVALID=0,
    E_UDP_INPUT_EVENT_OPENED,
    E_UDP_INPUT_EVENT_PACKETS_RECEIVED,
    E_UDP_INPUT_EVENT_TIMEOUT,
    E_UDP_INPUT_EVENT_CLOSE,
    E_UDP_INPUT_EVENT_LAST
} UDP_INPUT_EVENT;

/* states of udp_rx_srv buffer */
typedef enum _UDP_BUFFER_STATE
{
    E_UDP_BUFFER_STATE_INVALID=0,
    E_UDP_BUFFER_STATE_NOT_STARTED,
    E_UDP_BUFFER_STATE_READING,
    E_UDP_BUFFER_STATE_OVERFLOW,
    E_UDP_BUFFER_STATE_LAST
} UDP_BUFFER_STATE;

/* events types of udp_rx_srv buffer */
typedef enum _UDP_BUFFER_EVENT_TAG
{
    E_UDP_BUFFER_EVENT_INVALID=0,
    E_UDP_BUFFER_EVENT_START,
    E_UDP_BUFFER_EVENT_DATA_ADDED,
    E_UDP_BUFFER_EVENT_DATA_REMOVED,
    E_UDP_BUFFER_EVENT_THRESHOLD_SET,
    E_UDP_BUFFER_EVENT_STOP,
    E_UDP_BUFFER_EVENT_LAST
} UDP_BUFFER_EVENT_TAG;

/* event data */
typedef struct _DATA_ADDED_EVENT
{
    XBOOL threshold_crossed;
} DATA_ADDED_EVENT;

/* union of all udp buffer events */
typedef struct _UDP_BUFFER_EVENT
{
    UDP_BUFFER_EVENT_TAG tag;
    union
    {
	DATA_ADDED_EVENT data_added;
    } u;
} UDP_BUFFER_EVENT;

/* forward declaration */
typedef struct _UDP_RX_SRV_OBJECT UDP_RX_SRV_OBJECT;

#define NUM_BYTES_4_BITRATE_CALC 200000

/* struct to hold all data regarding a single socket */
typedef struct _UDP_RX_SRV_INPUT
{
    MS_NET_SRC     	 netsrc;
    int            	 sd;
    UDP_INPUT_STATE 	 state;
    unsigned int         timeout;
    unsigned int         num_bytes_4_bitrate;
    unsigned int         time_4_bitrate;
    UDP_RX_SRV_OBJECT   *p_object;
} UDP_RX_SRV_INPUT;

/* struct to hold data for a single client */
struct _UDP_RX_SRV_OBJECT
{
    void                *p_user_data;
    NET_RX_SRV_NFY_FUNC  nfy_func;	/* notify function to call */
    XCONNECTION          xcon;
    unsigned int       	 tp_size;
    XI64                 tp_size64;
    XI64                 next_packet_to_report;	/* for creating headers */
    BUFFER_MGR           buffer;	/* for managing the buffer */
    UDP_BUFFER_STATE     state;
    XULONG               threshold;
    unsigned int         push_quantum;	/* required alignment */
    XBOOL                is_reading;     /* true if server should be
					    reading from sockets */
    XULONG               unreported_bytes; /* data already read, but not yet
					      reported to client */
};

/* types of reuests that can be sent to the worker thread */
typedef enum _UDP_RX_SRV_REQ_TAG
{
    E_UDP_RX_SRV_REQ_INVALID = 0,

    E_UDP_RX_SRV_SET_THRESHOLD_REQ,
    E_UDP_RX_SRV_START_REQ,
    E_UDP_RX_SRV_STOP_REQ,
    E_UDP_RX_SRV_RELEASE_CHUNK_REQ,
    E_UDP_RX_SRV_TERM_REQ,

    E_UDP_RX_SRV_REQ_LAST
} UDP_RX_SRV_REQ_TAG;

/* information needed for setting threshold */
typedef struct _UDP_RX_SRV_SET_THRESH_INFO
{
    unsigned int          num_bytes;
} UDP_RX_SRV_SET_THRESH_INFO;

/* information needed for starting the server */
typedef struct _UDP_RX_SRV_START_INFO
{
    char        *p_buffer;
    int          buffer_size;
    unsigned int initial_threshold;
    unsigned int packet_size;
    unsigned int push_quantum;
    int          tp_size;
    MS_NET_SRC   p_srcs[MAX_NETWORK_SOURCES];
    int          num_srcs;
} UDP_RX_SRV_START_INFO;

/* information needed for releasing a chunk */
typedef struct _UDP_RX_SRV_RELEASE_CHUNK_INFO
{
    unsigned int num_bytes;
} UDP_RX_SRV_RELEASE_CHUNK_INFO;
/* struct used to convey data to the worker thread */
typedef struct _UDP_RX_SRV_REQ
{
    UDP_RX_SRV_OBJECT    *p_this;
    UDP_RX_SRV_REQ_TAG   tag;
    union
    {
	UDP_RX_SRV_SET_THRESH_INFO    set_threshold;
	UDP_RX_SRV_START_INFO         start;
	UDP_RX_SRV_RELEASE_CHUNK_INFO release_chunk;
    } u;
} UDP_RX_SRV_REQ;

/* struct used to convey data to the event_mgr_thread */
typedef struct _UDP_RX_SRV_RESPONSE
{
    UDP_RX_SRV_OBJECT   *p_this;
    NET_RX_SRV_NFY_DATA  nfy;
} UDP_RX_SRV_RESPONSE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* semaphore used to signal when the thread is up and running */
static void *ThreadActivationSem = XNULL;

/* storage for allocating src inputs (socket objects) */
static UDP_RX_SRV_INPUT *Inputs;

/* pipe for commands */
static int      CommandPipe[2] = {-1, -1};

/* array of file descriptors for poll */
static struct pollfd *PollFds;

/* polle'd socket map table, for fast lookup of sockets */
static UDP_RX_SRV_INPUT **SocketMap;

/* flags that one of the objects is dirty, i.e. either a socket has been
   added/removed, or it's state has changed. Only if this flag is raised, the
   global list of socket descriptors needs to be updated. */
static XBOOL IsDirty = XTRUE;
static XLONG MaxServers = -1;
static XLONG MaxInputs = -1;
static XLONG IpTunerUnlockedTimeout = -1;
static XLONG DataSocketClosingTimeout = -1;
static XLONG MaxContinuousReadsFromSocket = -1;
static XBOOL ChangeDefaultRcvBufferSize=XFALSE;
static XLONG CustomRcvBufferSize=-1;
static XLONG UdpErrorTolerance=-1;

/*****************************************************************************\
  \static function prototypes
\*****************************************************************************/

PRVFUNC MS_STATUS 	LoadConfiguration(void);
/* functions used to calculate memory allocation size */
PRVFUNC XULONG 		UdpSrvInputsSize(void);
PRVFUNC XULONG 		PollFdsSize(void);
PRVFUNC XULONG 		SocketMapSize(void);
PRVFUNC MS_STATUS 	DeclareMemoryNeeded(void);

/* thread used for accumalating multiple reads from UDP */
PRVFUNC void 	*UdpRecvServerThread(void *arg);

/* callback function used to change context to the event manager */
PRVFUNC void 	ReponseEvMgrCallback(EVENTMGR_NFY_DATA nfy_data);

PRVFUNC int 	UpdateGlobalFds(void);

PRVFUNC void 	HandleCommand(XBOOL *p_is_running);

PRVFUNC void HandleReadFromSockets(_in_ int 	nfds,
				   _in_ int 	nevents);

PRVFUNC void ReadFromSocket(_in_ UDP_RX_SRV_INPUT 	*p_input,
			    _in_ int 			 sd);

PRVFUNC int SetupIovec(_in_ UDP_RX_SRV_INPUT *p_input,
		       _in_ struct iovec     iov[]);

PRVFUNC MS_STATUS AddNetSrcs(_in_ UDP_RX_SRV_OBJECT     *p_this,
			     _in_ const MS_NET_SRC 	*p_srcs,
			     _in_ int   		 num_srcs);

PRVFUNC MS_STATUS AddNetSrc(
    _in_ UDP_RX_SRV_OBJECT   	*p_this,
    _in_ const MS_NET_SRC    	*p_src);

PRVFUNC UDP_RX_SRV_INPUT *AdoptOrphanedInput (
    _in_ UDP_RX_SRV_OBJECT      *p_this,
    _in_ const MS_NET_SRC       *p_src);

PRVFUNC XBOOL IsIpAddressEqual(_in_ const MS_NET_SRC 	*p_src1,
			       _in_ const MS_NET_SRC 	*p_src2);

PRVFUNC UDP_RX_SRV_INPUT *NewInput (
    _in_ UDP_RX_SRV_OBJECT      *p_this,
    _in_ const MS_NET_SRC       *p_src);

PRVFUNC XBOOL 	IsInUse(UDP_RX_SRV_INPUT *p_input);

PRVFUNC void 	FreeInput(UDP_RX_SRV_INPUT *p_input);

PRVFUNC XBOOL BelongsToThisObject(_in_ UDP_RX_SRV_OBJECT* 	p_object,
				  _in_ UDP_RX_SRV_INPUT*  	p_input);

PRVFUNC MS_STATUS 	CreateSocket(_out_ int *p_sd);

PRVFUNC MS_STATUS SetupAddressStruct(
    _in_ const MS_NET_SRC 	*p_src,
    _out_ struct sockaddr_in 	*p_address);

PRVFUNC MS_STATUS JoinMulticastGroup(
    _in_ const struct sockaddr_in 	*p_bind_address,
    _in_ const UDP_RX_SRV_INPUT 	*p_input);

PRVFUNC void CloseInputInfo(
    _in_out_ UDP_RX_SRV_INPUT  	*p_input);

PRVFUNC void 	CloseAllInputs(_in_ UDP_RX_SRV_OBJECT   *p_this);

PRVFUNC void HandleStartServerRequest(
    _in_ UDP_RX_SRV_OBJECT     	*p_this,
    _in_ const UDP_RX_SRV_START_INFO 	*p_start_info);

PRVFUNC void HandleStopServerRequest(_in_ UDP_RX_SRV_OBJECT     *p_this);

PRVFUNC void HandleReleaseChunkRequest(
    _in_ UDP_RX_SRV_OBJECT   		        *p_this,
    _in_ const  UDP_RX_SRV_RELEASE_CHUNK_INFO 	*p_release_chunk);

PRVFUNC void HandleSetThresholdRequest(
    _in_ UDP_RX_SRV_OBJECT   		   *p_this,
    _in_ const UDP_RX_SRV_SET_THRESH_INFO  *p_set_threshold);

PRVFUNC void HandleTermRequest(XBOOL *p_is_running);

PRVFUNC void CreateChunkReadNeededInfo(
    _in_ UDP_RX_SRV_OBJECT       	*p_this,
    _in_ unsigned int                  	 num_bytes,
    _out_ NET_RX_SRV_CHUNK_READY_INFO 	*p_chunk_ready_info);

PRVFUNC MS_STATUS CreateDestHeader(_in_ UDP_RX_SRV_OBJECT    *p_this,
				   _in_ unsigned int          num_bytes,
				   _out_ DEST_CONTENT_HEADER *p_header);

PRVFUNC MS_STATUS  UpdateDataReceived(_in_ UDP_RX_SRV_OBJECT  *p_this,
				      _in_ int                 num_bytes);

PRVFUNC void SendResponse(_in_ UDP_RX_SRV_OBJECT 	*p_this,
			  _in_ UDP_RX_SRV_RESPONSE 	*p_response);

PRVFUNC void SendServerStarted(_in_ UDP_RX_SRV_OBJECT 	*p_this,
			       _in_ MS_STATUS          	 ms_status);

PRVFUNC void 	SendServerStopped(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC void 	SendInitialSpeedCommand(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC void SendChunkReady(_in_ UDP_RX_SRV_OBJECT   	*p_this);

PRVFUNC void SendOverflow(_in_ UDP_RX_SRV_OBJECT   *p_this);

PRVFUNC void SendChunkReleased(_in_ UDP_RX_SRV_OBJECT   *p_this,
			       _in_ unsigned int         num_bytes);

PRVFUNC void SendError(_in_ UDP_RX_SRV_OBJECT         *p_this,
		       _in_ MS_STATUS                  ms_status);

PRVFUNC unsigned int CalcualateTimeDiff(_in_ unsigned int 	start_time,
					_in_ unsigned int 	end_time);

PRVFUNC void SendSrcTimeout(_in_ UDP_RX_SRV_OBJECT   	*p_this,
			    _in_ MS_NET_SRC            	*p_netsrc);

PRVFUNC void 	HandleTimeouts(unsigned int time_passed);

PRVFUNC int 	GetMinTimeout(void);

PRVFUNC XBOOL 	IsAboveThreshold(_in_ const UDP_RX_SRV_OBJECT *p_this,
				 _in_ XULONG             buffer_level);

PRVFUNC void CalculateBitrate(_in_ UDP_RX_SRV_INPUT *p_input,
			      _in_ int num_bytes);

/* input fsm functions */
PRVFUNC void InputFsm(_in_ UDP_RX_SRV_INPUT 	*p_input,
		      _in_ UDP_INPUT_EVENT 	 event_tag);

PRVFUNC void InputFsmSetState(_in_ UDP_RX_SRV_INPUT 	*p_input,
			      _in_ UDP_INPUT_STATE 	 new_state);

PRVFUNC void HandleInputEventOpened(
    _in_ UDP_RX_SRV_INPUT 	*p_input);

PRVFUNC void HandleInputEventPacketArrived(
    _in_ UDP_RX_SRV_INPUT 	*p_input);

PRVFUNC void HandleInputEventTimeout(
    _in_ UDP_RX_SRV_INPUT 	*p_input);

PRVFUNC void HandleInputEventClose(
    _in_ UDP_RX_SRV_INPUT 	*p_input);


/* buffer fsm functions */
PRVFUNC void BufferFsm(_in_ UDP_RX_SRV_OBJECT 	    *p_object,
		       _in_ const UDP_BUFFER_EVENT  *p_event);

PRVFUNC void BufferFsmSetState(_in_ UDP_RX_SRV_OBJECT 	*p_object,
			       _in_ UDP_BUFFER_STATE   	 new_state);

PRVFUNC void 	HandleBufferEventStart(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC void 	HandleBufferEventDataAdded(
    _in_ UDP_RX_SRV_OBJECT *p_this,
    _in_ const DATA_ADDED_EVENT  *p_data_added);

PRVFUNC void 	HandleBufferEventDataRemoved(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC void 	HandleBufferEventThresholdSet(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC void 	HandleBufferEventStop(_in_ UDP_RX_SRV_OBJECT *p_this);

PRVFUNC XBOOL   HasSpaceInBuffer(_in_ const UDP_RX_SRV_OBJECT *p_this);

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
const char *UdpRxSrvInputFsmEventToString(_in_ UDP_INPUT_EVENT event);

const char *UdpRxSrvInputFsmStateToString(_in_ UDP_INPUT_STATE state);

const char *UdpRxSrvBufferFsmEventToString(_in_ UDP_BUFFER_EVENT_TAG event_tag);

const char *UdpRxSrvBufferFsmStateToString(_in_ UDP_BUFFER_STATE state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_InitMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_InitMemory");
    MS_STATUS    ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_0("in initmemory");
    /* Load Configuration */
    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Declare all needed memory */
    ms_status = DeclareMemoryNeeded();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_0("InitMemory complete\n");

XDEBUG_EXIT_POINT:

    if(ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Memory declarations failed for UDP Receive Server");
    }
    return ms_status;
}


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Init");
    MS_STATUS    ms_status = MS_STATUS_OK;
    int i = 0;
    UDP_RX_SRV_INPUT *p_input;

    /* allocate memory for udp server objects */
    Inputs = (UDP_RX_SRV_INPUT*) MEMORY_MGR_malloc (UdpSrvInputsSize());

    /* allocate memory for PollFds */
    PollFds = (struct pollfd*) MEMORY_MGR_malloc(PollFdsSize());

    /* allocate memory for socket map */
    SocketMap = (UDP_RX_SRV_INPUT**) MEMORY_MGR_malloc(SocketMapSize());

    if((Inputs == XNULL) || (PollFds == XNULL) ||(SocketMap == XNULL))
    {
        MS_ASSERT_ZERO("Failed toallocate memory for udp receive server");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* initialize inputs pool */
    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];
	FreeInput(p_input);
    }

    /* Create this semaphore locked so we can block the thread until it's
       handle is valid */
    MS_PORT_CreateSemaphore(&ThreadActivationSem, 0); /* locked */

    /* Create the MDI SERVER Thread */
    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_UDP_RX_WT),
	UdpRecvServerThread,
	E_MS_PORT_THREAD_TYPE_UDP_RX_WT,
	XFALSE, /* do not create msg_q.
		   NOTE: flag IGNORED when using X_NDS_OS porting layer */
	XNULL);

    /* create pipe for control messages.
       NOTE: Pipes are created AFTER thread creation in order to support non
       posix porting that is using the thread's message queue as the pipes
    */
    MS_PORT_PipeCreate(&CommandPipe[0], &CommandPipe[1]);

    /* releasing this semaphore will allow the thread to start running */
    MS_PORT_ReleaseSemaphore(ThreadActivationSem);

    XDEBUG_TRACE2_0("init completed succesfully\n");

    /* this call will block until thread is up */
    INITERM_ThreadCreated("udp_recv_server_thread");

XDEBUG_EXIT_POINT:
    /* cleanup if error occured */
    if (ms_status != MS_STATUS_OK)
    {
	/* free allocated memory */
	if (Inputs != XNULL)
	{
	    MEMORY_MGR_free(Inputs);
	}
	if (PollFds != XNULL)
	{
	    MEMORY_MGR_free(PollFds);
	}
	if (SocketMap != XNULL)
	{
	    MEMORY_MGR_free(SocketMap);
	}
	/* close pipe ends*/
	if (CommandPipe[0] != -1)
	{
	    MS_PORT_PipeClose(CommandPipe[0]);
	}
	if (CommandPipe[1] != -1)
	{
	    MS_PORT_PipeClose(CommandPipe[1]);
	}
    }

    return ms_status;
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Term(void)
{
    UDP_RX_SRV_REQ req;
    req.tag = E_UDP_RX_SRV_TERM_REQ;

    /* send message to UDP thread */
    MS_PORT_PipeWrite(CommandPipe[1], &req, sizeof(req));
}

/*===========================================================================*/
PUBFUNC NET_RX_SRV_OBJECT *NET_RX_SRV_New(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_New");
    XDEBUG_TRACE1_0("");
    /* Allocate new object */
    return (NET_RX_SRV_OBJECT*)MEMORY_MGR_malloc(sizeof(UDP_RX_SRV_OBJECT));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Free(_in_ NET_RX_SRV_OBJECT     *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Free");
    XDEBUG_TRACE1_0("");

    MEMORY_MGR_free(p_net_srv);
}


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_Construct(
    _in_ NET_RX_SRV_OBJECT     *p_net_srv,
    _in_ XCONNECTION            xcon,
    _in_ void                  *p_user_data,
    _in_ NET_RX_SRV_NFY_FUNC    nfy_func)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Construct");
    MS_STATUS ms_status = MS_STATUS_OK;
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE1_4("IN p_this= %p, xcon = %ld, p_user_data = %p,"
		    " nfy_func = %p\n",
		    p_this, xcon, p_user_data, nfy_func);

    /* nullify whole struct */
    memset(p_this, 0, sizeof(UDP_RX_SRV_OBJECT));

    /* set some members */
    p_this->p_user_data = p_user_data;
    p_this->xcon = xcon;
    p_this->nfy_func = nfy_func;
    p_this->state = E_UDP_BUFFER_STATE_NOT_STARTED;

    return ms_status;
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Destruct(NET_RX_SRV_OBJECT *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Destruct");
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE1_1("IN p_this= %#x\n", p_this);

    /* nullify whole struct */
    memset(p_this, 0, sizeof(UDP_RX_SRV_OBJECT));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_SetThreshold (
    _in_ NET_RX_SRV_OBJECT   *p_net_srv,
    _in_ unsigned int        threshold)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_SetThreshold");
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;
    UDP_RX_SRV_REQ req;

    XDEBUG_TRACE1_1("threshold = %d", threshold);
    req.p_this = p_this;
    req.tag = E_UDP_RX_SRV_SET_THRESHOLD_REQ;
    req.u.set_threshold.num_bytes = threshold;

    /* send message to UDP thread */
    MS_PORT_PipeWrite(CommandPipe[1], &req, sizeof(req));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Start (
    _in_ NET_RX_SRV_OBJECT   	*p_net_srv,
    _in_ char                	*p_buffer,
    _in_ unsigned int            buffer_size,
    _in_ int                     initial_threshold,
    _in_ unsigned int            tp_size,
    _in_ unsigned int         	 push_quantum,
    _in_ const MS_NET_SRC 	*p_srcs,
    _in_ int 			 num_srcs)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Start");
    UDP_RX_SRV_REQ req;
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE1_7("p_this = %p, p_buffer = %p, buffer_size = %d,"
		    " initial_threshold = %d, "
		    "tp_size = %d, push_quantum = %d, num_srcs = %d",
		    p_this, p_buffer, buffer_size, initial_threshold,
		    tp_size, push_quantum, num_srcs);
    MS_ASSERT((buffer_size % push_quantum) == 0u);

    req.p_this = p_this;
    req.tag = E_UDP_RX_SRV_START_REQ;
    req.u.start.p_buffer = p_buffer;
    req.u.start.buffer_size = buffer_size;
    req.u.start.initial_threshold = initial_threshold;
    req.u.start.tp_size = tp_size;
    req.u.start.push_quantum = push_quantum;
    memcpy(req.u.start.p_srcs, p_srcs, num_srcs*sizeof(p_srcs[0]));
    req.u.start.num_srcs = num_srcs;

    /* send message to UDP thread to start the server */
    MS_PORT_PipeWrite(CommandPipe[1], &req, sizeof(req));
}


/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Stop (_in_ NET_RX_SRV_OBJECT   *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Stop");
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;
    UDP_RX_SRV_REQ req;

    XDEBUG_TRACE1_0("");

    req.p_this = p_this;
    req.tag = E_UDP_RX_SRV_STOP_REQ;

    /* send message to UDP thread to begin reading */
    MS_PORT_PipeWrite(CommandPipe[1], &req, sizeof(req));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_ReleaseChunk (
    _in_ NET_RX_SRV_OBJECT   *p_net_srv,
    _in_ int                  num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_ReleaseChunk");
    UDP_RX_SRV_OBJECT *p_this = (UDP_RX_SRV_OBJECT *)p_net_srv;
    UDP_RX_SRV_REQ req;

    XDEBUG_TRACE2_1("num_bytes = %d", num_bytes);

    req.p_this = p_this;
    req.tag = E_UDP_RX_SRV_RELEASE_CHUNK_REQ;
    req.u.release_chunk.num_bytes = num_bytes;

    /* send message to UDP thread to begin reading */
    MS_PORT_PipeWrite(CommandPipe[1], &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XULONG UdpSrvInputsSize(void)
/*!<
  \Description: returns the size (in bytes) of the udp server array
  \Returns: the size (in bytes) of the udp server array (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UdpSrvInputsSize");

    MS_ASSERT(MaxInputs >= 0);

    return (sizeof(UDP_RX_SRV_INPUT) * MaxInputs);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XULONG PollFdsSize(void)
/*!<
  \Description: returns the size (in bytes) of the PollFds array
  \Returns: the size (in bytes) of the PollFds array (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PollFdsSize");

    MS_ASSERT(MaxInputs > 0);

    /* PollFds length = MaxInputs + 1
       (one extra for command pipe)
       PollFds size = length * sizeof each element
    */
    return ((MaxInputs +1) * sizeof(struct pollfd));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XULONG SocketMapSize(void)
/*!<
  \Description: returns the size (in bytes) of the SocketMap array
  \Returns: the size (in bytes) of the SocketMap array (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SocketMapSize");

    MS_ASSERT(MaxInputs > 0);

    /* SocketMap length = MaxInputs+1
       (one extra for command pipe)
       SocketMap size = length * sizeof each element
    */
    return ((MaxInputs +1) * sizeof(UDP_RX_SRV_INPUT*));
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS LoadConfiguration(void)
/*!<
  \Description: Load params from the configuration manager
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("LoadConfiguration");

    MS_STATUS ms_status;
    XLONG max_inputs_per_server;

    /* max number of udp servers: load MaxClientPlayBacks */
    /* TODO: in the future, we need to add also the number of all
       client xconnections, not only playback */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxClientPlaybacks",
					       &MaxServers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxServers > 0);

    /* Load MaxRemuxedSockets */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxRemuxedSockets",
					       &max_inputs_per_server);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(max_inputs_per_server > 0);

    /* Load IpTunerUnlockedTimeout */
    ms_status = CONFIG_MGR_GetValueSignedInt32("IpTunerUnlockedTimeout",
					       &IpTunerUnlockedTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(IpTunerUnlockedTimeout >= 0);

    /* Load MaxContinuousReadsFromSocket */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxContinuousReadsFromSocket",
					       &MaxContinuousReadsFromSocket);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxContinuousReadsFromSocket >= 0);

    /* Load DataSocketClosingTimeout */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DataSocketClosingTimeout",
					       &DataSocketClosingTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(DataSocketClosingTimeout >= 0);

    /* Load ChangeDefaultRcvBufferSize */
    ms_status = CONFIG_MGR_GetValueBool("ChangeDefaultRcvBufferSize",
					&ChangeDefaultRcvBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load CustomRcvBufferSize */
    ms_status = CONFIG_MGR_GetValueSignedInt32("CustomRcvBufferSize",
					       &CustomRcvBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(CustomRcvBufferSize >= 0);

    /* Load number of erronus consecutive UDP packets that will be
       tolerated before a fatal error is raised */
    ms_status = CONFIG_MGR_GetValueSignedInt32("UdpErrorTolerance",
					       &UdpErrorTolerance);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(UdpErrorTolerance >= 0);

    /* calculate total number of inputs */
    MaxInputs = MaxServers * max_inputs_per_server;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS DeclareMemoryNeeded(void)
/*!<
  \Description: Declare all the needed memory for UDP receive servers
  \Returns: MS_STATUS_OK, or MS_STATUS_NO_MEMORY in case of failure
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DeclareMemoryNeeded");
    MS_STATUS ms_status;

    /* Declare needed memory for the UDP_RX_SRV_INPUT array (Inputs) */
    ms_status = MEMORY_MGR_DeclareNeededMemory(UdpSrvInputsSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for udp server objects */
    ms_status = MEMORY_MGR_DeclareNeededMemory(sizeof(UDP_RX_SRV_OBJECT),
					       MaxServers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for PollFds  */
    ms_status = MEMORY_MGR_DeclareNeededMemory(PollFdsSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for SocketMap */
    ms_status = MEMORY_MGR_DeclareNeededMemory(SocketMapSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FreeInput(UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Free's the given input by setting it's fields to invalid values
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    p_input->p_object = XNULL;
    p_input->sd = -1;
    p_input->timeout = UINT_MAX;
    p_input->state = E_UDP_INPUT_STATE_INVALID;
    memset(&p_input->netsrc, 0, sizeof(p_input->netsrc));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void ReponseEvMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the event_mgr callback, and passes udp
  data onto the netsrc filter
  \Parameters:
  \- nfy_data  :  data specific for each request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReponseEvMgrCallback");
    UDP_RX_SRV_OBJECT      *p_this;
    UDP_RX_SRV_RESPONSE    *p_response;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
		  sizeof(UDP_RX_SRV_RESPONSE));

    p_response =
	(UDP_RX_SRV_RESPONSE *)nfy_data.data.nfy_requested_data.p_arg;
    p_this = p_response->p_this;

    /* make sure that a function is registered */
    MS_ASSERT(p_this->nfy_func != XNULL);

    p_this->nfy_func(&p_response->nfy);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *UdpRecvServerThread(void *arg)
/*!<
  \Description: Thread which is in charge of accumalating multiple UDP packets
  into one cunk of data, according to the pre-defined threshold.
  If there is room for more packets request a read from UDP, else send a
  read_done command to the client.

  \Parameters:
  \- arg : is not used
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UdpRecvServerThread");
    XBOOL               is_running = XTRUE;
    int                 nevents;
    int                 nfds;
    int                 poll_timeout;
    unsigned int        poll_start_time;
    unsigned int        poll_end_time;
    unsigned int        time_passed;

    /* block the thread until it's handle is valid and pipes are created,
       this semaphore is released in the InitFrontEnd() function */
    MS_PORT_AcquireSemaphore(ThreadActivationSem);

    XDEBUG_TRACE1_2("UDP receive server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
 		    MS_PORT_GetThreadID());

    INITERM_ThreadIsUp("udp_recv_server", E_MS_PORT_THREAD_TYPE_UDP_RX_WT);

    while (is_running)
    {
	/* if needed, update list of file descriptors being polled on */
	if (IsDirty)
	{
	    nfds = UpdateGlobalFds(); /* will lower the isdirty flag */
	}

	/* get the minimum timeout */
	poll_timeout = GetMinTimeout();

	/* remember the time of the poll */
	poll_start_time = MS_PORT_GetTimeInMilli();

	XDEBUG_TRACE3_3("before poll: start_time = %u, nfds = %d,"
			" timeout = %d",
			poll_start_time, nfds, poll_timeout);

	/* the poll itself.
	   the number or file descriptors is the number of reading
	   sockets plus one for the command pipe */
	/* Shali : nfds might be not initialized */
	nevents = poll(PollFds, nfds, poll_timeout);
	if (nevents < 0)
	{
	    /*TODO: Check if need to handle interrupted system call */
	    if (errno != EINTR)
	    {
		XDEBUG_ERR1_1("poll failed: %s", MS_PORT_ErrnumToString(errno));
		MS_ASSERT_ZERO("Poll() error occured");
		MS_ERROR_NfyFatalError(MS_STATUS_ERROR,
				       "Poll error in udp_recv_server");
		/* there is no point in continuing, so exit the loop */
		break;
	    }
	    /* loop back and try again */
	    continue;
	}

	/* get current time */
	poll_end_time = MS_PORT_GetTimeInMilli();

	/* calculate time spent blocked on poll */
	time_passed = CalcualateTimeDiff(poll_start_time, poll_end_time);

	XDEBUG_TRACE3_3("after poll: end_time = %u, nevents = %d,"
			" time_passed = %u",
			poll_start_time, nevents, time_passed);

	/* check for any timeouts, and handle them */
	HandleTimeouts(time_passed);

	if (nevents > 0) /* if there are other events proceed to handle them*/
	{
	    /* first check if there were any commands given (entry 0 in array)*/
	    if (PollFds[0].revents)
	    {

		MS_ASSERT(PollFds[0].revents == POLLIN);
		HandleCommand(&is_running);
		--nevents;
	    }

	    /* socketmap is valid only if number of sockets has not changed due
	       to a command, hence read only if it is not dirty */
	    if ((! IsDirty) && is_running)
	    {
		/* now check if there is data to read (from sockets) */
		HandleReadFromSockets(nfds-1, nevents);
	    }
	}
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC unsigned int CalcualateTimeDiff(_in_ unsigned int start_time,
					_in_ unsigned int end_time)
/*!<
  \Description: Calculates the amount of time (in milliseconds) that has
  passed between start_time and end_time, considering wrap-around also.
  \Parameters:
  \- start_time:
  \- end_time:
  \Returns: number of milli seconds passed between start and end
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalcualateTimeDiff");
    unsigned int diff;
    XDEBUG_TRACE3_2("start_time = %u, end_time = %u", start_time, end_time);

    if (end_time >= start_time) /* normal behaviour */
    {
	diff  = end_time - start_time;
    }
    else   /* wrap-around occured */
    {
	diff = (UINT_MAX - start_time) + end_time;
	XDEBUG_TRACE1_3("wrap-around detected: start = %u, end = %u, "
			"diff = %u", start_time, end_time, diff);
    }
    return diff;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTimeouts(unsigned int time_passed)
/*!<
  \Description: Iterates over all objects and all open sockets to check if
  any timeouts have expired. If a timeout has been reached, sends an event to
  the InputFsm. If timeout has not been reached yet, subtract the time_passed
  from the time left till timeout.
  \Parameters:
  \- time_passed: Amount of time passed during the poll() command.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    int i;
    UDP_RX_SRV_INPUT 	*p_input;

    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];

	if (IsInUse(p_input))
	{
	    if (time_passed >= p_input->timeout) /* timed-out */
	    {
		/* send event to fsm */
		InputFsm(p_input, E_UDP_INPUT_EVENT_TIMEOUT);
	    }
	    else
	    {
		p_input->timeout -= time_passed;
	    }
	}
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC int GetMinTimeout(void)
/*!<
  \Description: Iterates over all open socket objects and finds the
  minimum timeout.
  \Parameters:
  \-
  \Returns: The minimum timeout for the next poll.
  NOTE: This function relies on the fact that all unused input structs have
  there timeout set to (-1), make sure it's true!
  \*---------------------------------------------------------------------------*/
{
    int 		i;
    unsigned int 	min_timeout = UINT_MAX;
    int 		poll_timeout;

    UDP_RX_SRV_INPUT 	*p_input;

    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];

        /* check if is in use and has valid timeout */
	if (IsInUse(p_input))
	{
	    min_timeout = MIN(min_timeout, p_input->timeout);
	}
    }
    /* poll received an int (not unsigned int), so need to convert it */
    if (min_timeout <= INT_MAX)
    {
	poll_timeout = min_timeout;
    }
    else
    {
	/* same as writting: poll_timeout = UINT_MAX */
	poll_timeout = -1 ;
    }

    return poll_timeout;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int UpdateGlobalFds(void)
/*!<
  \Description: Iterates over all objects and 'collects' all the valid sockets
  that are in 'reading' state.
  \Parameters:
  \Returns: number of 'reading' sockets found
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateGlobalFds");

    int i;
    int nfds = 1; /* one for command pipe */
    UDP_RX_SRV_INPUT *p_input;

    /* initialize fds array */
    memset (PollFds, 0, sizeof(PollFds));
    memset (SocketMap, 0, sizeof(SocketMap));

    /* set first fds to the command pipe read fd */
    PollFds[0].fd = CommandPipe[0];
    PollFds[0].events = POLLIN;

    /* set another fds for each socket */
    for (i=0; i< MaxInputs; ++i)
    {
	p_input = &Inputs[i];

	/* check if input is used by a reading object */
	if ((IsInUse(p_input)) &&
	    (p_input->p_object) &&
	    (p_input->p_object->is_reading))
	{
	    /* set fd */
	    PollFds[nfds].fd = p_input->sd;
	    /* set events to POLLIN */
	    PollFds[nfds].events = POLLIN;
	    /* set entry in socket map table */
	    SocketMap[nfds] = p_input;
	    /* increment counter */
	    ++nfds;
	}
    }

    /* lower 'dirty' flag */
    IsDirty = XFALSE;

    XDEBUG_TRACE3_1("nfds = %d", nfds);
    return nfds;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleReadFromSockets(_in_ int nfds,
				   _in_ int nevents)
/*!<
  \Description: check all sockets (upto nevents) in list and read from
  any one that is ready. If an error is encountered for one of the objects,
  an error message is sent to the object and reading stops for that object.
  \Parameters:
  \- nfds : total number of fds to iterate over
  \- nevents : number of event in those fds, used to optimize the loop
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadFromSockets");
    int 		 i;
    UDP_RX_SRV_INPUT    *p_input;

    XDEBUG_TRACE3_2("nfds = %d, nevents = %d", nfds, nevents);

    for (i=1; (i<=nfds) && (nevents>0); ++i)
    {
	if (PollFds[i].revents)
	{
	    /* currently only POLLIN supported */
	    if (PollFds[i].revents != POLLIN)
	    {
		XDEBUG_ERR1_2("polling fd %d, returned unsupported event %d",
			      PollFds[i].fd, PollFds[i].revents);
		continue;
	    }

	    /* the object that 'owns' this socket */
	    p_input = SocketMap[i];

	    /* check that input is still in use and that the object's state
	       has not changed to 'not reading' due to an explicit command or
	       due to lack of space (from reading a previous socket belonging
	       to the same object) */
	    if ((IsInUse(p_input)) &&
		(p_input->p_object) &&
		(p_input->p_object->is_reading))
	    {
		/* read from the socket until it there is no more data
		   (read would block), or client buffer is full (overflow) */
		ReadFromSocket(p_input, PollFds[i].fd);
	    }

	    /* decrement unserviced event counter */
	    --nevents;
	}
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void ReadFromSocket(_in_ UDP_RX_SRV_INPUT *p_input,
			    _in_ int               sd)
/*!<
  \Description: finds the object which owns this sd, and performs a read
  from the socket.
  \Parameters:
  \- p_this : pointer to this object
  \- sd : socket to read from
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFromSocket");
    MS_STATUS  		 ms_status 	   = MS_STATUS_OK;
    struct iovec 	 iov[2];
    struct msghdr 	 hdr;
    int    		 num_dests = 1;
    int    		 len = 0;
    int    		 num_loops = 0;
    int                  num_bytes_in_loops = 0;
    unsigned int         num_consecutive_errors = 0;

    /* make sure this isn't an orphan input */
    MS_ASSERT(p_input->p_object);
    /* sanity check */
    MS_ASSERT(MaxContinuousReadsFromSocket > 0);

    /* read in a loop until it has no more data, or the buffer is full,
       or errors have exceeded the tolerance level */
    while ((HasSpaceInBuffer(p_input->p_object)) &&
	   (num_loops < MaxContinuousReadsFromSocket) &&
	   (num_consecutive_errors < (unsigned)UdpErrorTolerance))
    {
	/* increment loop counter */
	++num_loops;

	/* setup iovec to read into */
	num_dests = SetupIovec(p_input, &iov[0]);

	/* recvmsg */
	/* set msg header */
	memset(&hdr, 0,  sizeof(hdr));
	hdr.msg_iov = iov;
	hdr.msg_iovlen = num_dests;
	hdr.msg_control = 0;
	hdr.msg_controllen = 0;
	hdr.msg_flags = 0;
	/* read a udp packet if such exists (non-blocking) */
	len = recvmsg(sd, &hdr, 0);
	if (len < 0)
	{
	    if (errno == EAGAIN) /* read would block, exit function */
	    {
		break;
	    }
	    else if (errno == EINTR)  /* interrupted system call, read again */
	    {
		continue;
	    }
	    else
	    {
		XDEBUG_ERR1_1("recvmsg failed: %s", MS_PORT_ErrnumToString(errno));
		XDEBUG_TRACE1_1("iov[0].iov_len=%d", iov[0].iov_len);
		if (hdr.msg_iovlen > 1)
		{
		    XDEBUG_TRACE1_1("iov[1].iov_len=%d", iov[1].iov_len);
		}
		MS_ASSERT_ZERO("recvmsg failed");
		XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
		break;
	    }
	}

	/* check that we received whole packets*/
	if ((len % p_input->p_object->tp_size) != 0)
	{
	    XDEBUG_ERR1_3("received %d bytes on socket %d, transport packet"
			  " size is %d, so we didn't receive whole tranport"
			  " packets!!!", len, sd,
			  p_input->p_object->tp_size);

	    MS_ASSERT_ZERO("num of bytes received does not divide into"
			       " whole transport packets");
	    /* since we did not receive whole packets, assume it is corrupt
	       data and ignore it. Hence set len=0 */
	    len = 0;
	    /* raise error counter */
	    num_consecutive_errors++;
	}
	else /* received whole transport packets */
	{
	    /* update amount of data in buffer, this function will send a
	       'chunk ready' of 'overflow' event if needed */
	    ms_status = UpdateDataReceived(p_input->p_object, len);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* calculate bitrate */
	    CalculateBitrate(p_input, len);
	}

	/* remember the cumulative number of bytes read in the while loop */
	num_bytes_in_loops += len;

    } /* while */

    /* check if we exited the loop due to udp errors */
    if (num_consecutive_errors == (unsigned)UdpErrorTolerance)
    {
	XDEBUG_ERR1_1("seen %d consecutive erroneous UDP packets",
		      UdpErrorTolerance);
	XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
    }


    /* If received a numberof good packets (num_bytes > 0),
       send event to Fsm */
    if (num_bytes_in_loops > 0)
    {
	InputFsm(p_input, E_UDP_INPUT_EVENT_PACKETS_RECEIVED);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* stop server reading, and raise dirty flag */
	p_input->p_object->is_reading = XFALSE;
	IsDirty = XTRUE;
	/* send error to client */
	SendError(p_input->p_object, ms_status);
    }
    XDEBUG_TRACE3_3("exiting... socket  = %d, num_loops = %d"
		    "bytes read in all loops = %d",
		    sd, num_loops, num_bytes_in_loops);
}

/*---------------------------------------------------------------------------*/
PRVFUNC int SetupIovec(_in_ UDP_RX_SRV_INPUT *p_input,
		       _in_ struct iovec     iov[])
/*!<
  \Description: Setup array of iovec structs, according to available space
  in client buffer.
  \Parameters:
  \- p_input: pointer to input object
  \- iov: pointer to iovec array, which is to be filled.
  \Returns: number of entries in iovec array.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetupIovec");

    char                *p_dest;
    char 		*p_dest_aux;
    XULONG 		 num_bytes;
    XULONG		 num_bytes_aux;
    int                  num_dests = 1; /* default value */

    /* get write pointers */
    BUFFER_MGR_GetWritePointers(&p_input->p_object->buffer,
				&num_bytes, &p_dest,
				&num_bytes_aux, &p_dest_aux);

    XDEBUG_TRACE3_2("num_bytes = %d, num_bytes_aux = %d",
		    num_bytes, num_bytes_aux);

    /* setup iovec for the two destinations */
    iov[0].iov_base = p_dest;
    iov[0].iov_len  = num_bytes;
    if (num_bytes_aux > 0)
    {
	iov[1].iov_base = p_dest_aux;
	iov[1].iov_len  = num_bytes_aux;
	num_dests = 2; /* TODO: Consider creating iovec of length 2,
			  only when p_dest < MTU */
    }

#if defined(STBS_RECVMSG_PROBLEMS)
    /*
       TODO: In STBS when num_dests = 2, recv msg returns two packets but
       the second packet is all zeros
    */
    num_dests = 1;
#endif

    return num_dests;
}



/*---------------------------------------------------------------------------*/
PRVFUNC void CalculateBitrate(_in_ UDP_RX_SRV_INPUT 	*p_input,
			      _in_ int 			 num_bytes)
/*!<
  \Description: Calculates the bitrate of the last NUM_BYTES_4_BITRATE_CALC
  for this socket.
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

    XDEBUG_DEFINE_FUNC_INFO("CalculateBitrate");
    unsigned int current_time = 0u;

    p_input->num_bytes_4_bitrate += num_bytes;

    if (p_input->num_bytes_4_bitrate > NUM_BYTES_4_BITRATE_CALC)
    {
	current_time = MS_PORT_GetTimeInMilli();

	XDEBUG_TRACE1_2("sd = %d, bitrate = %d KByte/Sec", p_input->sd,
			(((p_input->num_bytes_4_bitrate*1000)/
			  (1024)) /
			 (CalcualateTimeDiff(p_input->time_4_bitrate , current_time))));

	/* reset byte counter */
	p_input->num_bytes_4_bitrate = 0;
	/* keep record of current time */
	p_input->time_4_bitrate = current_time;
    }
#endif
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleCommand(XBOOL *p_is_running)
/*!<
  \Description: read command from pipe and dispatch to appropriate handler
  \Parameters:
    \- p_is_running : pointer to the running condition of the UDP receive
                      server main-thread's loop
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCommand");
    UDP_RX_SRV_REQ      req;
    UDP_RX_SRV_OBJECT   *p_this;

    /* read command from pipe */
    MS_PORT_PipeRead(CommandPipe[0], &req, sizeof(req));

    p_this = req.p_this;

    XDEBUG_TRACE2_2("received command %d, for p_this = %p", req.tag, p_this);

    switch(req.tag)
    {
	case E_UDP_RX_SRV_SET_THRESHOLD_REQ:
	    HandleSetThresholdRequest(p_this, &req.u.set_threshold);
	    break;

	case E_UDP_RX_SRV_START_REQ:
	    HandleStartServerRequest(p_this, &req.u.start);
	    break;

	case E_UDP_RX_SRV_STOP_REQ:
	    HandleStopServerRequest(p_this);
	    break;

	case E_UDP_RX_SRV_RELEASE_CHUNK_REQ:
	    HandleReleaseChunkRequest(p_this, &req.u.release_chunk);
	    break;

	case E_UDP_RX_SRV_TERM_REQ:
	    HandleTermRequest(p_is_running);
	    break;

	default:
	    MS_ASSERT_ZERO("unrecongnized command to thread");
	    break;
    }

    /* raise the dirty flag */
    IsDirty = XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS AddNetSrcs(_in_ UDP_RX_SRV_OBJECT     *p_this,
			     _in_ const MS_NET_SRC 	*p_srcs,
			     _in_ int   		 num_srcs)
/*!<
  \Description: loops over list of srcs and adds them, if an error occurs it
  stops adding the sources and exits.

  \Parameters:
  \- p_this  :  This server object
  \- p_srcs: array of net srcs
  \- num_srcs :  number of net srcs in array.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddNetSrcs");
    MS_STATUS ms_status = MS_STATUS_OK;
    int i;

    for (i=0; i<num_srcs; ++i)
    {
	ms_status = AddNetSrc(p_this, &p_srcs[i]);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS AddNetSrc(
    _in_ UDP_RX_SRV_OBJECT   *p_this,
    _in_ const MS_NET_SRC    *p_src)
/*!<
  \Description: Allocates a new socket_info object, creates a new socket,
  binds it and if a multicast address is
  supplied - joins the mulitcast group via IGMP.

  \Parameters:
  \- p_this  :  This server object
  \- p_src: information describing the network src.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddNetSrc");
    MS_STATUS ms_status = MS_STATUS_OK;
    UDP_RX_SRV_INPUT *p_input;
    struct sockaddr_in bind_address;
    int address_first_byte;

     XDEBUG_TRACE1_3("address = %s:%d, type = %s",
		    p_src->ip_address, p_src->port_num,
		   ( p_src->type==MS_NET_SRC_TYPE_AV)?"AV":
		    ((p_src->type==MS_NET_SRC_TYPE_DATA)?"DATA":
		    "???"));

    /* try to find an open 'orphaned' input that is connected to this netsrc
       and 'adopt' it */
    p_input = AdoptOrphanedInput(p_this, p_src);
    if (!p_input) /* couldn't find one */
    {
	/* did not find orphanged input, so create new one */
	p_input = NewInput(p_this, p_src);

	if (p_input == XNULL)
	{
	    XDEBUG_ERR1_1("p_this = %p, can't add src, out of memory",
			  p_this);
	    XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
	}

	/* create socket */
	ms_status = CreateSocket(&p_input->sd);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* setup network address struct */
	ms_status = SetupAddressStruct(p_src, &bind_address);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef STBS_PROBLEMS
	bind_address.sin_addr.s_addr = htonl(INADDR_ANY);
#endif

	/* bind socket */
	if (bind(p_input->sd, (struct sockaddr*)&bind_address,
		 sizeof(bind_address)) < 0)
	{
	    XDEBUG_ERR1_1("bind socket failed: %s", MS_PORT_ErrnumToString(errno));
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

#ifdef STBS_PROBLEMS
	inet_pton(AF_INET, p_src->ip_address, &bind_address.sin_addr);
#endif

	/* if this is multicast address - send add membership request */
	address_first_byte = atoi(p_src->ip_address);
	if ((address_first_byte >= 224) && (address_first_byte <= 239))
	{
	    ms_status = JoinMulticastGroup(&bind_address, p_input);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }

    /* initialize timeout */
    p_input->timeout = UINT_MAX;

    /* send event to input fsm */
    InputFsm(p_input, E_UDP_INPUT_EVENT_OPENED);

XDEBUG_EXIT_POINT:
    if ((ms_status != MS_STATUS_OK) && p_input)
    {
	XDEBUG_ERR1_2("failed to add netsrc %s:%p",
		      p_src->ip_address, p_src->port_num);
	/* specifically close this input info, all other opened inputs will
	   be closed in the FSM via with the usual timeout mechanism */
	CloseInputInfo(p_input);
    }
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC UDP_RX_SRV_INPUT *AdoptOrphanedInput (
    _in_ UDP_RX_SRV_OBJECT      *p_this,
    _in_ const MS_NET_SRC       *p_src)
/*!<
  \Description: Keeps a record of the given (sd, multicast group) pair,
  for further referencing.
  \Parameters:
  \- p_this  :  This server object
  \- sd : The socket used for receiving this input.
  \- p_src: Information describing the network source.
  \Returns: pointer to new input_info (in array) or XNULL if no room is left
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AdoptOrphanedInput");

    int i;
    UDP_RX_SRV_INPUT *p_input;

    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];

	/* check if it is an opened, equal netsrced, orphaned input */
	if ((IsInUse(p_input)) &&
	    IsIpAddressEqual(&p_input->netsrc, p_src) &&
	    (!p_input->p_object))
	{
	    XDEBUG_TRACE1_3("found orphaned netsrc %s:%d, on socket = %d",
			    p_src->ip_address, p_src->port_num, p_input->sd);
	    /* adopt it, note that the type of netsrc might have changed, e.g.
	     it may change from SI to AV */
	    p_input->p_object = p_this;
	    return p_input;
	}
    }
    return XNULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC UDP_RX_SRV_INPUT *NewInput (
    _in_ UDP_RX_SRV_OBJECT      *p_this,
    _in_ const MS_NET_SRC       *p_src)
/*!<
  \Description: Keeps a record of the given (sd, multicast group) pair,
  for further referencing.
  \Parameters:
  \- p_this  :  This server object
  \- p_src: Information describing the network source.
  \Returns: pointer to new input_info (in array) or XNULL if no room is left
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("NewInput");
    int i;
    UDP_RX_SRV_INPUT *p_input;

    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];

	if (!IsInUse(p_input)) /* available */
	{
	    XDEBUG_TRACE1_2("creating new input %s:%d",
			    p_src->ip_address, p_src->port_num);
	    /* keep sd and input address */
	    p_input->p_object = p_this;
	    p_input->netsrc = *p_src;
	    return p_input;
	}
    }

    return XNULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsInUse(_in_ UDP_RX_SRV_INPUT* p_input)
/*!<
  \Description: Checks if the given input object is in use, by checking the
  value of the socket.
  \Parameters:
  \- p_input: pointer to the input object
  \Returns: XTRUE if is free, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    return XBOOLIFY(p_input->sd != -1);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL BelongsToThisObject(_in_ UDP_RX_SRV_OBJECT* p_this,
				  _in_ UDP_RX_SRV_INPUT*  p_input)
/*!<
  \Description: Checks if the given input object is used by this object.
  \Parameters:
  \- p_object: pointer to this object
  \- p_input: pointer to the input object in question
  \Returns: XTRUE if belongs, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    return XBOOLIFY((IsInUse(p_input)) &&
		    (p_input->p_object == p_this));
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS CreateSocket(_out_ int *p_sd)
/*!<
  \Description: Creates a socket and sets it no non blocking mode.
  \Parameters:
  \- p_sd: will hold new socket descriptor.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateSocket");
    MS_STATUS ms_status = MS_STATUS_OK;
    int recv_buf_size;
    socklen_t arg_size;

    *p_sd=socket(AF_INET, SOCK_DGRAM, 0);
    if (*p_sd < 0)
    {
	XDEBUG_ERR1_1("create socket failed: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("created socket %d", *p_sd);

    /* set the o_nonblock flag */
    arg_size = sizeof(recv_buf_size);
    if (getsockopt(*p_sd,
		   SOL_SOCKET,
		   SO_RCVBUF,
		   &recv_buf_size,
		   &arg_size) == -1)
    {
        XDEBUG_ERR1_1("client get socket options: %s", MS_PORT_ErrnumToString(errno));
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("Socket receive buffer size is %d bytes",
			recv_buf_size);
    }

    if (ChangeDefaultRcvBufferSize)
    {
	if (setsockopt(*p_sd,
		       SOL_SOCKET,
		       SO_RCVBUF,
		       &CustomRcvBufferSize,
		       sizeof(CustomRcvBufferSize)) == -1)
	{
	    XDEBUG_ERR1_1("set receive buffer size failed: %s",
			  MS_PORT_ErrnumToString(errno));
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if (getsockopt(*p_sd,
		       SOL_SOCKET,
		       SO_RCVBUF,
		       &recv_buf_size,
		       &arg_size) == -1)
	{
	    XDEBUG_ERR1_1("client get socket options: %s", MS_PORT_ErrnumToString(errno));
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("After changing - socket receive buffer size "
			    "is %d bytes", recv_buf_size);
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS JoinMulticastGroup(
    _in_ const struct sockaddr_in *p_address,
    _in_ const UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Tell the kernel we want to join that multicast group.
  \Parameters:
  \- p_address  : Pointer to network address struct
  \- p_input: information describing the multicast group.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JoinMulticastGroup");
    MS_STATUS ms_status = MS_STATUS_OK;
    struct ip_mreq mreq;

    mreq.imr_multiaddr = p_address->sin_addr;
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    if (setsockopt(p_input->sd,
		   IPPROTO_IP,
		   IP_ADD_MEMBERSHIP,
		   &mreq,
		   sizeof(mreq)) < 0)
    {
	XDEBUG_ERR1_2("join multicast setsockopt failed : %s address is %s",
		      MS_PORT_ErrnumToString(errno),
		      p_input->netsrc.ip_address);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE2_2("joined multicast group %s:%d",
		    p_input->netsrc.ip_address, p_input->netsrc.port_num);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS SetupAddressStruct(
    _in_ const MS_NET_SRC *p_src,
    _out_ struct sockaddr_in *p_address)
/*!<
  \Description: fills in a network address struct, based on the address string
  and port number received in the input.
  \Parameters:
  \- p_src: information describing the network address group.
  \- p_address  : Pointer to network address struct to be filled.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetupAddressStruct");
    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    memset(p_address, 0, sizeof(*p_address));
    p_address->sin_family = (sa_family_t) AF_INET;
    p_address->sin_port = htons(p_src->port_num);
    if (strlen(p_src->ip_address) > 0u)
    {
	/* convert string to address struct */
	res = inet_pton(AF_INET,
			p_src->ip_address, &p_address->sin_addr);
	if (res < 0)
	{
	    XDEBUG_ERR1_1("invalid address family: %s", MS_PORT_ErrnumToString(errno));
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	if (res == 0)
	{
	    XDEBUG_ERR1_1("address %s is not a valid address",
			  p_src->ip_address);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }
    else /* no address was supplied - use any */
    {
	p_address->sin_addr.s_addr = htonl(INADDR_ANY);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CloseInputInfo(_in_out_ UDP_RX_SRV_INPUT  *p_input)
/*!<
  \Description: If socket is valid, close it. Signal that object is free by
  setting sd to invalid value.
  \Parameters:
  \- p_input: pointer to the input_info struct to be cleaned
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CloseInputInfo");

    /* if socket was already opened, try to close it */
    if (p_input->sd >= 0)
    {
	if (close(p_input->sd) < 0)
	{
	    XDEBUG_ERR1_2("closing of socket %d failed: %s",
			  p_input->sd, MS_PORT_ErrnumToString(errno));
	    MS_ASSERT_ZERO("failed to close socket");
	}
	else
	{
	    XDEBUG_TRACE1_1("closed socket %d", p_input->sd);
	}
    }

    /* release allocated struct by invalidating object, socket and state */
    FreeInput(p_input);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsIpAddressEqual(_in_ const MS_NET_SRC *p_src1,
			       _in_ const MS_NET_SRC *p_src2)
/*!<
  \Description: Compares the IP address in two netsrcs
  \Parameters:
  \- p_src1: first netsrc to compare
  \- p_src2: second netsrc to compare
  \Returns: XTRUE if netsrcs are equal, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    return XBOOLIFY( (strcmp(p_src1->ip_address, p_src2->ip_address) == 0) &&
		     (p_src1->port_num == p_src2->port_num));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleStartServerRequest(_in_ UDP_RX_SRV_OBJECT     *p_this,
				      _in_ const UDP_RX_SRV_START_INFO *p_start_info)
/*!<
  \Description: Change state to 'reading'. The next iteration of the 'poll'
  loop will add all these sockets to the poll.
  \Parameters:
  \- p_this  :  This server object
  \- p_start_info: Information needed to start reading from network
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartServerRequest");
    MS_STATUS ms_status = MS_STATUS_OK;
    UDP_BUFFER_EVENT event;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* add netsrcs */
    ms_status = AddNetSrcs(p_this, p_start_info->p_srcs,
			   p_start_info->num_srcs);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* send initial speed command */
    SendInitialSpeedCommand(p_this);

    /* setup buffer manager */
    BUFFER_MGR_Construct(&p_this->buffer,
			 p_start_info->p_buffer,
			 (XULONG)p_start_info->buffer_size);

    /* set initial threshold */
    p_this->threshold = p_start_info->initial_threshold;

    /* keep packet size (as int) */
    p_this->tp_size = p_start_info->tp_size;

    /* and keep it as XI64 also (for quicker calculations later on) */
    XI64SetLong(&p_this->tp_size64, 0, p_start_info->tp_size);

    /* keep record of required alignment */
    p_this->push_quantum = p_start_info->push_quantum;

    /* send event to fsm */
    event.tag = E_UDP_BUFFER_EVENT_START;
    BufferFsm(p_this, &event);

XDEBUG_EXIT_POINT:
    /* if not all inputs were opened succesfully, close & notify error */
    if (ms_status != MS_STATUS_OK)
    {
	/* close all inputs that may have been opened */
	CloseAllInputs(p_this);
	/* notify that server has not started due to error */
	SendServerStarted(p_this, ms_status);
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleReleaseChunkRequest(
    _in_ UDP_RX_SRV_OBJECT           		*p_this,
    _in_ const UDP_RX_SRV_RELEASE_CHUNK_INFO 	*p_release_chunk)
/*!<
  \Description: Releases the given number of bytes, i.e. advances the buffer
  read pointers to make more room in buffer.
  \Parameters:
  \- p_this  :  This server object
  \- p_release_chunk: info describing chunk to release
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReleaseChunkRequest");
    MS_STATUS ms_status = MS_STATUS_OK;
    UDP_BUFFER_EVENT event;
    unsigned int bytes_to_release = p_release_chunk->num_bytes;
    XULONG max_bytes_to_release =
	(BUFFER_MGR_GetSize(&p_this->buffer) - p_this->unreported_bytes);


    XDEBUG_TRACE2_3("before removing: num_bytes = %d, buffer_size = %d,"
		    " unreported_bytes = %d",
		    bytes_to_release,
		    BUFFER_MGR_GetSize(&p_this->buffer),
		    p_this->unreported_bytes);

    /* check that chunk to release isn't too big */
    if (p_release_chunk->num_bytes > max_bytes_to_release)
    {
	XDEBUG_ERR1_4("can't remove %d bytes, buffer_size = %d,"
		      " unreported_bytes = %d, so only %d bytes remain "
		      "unreleased",
		      bytes_to_release,
		      BUFFER_MGR_GetSize(&p_this->buffer),
		      p_this->unreported_bytes,
		      max_bytes_to_release);
	MS_ASSERT_ZERO("truncating released chunk");

	/* truncate bytes to release */
	bytes_to_release = max_bytes_to_release;
    }

    /* advance buffer read pointers by amount read */
    ms_status = BUFFER_MGR_AdvanceReadPointers(
	&p_this->buffer,
	p_release_chunk->num_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* send event to buffer fsm */
    event.tag = E_UDP_BUFFER_EVENT_DATA_REMOVED;
    BufferFsm(p_this, &event);

    /* notify client */
    SendChunkReleased(p_this, p_release_chunk->num_bytes);
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to remove chunk from buffer");
	/* tell client to cancel item due to error */
	SendError(p_this, ms_status);
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleSetThresholdRequest(
    _in_ UDP_RX_SRV_OBJECT          *p_this,
    _in_ const UDP_RX_SRV_SET_THRESH_INFO *p_set_threshold)
/*!<
  \Description: Set's the new high threshold value. If at the time of setting
  the amount of data in buffer is already higher than given threshold. A
  chunk ready event will be fired.
  \Parameters:
  \- p_this  :  This server object
  \- p_set_threshold: info how to set threshold
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetThresholdRequest");
    UDP_BUFFER_EVENT event;

    XDEBUG_TRACE2_2("setting threshold to %d, buffer_size = %d",
		    p_set_threshold->num_bytes,
		    BUFFER_MGR_GetSize(&p_this->buffer));

    /* make sure that threshold is larger than push quantum */
    if (p_set_threshold->num_bytes >= p_this->push_quantum)
    {
	p_this->threshold = p_set_threshold->num_bytes;
    }
    else
    {
	XDEBUG_ERR1_2("Can't set threshold %u, it's too low..."
		      " setting it to the push quantum %u",
		      p_set_threshold->num_bytes, p_this->push_quantum);
    }
    /* send event to buffer fsm */
    event.tag = E_UDP_BUFFER_EVENT_THRESHOLD_SET;
    BufferFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleStopServerRequest(_in_ UDP_RX_SRV_OBJECT     *p_this)
/*!<
  \Description: Change state to 'not reading'. The next iteration of the 'poll'
  loop will remove all these sockets from the poll.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopServerRequest");
    UDP_BUFFER_EVENT event;
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    /* send event to buffer fsm */
    event.tag = E_UDP_BUFFER_EVENT_STOP;
    BufferFsm(p_this, &event);
    /* destruct buffer manager */
    BUFFER_MGR_Destruct(&p_this->buffer);
    /* close all inputs */
    CloseAllInputs(p_this);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTermRequest(XBOOL *p_is_running)
/*!<
  \Description: Handles the server's termination request
  \Parameters:
    \- p_is_running  :  pointer to the running condition of the UDP receive
                        server main-thread's loop
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTermRequest");

    /* time to stop the loop, and exit this thread */
    *p_is_running = XFALSE;

    /* deallocate all common resources */
    XDEBUG_TRACE2_0("UDP receive server closes ThreadActivationSem\n");
    MS_PORT_DestroySemaphore(ThreadActivationSem);
    ThreadActivationSem = XNULL;

    XDEBUG_TRACE2_0("UDP receive server closes CommandPipe[0]\n");
    MS_PORT_PipeClose(CommandPipe[0]);
    CommandPipe[0] = -1;

    XDEBUG_TRACE2_0("UDP receive server closes CommandPipe[1]\n");
    MS_PORT_PipeClose(CommandPipe[1]);
    CommandPipe[1] = -1;

    XDEBUG_TRACE2_0("UDP receive server is about to free SocketMap, PollFds and"
		    " Inputs file descriptors");
    MEMORY_MGR_free(SocketMap);
    MEMORY_MGR_free(PollFds);
    MEMORY_MGR_free(Inputs);
    XDEBUG_TRACE2_0("UDP receive server has completed all MEMORY_MGR_free() calls");

    INITERM_ThreadIsDown("udp_recv_server");

    XDEBUG_TRACE2_0("UDP receive server thread exiting");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendInitialSpeedCommand(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Sends an initial speed command (1000, smooth), so that
  the decoders are ready for receiving udp data.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendInitialSpeedCommand");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE2_1("p_this = %p, speed = 1000", p_this);

    response.nfy.tag = E_NET_RX_SRV_SPEED_CHANGED;
    response.nfy.u.speed_change.new_speed = 1000;
    response.nfy.u.speed_change.is_key_frame = XFALSE;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendServerStarted(_in_ UDP_RX_SRV_OBJECT *p_this,
			       _in_ MS_STATUS          ms_status)
/*!<
  \Description: Sends server started notification.
  \Parameters:
  \- p_this  :  This server object
  \- ms_status : did server start succesfully?
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerStarted");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_2("p_this = %p, ms_status = %s",
		    p_this, MS_StatusToString(ms_status));

    response.nfy.tag = E_NET_RX_SRV_STARTED;
    response.nfy.u.server_started.ms_status = ms_status;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendServerStopped(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Sends server stopped notification.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerStopped");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy.tag = E_NET_RX_SRV_STOPPED;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void CloseAllInputs(_in_ UDP_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: Closes all open sockets (leaving all multicast groups), and
  then sends a notification to the client.
  \Parameters:
  \- p_this  :  This server object
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    int i;
    UDP_RX_SRV_INPUT *p_input;

    for (i=0; i<MaxInputs; ++i)
    {
	p_input = &Inputs[i];

	if (BelongsToThisObject(p_this, p_input))
	{
	    /* send event to fsm */
	    InputFsm(p_input, E_UDP_INPUT_EVENT_CLOSE);
	}
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS UpdateDataReceived(_in_ UDP_RX_SRV_OBJECT       *p_this,
				     _in_ int                     num_bytes)
/*!<
  \Description: Updates the read_info and read_done_info to reflect the given
  amounts of data added.
  \Parameters:
  \- p_this  :  This server object
  \- num_bytes: Number of bytes read.
  \Returns: status
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateDataReceived");
    MS_STATUS ms_status = MS_STATUS_OK;
    UDP_BUFFER_EVENT event;
    XULONG before_adding_buffer_level = BUFFER_MGR_GetSize(&p_this->buffer);
    XULONG after_adding_buffer_level;

    XDEBUG_TRACE3_3("p_this = %p, before_buffer_level = %d,"
		    " received num_bytes = %d",
		    p_this,  before_adding_buffer_level, num_bytes);

    /* update buffer pointers */
    ms_status = BUFFER_MGR_AdvanceWritePointers(
	&p_this->buffer, (XULONG)num_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* update amount of unreported data in buffer */
    p_this->unreported_bytes += (XULONG)num_bytes;

    after_adding_buffer_level = BUFFER_MGR_GetSize(&p_this->buffer);
    MS_ASSERT(after_adding_buffer_level ==
		  (before_adding_buffer_level + (XULONG)num_bytes));
    /* send event to buffer fsm, if threshold has just been crossed the fsm
       will notify client that a chunk is ready  */
    event.tag = E_UDP_BUFFER_EVENT_DATA_ADDED;
    event.u.data_added.threshold_crossed =
	XBOOLIFY((!IsAboveThreshold(p_this, before_adding_buffer_level))
		 &&
		 (IsAboveThreshold(p_this, after_adding_buffer_level)));

    XDEBUG_TRACE3_3("p_this = %p, after_buffer_level = %d,"
		    " threshold_crossed = %s",
		    p_this, after_adding_buffer_level,
		    XBOOL_TO_STRING(event.u.data_added.threshold_crossed));

    BufferFsm(p_this, &event);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendChunkReady(_in_ UDP_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: sends a read_done message to the netsrc filter. and resets the
  read_done_info struct. This function also trims the size of the chunk
  to a multiple of push_quantum_size.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  Note: If we were dealing with I-frames and other discontinous chunks, we
  wouldn't be able to trim those chunks, instead we would have to add padding
  bytes to them.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendChunkReady");
    UDP_RX_SRV_RESPONSE response;
    XULONG trimmed_num_bytes;

    response.nfy.tag = E_NET_RX_SRV_CHUNK_READY;
    /* trim the amount of data in chunk down to the required quantum,
       in order to ensure that next chunk will begin aligned */
    trimmed_num_bytes = p_this->unreported_bytes -
	(p_this->unreported_bytes % p_this->push_quantum);

    /* make sure it makes sense */
    MS_ASSERT(trimmed_num_bytes > 0u);

    XDEBUG_TRACE3_4("p_this = %p, total buffer size = %d, threshold = %d, "
		    "reporting chunk ready on %d bytes",
		    p_this, BUFFER_MGR_GetSize(&p_this->buffer),
		    p_this->threshold, trimmed_num_bytes);

    /* create chunk_ready_info struct */
    CreateChunkReadNeededInfo(p_this, trimmed_num_bytes,
			      &response.nfy.u.chunk_ready);

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendChunkReleased(_in_ UDP_RX_SRV_OBJECT   *p_this,
			       _in_ unsigned int         num_bytes)
/*!<
  \Description: sends a chunk_released event to the netsrc filter, so it knows
  how much data has been released from the buffer.
  \Parameters:
  \- p_this  :  This server object
  \- ms_status : status of the chunk
  \Returns:
  Note: If we were dealing with I-frames and other discontinous chunks, we
  wouldn't be able to trim those chunks, instead we would have to add padding
  bytes to them.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendChunkReleased");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE2_2("p_this = %p, num_bytes = %d", p_this, num_bytes);

    response.nfy.tag = E_NET_RX_SRV_CHUNK_RELEASED;
    response.nfy.u.chunk_released.num_bytes = num_bytes;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CreateChunkReadNeededInfo(
    _in_ UDP_RX_SRV_OBJECT       	*p_this,
    _in_ unsigned int                    num_bytes,
    _out_ NET_RX_SRV_CHUNK_READY_INFO 	*p_chunk_ready_info)
/*!<
  \Description: creates chunk read info, based the object's read_done_info and
  the number of bytes given. The object's read_done_info is updated to reflect
  the number of bytes that will soon be reported to client.
  \Parameters:
  \- p_this  :  This server object
  \- num_bytes : number of bytes to report in header.
  \- p_chunk_ready_info : will hold chunk describing the data;
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateChunkReadNeededInfo");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    XI64 	num_bytes64;
    XI64 	num_packets_read64;

    XDEBUG_TRACE3_3("p_this = %p, num_bytes = %d,"
		    " unreported_bytes(before this chunk) = %d",
		    p_this, num_bytes, p_this->unreported_bytes);

    /* make dest content header */
    ms_status = CreateDestHeader(p_this, num_bytes,
				 &p_chunk_ready_info->read_needed.header);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* update object's unreported_bytes */
    p_this->unreported_bytes -= num_bytes;

    /* update next packet to read XI64 calculation:
       next_packet_to_report =
       next_packet_to_report + (num_bytes_read/tp_size)
    */
    XI64SetLong(&num_bytes64, 0, (unsigned)num_bytes);
    XI64Div(&num_packets_read64, &num_bytes64, &p_this->tp_size64);
    XI64Add(&p_this->next_packet_to_report,
	    &p_this->next_packet_to_report,
	    &num_packets_read64);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("can't get header for %d bytes, buffer has %d unreported "
		      "bytes",
		      num_bytes,
		      p_this->unreported_bytes);
	MS_ASSERT_ZERO("not enough data in buffer to create header");
	/* tell client to cancel item due to error */
	SendError(p_this, ms_status);
    }
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS CreateDestHeader(_in_ UDP_RX_SRV_OBJECT    *p_this,
				   _in_ unsigned int          num_bytes,
				   _out_ DEST_CONTENT_HEADER *p_header)
/*!<
  \Description: creates dest header, using the next_packet_to_report and the
  number of bytes read.
  \Parameters:
  \- p_this  :  This server object
  \- num_bytes : number of bytes to report in header.
  \- p_header : will hold dest_content_header describing the data;
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateDestHeader");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    XULONG 	reported_bytes;

    XDEBUG_TRACE3_3("num_bytes = %d, first_packet_number = (%ld, %lu)",
		    num_bytes,
		    XI64Hi(&p_this->next_packet_to_report),
		    XI64Low(&p_this->next_packet_to_report));

    /* only expect whole transport packets to be read from network */
    MS_ASSERT((num_bytes % p_this->push_quantum) == 0u);

    /* calculate number of bytes in current buffer that have already been
       reported to client */
    reported_bytes = (BUFFER_MGR_GetSize(&p_this->buffer) - p_this->unreported_bytes);

    /* initialize */
    memset(p_header, 0, sizeof(*p_header));

    /* fill header */
    p_header->first_packet_number = p_this->next_packet_to_report;
    p_header->packet_bytes_data = (unsigned)num_bytes;

    p_header->num_bytes = (unsigned)num_bytes;

    /* to get header read pointers we add the number of reported bytes to the
   current read pointer. the amount of bytes that should be read is the
       size of the header which equals number received as an argument */
    ms_status = BUFFER_MGR_GetReadPointers(
	&p_this->buffer,
	num_bytes,      /* size to read */
	reported_bytes,  /* offset in buffer */
	&p_header->p_src,
	&p_header->num_bytes,
	&p_header->p_src_aux,
	&p_header->num_bytes_aux);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendOverflow(_in_ UDP_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: sends an overflow message to the netsrc filter.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendOverflow");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_WARN1_1("p_this = %p", p_this);

    response.nfy.tag = E_NET_RX_SRV_OVERFLOW;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendError(_in_ UDP_RX_SRV_OBJECT   *p_this,
		       _in_ MS_STATUS            ms_status)
/*!<
  \Description: sends an error message to the client.
  \Parameters:
  \- p_this  :  This server object
  \- ms_status : The error status
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendError");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_WARN1_1("p_this = %p", p_this);

    response.nfy.tag = E_NET_RX_SRV_ERROR;
    response.nfy.u.error.ms_status = ms_status;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendSrcRunning(_in_ UDP_RX_SRV_OBJECT   	*p_this,
			    _in_ MS_NET_SRC            	*p_netsrc)
/*!<
  \Description: sends notification that a specific netsrc (socket) is now
  locked onto the stream. It is sent when the first packet is received.
  \Parameters:
  \- p_this  :  This server object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendSrcRunning");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_3("p_this = %p, netsrc = %s:%d", p_this,
		    p_netsrc->ip_address, p_netsrc->port_num);

    response.nfy.tag = E_NET_RX_SRV_SRC_RUNNING;
    response.nfy.u.net_src = *p_netsrc;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendSrcTimeout(_in_ UDP_RX_SRV_OBJECT   	*p_this,
			    _in_ MS_NET_SRC            	*p_netsrc)
/*!<
  \Description: sends notification that a specific netsrc (socket) is now
  un-locked from the stream. It is sent when no packets were received during
  a given time.
  \Parameters:
  \- p_this  :  This server object
  \- p_netsrc : The netsrc opject (IP address and port)
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendSrcTimeout");
    UDP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_3("p_this = %p, netsrc = %s:%d", p_this,
		    p_netsrc->ip_address, p_netsrc->port_num);

    response.nfy.tag = E_NET_RX_SRV_SRC_TIMEOUT;
    response.nfy.u.net_src = *p_netsrc;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InputFsm(_in_ UDP_RX_SRV_INPUT *p_input,
		      _in_ UDP_INPUT_EVENT event_tag)
/*!<
  \Description: FSM for each input (socket).
  NOTE: This FSM should run entirely on the udp_recv_server thread.
  \Parameters:
  \- p_input  :  This input object
  \- event_tag: event that occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("InputFsm");

    XDEBUG_TRACE3_3(
	"p_input = %p, received event = %s, at state %s",
	p_input,
	UdpRxSrvInputFsmEventToString(event_tag),
	UdpRxSrvInputFsmStateToString(p_input->state));

    switch(event_tag)
    {
	case E_UDP_INPUT_EVENT_OPENED:
	    HandleInputEventOpened(p_input);
	    break;

	case E_UDP_INPUT_EVENT_PACKETS_RECEIVED:
	    HandleInputEventPacketArrived(p_input);
	    break;

	case E_UDP_INPUT_EVENT_TIMEOUT:
	    HandleInputEventTimeout(p_input);
	    break;

	case E_UDP_INPUT_EVENT_CLOSE:
	    HandleInputEventClose(p_input);
	    break;

	default:
	    XDEBUG_ERR1_3(
		"p_input = %p, received unexpected event = %s, at state %s",
		p_input,
		UdpRxSrvInputFsmEventToString(event_tag),
		UdpRxSrvInputFsmStateToString(p_input->state));
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleInputEventOpened(
    _in_ UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Event handler called when socket is initially opened.
  \Parameters:
  \- p_input  :  This input object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInputEventOpened");

    switch(p_input->state)
    {
	case E_UDP_INPUT_STATE_INVALID:
	case E_UDP_INPUT_STATE_ORPHANED:
	    /* change to un-locked state */
	    InputFsmSetState(p_input,
			     E_UDP_INPUT_STATE_UNLOCKED);
	    break;

	default:
	    XDEBUG_ERR1_1("unexpected state %s",
			  UdpRxSrvInputFsmStateToString(p_input->state));
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleInputEventPacketArrived(
    _in_ UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Event handler called for every packet that is received from
  a socket.
  \Parameters:
  \- p_input  :  This input object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInputEventPacketArrived");

    switch(p_input->state)
    {
	case E_UDP_INPUT_STATE_UNLOCKED:
	    /* change to locked state */
	    InputFsmSetState(p_input,
			     E_UDP_INPUT_STATE_LOCKED);
	    /* reset the socket unlocked timeout */
	    p_input->timeout = (unsigned int)IpTunerUnlockedTimeout;
	    /* notify client */
	    SendSrcRunning(p_input->p_object, &p_input->netsrc);
	    break;

	case E_UDP_INPUT_STATE_LOCKED:
	    /* reset the socket unlocked timeout */
	    p_input->timeout = (unsigned int)IpTunerUnlockedTimeout;
	    break;

	default:
	    XDEBUG_ERR1_1("unexpected state %s",
			  UdpRxSrvInputFsmStateToString(p_input->state));
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleInputEventTimeout(
    _in_ UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Event handler called if a packet isn't recieved on a certain
  socket for the given timeout.
  timeout
  \Parameters:
  \- p_input  :  This input object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInputEventTimeout");

    XDEBUG_TRACE2_3("netsrc = %s:%d, in state = %s",
		    p_input->netsrc.ip_address,
		    p_input->netsrc.port_num,
		    UdpRxSrvInputFsmStateToString(p_input->state));

    switch(p_input->state)
    {
	case E_UDP_INPUT_STATE_LOCKED:
	    /* change to unlocked state */
	    InputFsmSetState(p_input,
			     E_UDP_INPUT_STATE_UNLOCKED);
	    /* unset the socket timeout */
	    p_input->timeout = UINT_MAX;
	    /* if still has parents (not orphaned) notify client */
	    SendSrcTimeout(p_input->p_object, &p_input->netsrc);
	    break;

	case E_UDP_INPUT_STATE_ORPHANED:
	    /* change to unlocked state */
	    InputFsmSetState(p_input,
			     E_UDP_INPUT_STATE_INVALID);
	    /* time to close the socket */
	    CloseInputInfo(p_input);
	    break;

	default:
	    XDEBUG_ERR1_1("unexpected state %s",
			  UdpRxSrvInputFsmStateToString(p_input->state));
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleInputEventClose(
    _in_ UDP_RX_SRV_INPUT *p_input)
/*!<
  \Description: Event handler called a socket is to be closed.
  close
  \Parameters:
  \- p_input  :  This input object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInputEventClose");

    XDEBUG_TRACE1_2("ip_address = %s, port = %d",
		    p_input->netsrc.ip_address,
		    p_input->netsrc.port_num);

    switch(p_input->state)
    {
	case E_UDP_INPUT_STATE_UNLOCKED:
	case E_UDP_INPUT_STATE_LOCKED:
	    /* change to closing state */
	    InputFsmSetState(p_input,
			     E_UDP_INPUT_STATE_ORPHANED);
	    /* DATA inputs have a closing timeout, for saving IGMP leave/join
	       , but AV inputs do not since we fear network congestion.
	    */
	    if (p_input->netsrc.type == MS_NET_SRC_TYPE_DATA)
	    {
		p_input->timeout = (unsigned int)DataSocketClosingTimeout;
	    }
	    else
	    {
		p_input->timeout = 0u;
	    }
	    /* detach from object, to signal that it is an orphan */
	    p_input->p_object = XNULL;
	    break;

	default:
	    XDEBUG_ERR1_1("unexpected state %s",
			  UdpRxSrvInputFsmStateToString(p_input->state));
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InputFsmSetState(_in_ UDP_RX_SRV_INPUT *p_input,
			      _in_ UDP_INPUT_STATE new_state)
/*!<
  \Description: Change the input (socket) state.
  \Parameters:
  \- p_input  :  This input object
  \- new_state: state to change to
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("InputFsmSetState");
    XDEBUG_TRACE1_3(
	"p_input = %p, state change: %s --> %s",
	p_input,
	UdpRxSrvInputFsmStateToString(p_input->state),
	UdpRxSrvInputFsmStateToString(new_state));

    p_input->state = new_state;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void BufferFsm(_in_ UDP_RX_SRV_OBJECT       *p_this,
		       _in_ const UDP_BUFFER_EVENT  *p_event)
/*!<
  \Description: FSM for monitoring the server's buffer state
  \Parameters:
  \- p_this : This server object
  \- event_tag : The event that occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("BufferFsm");

    XDEBUG_TRACE3_3(
	"p_this = %p, received event = %s, at state %s",
	p_this,
	UdpRxSrvBufferFsmEventToString(p_event->tag),
	UdpRxSrvBufferFsmStateToString(p_this->state));

    switch(p_event->tag)
    {
	case E_UDP_BUFFER_EVENT_START:
	    HandleBufferEventStart(p_this);
	    break;

	case E_UDP_BUFFER_EVENT_DATA_ADDED:
	    HandleBufferEventDataAdded(p_this, &p_event->u.data_added);
	    break;

	case E_UDP_BUFFER_EVENT_DATA_REMOVED:
	    HandleBufferEventDataRemoved(p_this);
	    break;

	case E_UDP_BUFFER_EVENT_THRESHOLD_SET:
	    HandleBufferEventThresholdSet(p_this);
	    break;

	case E_UDP_BUFFER_EVENT_STOP:
	    HandleBufferEventStop(p_this);
	    break;

	default:
	    XDEBUG_ERR1_3(
		"p_this = %p, received unexpected event = %s, at state %s",
		p_this,
		UdpRxSrvBufferFsmEventToString(p_event->tag),
		UdpRxSrvBufferFsmStateToString(p_this->state));
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleBufferEventStart(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Event handler for start event.
  \Parameters:
  \- p_this  :  This object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventStart");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_UDP_BUFFER_STATE_NOT_STARTED:
	    /* raise the is_reading & raise dirty flag */
	    p_this->is_reading = XTRUE;
	    IsDirty = XTRUE;
	    BufferFsmSetState(p_this, E_UDP_BUFFER_STATE_READING);
	    /* send notification to client */
	    SendServerStarted(p_this, MS_STATUS_OK);
	    break;

	default:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  UdpRxSrvBufferFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void  HandleBufferEventDataAdded(
    _in_ UDP_RX_SRV_OBJECT *p_this,
    _in_ const DATA_ADDED_EVENT  *p_data_added)
/*!<
  \Description: Event handler for data received event.
  \Parameters:
  \- p_this  :  This object
  \- p_data_added : data describing amount of data added
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventDataAdded");

    switch(p_this->state)
    {
	case E_UDP_BUFFER_STATE_READING:
	    /* check for overflow */
	    if (!HasSpaceInBuffer(p_this))
	    {
		XDEBUG_WARN1_0("network buffer overflow!!!");
		BufferFsmSetState(p_this, E_UDP_BUFFER_STATE_OVERFLOW);
		/* lower the is_reading & raise dirty flag */
		p_this->is_reading = XFALSE;
		IsDirty = XTRUE;
		/* send chunk ready event */
		SendChunkReady(p_this);
		/* followed by overflow event */
		SendOverflow(p_this);
	    }
	    /*check if threshold has been crossed, due to new data */
	    else
	    {
		if (p_data_added->threshold_crossed)
		{
		    /* send chunk to client */
		    SendChunkReady(p_this);
		}
	    }
	    break;

	default:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  UdpRxSrvBufferFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsAboveThreshold(_in_ const  UDP_RX_SRV_OBJECT *p_this,
			       _in_ XULONG                   buffer_level)
/*!<
  \Description: Checks if data level in buffer is above the threshold, and
  that there are at least 'push_quantum' bytes to send.
  \Parameters:
  \- p_this  :  This object
  \- buffer_level : Buffer level to compare whith threshold.
  \Returns: XTRUE if data level is below threshold, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsAboveThreshold");
    XBOOL is_above;

    is_above = XBOOLIFY((buffer_level >=
			 (p_this->threshold + p_this->push_quantum))
			&&
			(p_this->unreported_bytes >= p_this->push_quantum));

    XDEBUG_TRACE3_4("comparing buffer_level = %d, whith threshold = %d,"
		    " is_above = %s"
		    " unreported bytes = %d",
		    buffer_level,
		    p_this->threshold,
		    XBOOL_TO_STRING(is_above),
		    p_this->unreported_bytes);

    return is_above;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleBufferEventDataRemoved(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Event handler for data removed event.
  \Parameters:
  \- p_this  :  This object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventDataRemoved");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_UDP_BUFFER_STATE_READING:
	    if (IsAboveThreshold(p_this, BUFFER_MGR_GetSize(&p_this->buffer)))
	    {
		SendChunkReady(p_this);
	    }
	    break;

	case E_UDP_BUFFER_STATE_OVERFLOW:
	    XDEBUG_WARN1_0("network buffer recovering from overflow");
	    BufferFsmSetState(p_this, E_UDP_BUFFER_STATE_READING);
	    /* raise the is_reading & raise dirty flag */
	    p_this->is_reading = XTRUE;
	    IsDirty = XTRUE;
	    break;

	default:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  UdpRxSrvBufferFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleBufferEventThresholdSet(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Event handler for threshold set event.
  \Parameters:
  \- p_this  :  This object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventThresholdSet");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_UDP_BUFFER_STATE_NOT_STARTED:
	    /* ignore */
	    break;

	case E_UDP_BUFFER_STATE_READING:
	    if (IsAboveThreshold(p_this, BUFFER_MGR_GetSize(&p_this->buffer)))
	    {
		/* send chunk to client */
		SendChunkReady(p_this);
	    }
	    break;

	case E_UDP_BUFFER_STATE_OVERFLOW:
	    /* ignore */
	    break;

	default:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  UdpRxSrvBufferFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleBufferEventStop(_in_ UDP_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Event handler for stop event.
  \Parameters:
  \- p_this  :  This object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventStop");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_UDP_BUFFER_STATE_READING:
	case E_UDP_BUFFER_STATE_OVERFLOW:
	    /* lower the is_reading & raise dirty flag */
	    p_this->is_reading = XFALSE;
	    IsDirty = XTRUE;
	    BufferFsmSetState(p_this, E_UDP_BUFFER_STATE_INVALID);
	    /* send notification to client */
	    SendServerStopped(p_this);
	    break;

	default:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  UdpRxSrvBufferFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void BufferFsmSetState(_in_ UDP_RX_SRV_OBJECT *p_this,
			       _in_ UDP_BUFFER_STATE new_state)
/*!<
  \Description: Change the object's buffer state.
  \Parameters:
  \- p_this  :  This server object
  \- new_state: state to change to
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("BufferFsmSetState");
    XDEBUG_TRACE1_3(
	"p_this = %p, state change: %s --> %s",
	p_this,
	UdpRxSrvBufferFsmStateToString(p_this->state),
	UdpRxSrvBufferFsmStateToString(new_state));

    p_this->state = new_state;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendResponse(_in_ UDP_RX_SRV_OBJECT *p_this,
			  _in_ UDP_RX_SRV_RESPONSE *p_response)
/*!<
  \Description: Request Event Manager to call back, in order to send a
  response on the EventMgr thread to client.
  \Parameters:
  \- p_response : pointer to response
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    p_response->p_this = p_this;
    p_response->nfy.p_user_data = p_this->p_user_data;

    EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, XNULL,
			 p_response, sizeof(*p_response));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL HasSpaceInBuffer(_in_ const UDP_RX_SRV_OBJECT * p_this)
/*!<
  \Description: Returns true if the buffer still has space for more packets.
  The buffer is considered full when the space left is less than MTU.
  The reason for this is that If we try to read from a
  UDP socket to a buffer which is not big enough to contain the
  whole UDP packet, then we either lose data or get an error.
  \Parameters: p_this : pointer to this receive server object.
  \Returns: true true if the buffer still has space for more packets.
  \*---------------------------------------------------------------------------*/
{
    if (BUFFER_MGR_GetFreeSpace(&p_this->buffer) >= (unsigned)MS_MTU)
    {
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }

}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *UdpRxSrvInputFsmStateToString(_in_ UDP_INPUT_STATE state)
/*!<
  \Description: return string reperesentation of input state
  \Parameters:
  \- state : state
  \Returns: the string
  \*---------------------------------------------------------------------------*/
{
    switch(state)
    {
	case E_UDP_INPUT_STATE_INVALID:
	    return "E_UDP_INPUT_STATE_INVALID";
	case E_UDP_INPUT_STATE_UNLOCKED:
	    return "E_UDP_INPUT_STATE_UNLOCKED";
	case E_UDP_INPUT_STATE_LOCKED:
	    return "E_UDP_INPUT_STATE_LOCKED";
	case E_UDP_INPUT_STATE_ORPHANED:
	    return "E_UDP_INPUT_STATE_ORPHANED";
	case E_UDP_INPUT_STATE_LAST:
	    return "E_UDP_INPUT_STATE_LAST)";
    }
    return XNULL;
}

/*---------------------------------------------------------------------------*/
const char *UdpRxSrvInputFsmEventToString(_in_ UDP_INPUT_EVENT event)
/*!<
  \Description: return string reperesentation of input event
  \Parameters:
  \- event : event
  \Returns: the string
  \*---------------------------------------------------------------------------*/
{
    switch(event)
    {
	case E_UDP_INPUT_EVENT_INVALID:
	    return "E_UDP_INPUT_EVENT_INVALID";
	case E_UDP_INPUT_EVENT_OPENED:
	    return "E_UDP_INPUT_EVENT_OPENED";
	case E_UDP_INPUT_EVENT_PACKETS_RECEIVED:
	    return "E_UDP_INPUT_EVENT_PACKETS_RECEIVED";
	case E_UDP_INPUT_EVENT_TIMEOUT:
	    return "E_UDP_INPUT_EVENT_TIMEOUT";
	case E_UDP_INPUT_EVENT_CLOSE:
	    return "E_UDP_INPUT_EVENT_CLOSE";
	case E_UDP_INPUT_EVENT_LAST:
	    return "E_UDP_INPUT_EVENT_LAST";
    }
    return XNULL;
}

/*---------------------------------------------------------------------------*/
const char *UdpRxSrvBufferFsmEventToString(_in_ UDP_BUFFER_EVENT_TAG event_tag)
/*!<
  \Description: return string reperesentation of buffer event
  \Parameters:
  \- state : state
  \Returns: the string
  \*---------------------------------------------------------------------------*/
{
    switch(event_tag)
    {
	case E_UDP_BUFFER_EVENT_INVALID:
	    return "E_UDP_BUFFER_EVENT_INVALID";
	case E_UDP_BUFFER_EVENT_START:
	    return "E_UDP_BUFFER_EVENT_START";
	case E_UDP_BUFFER_EVENT_DATA_ADDED:
	    return "E_UDP_BUFFER_EVENT_DATA_ADDED";
	case E_UDP_BUFFER_EVENT_DATA_REMOVED:
	    return "E_UDP_BUFFER_EVENT_DATA_REMOVED";
	case E_UDP_BUFFER_EVENT_THRESHOLD_SET:
	    return "E_UDP_BUFFER_EVENT_THRESHOLD_SET";
	case E_UDP_BUFFER_EVENT_STOP:
	    return "E_UDP_BUFFER_EVENT_STOP";
	case E_UDP_BUFFER_EVENT_LAST:
	    return "E_UDP_BUFFER_EVENT_LAST";

    }
    return XNULL;
}

/*---------------------------------------------------------------------------*/
const char *UdpRxSrvBufferFsmStateToString(_in_ UDP_BUFFER_STATE state)
/*!<
  \Description: return string reperesentation of buffer state
  \Parameters:
  \- state : state
  \Returns: the string
  \*---------------------------------------------------------------------------*/
{
    switch(state)
    {
	case E_UDP_BUFFER_STATE_INVALID:
	    return "E_UDP_BUFFER_STATE_INVALID";
	case E_UDP_BUFFER_STATE_NOT_STARTED:
	    return "E_UDP_BUFFER_STATE_NOT_STARTED";
	case E_UDP_BUFFER_STATE_READING:
	    return "E_UDP_BUFFER_STATE_READING";
	case E_UDP_BUFFER_STATE_OVERFLOW:
	    return "E_UDP_BUFFER_STATE_OVERFLOW";
	case E_UDP_BUFFER_STATE_LAST:
	    return "E_UDP_BUFFER_STATE_LAST";

    }
    return XNULL;
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
