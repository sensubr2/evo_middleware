/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup ipdatagram_rtp_recv_server ipdatagram_rtp_recv_server
 * @{
 */

/**
 *
 * @file   ipdatagram_rtp_recv_server.c
 * @author Ariel Zentner
 * @date   Mon Dec 31 15:30:26 2007
 *
 * @brief Implements the net_recv_server api (see net_recv_server.h)
 *
 * For use over RTP with the ip_datagram_reader device.
 * Each server has an intermediate RTP cache buffer into which the packets are
 * read, from this buffer the packets are copied in the correct order into the
 * chunk input buffer.
 * The server copies data continuously into the chunk input buffer, with the
 * aid of a buffer_mgr object and keeps a count of the 'unreported' data. When
 * the unreported data crosses the threshold level a dest_conten_header
 * describing the data is created and is sent in the CHUNKS_READY notification,
 * then the unreported data is decremented appropriately.
 *
 * The server parses RTP headers and extract interesting data from them. Some
 * of the information in the RTP is propriatery @e BitBand stuff, that their
 * server sends. Any place that is @e BitBand propriatery is commented with
 * @c BITBAND_RTP to ease identification.
 * The server also uses a sorted queue (base on llist) to do rtp re-ordering.
 *
 * The main algorithm for receiving/re-ordering/discarding rtp packets can
 * be found in the function ProcessReceivedData()
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/ipdatagram_rtp_recv_server.mdl">
 Link to FSM diagram </a> \endhtmlonly
*/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>  /* for memset */
#include <stddef.h>  /* for offsetof */
#include <stdlib.h>  /* for atoi */
#include <errno.h>   /* obvious */
#include <limits.h>  /* for UINT_MAX */
#include <stropts.h> /* ioctl */
#include <arpa/inet.h> /* ntohs */

/* project include files */
#include "common.h"
#include "ipfrontend.h"
#include "ipdatagramreader.h"
#include "ms_types.h"
#include "ms_common.h" /* For MS_StatusToString() */
#include "item.h"
#include "ms_xdebug.h"
#include "event_mgr.h"
#include "xporting.h"
#include "config_mgr.h"
#include "device_resolver.h"
#include "ms_port.h"  /* for gettid(), uXXX_t types */
#include "memory_mgr.h"
#include "initerm.h"
#include "ms_error.h"
#include "llist.h"  /* linked list to hold servers */
#include "ioctl_debug.h"
#include "device_resolver.h"
#include "net_recv_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*
  There is a driver bug, where we can't set the ipdatagram threshold to over
  150, it simply doesn't work for any higher value.
*/
/* #define BROADCOM_IPDG_THRESHOLD_BUG */

/*
  Setting a the ipdatagram header size to 20, should mean skipping the IP
  header, instead Broadcom want us to set it to 0 in order to skip the header
*/
/* #define BROADCOM_IPDG_HEADER_SIZE_BUG */

/*
  There is a driver bug where Stopping the ipfrontend is final. Starting the
  device again does nothing, instead of renewing the data flow.
*/
/* #define BROADCOM_IPDG_STOP_START_BUG */


/*
  There is a driver bug where the buffer passed to the read() command has to be
  aprox. 20 or 30 bytes larger than the size we want to read, otherwise read
  returns 0 bytes.
*/
#define BROADCOM_READ_SIZE_BUG


/* when using ip datagram simulator, ioctl and read are overriden */
#ifdef USE_IPDG_SIMULATOR
#undef MS_open
#undef MS_ioctl
#undef MS_close
#undef MS_CDI_PROXY_Open
#undef MS_CDI_PROXY_Close
#undef MS_CDI_PROXY_IoctlWait

#define MS_open 		IPDGS_open
#define MS_ioctl 		IPDGS_ioctl
#define MS_close 		IPDGS_close
#define read 			IPDGS_read
#define MS_CDI_PROXY_Open 	IPDGS_open
#define MS_CDI_PROXY_Close 	IPDGS_close
#define MS_CDI_PROXY_IoctlWait 	IPDGS_ioctl


extern int IPDGS_open(char *path, int flags, ...);
extern int IPDGS_ioctl(int fd, int command, ...);
extern int IPDGS_read(int fd, void *p_dest, int num_bytes);
extern int IPDGS_close(int fd);
#endif



/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_RTP_RX_SRV_FILE_ID, "RTP_RX_SRV");


/**
 * @brief forward declaration
 */
typedef struct _RTP_RX_SRV_OBJECT RTP_RX_SRV_OBJECT;

/**
 * @brief types of requests that can be sent to the worker thread
 */
typedef enum _RTP_RX_SRV_REQ_TAG
{
    E_RTP_RX_SRV_REQ_INVALID = 0,

    E_RTP_RX_SRV_SET_THRESHOLD_REQ, /*!< @brief request to set threshold */
    E_RTP_RX_SRV_CONSTRUCT_REQ,	/*!< @brief request to construct a server */
    E_RTP_RX_SRV_DESTRUCT_REQ,	/*!< @brief request to destruct a server */
    E_RTP_RX_SRV_START_REQ,	/*!< @brief request to start the server */
    E_RTP_RX_SRV_STOP_REQ,	/*!< @brief request to stop the server */
    E_RTP_RX_SRV_RELEASE_CHUNK_REQ, /*!< @brief request to release a chunk */
    E_RTP_RX_SRV_TERM_REQ,	/*!< @brief request to terminate ther server */

    E_RTP_RX_SRV_REQ_LAST
} RTP_RX_SRV_REQ_TAG;

/**
 * @brief information needed for setting threshold
 */
typedef struct _RTP_RX_SRV_SET_THRESH_INFO
{
    unsigned int          num_bytes; /*!< @brief number of bytes to set */
} RTP_RX_SRV_SET_THRESH_INFO;

/**
 * @brief information needed for constructing the server
 */
typedef struct _RTP_RX_SRV_CONSTRUCT_INFO
{
    void        	*p_user_data; /*!< @brief gigo user data, will be given
					in client notify function */
    XCONNECTION  	 xcon;	/*!< @brief xconnection */
    NET_RX_SRV_NFY_FUNC  nfy_func; /*!< @brief notification function for
				     notifying client*/
    char        	*p_buffer; /*!< @brief pointer to buffer into which server
				     should read data */
    int          	 buffer_size; /*!< @brief size of buffer */
    int          	 initial_threshold; /*!< @brief initial threshold, which is
					      used until NET_RX_SRV_SetThreshold
					      is called */
    int          	 tp_size; /*!< @brief size of tranport packet (188) for
				    Mpeg2 transport */
    int          	 push_quantum; /*!< @brief data will be pushed in multiples
					 of this push_quantum */
} RTP_RX_SRV_CONSTRUCT_INFO;

/**
 * @brief information needed for releasing a chunk
 */
typedef struct _RTP_RX_SRV_RELEASE_CHUNK_INFO
{
    int num_bytes;		/*!< @brief number of bytes to release from
				  buffer */
} RTP_RX_SRV_RELEASE_CHUNK_INFO;

/**
 * @brief struct used to convey data to the worker thread
 */
typedef struct _RTP_RX_SRV_REQ
{
    RTP_RX_SRV_OBJECT    *p_this; /*!< @brief pionter to this server object */
    RTP_RX_SRV_REQ_TAG   tag;	/*!< @brief type of request */
    union
    {
	RTP_RX_SRV_SET_THRESH_INFO    	set_threshold; /*!< @brief set threshold
							 information */
	RTP_RX_SRV_CONSTRUCT_INFO       construct; /*!< @brief const info */
	RTP_RX_SRV_RELEASE_CHUNK_INFO 	release_chunk; /*!< @brief release chunk
							 info */
    } u;			/*!< @brief union holding all request info */
} RTP_RX_SRV_REQ;

/**
 * @brief struct used to convey data to the event_mgr_thread
 */
typedef struct _RTP_RX_SRV_RESPONSE
{
    RTP_RX_SRV_OBJECT   *p_this; /*!< @brief pointer to this server object */
    NET_RX_SRV_NFY_FUNC  nfy_func; /*!< @brief notification function to call */
    NET_RX_SRV_NFY_DATA  nfy_data; /*!< @brief notification data, which will
				     be passed in notification function*/
} RTP_RX_SRV_RESPONSE;


/**
 * @brief states of rtp_rx_srv fsm
 */
typedef enum _RTP_FSM_STATE
{
    E_RTP_FSM_STATE_INVALID=0,

    E_RTP_FSM_STATE_STOPPED,	/*!< @brief stopped state */
    E_RTP_FSM_STATE_UNLOCKED,	/*!< @brief started, but no data is
				  being received */
    E_RTP_FSM_STATE_READING,	/*!< @brief data is being received */
    E_RTP_FSM_STATE_OVERFLOW,	/*!< @brief buffer is full, waiting for a chunk
				  to be released */
    E_RTP_FSM_STATE_LAST
} RTP_FSM_STATE;

/**
 * @brief events types of rtp_rx_srv fsm, see RTP_FSM_STATE
 */
typedef enum _RTP_FSM_EVENT_TAG
{
    E_RTP_FSM_EVENT_INVALID=0,

    E_RTP_FSM_EVENT_START,	/*!< @brief start server */
    E_RTP_FSM_EVENT_DATA_ADDED,	/*!< @brief data has been added */
    E_RTP_FSM_EVENT_REMOVE_DATA, /*!< @brief data needs to be removed */
    E_RTP_FSM_EVENT_SET_THRESHOLD, /*!< @brief set new threshold */
    E_RTP_FSM_EVENT_STOP,	/*!< @brief stop server */
    E_RTP_FSM_EVENT_TIMEOUT,	/*!< @brief timeout occured, since data
				  has not been received for the specified
				  timeout, we are not @e unlocked
				*/
    E_RTP_FSM_EVENT_LAST
} RTP_FSM_EVENT_TAG;

/**
 * @brief data added event information
 */
typedef struct _DATA_ADDED_EVENT
{
    uint32_t 	ssrc;		/*!< @brief ssrc of data received */
    int         num_bytes;	/*!< @brief number of bytes received */
    XBOOL 	push_now;	/*!< @brief flag if this chunk of data
				  must be pushed now, even if we are under
				  the current threshold */
} DATA_ADDED_EVENT;

/**
 * @brief generic struct which can hold rtp fsm events
 */
typedef struct _RTP_FSM_EVENT
{
    RTP_FSM_EVENT_TAG tag;	/*!< @brief type of fsm event */
    union
    {
	DATA_ADDED_EVENT   		 data_added; /*!< @brief data added
						       event info */
	RTP_RX_SRV_SET_THRESH_INFO 	*p_set_threshold; /*!< @brief pointer to
							    set threshold info */
	RTP_RX_SRV_RELEASE_CHUNK_INFO   *p_remove_data;	/*!< @brief pointer to
							  release data info */
    } u;			/*!< @brief the union itself */
} RTP_FSM_EVENT;

/**
 * @brief ip header size, will be discarded by ipdatagramreader device
 */
#define IP_HEADER_SIZE          	(20)

/**
 * @brief we expect at least 7 188 bytes TPs in each datagram
 */
#define MIN_PAYLOAD_SIZE                (1316)

#ifdef BROADCOM_READ_SIZE_BUG
#define MAX_PAYLOAD_SIZE        	(MS_MTU)
#else /* not BROADCOM_READ_SIZE_BUG */
#ifdef BITBAND_RTP
/**
 * @brief we know the size of payload expected from a bitband server
 */
#define MAX_PAYLOAD_SIZE                (1344)
#else
/**
 * @brief maximum expected payload size, after discarding header
 */
#define MAX_PAYLOAD_SIZE        	(MS_MTU-IP_HEADER_SIZE)
#endif /* BITBAND_RTP */
#endif  /* BROADCOM_READ_SIZE_BUG */

/**
 * @brief size of udp header, needed for parsing
 */
#define UDP_HEADER_SIZE 		(8)
/**
 * @brief minimal size of rtp header, needed for parsing
 */
#define MIN_RTP_HEADER_SIZE     	(12)
/**
 * @brief the threshold IN DATAGRAMS for reading from the ipdatagramreader device
 */
#define DATA_READ_THRESHOLD     	(10)
/**
 * @brief max number of nodes that should be cached for re-ordering purposes
 */
#define MAX_OUT_OF_ORDER_RTP       	(10)
/**
 * @brief maximum number of headers that will ever be queued in rtp cache queue
 */
#define MAX_HEADERS_QUEUED      	(MAX_OUT_OF_ORDER_RTP+DATA_READ_THRESHOLD)
/**
 * @brief size of rtp cache buffer
 */
#define RTP_INTERM_BUF_SIZE      	(MAX_PAYLOAD_SIZE*MAX_HEADERS_QUEUED)
/**
 * @brief number of bytes to read between bitrate calculations
 */
#define NUM_BYTES_4_BITRATE_CALC 	(200000)
/**
 * @brief number of pts ticks to pass before updating pts to npt
 */
#define NPT_TO_PTS_GRANULARITY  	(5000000)
/**
 * @brief invalid timestamp for initializing variables
 */
#define INVALID_TIMESTAMP 		(0xffffffff)

/**
 * @brief struct to hold data for a single client
 */
struct _RTP_RX_SRV_OBJECT
{
    void                *p_user_data;   /*!< @brief user data used to identify this
					  object */
    NET_RX_SRV_NFY_FUNC  nfy_func;	/*!< @brief notify function to call */
    XCONNECTION          xcon;          /*!< @brief xconnection */
    unsigned int       	 tp_size;       /*!< @brief size of packet,
					  needed for header calculations */
    XI64                 tp_size64;  /*!< @brief size in XI64 to avoid recalculations */
    uint32_t             current_ssrc; /*!< @brief holds current ssrc */
    BUFFER_MGR           chunk_input_buffer;/*!< @brief for managing chunk input buffer*/
    RTP_FSM_STATE        state;         /*!< @brief buffer fsm state */
    uint32_t             threshold;     /*!< @brief current threshold */
    unsigned int         push_quantum;	/*!< @brief required push quantum */
    XBOOL                is_reading;    /*!< @brief true if server should be
					  reading from input */
    uint32_t             unreported_bytes; /*!< @brief data already read, but not yet
					     reported to client */
    XI64                 dest_header_first_packet_num;	/*!< @brief for creating headers */
    uint32_t             dest_header_first_packet_time_stamp; /*!< @brief for creating header */
    uint32_t           	 dest_header_last_packet_time_stamp; /*!< @brief for creating header */
    uint32_t             dest_header_ssrc; /*!< @brief ssrc to be inserted in
					     dest content header */


    int                  ipfrontend_fd; /*!< @brief file descriptor for start/stop */
    int            	 ipdatagramreader_fd; /*!< @brief file descriptor for reading */
    unsigned int         timeout; /*!< @brief current timeout for unlocked event */
    LLIST                llist; /*!< @brief linked list node for linking objects */
    uint32_t             last_seen_pts;	/*!< @brief last pts received */
    uint32_t             last_seen_npt;	/*!< @brief last npt received */
    uint16_t             last_copied_seq_num; /*!< @brief seq number of last
						rtp packet that was copied to
						chunk input buffer */
    LLIST                rtp_interm_head; /*!< @brief llist node for maintaining
					    queue of pending datagrams */
    unsigned int         num_rtp_packets_in_interim_buffer; /*!< @brief number of
							      datagrams in rtp cache */
    BUFFER_MGR           rtp_interm_buffer; /*!< @brief buffer for caching rtp
					      packets before copying them to
					      final (chunk input) buffer*/
    /*!< @brief static allocation of rtp cache buffer */
    char                 p_rtp_interm_buffer[RTP_INTERM_BUF_SIZE];
    LLIST                sorted_queue_head; /*!< @brief a queue poniting to the
					      rtp packets, that is sorted by
					      sequence number for O(1) access to
					      next lowest seq num */
    XBOOL                is_first_packet; /*!< @brief XTRUE if expecting first
					    packet. When true we don't expect
					    rtp seq_num to be sequential */
    unsigned int         num_bytes_4_bitrate; /*!< @brief used for bitrate calculation */
    unsigned int         time_4_bitrate;

    unsigned int         ipdatagram_queue_size; /*!< @brief keep ipdatagram queue
						  size, so we can anticipate max read
						  size */
};

/**
 * @brief definition to get the RTP server object holding the given llist node
 */
#define P_RTP_SRV_FROM_LLIST(p_llist) \
P_OBJECT_FROM_P_LLIST(RTP_RX_SRV_OBJECT, llist, (p_llist));

typedef struct _UDP_HEADER
{
    uint16_t source;  /* source port */
    uint16_t dest;    /* dest port */
    uint16_t datagram_len; /* length of UDP datagram including this header */
    uint16_t check;   /* check sum */
} UDP_HEADER;

/**
 * @brief struct used to hold the interesting fields in an RTP header
 */
typedef struct _RTP_HEADER
{
    int      	version;	/*!< @brief RTP version (should be fixed 2) */
    int    	padding;  	/*!< @brief  true if there are padding bytes
				  at the end */
    int    	extension; 	/*!< @brief  true if there is an extension at
				  the end */
    int      	csrc_count; 	/*!< @brief  number of csrc identifiers */
    int    	marker;   	/*!< @brief  1 if marker bit is lit */
    int         payload_type;   /*!< @brief  rtp payload type (33 for mp2t) */
    uint16_t 	seq_num; /*!< @brief  used to detect packet
			   loss/reordering */
    uint32_t 	timestamp;       /*!< @brief  BITBAND_RTP - time in
				   milli seconds since beginning of
				   asset (NPT) */
    uint32_t 	ssrc;           /*!< @brief  identifies the RTSP request */
    uint32_t 	pts;  /*!< @brief  BITBAND_RTP - the PTS of the
			current frame, used for mapping PTS to NPT */
    uint16_t 	header_length; /*!< @brief length of rtp header including
				 csrc bytes, excluding extension bytes */
    uint16_t    extension_length; /*!< @brief length of rtp extension */
    char        *p_payload;	/*!< @brief points to beginning of payload */
    uint16_t 	payload_length;	/*!< @brief num of payload bytes
				  (actual transport packets) in rtp datagram */
    uint8_t 	num_padding_bytes; /*!< @brief  number of padding octets at end
				     of payload*/
} RTP_HEADER;

/**
 * @brief Struct for keeping the important header and data information
 * until we're ready to create a dest_content_header and push it to the
 * netsrc filter.
 */
typedef struct _DATAGRAM_Q_NODE
{
    char     	*p_datagram;	/*!< @brief pointer to the datagram */
    uint16_t 	 datagram_len;	/*!< @brief length of the datagram */
    uint16_t   	 seq_num;	/*!< @brief rtp sequence number */
    uint32_t   	 ssrc;		/*!< @brief rtp ssrc */
    uint32_t     timestamp;	/*!< @brief timestamp of frame which contains
				  this datagram */
    char    	*p_payload;	/*!< @brief pointer to datagram payload
				  (after udp and rtp headers) */
    uint16_t   	 payload_length; /*!< @brief payload length */
    XBOOL        can_discard;  /*!< @brief flag that is set to XTRUE when
				 node can be removed from queue and buffer */
    LLIST      	 rtp_interm_llist; /*!< @brief linked list holding received
				     packets in order of receiving */
    LLIST        sorted_queue_llist; /*!< @brief linked list of received
				       packets, sorted by sequence_number*/
} DATAGRAM_Q_NODE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/**
 * @brief semaphore used to signal when the thread is up and running
 */
static void *ThreadActivationSem = XNULL;

/**
 * @brief pipe for commands
 */
static int CommandPipe[2] = {-1, -1};

/**
 * @brief array of file descriptors for poll
 */
static struct pollfd *PollFds;

/**
 * @brief head of linked list of all server objects
 */
LLIST Objects;

/**
 * @brief polle'd socket map table, for fast lookup of sockets
 */
static RTP_RX_SRV_OBJECT **SocketMap;

static XLONG MaxServers = -1;
static XLONG IpTunerUnlockedTimeout = -1;

/*****************************************************************************\
  \static function prototypes
\*****************************************************************************/

PRVFUNC MS_STATUS 	LoadConfiguration(void);
/* functions used to calculate memory allocation size */
PRVFUNC uint32_t 	PollFdsSize(void);
PRVFUNC uint32_t 	SocketMapSize(void);
PRVFUNC MS_STATUS 	DeclareMemoryNeeded(void);

/* thread used for accumalating multiple reads from RTP */
PRVFUNC void 	*RtpRecvServerThread(void *arg);

/* callback function used to change context to the event manager */
PRVFUNC void 	ReponseEvMgrCallback(EVENTMGR_NFY_DATA nfy_data);

/* other internal functions */
PRVFUNC int 	UpdateGlobalFds(void);

PRVFUNC XBOOL 	HandleRequest(void);

PRVFUNC MS_STATUS OpenAndConfigureIpDatagramReader(
    _in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void HandleReads(_in_ int nfds,
			 _in_ int nevents);

PRVFUNC void ReadFromIpDatagramReader(_in_ RTP_RX_SRV_OBJECT 	*p_this);

PRVFUNC void HandleConstructServerRequest(
    _in_ RTP_RX_SRV_OBJECT     		*p_this,
    _in_ RTP_RX_SRV_CONSTRUCT_INFO 	*p_construct_info);

PRVFUNC void HandleDestructServerRequest(_in_ RTP_RX_SRV_OBJECT     *p_this);

PRVFUNC void HandleStartServerRequest(_in_ RTP_RX_SRV_OBJECT 	*p_this);

PRVFUNC void HandleStopServerRequest(_in_ RTP_RX_SRV_OBJECT     *p_this);

PRVFUNC void HandleReleaseChunkRequest(
    _in_ RTP_RX_SRV_OBJECT   		*p_this,
    _in_ RTP_RX_SRV_RELEASE_CHUNK_INFO 	*p_release_chunk);

PRVFUNC void HandleSetThresholdRequest(
    _in_ RTP_RX_SRV_OBJECT   		*p_this,
    _in_ RTP_RX_SRV_SET_THRESH_INFO 	*p_set_threshold);

PRVFUNC void HandleTermRequest(void);

PRVFUNC void CreateChunkReadNeededInfo(
    _in_ RTP_RX_SRV_OBJECT       	*p_this,
    _in_ int                      	 num_bytes,
    _out_ NET_RX_SRV_CHUNK_READY_INFO 	*p_chunk_ready_info);

PRVFUNC MS_STATUS CreateDestHeader(_in_ RTP_RX_SRV_OBJECT    *p_this,
				   _in_ int                   num_bytes,
				   _in_ int 			 reported_bytes,
				   _out_ DEST_CONTENT_HEADER *p_header);

PRVFUNC void UpdateDataReceived(
    _in_ RTP_RX_SRV_OBJECT  	*p_this,
    _in_ int                 	 num_bytes,
    _in_ XBOOL               	 push_now);

PRVFUNC XBOOL IsSeqNumLarger(_in_ uint16_t first_seq_num,
			     _in_ uint16_t second_seq_num);

PRVFUNC uint16_t NextSeqNum(_in_ uint16_t seq_num);

PRVFUNC uint16_t PrevSeqNum(_in_ uint16_t seq_num);

PRVFUNC void SendRequest(_in_ RTP_RX_SRV_OBJECT *p_this,
			 _in_ RTP_RX_SRV_REQ 	*p_request);

PRVFUNC void SendResponse(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			  _in_ RTP_RX_SRV_RESPONSE 	*p_response);

PRVFUNC void SendServerConstructed(_in_ RTP_RX_SRV_OBJECT *p_this,
				   _in_ MS_STATUS          ms_status);

PRVFUNC void SendServerDestructed(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void SendServerStarted(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			       _in_ MS_STATUS          	 ms_status);

PRVFUNC void 	SendServerStopped(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void SendChunkReady(_in_ RTP_RX_SRV_OBJECT   	*p_this);

PRVFUNC void SendOverflow(_in_ RTP_RX_SRV_OBJECT   *p_this);

PRVFUNC void SendChunkReleased(_in_ RTP_RX_SRV_OBJECT   *p_this,
			       _in_ int                  num_bytes);

PRVFUNC void SendError(_in_ RTP_RX_SRV_OBJECT         *p_this,
		       _in_ MS_STATUS                  ms_status);

PRVFUNC void SendLocked(_in_ RTP_RX_SRV_OBJECT   	*p_this);

PRVFUNC void SendUnlocked(_in_ RTP_RX_SRV_OBJECT   	*p_this);

PRVFUNC void SendPtsToNpt(_in_ RTP_RX_SRV_OBJECT  *p_this);

PRVFUNC void HandleTimeouts(unsigned int time_passed);

PRVFUNC int 	GetMinTimeout(void);

PRVFUNC void EnableTimeout(RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void DisableTimeout(RTP_RX_SRV_OBJECT *p_this);

PRVFUNC XBOOL IsTimeoutEnabled(RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void GetEvents(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void CalculateBitrate(_in_ RTP_RX_SRV_OBJECT *p_this,
			      _in_ int num_bytes);

PRVFUNC MS_STATUS AddDatagramToQueues(_in_ RTP_RX_SRV_OBJECT 	*p_this,
				      _in_ char 		*p_buff,
				      _in_ UDP_HEADER 		*p_udp_header,
				      _in_ RTP_HEADER 		*p_rtp_header);


PRVFUNC MS_STATUS ProcessReceivedData(RTP_RX_SRV_OBJECT *p_this,
				      char 		*p_dest,
				      int 		 len);

PRVFUNC MS_STATUS CopyAllPossiblePayloads(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void RemoveAllDiscardablePackets(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void AdvanceSeqNumToFirstInCache(_in_ RTP_RX_SRV_OBJECT *p_object);

PRVFUNC MS_STATUS CopyAndRemoveFromSortedQueue(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ DATAGRAM_Q_NODE *p_queue_node);

PRVFUNC MS_STATUS CopyPayloadToChunkInputBuffer(
    _in_ RTP_RX_SRV_OBJECT 	*p_this,
    _in_ char 			*p_payload,
    _in_ uint16_t 		 payload_length);

PRVFUNC void PadRtpCacheIfNeeded(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void AddToSortedQueue(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			      _in_ DATAGRAM_Q_NODE 	*p_new_node);

PRVFUNC int FindSmallerSeqNum(void *p_data, LLIST *p_iter);

PRVFUNC MS_STATUS StartReading(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC MS_STATUS StopReading(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC MS_STATUS DiscardAllUnreportedData(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC XBOOL IsAboveThreshold(_in_ const RTP_RX_SRV_OBJECT *p_this,
			       _in_ uint32_t           buffer_level);

PRVFUNC XBOOL HasThresholdBeenCrossed(
    _in_ const RTP_RX_SRV_OBJECT 	*p_this,
    _in_ uint32_t 		 	 before_adding_buffer_level,
    _in_ uint32_t 		 	 after_adding_buffer_level);

/* buffer fsm functions */
PRVFUNC void Fsm(_in_ RTP_RX_SRV_OBJECT 	*p_this,
		 _in_ RTP_FSM_EVENT   	*p_event);

PRVFUNC void FsmSetState(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			 _in_ RTP_FSM_STATE   	 new_state);

PRVFUNC void 	HandleFsmEventStart(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC void 	HandleFsmEventDataAdded(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ DATA_ADDED_EVENT  *p_data_added);

PRVFUNC void HandleFsmEventRemoveData(
    _in_ RTP_RX_SRV_OBJECT 		*p_this,
    _in_ RTP_RX_SRV_RELEASE_CHUNK_INFO 	*p_remove_data);

PRVFUNC void HandleFsmEventThresholdSet(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ RTP_RX_SRV_SET_THRESH_INFO *p_set_threshold);

PRVFUNC void 	HandleFsmEventStop(_in_ RTP_RX_SRV_OBJECT *p_this);

PRVFUNC XBOOL   HasSpaceInChunkInputBuffer(_in_ RTP_RX_SRV_OBJECT *p_this);

/* function for parsing headers */
PRVFUNC MS_STATUS ParseHeaders(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			       _in_ char 		*p_buff,
			       _in_ int            	 len);

PRVFUNC void ParseUdpHeader(_in_ char 		*p_buff,
			    _out_ UDP_HEADER 	*p_udp_header);

PRVFUNC void ParseRtpHeader(_in_ char 		*p_buff,
			    _in_ uint16_t   	 rtp_datagram_length,
			    _out_ RTP_HEADER 	*p_rtp_header);

PRVFUNC uint8_t GetInt8(_in_ char 	*p_ptr,
			_in_ int 	 from_byte);

PRVFUNC uint16_t GetInt16(_in_ uint16_t *p_ptr,
			  _in_ int 	 from_half);

PRVFUNC uint32_t GetInt32(_in_ uint32_t *p_ptr,
			  _in_ int 	 from_word);

PRVFUNC uint8_t GetBitsInByte(_in_ uint8_t    buff,
			      _in_ int      	position,
			      _in_ int      	num_bits);

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
PRVFUNC const char *RtpRxSrvFsmEventToString(_in_ RTP_FSM_EVENT_TAG event_tag);

PRVFUNC const char *RtpRxSrvReqToString(_in_ RTP_RX_SRV_REQ_TAG req_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

PRVFUNC const char *RtpRxSrvFsmStateToString(_in_ RTP_FSM_STATE state);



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
	MS_ASSERT_ZERO("Memory declarations failed for RTP Receive Server");
    }
    return ms_status;
}


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Init");
    MS_STATUS    ms_status = MS_STATUS_OK;
    /* allocate memory for PollFds */
    PollFds = (struct pollfd*) MEMORY_MGR_malloc(PollFdsSize());

    /* allocate memory for socket map */
    SocketMap = (RTP_RX_SRV_OBJECT**) MEMORY_MGR_malloc(SocketMapSize());

    if(PollFds == XNULL || SocketMapSize == XNULL)
    {
        MS_ASSERT_ZERO("Failed toallocate memory for rtp receive server");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* initialize Objects list to an empty list */
    LLIST_Init(&Objects);

    /* Create this semaphore locked so we can block the thread until it's
       handle is valid */
    MS_PORT_CreateSemaphore(&ThreadActivationSem, 0); /* locked */

    /* create pipe for control messages.
       @note Pipes are created AFTER thread creation in order to support non
       posix porting that is using the thread's message queue as the pipes
    */
    MS_PORT_PipeCreate(&CommandPipe[0], &CommandPipe[1]);

    /* Create the MDI SERVER Thread */
    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_RTP_RX_WT),
	RtpRecvServerThread,
	E_MS_PORT_THREAD_TYPE_RTP_RX_WT,
	XFALSE, /* do not create msg_q.
		   @note flag IGNORED when using X_NDS_OS porting layer */
	XNULL);

    /* releasing this semaphore will allow the thread to start running */
    MS_PORT_ReleaseSemaphore(ThreadActivationSem);

    XDEBUG_TRACE2_0("init completed succesfully\n");

    /* this call will block until thread is up */
    INITERM_ThreadCreated("ip_datagram_recv_server_thread");

XDEBUG_EXIT_POINT:
    /* cleanup if error occured */
    if (ms_status != MS_STATUS_OK)
    {
	/* free allocated memory */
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
    RTP_RX_SRV_REQ req;
    req.tag = E_RTP_RX_SRV_TERM_REQ;

    /* send message to RTP thread */
    SendRequest(NULL, &req);
}

/*===========================================================================*/
PUBFUNC NET_RX_SRV_OBJECT *NET_RX_SRV_New(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_New");
    XDEBUG_TRACE1_0("");
    /* Allocate new object */
    return (NET_RX_SRV_OBJECT*)MEMORY_MGR_malloc(sizeof(RTP_RX_SRV_OBJECT));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Free(_in_ NET_RX_SRV_OBJECT     *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Free");
    XDEBUG_TRACE1_0("");

    MEMORY_MGR_free(p_net_srv);
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Construct(
    _in_ NET_RX_SRV_OBJECT     	*p_net_srv,
    _in_ XCONNECTION             xcon,
    _in_ void                  	*p_user_data,
    _in_ NET_RX_SRV_NFY_FUNC     nfy_func,
    _in_ char                	*p_buffer,
    _in_ unsigned int            buffer_size,
    _in_ int                     initial_threshold,
    _in_ unsigned int            tp_size,
    _in_ unsigned int            push_quantum,
    _in_ const MS_NET_SRC 	*p_srcs,
    _in_ int 			 num_srcs)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Construct");
    RTP_RX_SRV_REQ 	 req;
    RTP_RX_SRV_OBJECT 	*p_this    = (RTP_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE1_10("IN p_this= %p, xcon = %ld, p_user_data = %p,"
		     " nfy_func = %p, p_buffer = %p, buffer_size = %d,"
		     " initial_threshold = %d, "
		     "tp_size = %d, push_quantum = %d, num_srcs = %d",
		     p_this, xcon, p_user_data, nfy_func,
		     p_buffer, buffer_size, initial_threshold,
		     tp_size, push_quantum, num_srcs);

    MS_ASSERT(buffer_size % push_quantum == 0);

    req.tag = E_RTP_RX_SRV_CONSTRUCT_REQ;
    req.u.construct.xcon 	      = xcon;
    req.u.construct.p_user_data       = p_user_data;
    req.u.construct.nfy_func 	      = nfy_func;
    req.u.construct.p_buffer 	      = p_buffer;
    req.u.construct.buffer_size       = buffer_size;
    req.u.construct.initial_threshold = initial_threshold;
    req.u.construct.tp_size 	      = tp_size;
    req.u.construct.push_quantum      = push_quantum;

    /* send message to RTP thread to construct the server */
    SendRequest(p_this, &req);
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Destruct(NET_RX_SRV_OBJECT *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Destruct");
    RTP_RX_SRV_OBJECT *p_this = (RTP_RX_SRV_OBJECT *)p_net_srv;
    RTP_RX_SRV_REQ req;

    req.tag = E_RTP_RX_SRV_DESTRUCT_REQ;

    XDEBUG_TRACE1_1("IN p_this= %p\n", p_this);

    /* send message to RTP thread to construct the server */
    SendRequest(p_this, &req);
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_SetThreshold (
    _in_ NET_RX_SRV_OBJECT   *p_net_srv,
    _in_ unsigned int         threshold)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_SetThreshold");
    RTP_RX_SRV_OBJECT *p_this = (RTP_RX_SRV_OBJECT *)p_net_srv;
    RTP_RX_SRV_REQ req;

    XDEBUG_TRACE1_1("threshold = %d", threshold);
    req.tag = E_RTP_RX_SRV_SET_THRESHOLD_REQ;
    req.u.set_threshold.num_bytes = threshold;

    /* send message to RTP thread */
    SendRequest(p_this, &req);
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Start (_in_ NET_RX_SRV_OBJECT  *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Start");
    RTP_RX_SRV_REQ req;
    RTP_RX_SRV_OBJECT *p_this = (RTP_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    req.tag = E_RTP_RX_SRV_START_REQ;

    /* send message to RTP thread to start the server */
    SendRequest(p_this, &req);
}


/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Stop (_in_ NET_RX_SRV_OBJECT   *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Stop");
    RTP_RX_SRV_OBJECT *p_this = (RTP_RX_SRV_OBJECT *)p_net_srv;
    RTP_RX_SRV_REQ req;

    XDEBUG_TRACE1_0("");

    req.tag = E_RTP_RX_SRV_STOP_REQ;

    /* send message to RTP thread to begin reading */
    SendRequest(p_this, &req);
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_ReleaseChunk (
    _in_ NET_RX_SRV_OBJECT   *p_net_srv,
    _in_ int                  num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_ReleaseChunk");
    RTP_RX_SRV_OBJECT *p_this = (RTP_RX_SRV_OBJECT *)p_net_srv;
    RTP_RX_SRV_REQ req;

    XDEBUG_TRACE2_1("num_bytes = %d", num_bytes);

    req.tag = E_RTP_RX_SRV_RELEASE_CHUNK_REQ;
    req.u.release_chunk.num_bytes = num_bytes;

    /* send message to RTP thread to begin reading */
    SendRequest(p_this, &req);
}

/*****************************************************************************/
/** @name Private Functions                                                  */
/* @{                                                                        */
/*****************************************************************************/


/**
 *   @brief returns the size (in bytes) of the PollFds array
 *   @return the size (in bytes) of the PollFds array (the SIZE not the length)
 */
PRVFUNC uint32_t PollFdsSize(void)
{
    XDEBUG_DEFINE_FUNC_INFO("PollFdsSize");

    MS_ASSERT(MaxServers > 0);

    /* PollFds length = MaxServers + 1
       (one extra for command pipe)
       PollFds size = length * sizeof each element
    */
    return (uint32_t)((MaxServers +1) * sizeof(struct pollfd));
}


/**
 *   @brief returns the size (in bytes) of the SocketMap array
 *   @return the size (in bytes) of the SocketMap array (the SIZE not the length)
 */
PRVFUNC uint32_t SocketMapSize(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SocketMapSize");

    MS_ASSERT(MaxServers > 0);

    /* SocketMap length = MaxServers+1
       (one extra for command pipe)
       SocketMap size = length * sizeof each element
    */
    return (uint32_t)((MaxServers +1) * sizeof(RTP_RX_SRV_OBJECT*));
}


/**
 *   @brief Load params from the configuration manager
 *   @return MS_STATUS_OK, MS_STATUS_ERROR
 */
PRVFUNC MS_STATUS LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO("LoadConfiguration");

    MS_STATUS ms_status;

    /* max number of rtp servers: load MaxClientPlayBacks */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxClientPlaybacks",
					       &MaxServers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxServers > 0);

    /* Load IpTunerUnlockedTimeout */
    ms_status = CONFIG_MGR_GetValueSignedInt32("IpTunerUnlockedTimeout",
					       &IpTunerUnlockedTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(IpTunerUnlockedTimeout >= 0);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 *   @brief Declare all the needed memory for RTP receive servers
 *   @return MS_STATUS_OK, or MS_STATUS_NO_MEMORY in case of failure
 */
PRVFUNC MS_STATUS DeclareMemoryNeeded(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DeclareMemoryNeeded");
    MS_STATUS ms_status;

    /* declare needed memory for rtp server objects */
    ms_status = MEMORY_MGR_DeclareNeededMemory(sizeof(RTP_RX_SRV_OBJECT),
					       (int)MaxServers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for PollFds  */
    ms_status = MEMORY_MGR_DeclareNeededMemory(PollFdsSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for SocketMap */
    ms_status = MEMORY_MGR_DeclareNeededMemory(SocketMapSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* declare needed memory for header queue nodes */
    ms_status = MEMORY_MGR_DeclareNeededMemory(sizeof(DATAGRAM_Q_NODE),
					       MAX_HEADERS_QUEUED);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 *   @brief This function runs on the event_mgr callback, and passes rtp
 *   data onto the netsrc filter
 *
 *   @param nfy_data    data specific for each request
 *   @return
 */
PRVFUNC void ReponseEvMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ReponseEvMgrCallback");
    RTP_RX_SRV_RESPONSE    *p_response;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
		  sizeof(RTP_RX_SRV_RESPONSE));

    p_response =
	(RTP_RX_SRV_RESPONSE *)nfy_data.data.nfy_requested_data.p_arg;

    /* make sure that a function is registered */
    MS_ASSERT(p_response->nfy_func != XNULL);

    p_response->nfy_func(&p_response->nfy_data);
}


/**
 *   @brief Thread which is in charge of accumalating multiple RTP packets
 *   into one cunk of data, according to the pre-defined threshold.
 *   If there is room for more packets request a read from RTP, else send a
 *   read_done command to the client.
 *
 *
 *   @param arg  is not used
 *   @return None
 */
PRVFUNC void *RtpRecvServerThread(void *arg)
{
    XDEBUG_DEFINE_FUNC_INFO("RtpRecvServerThread");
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

    XDEBUG_TRACE1_2("RTP receive server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    INITERM_ThreadIsUp("rtp_recv_server", E_MS_PORT_THREAD_TYPE_RTP_RX_WT);

    while (is_running)
    {
	/* if needed, update list of file descriptors being polled on */
	nfds = UpdateGlobalFds(); /* will lower the isdirty flag */

	/* get the minimum timeout */
	poll_timeout = GetMinTimeout();

	XDEBUG_TRACE3_1("polling for %d seconds", poll_timeout/1000);
	/* remember the time of the poll */
	poll_start_time = MS_PORT_GetTimeInMilli();

	XDEBUG_TRACE3_3("before poll: start_time = %u, nfds = %d,"
			" timeout = %d",
			poll_start_time, nfds, poll_timeout);

	/* the poll itself.
	   the number or file descriptors is the number of reading
	   sockets plus one for the command pipe */
	nevents = poll(PollFds, nfds, poll_timeout);

	if (nevents < 0)
	{
	    /*TODO: Check if need to handle interrupted system call */
	    if (errno != EINTR)
	    {
		XDEBUG_ERR1_1("poll failed: %s", MS_PORT_ErrnumToString(errno));
		MS_ASSERT_ZERO("Poll() error occured");
		MS_ERROR_NfyFatalError(MS_STATUS_ERROR,
				       "Poll error in rtp_recv_server");
		/* there is no point in continuing, so exit the loop */
		break;
	    }
	    /* loop back and try again */
	    continue;
	}

	/* get current time */
	poll_end_time = MS_PORT_GetTimeInMilli();

	/* calculate time spent blocked on poll */
	time_passed = MSUTILS_CalcualateTimeDiff(poll_start_time,
						 poll_end_time);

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
		is_running = HandleRequest();
		--nevents;
	    }

	    if (is_running)
	    {
		/* now check if there is data to read (from sockets) */
		HandleReads(nfds-1, nevents);
	    }
	}
    } /* while (is_running) */

    XDEBUG_TRACE1_0("RTP receive server thread exiting");
}


/**
 *   @brief Iterates over all objects and all open sockets to check if
 *   any timeouts have expired. If a timeout has been reached, sends an event to
 *   the Fsm. If timeout has not been reached yet, subtract the
 *   time_passed from the time left till timeout.
 *
 *   @param time_passed Amount of time passed during the poll() command.
 *   @return
 */
PRVFUNC void HandleTimeouts(unsigned int time_passed)
{
    LLIST 		*p_iter;
    RTP_RX_SRV_OBJECT 	*p_this;
    RTP_FSM_EVENT        event;

    /* loop over whole list, comparing timeouts */
    for (p_iter=LLIST_Next(&Objects); p_iter!=&Objects; p_iter=p_iter->p_next)
    {
	p_this = P_RTP_SRV_FROM_LLIST(p_iter);

	if (IsTimeoutEnabled(p_this))
	{
	    if (time_passed > p_this->timeout) /* timed-out */
	    {
		/* send event to fsm */
		Fsm(p_this, &event);
	    }
	    else
	    {
		p_this->timeout -= time_passed;
	    }
	}
    }
}



/**
 *   @brief Iterates over all open socket objects and finds the
 *   minimum timeout.
 *
 *   @return The minimum timeout for the next poll.
 */
PRVFUNC int GetMinTimeout(void)
{
    int 		 poll_timeout = INT_MAX;
    LLIST 		*p_iter;
    RTP_RX_SRV_OBJECT 	*p_this;

    /* iterate over all objects and keep minimum timeout */
    for (p_iter=(&Objects)->p_next;
	 p_iter!=&Objects;
	 p_iter=p_iter->p_next)
    {
	p_this = P_RTP_SRV_FROM_LLIST(p_iter);

	if (IsTimeoutEnabled(p_this))
	{
	    poll_timeout = MIN((unsigned)poll_timeout, p_this->timeout);
	}
    }

    if (poll_timeout == INT_MAX)
    {
	poll_timeout = -1;
    }
    return poll_timeout;
}


/**
 *   @brief enables 'unlocked timeout' for this object
 *
 *   @param p_this pointer to this object
 *   @return number of 'reading' sockets found
 */
PRVFUNC void EnableTimeout(RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("EnableTimeout");

    p_this->timeout = (unsigned int)IpTunerUnlockedTimeout;

    XDEBUG_TRACE1_2("p_this = %p, timeout = %d", p_this, p_this->timeout);
}



/**
 *   @brief disables 'unlocked timeout' for this object
 *
 *   @param p_this pointer to this object
 *   @return number of 'reading' sockets found
 */
PRVFUNC void DisableTimeout(RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("DisableTimeout");
    XDEBUG_TRACE1_1("p_this = %p", p_this);
    p_this->timeout = -1;
}


/**
 *   @brief checks if timeout is enabled for this object
 *
 *   @param p_this pointer to this object
 *   @return number of 'reading' sockets found
 */
PRVFUNC XBOOL IsTimeoutEnabled(RTP_RX_SRV_OBJECT *p_this)
{
    if (p_this->timeout != -1)
    {
	return XTRUE;
    }
    return XFALSE;
}


/**
 *   @brief Iterates over all objects and 'collects' all the valid
 *   ipdgreaders that are in 'reading' state.
 *
 *   @return number of 'reading' sockets found
 */
PRVFUNC int UpdateGlobalFds(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateGlobalFds");

    int nfds = 1; /* one for command pipe */
    LLIST 		*p_iter;
    RTP_RX_SRV_OBJECT 	*p_this;

    /* initialize fds array */
    memset (PollFds, 0, sizeof(PollFds));
    memset (SocketMap, 0, sizeof(SocketMap));

    /* set first fds to the command pipe read fd */
    PollFds[0].fd = CommandPipe[0];
    PollFds[0].events = POLLIN;


    /* set another fds for each socket */
    for (p_iter=(&Objects)->p_next; p_iter!=&Objects; p_iter=p_iter->p_next)
    {
	p_this = P_RTP_SRV_FROM_LLIST(p_iter);
	/* check if server is in a reading state */
	if (p_this->is_reading)
	{
	    /* set fd */
	    PollFds[nfds].fd = p_this->ipdatagramreader_fd;
	    /* set events to POLLIN */
	    PollFds[nfds].events = POLLIN|POLLPRI;
	    /* set entry in socket map table */
	    SocketMap[nfds] = p_this;

	    XDEBUG_TRACE3_1("added fd=%d, to poll list", PollFds[nfds].fd);

	    /* increment counter */
	    ++nfds;
	}
    }

    XDEBUG_TRACE3_1("nfds = %d", nfds);
    return nfds;
}


/**
 *   @brief Read the maximum amount of data available from the ipdatagram
 *   reader devices. Of course the size to read will be limited by buffer
 *   occupancy, and configured device threshold.
 *
 *
 *   @return
 */
PRVFUNC void HandleReads(_in_ int nfds,
			 _in_ int nevents)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReads");
    int 		 i;
    RTP_RX_SRV_OBJECT    *p_this = NULL;

    XDEBUG_TRACE3_2("nfds = %d, nevents = %d", nfds, nevents);

    for (i=1; i<=nfds && nevents>0; ++i)
    {
	if ((PollFds[i].revents & POLLIN) || (PollFds[i].revents & POLLPRI))
	{
	    /* the object that 'owns' this socket */
	    p_this = SocketMap[i];

	    /* sanity chech that the lookup table is not currupt */
	    MS_ASSERT(p_this->ipdatagramreader_fd == PollFds[i].fd);

	    if (PollFds[i].revents & POLLIN) /* can read */
	    {
		XDEBUG_TRACE3_1("polling fd %d, raised POLLIN event",
				PollFds[i].fd);
		/* check that the object's state has not changed to
		   'not reading' due to an explicit command or due to
		   lack of space */
		if (p_this->is_reading)
		{
		    /* read from the ip device */
		    ReadFromIpDatagramReader(p_this);
		}
	    }
	    else  /* POLLPRI */
	    {
		XDEBUG_WARN1_1("polling fd %d, raised POLLPRI event",
			       PollFds[i].fd);
		/* get events from device */
		GetEvents(p_this);
	    }
	}
	else 	    /* currently only POLLIN and POLLPRI supported */
	{
	    XDEBUG_ERR1_2("polling fd %d, returned unsupported event %d",
			  PollFds[i].fd, PollFds[i].revents);
	    continue;
	}

	/* decrement unserviced event counter */
	--nevents;
    }
}


/**
 *   @brief performs a read on the ip device.
 *
 *   @param p_this  pointer to this object
 *   @return
 */
PRVFUNC void ReadFromIpDatagramReader(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFromIpDatagramReader");
    MS_STATUS  		 ms_status 	   	= MS_STATUS_OK;
    char                *p_dest;
    char 		*p_dest_aux;
    uint32_t 		 num_bytes;
    uint32_t		 num_bytes_aux;
    int    		 len 			= 0;
    uint32_t             amount_to_read;

    /* get write pointers, currently we only pay attention to p_dest and not
       to the p_dest_aux (the wrap-around), since we do not have a scatter
       mechanism.
       TBD: if there is any point in reading twice in a row, once to p_dest and
       once to p_dest_aux */
    BUFFER_MGR_GetWritePointers(&p_this->rtp_interm_buffer,
				(XULONG*)&num_bytes, &p_dest,
				(XULONG*)&num_bytes_aux, &p_dest_aux);

    /* assert that  there is enough room to read another packet */
    MS_ASSERT (num_bytes >= MAX_PAYLOAD_SIZE);

    /* we don't want to read more than we have room in our queue, so amount to read
       is limited by number of available headers */
    amount_to_read = MIN(num_bytes,
 			 ((MAX_HEADERS_QUEUED -
			   p_this->num_rtp_packets_in_interim_buffer)
			  *MIN_PAYLOAD_SIZE));

    XDEBUG_TRACE3_3("about to read: fd = %d, p_dest = %p, amount_to_read = %d",
		    p_this->ipdatagramreader_fd, p_dest, amount_to_read);


    /* read a some rtp packets if such exists (non-blocking) */
    len = read(p_this->ipdatagramreader_fd, p_dest, amount_to_read);

    while ((len<0) && (errno==EINTR)) /* interrupted system call, try again */
    {
	/* try reading again */
	len = read(p_this->ipdatagramreader_fd, p_dest, amount_to_read);
    }

    /* the only acceptable error is EAGAIN, the read would block */
    if ((len < 0) && (errno != EAGAIN))
    {
	/* some kind of serious error occured */
	XDEBUG_ERR1_1("read failed: %s", MS_PORT_ErrnumToString(errno));
	XDEBUG_ERR1_1("amount_to_read=%d", amount_to_read);
	MS_ASSERT_ZERO("read failed");
	XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
    }

    if (len > 0) /* some data was read */
    {
	XDEBUG_TRACE3_2("fd  = %d, bytes read = %d",
			p_this->ipdatagramreader_fd, len);
	/* advance write pointers of rtp cache buffer */
	BUFFER_MGR_AdvanceWritePointers(&p_this->rtp_interm_buffer, len);
	/* process the received data, parsing headers ect. */
	ms_status = ProcessReceivedData(p_this, p_dest, len);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* stop server reading, and raise dirty flag */
	StopReading(p_this);
	/* send error to client */
	SendError(p_this, ms_status);
    }
}

/**
 * @brief advances write pointer by given amount, and adds garbage to last
 * datgram in rtp cache.
 *
 * @param p_this pointer to this object
 */
PRVFUNC void PadRtpCacheIfNeeded(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("PadRtpCacheIfNeeded");
    char                *p_dest;
    char 		*p_dest_aux;
    XULONG 		 num_bytes;
    XULONG		 num_bytes_aux;
    LLIST 		*p_last_llist;
    DATAGRAM_Q_NODE 	*p_last_node;

    /* check the amount of contiguous free buffer space
       to make sure there is room for next write */
    BUFFER_MGR_GetWritePointers(&p_this->rtp_interm_buffer,
				&num_bytes, &p_dest,
				&num_bytes_aux, &p_dest_aux);
    if (num_bytes < MAX_PAYLOAD_SIZE)
    {
	XDEBUG_TRACE2_1("padding rtp cache with %d bytes", num_bytes);

	p_last_llist = (&p_this->rtp_interm_head)->p_prev;
	/* assert that list isn't empty */
	MS_ASSERT(p_last_llist != &p_this->rtp_interm_head);
	/* get pointer to node */
	p_last_node = P_OBJECT_FROM_P_LLIST(DATAGRAM_Q_NODE,
					    rtp_interm_llist,
					    p_last_llist);

	/* add padding bytes to buffer manager */
	BUFFER_MGR_AdvanceWritePointers(&p_this->rtp_interm_buffer, num_bytes);
	/* add padding bytes to datagram node */
	MS_ASSERT(num_bytes + p_last_node->datagram_len <= UINT16_MAX);
	p_last_node->datagram_len += (uint16_t)num_bytes;
    }
}

/**
 * @brief this function parses the headers, adds them to rtp cache queue
 * deals with rtp reordering, copies data to chunk input buffer,
 * sends events to fsms, raises events to client if needed
 * and calculates received bitrate.
 *
 * @param p_this pointer to this object
 * @param p_dest pointer to begin of data added
 * @param len length of data added
 *
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 */
PRVFUNC MS_STATUS ProcessReceivedData(RTP_RX_SRV_OBJECT *p_this,
				      char 		*p_dest,
				      int 		 len)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReceivedData");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* parse the udp and rtp headers for the received packets, and add them
       to the rtp cache queue.
       This function will also send a pts_to_npt event if needed */
    ms_status = ParseHeaders(p_this, p_dest, len);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* add padding to end of buffer if needed */
    PadRtpCacheIfNeeded(p_this);

    /* copies all possible headers from rtp cache queue to chunk input buffer */
    ms_status = CopyAllPossiblePayloads(p_this);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* remove all possible datagrams from rtp cache queue */
    RemoveAllDiscardablePackets(p_this);

    /* as long as number of packets in the queue is larger than rtp_interm
       size, skip missing sequence numbers and then copy + remove any
       appropriate packets */
    while (p_this->num_rtp_packets_in_interim_buffer > MAX_OUT_OF_ORDER_RTP)
    {
	/*
	  advance last_seen_seq_num until we reach a value currently in the
	  cache
	*/
	AdvanceSeqNumToFirstInCache(p_this);

	/*
	  copies all possible headers from rtp cache queue to
	  chunk input buffer
	*/
	ms_status = CopyAllPossiblePayloads(p_this);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* remove all possible datagrams from rtp cache queue */
	RemoveAllDiscardablePackets(p_this);
    } /* while (num_rtp_packets_in_interim_buffer > MAX_OUT_OF_ORDER_RTP) */

    /* calculate bitrate */
    CalculateBitrate(p_this, len);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief advances the current sequence number to the lowest available number
 * in the rtp cache. This is done by looking at the first node in the sorted
 * queue.
 *
 * @param p_this pointer to this object.
 */
void AdvanceSeqNumToFirstInCache(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    DATAGRAM_Q_NODE *p_lowest_seq_node;
    LLIST *p_lowest_seq_llist = p_this->sorted_queue_head.p_next;

    /* check that the sorted list isn't empty */
    if (p_lowest_seq_llist != &(p_this->sorted_queue_head))
    {
	/* get pointer to datagram q node object */
	p_lowest_seq_node = P_OBJECT_FROM_P_LLIST(DATAGRAM_Q_NODE,
						  sorted_queue_llist,
						  p_lowest_seq_llist);
	/* set last copied seq_num to one before the seq num in the queue,
	   so next time we'll try to copy the one in the queue */
	p_this->last_copied_seq_num = PrevSeqNum(p_lowest_seq_node->seq_num);
    }
    /* if the list is empty we do nothing, i.e. we keep the current seq num */
}


/**
 * @brief Checks if the next node in sorted queue is the next sequence number to
 * play. If it is, the payload is copied into the chunk input buffer, and node
 * is flagged to say that is now discardable. The sequence number is
 * incremented and the process continues until the sorted queue is done, or
 * until we have reached a sequence number that is not the next node in the
 * queue.
 *
 * @param p_this pointer to this object
 *
 * @return
 */
PRVFUNC MS_STATUS CopyAllPossiblePayloads(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("CopyAllPossiblePayloads");

    LLIST 		*p_first_sorted_queue_llist =
	(&p_this->sorted_queue_head)->p_next;
    DATAGRAM_Q_NODE 	*p_queue_node;
    int 		 num_bytes_copied 	    = 0;
    XBOOL 		 push_now 	    	    = XFALSE;
    MS_STATUS 		 ms_status 		    = MS_STATUS_OK;
    uint32_t             before_adding_buffer_level;
    XBOOL                has_threshold_been_crossed = XFALSE;

    /* continuously check the first node after the head can be copied and
       removed from the sorted list */
    while (p_first_sorted_queue_llist != &p_this->sorted_queue_head)
    {
	/* get pointer to queue node */
	p_queue_node = P_OBJECT_FROM_P_LLIST(DATAGRAM_Q_NODE,
					     sorted_queue_llist,
					     p_first_sorted_queue_llist);

	XDEBUG_TRACE3_4("considering node: seq = %d, ssrc = %d,"
			" last_copied_seq = %d, current_ssrc = %d",
			p_queue_node->seq_num, p_queue_node->ssrc,
			p_this->last_copied_seq_num, p_this->current_ssrc);

	/* break from the loop and push data received so far if:
	   1. there is not enough room in chunk input buffer for next packet
	   2. this is not the first packet and ssrc has changed */
	if (p_queue_node->payload_length >
	    BUFFER_MGR_GetFreeSpace(&p_this->chunk_input_buffer))
	{
	    XDEBUG_WARN1_2("no room in buffer buffer free space = %d,"
			   " node payload length = %d, ",
			   BUFFER_MGR_GetFreeSpace(&p_this->chunk_input_buffer),
			   p_queue_node->payload_length);

	    /* previous copied packets need to be pushed now, because there is
	       no more room in buffer to copy new packets */
	    push_now = XTRUE;
	    /* break from loop */
	    break;
	}
	else if ((p_this->is_first_packet == XFALSE) &&
		 (p_queue_node->ssrc != p_this->current_ssrc))
	{
	    XDEBUG_WARN1_2("ssrc changed, node ssrc = %d, current_ssrc = %d",
			   p_queue_node->ssrc, p_this->current_ssrc);

	    /* keep record of new ssrc */
	    p_this->current_ssrc = p_queue_node->ssrc;

	    /* since we received a new ssrc, all old data can be discarded */
	    /* TBD: is it OK to discard the old data? */
	    DiscardAllUnreportedData(p_this);

	    /* break from loop */
	    break;
	}
	else if ((p_this->is_first_packet == XFALSE) &&
		 (p_queue_node->seq_num !=
		  (NextSeqNum(p_this->last_copied_seq_num))))
	{
	    /* reached a sequence number that is not in the cache */
	    XDEBUG_WARN1_2("received seq_num %d, but seq_num %d is still"
			   " missing, waiting...",
			   p_queue_node->seq_num,
			   NextSeqNum(p_this->last_copied_seq_num));
	    /* break from loop */
	    break;
	}
	else  /* either this is the first packet or the sequence number is the
		 next one needing copy */
	{
	    /* keep record of bytes before adding to buffer */
	    before_adding_buffer_level =
		(uint32_t)BUFFER_MGR_GetSize(&p_this->chunk_input_buffer);

	    /* copy packet to chunk input buffer and remove from queue */
	    ms_status = CopyAndRemoveFromSortedQueue(p_this, p_queue_node);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* remember if threshold has been crossed */
	    if (! has_threshold_been_crossed)
	    {
		has_threshold_been_crossed =
		    HasThresholdBeenCrossed(
			p_this,
			before_adding_buffer_level,
			(uint32_t)BUFFER_MGR_GetSize(&p_this->chunk_input_buffer));
	    }

	    /* lower first packet flag */
	    p_this->is_first_packet = XFALSE;

	    /* sum number of bytes copied */
	    num_bytes_copied += p_queue_node->payload_length;

	    /* keep record of (possibly new) ssrc */
	    p_this->current_ssrc = p_queue_node->ssrc;

	    /* advance iterator to *new* first node */
	    p_first_sorted_queue_llist = (&p_this->sorted_queue_head)->p_next;
	}
    } /* while */

    /* push if threshold has been crossed */
    if (has_threshold_been_crossed)
    {
	push_now = XTRUE;
    }

    if ((push_now==XTRUE) || (num_bytes_copied > 0))
    {
	/* update amount of data in chunk input buffer.
	   The function will send 'chunk ready' or 'overflow' event if needed */
	UpdateDataReceived(p_this, num_bytes_copied, push_now);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief checks if threshold has been crossed
 *
 * @param p_this pointer to this object
 * @param before_adding_buffer_level buffer level before adding
 * @param after_adding_buffer_level buffer level after adding
 *
 * @return XTRUE if threshold has been crossed, XFALSE otherwise
 */
PRVFUNC XBOOL HasThresholdBeenCrossed(
    _in_ const RTP_RX_SRV_OBJECT 	*p_this,
    _in_ uint32_t 		 	 before_adding_buffer_level,
    _in_ uint32_t 		 	 after_adding_buffer_level)
{
    XDEBUG_DEFINE_FUNC_INFO("HasThresholdBeenCrossed");

    XDEBUG_TRACE3_4("p_this = %p, p_this->threshold = %d, "
		    "before_adding_buffer_level = %u, "
		    "after_adding_buffer_level = %u",
		    p_this, p_this->threshold,
		    before_adding_buffer_level,
		    after_adding_buffer_level);

    if ((!IsAboveThreshold(p_this, before_adding_buffer_level))
	&&
	(IsAboveThreshold(p_this, after_adding_buffer_level)))
    {
	XDEBUG_TRACE3_0("returning XTRUE");
	return XTRUE;
    }
    XDEBUG_TRACE3_0("returning XFALSE");
    return XFALSE;
}

/**
 * @brief copies payload to chunk iput buffer and then removes the node from
 * the sorted rtp queue
 *
 * @param p_this pointer to this object
 * @param p_queue_node pointer to the queue node to copy and remove
 *
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 */
PRVFUNC MS_STATUS CopyAndRemoveFromSortedQueue(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ DATAGRAM_Q_NODE *p_queue_node)
{
    XDEBUG_DEFINE_FUNC_INFO("CopyAndRemoveFromSortedQueue");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* copy the rtp payload into chunk input buffer */
    ms_status = CopyPayloadToChunkInputBuffer(
	p_this,
	p_queue_node->p_payload,
	p_queue_node->payload_length);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* increment last copied seq_num */
    p_this->last_copied_seq_num = p_queue_node->seq_num;

    /* keep ssrc */
    p_this->current_ssrc = p_queue_node->ssrc;

    /* if it's the first datagram in this dest_content_header keep
       first timestamp, and ssrc */
    if (p_this->dest_header_first_packet_time_stamp == INVALID_TIMESTAMP)
    {
	p_this->dest_header_first_packet_time_stamp = p_queue_node->timestamp;
	p_this->dest_header_ssrc = p_queue_node->ssrc;
    }

    /* keep last timestamp */
    p_this->dest_header_last_packet_time_stamp = p_queue_node->timestamp;

    /* flag node as discardable */
    p_queue_node->can_discard = XTRUE;

    /* remove the node from sorted queue.
       @note the node can not be de-allocated yet as it is still part
       of the rtp cache queue. */
    LLIST_Remove(&p_queue_node->sorted_queue_llist);

    XDEBUG_TRACE3_3("updated: dest_header_first_packet_timestamp = %d, "
		    "dest_header_last_packet_timestamp = %d,"
		    " dest_header_ssrc = %d",
		    p_this->dest_header_first_packet_time_stamp,
		    p_this->dest_header_last_packet_time_stamp,
		    p_this->dest_header_ssrc);

    XDEBUG_TRACE3_2("sequence num %d, ssrc %d, copied to chunk input and"
		    " removed from sorted queue",
		    p_queue_node->seq_num, p_queue_node->ssrc);
XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief Thsi function copies the given payload into the chunk input buffer,
 * updating the chunk input write pointer on the way. It does not update the
 * rtp cache read pointer, since it is not removed from the rtp cache buffer
 * yet. The data is removed from the rtp cache buffer in the
 * RemoveAllDiscardablePackets function.
 *
 * @param p_this
 * @param p_payload
 * @param payload_length
 */
PRVFUNC MS_STATUS CopyPayloadToChunkInputBuffer(
    _in_ RTP_RX_SRV_OBJECT 	*p_this,
    _in_ char 			*p_payload,
    _in_ uint16_t 		 payload_length)
{
    XDEBUG_DEFINE_FUNC_INFO("CopyPayloadToChunkInputBuffer");

    MS_STATUS 	 ms_status = MS_STATUS_OK;
    char 	*p_dest;
    char 	*p_dest_aux;
    XULONG 	 num_bytes;
    XULONG 	 num_bytes_aux;

    /* get write pointers, currently we only pay attention to p_dest and not
       to the p_dest_aux (the wrap-around), since we do not have a scatter
       mechanism.
       TBD: is there any point in reading twice in a row, once to p_dest and
       once to p_dest_aux */
    BUFFER_MGR_GetWritePointers(&p_this->chunk_input_buffer,
				&num_bytes, &p_dest,
				&num_bytes_aux, &p_dest_aux);

    if (num_bytes+num_bytes_aux < payload_length)
    {
	XDEBUG_ERR1_0("not enough room in chunk input buffer to "
		      "copy rtp payload");
	MS_ASSERT_ZERO("no room to copy rtp payload");
	XERR_RAISE(ms_status, MS_STATUS_BUFFER_ERROR);
    }

    MS_ASSERT((num_bytes % p_this->tp_size == 0) &&
		  (num_bytes_aux % p_this->tp_size == 0));

    XDEBUG_TRACE3_1("copying %d bytes to chunk input buffer\n",payload_length);
    if (payload_length <= num_bytes)
    {
	/* memcpy to chunk input buffer */
	memcpy(p_dest, p_payload, (size_t)payload_length);
    }
    else
    {
	/* memcpy to two destination */
	memcpy(p_dest, p_payload, (size_t)num_bytes);
	memcpy(p_dest_aux, p_payload+num_bytes, (size_t)(payload_length-num_bytes));
    }

    /* advance write pointers with amount copied */
    BUFFER_MGR_AdvanceWritePointers(&p_this->chunk_input_buffer,
				    payload_length);
XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief Runs through the rtp cache queue from the head and removes all
 * all discardable nodes, until a non-discardable one is reached. The idea is
 * to free all used continuous space in the buffer.
 *
 * @param p_this pointer to this object
 *
 * @return
 */
PRVFUNC void RemoveAllDiscardablePackets(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveAllDiscardablePackets");

    LLIST *p_first_rtp_interm_llist = (&p_this->rtp_interm_head)->p_next;
    DATAGRAM_Q_NODE *p_queue_node;

    while (p_first_rtp_interm_llist != &p_this->rtp_interm_head)
    {
	/* get pointer to queue node */
	p_queue_node = P_OBJECT_FROM_P_LLIST(DATAGRAM_Q_NODE,
					     rtp_interm_llist,
					     p_first_rtp_interm_llist);

	/* remove if it is discardable */
	if (p_queue_node->can_discard)
	{
	    XDEBUG_TRACE3_1("Removing sequence number %d from rtp cache",
			    p_queue_node->seq_num);

	    /* free space in rtp intermediate buffer */
	    BUFFER_MGR_AdvanceReadPointers(&p_this->rtp_interm_buffer,
					   p_queue_node->datagram_len);
	    /* removed node from rtp cache queue */
	    LLIST_Remove(p_first_rtp_interm_llist);
	    /* advance read pointers of rtp cache buffer, in order to free
	       up space */
	    /* free the memory allocated for the node */
	    MEMORY_MGR_free(p_queue_node);
	    /* set iterator to *new* first node */
	    p_first_rtp_interm_llist = (&p_this->rtp_interm_head)->p_next;
	    /* decrement number of rtp cache nodes */
	    --p_this->num_rtp_packets_in_interim_buffer;

	    XDEBUG_TRACE3_1("After removing, num_rtp_packets_in_interim_buffer = %d",
			    p_this->num_rtp_packets_in_interim_buffer);

	}
	else /* reached a node that is not discardable */
	{
/* 	    XDEBUG_WARN1_1("rtp cache node, seq num %d can not be removed yet", */
/* 			   p_queue_node->seq_num); */
	    /* exit the loop */
	    break;
	}
    }

    XDEBUG_TRACE3_1("After copying rtp from cache, last_copied sequence num %d",
		    NextSeqNum(p_this->last_copied_seq_num));
}


/**
 * @brief get events from ipdatagramreader device. If we get a DATA_DISCARDED
 * event (currenlty the only one), we don't do anything besides stopping and
 * restarting the ipfrontend device.
 * TBD: We might want to add a flag in the header to signal the discontinuity
 * in the future.
 *
 * @param p_this pointer to this object
 */
PRVFUNC void GetEvents(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("GetEvents");
    int res;
    int events;
    MS_STATUS ms_status = MS_STATUS_OK;

    res = MS_ioctl(p_this->ipdatagramreader_fd,
		   IP_DATAGRAM_READER_GET_EVENTS,
		   &events);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to get events for ipdatagram: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    /* check for data discarded event */
    if (events & IP_DATAGRAM_READER_EVENT_DATA_DISCARDED)
    {
	XDEBUG_ERR1_0("data was discarded due to overflow");
	/* stop and re-start the ipfronted device, in order to clean out the
	   queue of pending packets.
	   TBD: is this the correct behaviour? */
	StopReading(p_this);
	StartReading(p_this);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to get events from ipdatagramreader");
    }
}



/**
   @brief Calculates the bitrate of the last NUM_BYTES_4_BITRATE_CALC
   for this socket.

   @return
*/
PRVFUNC void CalculateBitrate(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			      _in_ int 			 num_bytes)
{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1

    XDEBUG_DEFINE_FUNC_INFO("CalculateBitrate");
    unsigned int current_time = 0;
    unsigned int time_diff = 0;

    p_this->num_bytes_4_bitrate += num_bytes;

    if (p_this->num_bytes_4_bitrate > NUM_BYTES_4_BITRATE_CALC)
    {
	current_time = MS_PORT_GetTimeInMilli();
	time_diff = MSUTILS_CalcualateTimeDiff(p_this->time_4_bitrate,
					       current_time);

	XDEBUG_TRACE1_2("sd = %d, bitrate = %d KByte/Sec",
			p_this->ipdatagramreader_fd,
			(((p_this->num_bytes_4_bitrate*1000)/
			  (1024)) /
			 (time_diff)));

	/* reset byte counter */
	p_this->num_bytes_4_bitrate = 0;
	/* keep record of current time */
	p_this->time_4_bitrate = current_time;
    }
#endif
}


/**
   @brief read command from pipe and dispatch to appropriate handler

   @return XTRUE if server is still running, false if it should stop.
*/
PRVFUNC XBOOL HandleRequest(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRequest");
    RTP_RX_SRV_REQ      req;
    RTP_RX_SRV_OBJECT   *p_this;
    XBOOL is_running = XTRUE;

    /* read command from pipe */
    MS_PORT_PipeRead(CommandPipe[0], &req, sizeof(req));

    p_this = req.p_this;

    XDEBUG_TRACE2_2("received request %s, for p_this = %p",
		    RtpRxSrvReqToString(req.tag), p_this);

    switch(req.tag)
    {
	case E_RTP_RX_SRV_CONSTRUCT_REQ:
	    HandleConstructServerRequest(p_this, &req.u.construct);
	    break;

	case E_RTP_RX_SRV_DESTRUCT_REQ:
	    HandleDestructServerRequest(p_this);
	    break;

	case E_RTP_RX_SRV_START_REQ:
	    HandleStartServerRequest(p_this);
	    break;

	case E_RTP_RX_SRV_SET_THRESHOLD_REQ:
	    HandleSetThresholdRequest(p_this, &req.u.set_threshold);
	    break;

	case E_RTP_RX_SRV_STOP_REQ:
	    HandleStopServerRequest(p_this);
	    break;

	case E_RTP_RX_SRV_RELEASE_CHUNK_REQ:
	    HandleReleaseChunkRequest(p_this, &req.u.release_chunk);
	    break;

	case E_RTP_RX_SRV_TERM_REQ:
	    HandleTermRequest();
	    is_running = XFALSE;
	    break;

	case E_RTP_RX_SRV_REQ_INVALID:
	case E_RTP_RX_SRV_REQ_LAST:
	    XDEBUG_ERR1_1("request no. %d, is not handled in switch", req.tag);
	    MS_ASSERT_ZERO("this request not handled");
	    break;

    }

    return is_running;
}


/**
 *   @brief construct the server
 *
 *   @param p_this    This server object
 *   @param p_construct_info Information needed to construct server
 *   @return
 */
PRVFUNC void HandleConstructServerRequest(
    _in_ RTP_RX_SRV_OBJECT     		*p_this,
    _in_ RTP_RX_SRV_CONSTRUCT_INFO 	*p_construct_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConstructServerRequest");
    MS_STATUS 		ms_status = MS_STATUS_OK;

    /* nullify whole struct */
    memset(p_this, 0, sizeof(RTP_RX_SRV_OBJECT));

    /* set some members */
    p_this->ipfrontend_fd = -1;
    p_this->ipdatagramreader_fd = -1;
    p_this->timeout = (unsigned int)UINT_MAX;
    p_this->state = E_RTP_FSM_STATE_STOPPED;
    LLIST_Init(&p_this->rtp_interm_head);
    LLIST_Init(&p_this->sorted_queue_head);

    p_this->p_user_data = p_construct_info->p_user_data;
    p_this->xcon = p_construct_info->xcon;
    p_this->nfy_func = p_construct_info->nfy_func;

    /* set initial threshold */
    p_this->threshold = p_construct_info->initial_threshold;

    /* keep packet size (as int) */
    p_this->tp_size = p_construct_info->tp_size;

    /* and keep it as XI64 also (for quicker calculations later on) */
    XI64SetLong(&p_this->tp_size64, 0, p_construct_info->tp_size);

    /* keep record of required alignment */
    p_this->push_quantum = p_construct_info->push_quantum;

    /* add the new object to linked list */
    LLIST_AddBefore(&Objects, &p_this->llist);

    /* open and configure ip datagram reader device */
    ms_status = OpenAndConfigureIpDatagramReader(p_this);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


#ifdef BROADCOM_IPDG_STOP_START_BUG
    XDEBUG_WARN1_0("ipfrontend is being started here due to driver bug");
    if (MS_CDI_PROXY_IoctlWait(p_this->ipfrontend_fd, IP_FRONT_END_START, NULL)
	== -1)
    {
	XDEBUG_ERR1_1("failed to start ipfrontend",
		      MS_PORT_ErrnumToString(errno));
    }
#endif

    /* setup chunk input buffer manager */
    BUFFER_MGR_Construct(&p_this->chunk_input_buffer,
			 p_construct_info->p_buffer,
			 p_construct_info->buffer_size);

    XDEBUG_TRACE1_1("chunk input buffer size = %d",
		    p_construct_info->buffer_size);

    /* setup rtp cache buffer manager */
    BUFFER_MGR_Construct(&p_this->rtp_interm_buffer,
			 p_this->p_rtp_interm_buffer,
			 RTP_INTERM_BUF_SIZE);

    XDEBUG_TRACE1_1("rtp cache buffer size = %d",
		    RTP_INTERM_BUF_SIZE);

XDEBUG_EXIT_POINT:
    /* send notification to client */
    SendServerConstructed(p_this, ms_status);
}


/**
 *   @brief destruct buffer managers, close devices and remove from lists.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void HandleDestructServerRequest(_in_ RTP_RX_SRV_OBJECT     *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDestructServerRequest");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    /* destruct buffer manager */
    BUFFER_MGR_Destruct(&p_this->chunk_input_buffer);

    /* destruct rtp intermin buffer */
    BUFFER_MGR_Destruct(&p_this->rtp_interm_buffer);

#ifdef BROADCOM_IPDG_STOP_START_BUG
    XDEBUG_WARN1_0("ipfrontend is being stopped here due to driver bug");
    if (MS_CDI_PROXY_IoctlWait(p_this->ipfrontend_fd, IP_FRONT_END_STOP, NULL)
	== -1)
    {
	XDEBUG_ERR1_1("failed to stop ipfrontend",
		      MS_PORT_ErrnumToString(errno));
    }
#endif

    /* close ipfrontend */
    if (MS_CDI_PROXY_Close(p_this->ipfrontend_fd) == -1)
    {
	XDEBUG_ERR1_1("Failed to close ipfrontend: %s",
		      MS_PORT_ErrnumToString(errno));
    }
    /* close ipdatagramreader */
    if (MS_close(p_this->ipdatagramreader_fd) == -1)
    {
	XDEBUG_ERR1_1("Failed to close ipdatagramreader: %s",
		      MS_PORT_ErrnumToString(errno));
    }


    /* removed the object from the linked list */
    LLIST_Remove(&p_this->llist);

    /* send notification to client */
    SendServerDestructed(p_this);

    /* nullify whole struct */
    memset(p_this, 0, sizeof(RTP_RX_SRV_OBJECT));
}



/**
   @brief Change state to 'reading'. The next iteration of the 'poll'
   loop will add all these sockets to the poll.

   @param p_this    This server object
   @return
*/
PRVFUNC void HandleStartServerRequest(_in_ RTP_RX_SRV_OBJECT     *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartServerRequest");
    RTP_FSM_EVENT 	event;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* send event to fsm */
    event.tag = E_RTP_FSM_EVENT_START;
    Fsm(p_this, &event);
}



/**
 *   @brief opens a datagram reader device and configures it.
 *
 *   @param p_this    This server object
 *   @return MS_STATUS_OK, MS_STATUS_ERROR
 */
PRVFUNC MS_STATUS OpenAndConfigureIpDatagramReader(
    _in_ RTP_RX_SRV_OBJECT *p_this)

{
    XDEBUG_DEFINE_FUNC_INFO("OpenAndConfigureIpDatagramReader");
    MS_STATUS ms_status = MS_STATUS_OK;
    char ipfrontend_name[NDS_MAX_DEV_LENGTH];
    char *ipfrontend_format = "/dev/nds/ipfrontend%d";
    char ipdatagramreader_name[NDS_MAX_DEV_LENGTH];
    int ipfrontend_id;
    int res;
    IPDatagramReaderCapsEx caps_ex;
    IPDatagramReaderCapsV0 caps_v0;
    IPDatagramReaderConfiguration configuration;
    unsigned int data_read_threshold = (DATA_READ_THRESHOLD*MAX_PAYLOAD_SIZE);

    /* resolve device names */
    ms_status = DEVRESOLVER_ResolveDeviceImmediate(
	p_this->xcon,
	E_MS_DEV_TYPE_IP_FRONTEND,
	ipfrontend_name);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = DEVRESOLVER_ResolveDeviceImmediate(
	p_this->xcon,
	E_MS_DEV_TYPE_IP_DGREADER,
	ipdatagramreader_name);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_3("Resolved IP devices: xcon = %d, ipfrontend = %s,"
		    " ipdatagramreader = %s",
		    p_this->xcon, ipfrontend_name, ipdatagramreader_name);

    /* open the ipdatagram device */
    p_this->ipdatagramreader_fd  =
	MS_open(ipdatagramreader_name, O_RDWR, O_NONBLOCK);
    if (p_this->ipdatagramreader_fd < 0)
    {
	XDEBUG_ERR1_1("failed to open ipdatagram reader: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("opened ipdatagram reader, fd = %d",
		    p_this->ipdatagramreader_fd);
    /* open the ipfrontend device and keep the fd */
    p_this->ipfrontend_fd = MS_CDI_PROXY_Open(ipfrontend_name, O_RDWR);
    if (p_this->ipfrontend_fd < 0)
    {
	XDEBUG_ERR1_1("failed to open ipfrontend reader: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("opened ipfrontend, fd = %d",
		    p_this->ipfrontend_fd);

    /* extract ip frontend device id (needed for configuration) */
    sscanf(ipfrontend_name, ipfrontend_format, &ipfrontend_id);

    /* configure ipdatagram device (which also attaches it to
       ipfrontend device) */
    res = MS_ioctl(p_this->ipdatagramreader_fd,
		   IP_DATAGRAM_READER_GET_CAPS_EX_VERSIONS,
		   &caps_ex.version);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to get ipdatagram caps versions: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure that version V0 is also supported */
    MS_ASSERT(caps_ex.version & IP_DATAGRAM_READER_CAP_V0);

    /* set only version v0 */
    caps_ex.version  = IP_DATAGRAM_READER_CAP_V0;
    caps_ex.capability = &caps_v0;
    caps_ex.capabilitySize = sizeof(caps_v0);
    /* get extended capabilities for version v0 */
    res = MS_ioctl(p_this->ipdatagramreader_fd,
		   IP_DATAGRAM_READER_GET_CAPS_EX,
		   &caps_ex);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to get ipdatagram caps ex: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    /* keep the max queue size */
    XDEBUG_TRACE1_1("get caps v0 returned max queue %d", caps_v0.queueSizeMax);


    /* register to data discarded event */
    res = MS_ioctl(p_this->ipdatagramreader_fd,
		   IP_DATAGRAM_READER_SUBSCRIBE_EVENTS,
		   IP_DATAGRAM_READER_EVENT_DATA_DISCARDED);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to subscribe events to ipdatagram: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* select queue size */
    p_this->ipdatagram_queue_size = MIN((MAX_HEADERS_QUEUED*MAX_PAYLOAD_SIZE),
					caps_v0.queueSizeMax);

    /* assert that we are providing valid values */
    MS_ASSERT((p_this->ipdatagram_queue_size > data_read_threshold) &&
		  (p_this->ipdatagram_queue_size <= caps_v0.queueSizeMax));

    /* configure the ipdatagram device */
    configuration.ipFrontEndId 	    = ipfrontend_id;
#ifdef BROADCOM_IPDG_THRESHOLD_BUG
    configuration.dataReadThreshold = 100; /* BUG: this can't be set
					      to more thaen 100~200 */
#else
    configuration.dataReadThreshold = data_read_threshold;
#endif

#ifdef BROADCOM_IPDG_HEADER_SIZE_BUG
    configuration.headerSize 	    = 0; /* BUG: 20 bytes should skip the ip
					    header not 0 bytes.*/
#else
    configuration.headerSize 	    = IP_HEADER_SIZE;
#endif

    configuration.queueSize 	    = p_this->ipdatagram_queue_size;
    res = MS_ioctl(p_this->ipdatagramreader_fd,
		   IP_DATAGRAM_READER_CONFIGURE,
		   &configuration);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to configure ipdatagram: %s",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_3("configured dgram: threshold = %d, header_size = %d,"
		    " queue_size = %d",
		    configuration.dataReadThreshold,
		    configuration.headerSize,
		    configuration.queueSize);




XDEBUG_EXIT_POINT:
    return ms_status;
}



/**
 *   @brief Releases the given number of bytes, i.e. advances the buffer
 *   read pointers to make more room in buffer.
 *
 *   @param p_this    This server object
 *   @param p_release_chunk info describing chunk to release
 *   @return
 */
PRVFUNC void HandleReleaseChunkRequest(
    _in_ RTP_RX_SRV_OBJECT   		*p_this,
    _in_ RTP_RX_SRV_RELEASE_CHUNK_INFO 	*p_release_chunk)
{
    RTP_FSM_EVENT 	event;

    /* send event to buffer fsm */
    event.tag = E_RTP_FSM_EVENT_REMOVE_DATA;
    event.u.p_remove_data = p_release_chunk;
    Fsm(p_this, &event);
}


/**
 *   @brief Set's the new high threshold value. If at the time of setting
 *   the amount of data in buffer is already higher than given threshold. A
 *   chunk ready event will be fired.
 *
 *   @param p_this    This server object
 *   @param p_set_threshold info how to set threshold
 *   @return
 */
PRVFUNC void HandleSetThresholdRequest(
    _in_ RTP_RX_SRV_OBJECT          *p_this,
    _in_ RTP_RX_SRV_SET_THRESH_INFO *p_set_threshold)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetThresholdRequest");
    RTP_FSM_EVENT event;

    XDEBUG_TRACE2_2("setting threshold to %d, buffer_size = %d",
		    p_set_threshold->num_bytes,
		    BUFFER_MGR_GetSize(&p_this->chunk_input_buffer));

    /* send event to buffer fsm */
    event.tag = E_RTP_FSM_EVENT_SET_THRESHOLD;
    event.u.p_set_threshold = p_set_threshold;
    Fsm(p_this, &event);
}



/**
 *   @brief Change state to 'not reading'. The next iteration of the 'poll'
 *   loop will remove all these sockets from the poll.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void HandleStopServerRequest(_in_ RTP_RX_SRV_OBJECT     *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopServerRequest");
    RTP_FSM_EVENT event;
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    /* send event to buffer fsm */
    event.tag = E_RTP_FSM_EVENT_STOP;
    Fsm(p_this, &event);
}



/**
 *   @brief Handles the server's termination request
 *
 */
PRVFUNC void HandleTermRequest(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTermRequest");

    /* deallocate all common resources */
    XDEBUG_TRACE2_0("RTP rx server closes ThreadActivationSem\n");
    MS_PORT_DestroySemaphore(ThreadActivationSem);
    ThreadActivationSem = XNULL;

    XDEBUG_TRACE2_0("RTP rx server closes CommandPipe[0]\n");
    MS_PORT_PipeClose(CommandPipe[0]);
    CommandPipe[0] = -1;

    XDEBUG_TRACE2_0("RTP rx server closes CommandPipe[1]\n");
    MS_PORT_PipeClose(CommandPipe[1]);
    CommandPipe[1] = -1;

    XDEBUG_TRACE2_0("RTP rx server is about to free SocketMap, and PollFds");
    MEMORY_MGR_free(SocketMap);
    MEMORY_MGR_free(PollFds);
    XDEBUG_TRACE2_0("RTP rx server has completed all MEMORY_MGR_free() calls");

    INITERM_ThreadIsDown("rtp_recv_server");
}


/**
 *   @brief Sends server constructed notification.
 *
 *   @param p_this    This server object
 *   @param ms_status  did server construct succesfully?
 *   @return
 */
PRVFUNC void SendServerConstructed(_in_ RTP_RX_SRV_OBJECT *p_this,
				   _in_ MS_STATUS          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerConstructed");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_2("p_this = %p, ms_status = %s",
		    p_this, MS_StatusToString(ms_status));

    response.nfy_data.tag = E_NET_RX_SRV_CONSTRUCTED;
    response.nfy_data.u.server_constructed.ms_status = ms_status;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief Sends server destructed notification.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendServerDestructed(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerDestructed");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_DESTRUCTED;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief Sends server started notification.
 *
 *   @param p_this    This server object
 *   @param ms_status  did server start succesfully?
 *   @return
 */
PRVFUNC void SendServerStarted(_in_ RTP_RX_SRV_OBJECT *p_this,
			       _in_ MS_STATUS          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerStarted");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_2("p_this = %p, ms_status = %s",
		    p_this, MS_StatusToString(ms_status));

    response.nfy_data.tag = E_NET_RX_SRV_STARTED;
    response.nfy_data.u.server_started.ms_status = ms_status;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief Sends server stopped notification.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendServerStopped(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendServerStopped");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_STOPPED;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief Updates the read_info and read_done_info to reflect the given
 *   amounts of data added.
 *
 *   @param p_this    This server object.
 *   @param num_bytes Number of bytes read.
 *   @param push_now XTRUE if should send read needed now.
 *   @return status
 */
PRVFUNC void UpdateDataReceived(
    _in_ RTP_RX_SRV_OBJECT  	*p_this,
    _in_ int                 	 num_bytes,
    _in_ XBOOL               	 push_now)

{
    XDEBUG_DEFINE_FUNC_INFO("UpdateDataReceived");
    RTP_FSM_EVENT event;

    XDEBUG_TRACE3_3("p_this = %p, received num_bytes = %d, push_now = %s",
		    p_this, num_bytes, XBOOL_TO_STRING(push_now));

    /* send event to fsm, if ssrc is about to change or if threshold has
       just been crossed the fsm will notify client that a chunk is ready */
    event.tag = E_RTP_FSM_EVENT_DATA_ADDED;
    event.u.data_added.num_bytes = num_bytes;
    event.u.data_added.push_now = push_now;

    XDEBUG_TRACE3_2("p_this = %p push_now = %s",
		    p_this, XBOOL_TO_STRING(event.u.data_added.push_now));

    Fsm(p_this, &event);
}


/**
 *   @brief sends a read_done message to the netsrc filter. and resets the
 *   read_done_info struct. This function also trims the size of the chunk
 *   to a multiple of push_quantum_size.
 *
 *   @param p_this    This server object
 *   @return
 *   @note If we were dealing with I-frames and other discontinous chunks, we
 *   wouldn't be able to trim those chunks, instead we would have to add padding
 *   bytes to them.
 */
PRVFUNC void SendChunkReady(_in_ RTP_RX_SRV_OBJECT   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendChunkReady");
    RTP_RX_SRV_RESPONSE response;
    int trimmed_num_bytes;

    response.nfy_data.tag = E_NET_RX_SRV_CHUNK_READY;
    /* trim the amount of data in chunk down to the required quantum,
       in order to ensure that next chunk will begin aligned */
    trimmed_num_bytes = p_this->unreported_bytes -
	(p_this->unreported_bytes % p_this->push_quantum);

    /* make sure it makes sense */
    MS_ASSERT(trimmed_num_bytes > 0);

    XDEBUG_TRACE2_4("p_this = %p, total buffer size = %d, threshold = %d, "
		    "reporting chunk ready on %d bytes",
		    p_this, BUFFER_MGR_GetSize(&p_this->chunk_input_buffer),
		    p_this->threshold, trimmed_num_bytes);

    /* create chunk_ready_info struct */
    CreateChunkReadNeededInfo(p_this, trimmed_num_bytes,
			      &response.nfy_data.u.chunk_ready);

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief sends a chunk_released event to the netsrc filter, so it knows
 *   how much data has been released from the buffer.
 *
 *   @param p_this    This server object
 *   @param num_bytes Number of bytes that have been released
 *   @return
 *   @note If we were dealing with I-frames and other discontinous chunks, we
 *   wouldn't be able to trim those chunks, instead we would have to add padding
 *   bytes to them.
 */
PRVFUNC void SendChunkReleased(_in_ RTP_RX_SRV_OBJECT   *p_this,
			       _in_ int                  num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("SendChunkReleased");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE3_2("p_this = %p, num_bytes = %d", p_this, num_bytes);

    response.nfy_data.tag = E_NET_RX_SRV_CHUNK_RELEASED;
    response.nfy_data.u.chunk_released.num_bytes = num_bytes;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief creates chunk read info, based the object's read_done_info and
 *   the number of bytes given. The object's read_done_info is updated to reflect
 *   the number of bytes that will soon be reported to client.
 *
 *   @param p_this    This server object
 *   @param num_bytes  number of bytes to report in header.
 *   @param p_chunk_ready_info  will hold chunk describing the data;
 *   @return
 */
PRVFUNC void CreateChunkReadNeededInfo(
    _in_ RTP_RX_SRV_OBJECT       	*p_this,
    _in_ int                      	 num_bytes,
    _out_ NET_RX_SRV_CHUNK_READY_INFO 	*p_chunk_ready_info)
{
    XDEBUG_DEFINE_FUNC_INFO("CreateChunkReadNeededInfo");
    int reported_bytes;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_3("p_this = %p, num_bytes = %d,"
		    " unreported_bytes(before this chunk) = %d",
		    p_this, num_bytes, p_this->unreported_bytes);

    /* initialize struct */
    memset(p_chunk_ready_info, 0, sizeof(*p_chunk_ready_info));

    /* calculate number of bytes in current buffer that have already beeen
       reported to client */
    reported_bytes = (uint32_t)(BUFFER_MGR_GetSize(&p_this->chunk_input_buffer) -
				p_this->unreported_bytes);

    /* make dest content header, length = num_bytes, offset = reported_bytes */
    ms_status = CreateDestHeader(p_this, num_bytes, reported_bytes,
				 &p_chunk_ready_info->read_needed.header);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* update object's unreported_bytes */
    p_this->unreported_bytes -= num_bytes;


    XDEBUG_TRACE3_3("p_this = %p, num_bytes = %d,"
		    " unreported_bytes(after reporting this chunk) = %d",
		    p_this, num_bytes, p_this->unreported_bytes);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("can't get header for %d bytes, buffer has %d unreported "
		      "bytes",
		      num_bytes,
		      (BUFFER_MGR_GetSize(&p_this->chunk_input_buffer) - reported_bytes));
	MS_ASSERT_ZERO("not enough data in buffer to create header");
	/* tell client to cancel item due to error */
	SendError(p_this, ms_status);
    }
}


/**
 *   @brief creates dest header, using the dest_header_first_packet_num and the
 *   number of bytes read.
 *
 *   @param p_this    This server object
 *   @param num_bytes  number of bytes to put in header.
 *   @param reported_bytes number of bytes previously reported to client
 *   @param p_header  will hold dest_content_header describing the data;
 *   @return
 */
PRVFUNC MS_STATUS CreateDestHeader(_in_ RTP_RX_SRV_OBJECT    *p_this,
				   _in_ int                   num_bytes,
				   _in_ int 			 reported_bytes,
				   _out_ DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("CreateDestHeader");
    XI64 num_bytes64;
    XI64 num_packets_read64;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_4("num_bytes = %d, reported_bytes = %d, "
		    "first_packet_number = (%ld, %lu)",
		    num_bytes, reported_bytes,
		    XI64Hi(&p_this->dest_header_first_packet_num),
		    XI64Low(&p_this->dest_header_first_packet_num));

    /* only expect whole transport packets to be read from network */
    MS_ASSERT(num_bytes % p_this->push_quantum == 0);

    /* initialize */
    memset(p_header, 0, sizeof(*p_header));

    /* to get header read pointers we add the number of reported bytes to the
       current read pointer. the amount of bytes that should be read is the
       size of the header which equals number received as an argument */
    ms_status = BUFFER_MGR_GetReadPointers(
	&p_this->chunk_input_buffer,
	num_bytes,      /* size to read */
	reported_bytes,  /* offset in buffer */
	&p_header->p_src,
	&p_header->num_bytes,
	&p_header->p_src_aux,
	&p_header->num_bytes_aux);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* fill other header fields */
    p_header->first_packet_number = p_this->dest_header_first_packet_num;
    XI64SetLong(&p_header->first_packet_time_stamp,
		0, p_this->dest_header_first_packet_time_stamp);
    XI64SetLong(&p_header->last_packet_time_stamp,
		0, p_this->dest_header_last_packet_time_stamp);
    p_header->packet_bytes_data = num_bytes;
    p_header->ssrc = p_this->dest_header_ssrc;

    /* update next packet to read XI64 calculation:
       dest_header_first_packet_num =
       dest_header_first_packet_num + (num_bytes_read/tp_size)
    */
    XI64SetLong(&num_bytes64, 0, num_bytes);
    XI64Div(&num_packets_read64, &num_bytes64, &p_this->tp_size64);
    XI64Add(&p_this->dest_header_first_packet_num,
	    &p_this->dest_header_first_packet_num,
	    &num_packets_read64);

    /* re-initialize first_packet_time_stamp, so that next time
       data is copied into chunk input buffer it will be updated */
    p_this->dest_header_first_packet_time_stamp = INVALID_TIMESTAMP;

XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 *   @brief sends an overflow message to the netsrc filter.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendOverflow(_in_ RTP_RX_SRV_OBJECT   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendOverflow");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_WARN1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_OVERFLOW;
    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief sends an error message to the client.
 *
 *   @param p_this    This server object
 *   @param ms_status  The error status
 *   @return
 */
PRVFUNC void SendError(_in_ RTP_RX_SRV_OBJECT   *p_this,
		       _in_ MS_STATUS            ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SendError");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_WARN1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_ERROR;
    response.nfy_data.u.error.ms_status = ms_status;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief sends notification that the stream is locked. It is sent when
 *   the first packet is received.
 *   a given time.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendLocked(_in_ RTP_RX_SRV_OBJECT   	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendLocked");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_SRC_RUNNING;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief sends notification that a specific netsrc (socket) is now
 *   un-locked from the stream. It is sent when no packets were received during
 *   a given time.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendUnlocked(_in_ RTP_RX_SRV_OBJECT   	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendUnlocked");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_SRC_TIMEOUT;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief sends notification that a new pair of PTS and NTP have been
 *   received in the stream.
 *
 *   @param p_this    This server object
 *   @return
 */
PRVFUNC void SendPtsToNpt(_in_ RTP_RX_SRV_OBJECT   	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendPtsToNpt");
    RTP_RX_SRV_RESPONSE response;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    response.nfy_data.tag = E_NET_RX_SRV_PTS_TO_NPT;
    response.nfy_data.u.pts_to_npt.pts = p_this->last_seen_pts;
    response.nfy_data.u.pts_to_npt.npt = p_this->last_seen_npt;

    /* send notification via eventmgr */
    SendResponse(p_this, &response);
}


/**
 *   @brief Event handler called if a packet isn't recieved on a certain
 *   socket for the given timeout.
 *   timeout
 *
 *   @param p_this    This input object
 *   @return
 */
PRVFUNC void HandleFsmEventTimeout(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConnectionEventTimeout");

    XDEBUG_TRACE2_1(
	"in state = %s",
	RtpRxSrvFsmStateToString(p_this->state));

    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_READING:
	    /* change to unlocked state */
	    FsmSetState(p_this, E_RTP_FSM_STATE_UNLOCKED);
	    /* unset the 'unlocked' timeout */
	    DisableTimeout(p_this);
	    /* send event to client */
	    SendUnlocked(p_this);
	    break;

	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_STOPPED:
	case E_RTP_FSM_STATE_UNLOCKED:
	case E_RTP_FSM_STATE_OVERFLOW:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("unexpected state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
}


/**
 *   @brief FSM for monitoring the server's buffer state
 *
 *   @param p_this  This server object
 *   @param p_event Pointer to the event that occured
 *   @return
 */
PRVFUNC void Fsm(_in_ RTP_RX_SRV_OBJECT *p_this,
		 _in_ RTP_FSM_EVENT  *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE2_3(
	"p_this = %p, received event = %s, at state %s",
	p_this,
	RtpRxSrvFsmEventToString(p_event->tag),
	RtpRxSrvFsmStateToString(p_this->state));

    switch(p_event->tag)
    {
	case E_RTP_FSM_EVENT_START:
	    HandleFsmEventStart(p_this);
	    break;

	case E_RTP_FSM_EVENT_DATA_ADDED:
	    HandleFsmEventDataAdded(p_this, &p_event->u.data_added);
	    break;

	case E_RTP_FSM_EVENT_REMOVE_DATA:
	    HandleFsmEventRemoveData(p_this, p_event->u.p_remove_data);
	    break;

	case E_RTP_FSM_EVENT_SET_THRESHOLD:
	    HandleFsmEventThresholdSet(p_this, p_event->u.p_set_threshold);
	    break;

	case E_RTP_FSM_EVENT_STOP:
	    HandleFsmEventStop(p_this);
	    break;

	case E_RTP_FSM_EVENT_TIMEOUT:
	    HandleFsmEventTimeout(p_this);
	    break;

	case E_RTP_FSM_EVENT_INVALID:
	case E_RTP_FSM_EVENT_LAST:
	    XDEBUG_ERR1_1("event no. %d, was not expected", p_event->tag);
	    MS_ASSERT_ZERO("unexpected event");
    }
}


/**
 *   @brief Event handler for start event.
 *
 *   @param p_this    This object
 *   @return
 */
PRVFUNC void HandleFsmEventStart(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEventStart");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_STOPPED:
	    FsmSetState(p_this, E_RTP_FSM_STATE_READING);

	    /* start the ipfrontend device */
	    StartReading(p_this);

	    /* send notification to client */
	    SendServerStarted(p_this, MS_STATUS_OK);
	    break;

	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_UNLOCKED:
	case E_RTP_FSM_STATE_READING:
	case E_RTP_FSM_STATE_OVERFLOW:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}

/**
 * @brief start the ipfrontend device, and raise the is_reading flag so that
 * the reading loop will add the ipdatagramreader's file descriptor to the list
 * of file descriptors being polled on.
 *
 * @param p_this pointer to this object
 */
PRVFUNC MS_STATUS StartReading(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("StartReading");
    MS_STATUS ms_status = MS_STATUS_OK;

#ifdef BROADCOM_IPDG_STOP_START_BUG
    XDEBUG_WARN1_0("Due to driver bug, ipfrontend is not being started"
		   " in this function. Instead it is done in "
		   "HandleConstructServerRequest");
#else
    int res;
    /* start the ipfrontend device */
    res = MS_CDI_PROXY_IoctlWait(p_this->ipfrontend_fd, IP_FRONT_END_START, NULL);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to start ipfrontend",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
#endif
    /* raise the is_reading flag */
    p_this->is_reading = XTRUE;
    /* raise the first packet flag */
    p_this->is_first_packet = XTRUE;

    XDEBUG_TRACE1_0("started reading, is_reading = XTRUE");

    return ms_status;
}

/**
 * @brief stop the ipfrontend device, empty the intermediate buffer
 * and lower the is_reading flag so that the reading loop will not
 * add the ipdatagramreader's file descriptor to the list of file
 * descriptors being polled on.
 *
 * @param p_this pointer to this object
 */
PRVFUNC MS_STATUS StopReading(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("StopReading");

    MS_STATUS ms_status = MS_STATUS_OK;

#ifdef BROADCOM_IPDG_STOP_START_BUG
    XDEBUG_WARN1_0("Due to driver bug, ipfrontend is not being stopped. Instead"
		   " it is stopped only in HandleDestructServerRequest");
#else
    int res;
    /* stop the ipfrontend device */
    res = MS_CDI_PROXY_IoctlWait(p_this->ipfrontend_fd, IP_FRONT_END_STOP, NULL);
    if (res == -1)
    {
	XDEBUG_ERR1_1("failed to stop ipfrontend",
		      MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
#endif
    /* lower the is_reading flag */
    p_this->is_reading = XFALSE;
    /* empty intermediate buffer */
    ms_status = DiscardAllUnreportedData(p_this);

    XDEBUG_TRACE1_0("stopped reading, is_reading = XFALSE");

    return ms_status;
}



/**
 *   @brief Empty the intermediate buffer, both queues and remove unreported
 *   data that has been copied into chunk input buffer. re-initialize the
 *   dest_content header that described the unreported data.
 *
 *   @param p_this    This object
 *   @return
 */
PRVFUNC MS_STATUS DiscardAllUnreportedData(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("DiscardAllUnreportedData");
    MS_STATUS ms_status = MS_STATUS_OK;
    LLIST *p_llist_to_remove = LLIST_Next(&p_this->rtp_interm_head);
    DATAGRAM_Q_NODE *p_node_to_remove;

    /* empty the intermediate buffer */
    BUFFER_MGR_Empty(&p_this->rtp_interm_buffer);
    /* remove all nodes from the sorted list */
    LLIST_Init(&p_this->sorted_queue_head);
    /* remove all nodes from the rtp_interm queue, and free the nodes */
    while (p_llist_to_remove != &p_this->rtp_interm_head)
    {
	/* remove from rtp intermediate buffer queue */
	LLIST_Remove(p_llist_to_remove);
	/* get pointer to queue node */
	p_node_to_remove = P_OBJECT_FROM_P_LLIST(DATAGRAM_Q_NODE,
						 rtp_interm_llist,
						 p_llist_to_remove);
	/* de-allocate queue node */
	MEMORY_MGR_free(p_node_to_remove);
	/* decrease number of packets in intermediate buffer */
	--p_this->num_rtp_packets_in_interim_buffer;
	/* set iterator to next node */
	p_llist_to_remove = LLIST_Next(&p_this->rtp_interm_head);
    }
    /* sanity check */
    MS_ASSERT(p_this->num_rtp_packets_in_interim_buffer == 0);

    /* reset first packet */
    p_this->is_first_packet = XTRUE;

    /* reset dest contend header fields describing unreported bytes,
       by setting first packet time stamp to invalid value */
    p_this->dest_header_first_packet_time_stamp = INVALID_TIMESTAMP;

    /* removed all unreported data from chunk input buffer */
    /* @note this function can be used because the netsrc filter does not know
       about the unreported_bytes. If I was to share a buffer_mgr with the
       netsrc filter, there is a danger that the netsrc filter already
       read these bytes */
    ms_status = BUFFER_MGR_RecedeWritePointers(&p_this->chunk_input_buffer,
					       p_this->unreported_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("discarded %d bytes of unreported data",
		    p_this->unreported_bytes);

    /* reset number of unreported bytes */
    p_this->unreported_bytes = 0;


XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 *   @brief Event handler for data received event.
 *
 *   @param p_this    This object
 *   @param p_data_added  data describing amount of data added
 *   @return
 */
PRVFUNC void  HandleFsmEventDataAdded(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ DATA_ADDED_EVENT  *p_data_added)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEventDataAdded");

    /* update amount of unreported data in buffer */
    p_this->unreported_bytes += p_data_added->num_bytes;

    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_UNLOCKED:
	    /* notify client that data is being received */
	    SendLocked(p_this);

	    if (!HasSpaceInChunkInputBuffer(p_this))
	    {
		XDEBUG_WARN1_0("network buffer overflow!!!");
		FsmSetState(p_this, E_RTP_FSM_STATE_OVERFLOW);
		/* send chunk ready event */
		SendChunkReady(p_this);
		/* followed by overflow event */
		SendOverflow(p_this);
		/* lower the is_reading flag */
		StopReading(p_this);
	    }
	    else
	    {
		/* change to reading state */
		FsmSetState(p_this, E_RTP_FSM_STATE_READING);
		/* enable 'unlocked' timout */
		EnableTimeout(p_this);
		/* check if we have to push now, due to threshold being crossed,
		   or ssrc change up ahead */
		if (p_data_added->push_now)
		{
		    /* send chunk to client */
		    SendChunkReady(p_this);
		}
	    }
	    break;

	case E_RTP_FSM_STATE_READING:
	    if (!HasSpaceInChunkInputBuffer(p_this))
	    {
		XDEBUG_WARN1_0("network buffer overflow!!!");
		FsmSetState(p_this, E_RTP_FSM_STATE_OVERFLOW);
		/* disable the timer */
		DisableTimeout(p_this);
		/* send chunk ready event */
		SendChunkReady(p_this);
		/* followed by overflow event */
		SendOverflow(p_this);
		/* lower the is_reading flag */
		StopReading(p_this);
	    }
	    else
	    {
		/* check if we have to push now, due to threshold being crossed,
		   or ssrc change up ahead */
		if (p_data_added->push_now)
		{
		    /* send chunk to client */
		    SendChunkReady(p_this);
		}
	    }
	    break;

	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_STOPPED:
	case E_RTP_FSM_STATE_OVERFLOW:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}


/**
 *   @brief Checks if data level in buffer is above the threshold, and
 *   that there are at least 'push_quantum' bytes to send.
 *
 *   @param p_this    This object
 *   @param buffer_level  Buffer level to compare whith threshold.
 *   @return XTRUE if data level is below threshold, XFALSE otherwise
 */
PRVFUNC XBOOL IsAboveThreshold(_in_ const RTP_RX_SRV_OBJECT *p_this,
			       _in_ uint32_t             buffer_level)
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


/**
 *   @brief Event handler for data removed event.
 *
 *   @param p_this    This object
 *   @param p_remove_data pointer to remove data info
 *   @return
 */
PRVFUNC void HandleFsmEventRemoveData(
    _in_ RTP_RX_SRV_OBJECT 		*p_this,
    _in_ RTP_RX_SRV_RELEASE_CHUNK_INFO 	*p_remove_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEventRemoveData");
    MS_STATUS 	ms_status 	      = MS_STATUS_OK;
    int 	bytes_to_release      = p_remove_data->num_bytes;
    int         max_bytes_to_release;

    XDEBUG_TRACE2_3("before removing: num_bytes = %d, buffer_size = %d,"
		    " unreported_bytes = %d",
		    bytes_to_release,
		    BUFFER_MGR_GetSize(&p_this->chunk_input_buffer),
		    p_this->unreported_bytes);

    max_bytes_to_release = (uint32_t)((BUFFER_MGR_GetSize(&p_this->chunk_input_buffer) -
				       p_this->unreported_bytes));

    /* check that chunk to release isn't too big */
    if (p_remove_data->num_bytes > max_bytes_to_release)
    {
	XDEBUG_ERR1_4("can't remove %d bytes, buffer_size = %d,"
		      " unreported_bytes = %d, so only %d bytes remain "
		      "unreleased",
		      bytes_to_release,
		      BUFFER_MGR_GetSize(&p_this->chunk_input_buffer),
		      p_this->unreported_bytes,
		      max_bytes_to_release);
	MS_ASSERT_ZERO("truncating released chunk");

	/* truncate bytes to release */
	bytes_to_release = max_bytes_to_release;
    }

    /* advance buffer read pointers by amount read */
    ms_status = BUFFER_MGR_AdvanceReadPointers(
	&p_this->chunk_input_buffer,
	p_remove_data->num_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* notify client */
    SendChunkReleased(p_this, p_remove_data->num_bytes);

    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_READING:
	    if (IsAboveThreshold(
		    p_this,
		    (uint32_t)BUFFER_MGR_GetSize(&p_this->chunk_input_buffer)))
	    {
		SendChunkReady(p_this);
	    }
	    break;

	case E_RTP_FSM_STATE_OVERFLOW:
	    XDEBUG_WARN1_0("network buffer recovering from overflow");
	    FsmSetState(p_this, E_RTP_FSM_STATE_READING);
	    /* enable 'unlocked' timeout */
	    EnableTimeout(p_this);
	    /* raise the is_reading  flag */
	    StartReading(p_this);
	    break;

	case E_RTP_FSM_STATE_UNLOCKED:
	    /* ignore */
	    break;

	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_STOPPED:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to remove chunk from buffer");
	/* tell client to cancel item due to error */
	SendError(p_this, ms_status);
    }
}



/**
 *   @brief Event handler for threshold set event.
 *
 *   @param p_this    This object
 *   @param p_set_threshold pointer to set threshold info
 *   @return
 */
PRVFUNC void HandleFsmEventThresholdSet(
    _in_ RTP_RX_SRV_OBJECT *p_this,
    _in_ RTP_RX_SRV_SET_THRESH_INFO *p_set_threshold)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEventThresholdSet");
    XDEBUG_TRACE3_1("p_this = %p", p_this);


    /* make sure that threshold is larger than push quantum,
       and set threshold */
    if (p_set_threshold->num_bytes < p_this->push_quantum)
    {
	p_this->threshold  = p_this->push_quantum;
	XDEBUG_ERR1_2("Can't set threshold %u, it's too low..."
		      " setting it to the push quantum %u",
		      p_set_threshold->num_bytes, p_this->push_quantum);
    }
    else
    {
	p_this->threshold = p_set_threshold->num_bytes;
    }


    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_READING:
	    if (IsAboveThreshold(
		    p_this,
		    (uint32_t)BUFFER_MGR_GetSize(&p_this->chunk_input_buffer)))
	    {
		/* send chunk to client */
		SendChunkReady(p_this);
	    }
	    break;

	case E_RTP_FSM_STATE_STOPPED:
	case E_RTP_FSM_STATE_OVERFLOW:
	case E_RTP_FSM_STATE_UNLOCKED:
	    /* ignore */
	    break;


	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}


/**
 *   @brief Event handler for stop event.
 *
 *   @param p_this    This object
 *   @return
 */
PRVFUNC void HandleFsmEventStop(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEventStop");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    switch(p_this->state)
    {
	case E_RTP_FSM_STATE_READING:
	case E_RTP_FSM_STATE_OVERFLOW:
	case E_RTP_FSM_STATE_UNLOCKED:
	    /* change to stopped state */
	    FsmSetState(p_this, E_RTP_FSM_STATE_STOPPED);
	    /* stop ipfrontend device and lower is_reading flag */
	    StopReading(p_this);
	    /* send notification to client */
	    SendServerStopped(p_this);

	    if (p_this->state == E_RTP_FSM_STATE_READING)
	    {
		/* disable timeout also */
		DisableTimeout(p_this);
	    }
	    break;

	case E_RTP_FSM_STATE_INVALID:
	case E_RTP_FSM_STATE_STOPPED:
	case E_RTP_FSM_STATE_LAST:
	    XDEBUG_ERR1_1("event unexpected at state %s",
			  RtpRxSrvFsmStateToString(p_this->state));
	    MS_ASSERT_ZERO("unexpected event");
	    break;
    }
}


/**
 *   @brief Change the object's buffer state.
 *
 *   @param p_this    This server object
 *   @param new_state state to change to
 *   @return
 */
PRVFUNC void FsmSetState(_in_ RTP_RX_SRV_OBJECT *p_this,
			 _in_ RTP_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmSetState");
    XDEBUG_TRACE2_3(
	"p_this = %p, state change: %s --> %s",
	p_this,
	RtpRxSrvFsmStateToString(p_this->state),
	RtpRxSrvFsmStateToString(new_state));

    p_this->state = new_state;
}



/**
 *   @brief send request via pipe to background thread.
 *
 *   @param p_this  pointer to the sending object, or NULL if not associated with
 *   any specifie object.
 *   @param p_request  pointer to request
 *   @return
 */
PRVFUNC void SendRequest(_in_ RTP_RX_SRV_OBJECT *p_this,
			 _in_ RTP_RX_SRV_REQ 	*p_request)
{
    p_request->p_this = p_this;
    MS_PORT_PipeWrite(CommandPipe[1], p_request, sizeof(*p_request));
}


/**
 *   @brief Request Event Manager to call back, in order to send a
 *   response on the EventMgr thread to client.
 *
 *   @param p_this pointer to this server object
 *   @param p_response  pointer to response
 *   @return
 */
PRVFUNC void SendResponse(_in_ RTP_RX_SRV_OBJECT *p_this,
			  _in_ RTP_RX_SRV_RESPONSE *p_response)
{
    p_response->p_this 		     = p_this;
    p_response->nfy_func 	     = p_this->nfy_func;
    p_response->nfy_data.p_user_data = p_this->p_user_data;
    EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, XNULL,
			 p_response, sizeof(*p_response));
}


/**
 *   @brief Returns true if the buffer still has space for more packets.
 *   The buffer is considered full when the space left is less than the
 *   ipdatagram queue size.
 *   p_this : pointer to this receive server object.
 *   @return true true if the buffer still has space for more packets.
 */
PRVFUNC XBOOL HasSpaceInChunkInputBuffer(_in_ RTP_RX_SRV_OBJECT *p_this)
{
    if (BUFFER_MGR_GetFreeSpace(&p_this->chunk_input_buffer) >=
	p_this->ipdatagram_queue_size)
    {
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}


/**
 *   @brief Parses the UDP and  RTP headers in the given chunk of data,
 *   raises relevant events and adds an object to the rtp cache queues.
 *
 *
 *   @param p_this  Pointer to this server object.
 *   @param p_buff  pointer to buffer containing RTP headers and data.
 *   @param len  length of new chunk of data.
 *   @return MS_STATUS_OK if all is well, MS_STATUS_NETWORK_ERROR if one of the
 *   header fields, or total number of bytes does not meet expectations.
 */
PRVFUNC MS_STATUS ParseHeaders(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			       _in_ char 		*p_buff,
			       _in_ int            	 len)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseHeaders");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    UDP_HEADER 		udp_header;
    RTP_HEADER 		rtp_header;

    while (len > 0)
    {
	/* parse a single udp header */
	ParseUdpHeader(p_buff, &udp_header);

	/* parse a single rtp header (it starts after UDP header) */
	ParseRtpHeader(p_buff+UDP_HEADER_SIZE,
		       (uint16_t)(udp_header.datagram_len - UDP_HEADER_SIZE),
		       &rtp_header);

	/* make sure all the calculations make sense */
	if ((rtp_header.payload_length % p_this->tp_size) != 0)
	{
	    MS_ASSERT_ZERO("Format of RTP packet is unrecognized");
	    XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
	}

	/* check if need to send pts_to_npt notification */
	if (rtp_header.pts >
	    p_this->last_seen_pts + NPT_TO_PTS_GRANULARITY)
	{
	    /* update the server object */
	    p_this->last_seen_pts = rtp_header.pts;
	    p_this->last_seen_npt = rtp_header.timestamp;
	    /* notify client of new pts to npt mapping */
	    SendPtsToNpt(p_this);
	}

	/* create a Datagram queue node, and add it to the cache queue and
	   to the sorted queue */
	ms_status = AddDatagramToQueues(p_this, p_buff,
					&udp_header, &rtp_header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* move pointer to point to next udp datagram, and decrease length
	   of chunk left to be parsed */
	p_buff += udp_header.datagram_len;
	len -= udp_header.datagram_len;
    } /* while (len > 0) */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief Creates a queue node, fills it with information from the udp and rtp
 * headers. Enqueue it in the rtp cache queue, later to be copied to chunk input
 * buffer. If packets is obsolete it is flagged as such, if not it is also added
 * to the sorted queue, so that later the packet with lowest sequence num
 * can be accesed in O(1).
 * @note this function allocates the node via MEMORY_MGR_malloc() and adds it
 * to the llist, this node must be freed via MEMORY_MGR_free() after it has
 * been removed from the list.
 *
 * @param p_this pointer to this server object
 * @param p_buff pointert to beginning of datagram
 * @param p_udp_header pointer to udp_header
 * @param p_rtp_header pointer to rtp_header
 *
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 */
PRVFUNC MS_STATUS AddDatagramToQueues(_in_ RTP_RX_SRV_OBJECT 	*p_this,
				      _in_ char 		*p_buff,
				      _in_ UDP_HEADER 		*p_udp_header,
				      _in_ RTP_HEADER 		*p_rtp_header)
{
    XDEBUG_DEFINE_FUNC_INFO("AddDatagramToQueues");
    MS_STATUS ms_status = MS_STATUS_OK;
    DATAGRAM_Q_NODE *p_datagram_node;

    /* make sure there is enough room in queue */
    if (p_this->num_rtp_packets_in_interim_buffer == MAX_HEADERS_QUEUED)
    {
	XDEBUG_ERR1_1("can't add node, queue is full (%d headers)",
		      MAX_HEADERS_QUEUED);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* create queue node for datagram descriptor struct */
    p_datagram_node =
	(DATAGRAM_Q_NODE*)MEMORY_MGR_malloc(sizeof(DATAGRAM_Q_NODE));
    if (p_datagram_node == XNULL)
    {
	XDEBUG_ERR1_0("failed to allocate node for queue");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* update datagram_descriptor */
    memset(p_datagram_node, 0, sizeof(DATAGRAM_Q_NODE));
    p_datagram_node->p_datagram = p_buff;
    p_datagram_node->datagram_len = p_udp_header->datagram_len;
    p_datagram_node->seq_num = p_rtp_header->seq_num;
    p_datagram_node->timestamp = p_rtp_header->timestamp;
    p_datagram_node->ssrc = p_rtp_header->ssrc;
    p_datagram_node->p_payload = p_rtp_header->p_payload;
    p_datagram_node->payload_length = p_rtp_header->payload_length;
    p_datagram_node->can_discard = XFALSE;

    /* check if rtp packet is obsolete:
       if (is not first packet and the sequence number is smaller than
       last copied packet) */
    if ((p_this->is_first_packet == XFALSE) &&
	IsSeqNumLarger(p_this->last_copied_seq_num,
		       p_datagram_node->seq_num))
    {
	XDEBUG_WARN1_2("last_copied_seq_num = %d,"
		       " rtp packet with obsolete"
		       " seq_num %d, was received and will be discarded",
		       p_this->last_copied_seq_num,
		       p_datagram_node->seq_num);
	p_datagram_node->can_discard = XTRUE;
    }
    else  /* if it's not obsolete, add it to sorted queue */
    {
	/* add node to sorted queue too */
	AddToSortedQueue(p_this, p_datagram_node);
    }
    /* add node to tail of rtp cache queue */
    LLIST_AddBefore(&p_this->rtp_interm_head,
		    &p_datagram_node->rtp_interm_llist);
    /* increment length of rtp cache queue */
    ++p_this->num_rtp_packets_in_interim_buffer;

    XDEBUG_TRACE3_3("added rtp packet seq_num %d, ssrc %d to rtp cache queue"
		    " num_rtp_packets_in_interim_buffer = %d",
		    p_datagram_node->seq_num,
		    p_datagram_node->ssrc,
		    p_this->num_rtp_packets_in_interim_buffer);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/**
 * @brief Adds a new datagram node to the sorted queue. We search the queue
 * backwards in search of a node with a smaller sequence number than the new
 * node to be inserted. The new node is inserted after it. If the list was empty
 * the node is simply added after the head of the list.
 *
 * @param p_this pointer to this object.
 * @param p_new_node pointer to new node.
 */
PRVFUNC void AddToSortedQueue(_in_ RTP_RX_SRV_OBJECT 	*p_this,
			      _in_ DATAGRAM_Q_NODE 	*p_new_node)
{
    XDEBUG_DEFINE_FUNC_INFO("AddToSortedQueue");
    LLIST *p_prev_seq_num;

    /* if list is empty, we'll add after the head.
       If list isn't empty, find a smaller node that comes before it in the
       list and add after it.
       If no such node was found, this node must be the smallest so add after
       the head */
    p_prev_seq_num = LLIST_FindBackward(
	&p_this->sorted_queue_head,
	FindSmallerSeqNum,
	p_new_node);

    if (p_prev_seq_num == NULL)
    {
	p_prev_seq_num = &p_this->sorted_queue_head;
    }

    /* add the new node after the found node */
    LLIST_AddAfter(p_prev_seq_num, &p_new_node->sorted_queue_llist);
    XDEBUG_TRACE3_1("added packet with seq_num %d to sorted queue",
		    p_new_node->seq_num);
}

/**
 * @brief Comparator function used for inserting nodes into the sorted rtp
 * queue. It returns 0 for the first node found that's seq number is
 * smaller than this one.
 *
 * @param p_data pointer to datagram_q_node
 * @param p_iter iterator over list
 *
 * @return 0 if  seq counter of p_iter is smaller than the seq num of the
 * given datagram node (p_data).
 *
 */
PRVFUNC int FindSmallerSeqNum(void *p_data, LLIST *p_iter)
{
    DATAGRAM_Q_NODE *p_new_node = (DATAGRAM_Q_NODE*)p_data;
    DATAGRAM_Q_NODE *p_iterator_node = P_OBJECT_FROM_P_LLIST(
	DATAGRAM_Q_NODE,
	sorted_queue_llist,
	p_iter);

    if (IsSeqNumLarger(p_new_node->seq_num, p_iterator_node->seq_num))
    {
	return 0;
    }
    return -1;
}


/**
   @brief Parses the UDP header fields.
   See RFC768 for UDP header description.


   @param p_buff  pointer to buffer containing UDP header.
   @param p_udp_header  will hold the parsed UDP header.
   @return None
*/
PRVFUNC void ParseUdpHeader(_in_ char 		*p_buff,
			    _out_ UDP_HEADER 	*p_udp_header)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseUdpHeader");
    p_udp_header->source       = ntohs(GetInt16((uint16_t*)p_buff, 0));
    p_udp_header->dest 	       = ntohs(GetInt16((uint16_t*)p_buff, 1));
    p_udp_header->datagram_len = ntohs(GetInt16((uint16_t*)p_buff, 2));
    p_udp_header->check        = ntohs(GetInt16((uint16_t*)p_buff, 3));

    XDEBUG_TRACE3_4("source = %d, dest = %d, length = %d, checksum = %d\n",
		    p_udp_header->source, p_udp_header->dest,
		    p_udp_header->datagram_len, p_udp_header->check);
}


/**
 *   @brief Parses the interesting RTP header fields, including some
 *   BITBAND_RTP fields. See RFC3550 for RTP header description.
 *
 *
 *   @param p_buff  pointer to buffer containing RTP header.
 *   @param p_rtp_header  will hold the parsed RTP header.
 *   @return None
 */
PRVFUNC void ParseRtpHeader(_in_ char 		*p_buff,
			    _in_ uint16_t        rtp_datagram_length,
			    _out_ RTP_HEADER 	*p_rtp_header)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseRtpHeader");
    uint8_t version_byte;
    uint8_t marker_byte;
    char *p_extension;

    /* initialize header struct */
    memset(p_rtp_header, 0, sizeof (*p_rtp_header));

    /* parse all parts of header */
    version_byte 	     = GetInt8(p_buff, 0);
    p_rtp_header->version    = GetBitsInByte(version_byte, 7, 2);
    p_rtp_header->padding    = GetBitsInByte(version_byte, 5, 1);
    p_rtp_header->extension  = GetBitsInByte(version_byte, 4, 1);
    p_rtp_header->csrc_count = GetBitsInByte(version_byte, 3, 4);

    marker_byte 	  = GetInt8(p_buff, 1);
    p_rtp_header->marker  = GetBitsInByte(marker_byte, 7, 1);
    p_rtp_header->payload_type = GetBitsInByte(marker_byte, 6, 7);

    p_rtp_header->seq_num = ntohs(GetInt16((uint16_t*)p_buff, 1));
    p_rtp_header->timestamp       = ntohl(GetInt32((uint32_t*)p_buff, 1));
    p_rtp_header->ssrc 	       	  = ntohl(GetInt32((uint32_t*)p_buff, 2));

    /* calculate length of rtp_header.
       length = minimum_header_size + (csrc_count * 4) */
    p_rtp_header->header_length =
	MIN_RTP_HEADER_SIZE + (p_rtp_header->csrc_count << 2);
    /* check amount of extension bytes */
    if (p_rtp_header->extension == 1)
    {
	/* second half word of the extension holds the length in words
	   (hence it is multiplied by four) */
	p_extension = p_buff+p_rtp_header->header_length;
	p_rtp_header->extension_length =
	    ntohs(GetInt16((uint16_t*)(p_extension), 1)) << 2;
	/* The RTP extension length does not include the extension header itself,
	   so I'm adding a nother 4 bytes to the length. */
	p_rtp_header->extension_length += 4;
#ifdef BITBAND_RTP
	/* bitband put the pts inside the extension, after the header */
	p_rtp_header->pts  = ntohl(GetInt32((uint32_t*)p_extension, 1));
#endif
    }

    /* calculate (tranport packets) payload length */
    p_rtp_header->payload_length = rtp_datagram_length -
	p_rtp_header->header_length -
	p_rtp_header->extension_length -
	p_rtp_header->num_padding_bytes;

    XDEBUG_TRACE3_10("version = %d, padding = %d, extension = %d, "
		     "marker = %d, payload_type = %d, "
		     "csrc_count = %d, seq_num = %d,"
		     "timestamp = %lu, ssrc = %d, pts = %d",
		     p_rtp_header->version, p_rtp_header->padding,
		     p_rtp_header->extension, p_rtp_header->marker,
		     p_rtp_header->payload_type, p_rtp_header->csrc_count,
		     p_rtp_header->seq_num, p_rtp_header->timestamp,
		     p_rtp_header->ssrc, p_rtp_header->pts);

    /* check amount of padding octets */
    if (p_rtp_header->padding == 1)
    {
	p_rtp_header->num_padding_bytes = *(p_buff + rtp_datagram_length - 1);
    }

    /* keep pointer to beginning of payload (after header and extension) */
    p_rtp_header->p_payload = p_buff +
	p_rtp_header->header_length + p_rtp_header->extension_length;

    XDEBUG_TRACE3_4("header_length = %d, extension_length = %d,"
		    " num_padding_bytes = %d, payload_length = %d",
		    p_rtp_header->header_length,
		    p_rtp_header->extension_length,
		    p_rtp_header->num_padding_bytes,
		    p_rtp_header->payload_length);

#ifdef BITBAND_RTP
    /* some assertions to confirm our understanding of the way
       BitBand use the RTP protocol */
    MS_ASSERT(p_rtp_header->version == 2);
    MS_ASSERT(p_rtp_header->padding == 0);
    MS_ASSERT(p_rtp_header->csrc_count == 0);
    MS_ASSERT(p_rtp_header->extension == 1);
    MS_ASSERT(p_rtp_header->extension_length == 8);
#endif
}


/**
   @brief returns an 8 bit value from certain byte offset

   @param p_ptr  Base pointer
   @param from_byte  the byte offset of the requested octet
   @return The value
*/
PRVFUNC uint8_t GetInt8(_in_ char 	*p_ptr,
			_in_ int 	 from_byte)
{
    return *(p_ptr + from_byte);
}


/**
 *   @brief returns a  16 bit value from a certain 'short' offset.
 *
 *   @param p_ptr  Base pointer
 *   @param from_byte  The offset in 'shorts' (16 bit values) to the requested
 *   value
 *   @return The value
 */
PRVFUNC uint16_t GetInt16(_in_ uint16_t *p_ptr,
			  _in_ int 	 from_half)
{
    return *(p_ptr + from_half);
}


/**
 *   @brief returns a 32 bit value from a certain 'word' offset.
 *
 *   @param p_ptr  Base pointer
 *   @param from_byte  The offset in 'words' (32 bit values) to the requested
 *   value
 *   @return The value
 */
PRVFUNC uint32_t GetInt32(_in_ uint32_t *p_ptr,
			  _in_ int 	 from_word)
{
    return *(p_ptr + from_word);
}


/**
 *   @brief extract a number from teh octet buff that is 'num_bits'
 *   long and begins  at 'position' bits from the right of buff.
 *   See explanation in K&R section 2.9
 *
 *
 *   @param buff  original 32bit buffer.
 *   @param position  position from right of buff to the beginnig of requested number
 *   assumes that bit position 0 is at the right end of buff.
 *   @param num_bits  number of bits in requested number
 *   @return None
 */
PRVFUNC uint8_t GetBitsInByte(_in_ uint8_t    	buff,
			      _in_ int      	position,
			      _in_ int      	num_bits)
{
    return ((buff >> (position+1-num_bits)) & (~(~0 << num_bits)));
}


/**
 * @brief Checks if the first sequence number is larger than the second
 * one. This function takes into consideration the wraparound of a 16 bit
 * unsigned number. @note The functions assumes that the two rtp packets
 * were received relatively closely together, else wraparound erros can't be
 * avoided. Wraparound for a 10 Mbit stream should take about 1 minute, so
 * 'relatively close' would mean a few seconds apart (e.g. less than 10)
 *
 * @param first_seq_num self explanatory
 * @param second_seq_num self explanatory
 *
 * @return XTRUE if first_seq_num is larger then second_seq_num, XFALSE if not.
 */
PRVFUNC XBOOL IsSeqNumLarger(uint16_t first_seq_num,
			     uint16_t second_seq_num)
{
    XDEBUG_DEFINE_FUNC_INFO("IsSeqNumLarger");

    uint16_t max = MAX(first_seq_num, second_seq_num);
    uint16_t min = MIN(first_seq_num, second_seq_num);

    XDEBUG_TRACE3_2("first_seq_num = %d, second_seq_num = %d",
		    first_seq_num, second_seq_num);

    /* check for wraparound: if absolute difference between the two number
       is large (more that half the range = 32768) there was probably wrap
       around between them */
    if ((max - min) > 32768)
    {
	XDEBUG_TRACE3_0("wraparound occured");
	if (first_seq_num == min) /* wraparound, min is larger */
	{
	    return XTRUE;
	}
    }
    else if (first_seq_num == max)  /* no wraparound max is larger */
    {
	return XTRUE;
    }

    return XFALSE;
}

/**
 * @brief returns the next sequence number, taking into account the
 * 16 bit wraparound
 *
 * @param seq_num sequence number whose successor we seek
 *
 * @return the next expected sequence number
 *
 * @temporal synchronous, immediate
 */
PRVFUNC uint16_t NextSeqNum(_in_ uint16_t seq_num)
{
    if (seq_num == 65535)
    {
	return 0;
    }
    else
    {
	return seq_num+1;
    }
}

/**
 * @brief returns the previous sequence number, taking into account the
 * 16 bit wraparound
 *
 * @param seq_num sequence number whose predecessor we seek
 *
 * @return the previous expected sequence number
 *
 * @temporal synchronous, immediate
 */
PRVFUNC uint16_t PrevSeqNum(_in_ uint16_t seq_num)
{
    if (seq_num == 0)
    {
	return 65535;
    }
    else
    {
	return seq_num-1;
    }
}



/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)

/**
 *   @brief return string reperesentation of buffer event
 *
 *   @param state  state
 *   @return the string
 */
PRVFUNC const char *RtpRxSrvFsmEventToString(_in_ RTP_FSM_EVENT_TAG event_tag)
{
    switch(event_tag)
    {
	case E_RTP_FSM_EVENT_INVALID:
	    return "E_RTP_FSM_EVENT_INVALID";
	    break;
	case E_RTP_FSM_EVENT_START:
	    return "E_RTP_FSM_EVENT_START";
	    break;
	case E_RTP_FSM_EVENT_DATA_ADDED:
	    return "E_RTP_FSM_EVENT_DATA_ADDED";
	    break;
	case E_RTP_FSM_EVENT_REMOVE_DATA:
	    return "E_RTP_FSM_EVENT_REMOVE_DATA";
	    break;
	case E_RTP_FSM_EVENT_SET_THRESHOLD:
	    return "E_RTP_FSM_EVENT_SET_THRESHOLD";
	    break;
	case E_RTP_FSM_EVENT_STOP:
	    return "E_RTP_FSM_EVENT_STOP";
	    break;
	case E_RTP_FSM_EVENT_TIMEOUT:
	    return "E_RTP_FSM_EVENT_TIMEOUT";
	    break;
	case E_RTP_FSM_EVENT_LAST:
	    return "E_RTP_FSM_EVENT_LAST";
	    break;
    }
    return XNULL;
}

/**
 *   @brief return string reperesentation request
 *
 *   @param req_tag request tag
 *   @return the string
 */
PRVFUNC const char *RtpRxSrvReqToString(_in_ RTP_RX_SRV_REQ_TAG req_tag)
{
    switch(req_tag)
    {
	case E_RTP_RX_SRV_REQ_INVALID:
	    return "E_RTP_RX_SRV_REQ_INVALID";
	case E_RTP_RX_SRV_SET_THRESHOLD_REQ:
	    return "E_RTP_RX_SRV_SET_THRESHOLD_REQ";
	case E_RTP_RX_SRV_CONSTRUCT_REQ:
	    return "E_RTP_RX_SRV_CONSTRUCT_REQ";
	case E_RTP_RX_SRV_DESTRUCT_REQ:
	    return "E_RTP_RX_SRV_DESTRUCT_REQ";
	case E_RTP_RX_SRV_START_REQ:
	    return "E_RTP_RX_SRV_START_REQ";
	case E_RTP_RX_SRV_STOP_REQ:
	    return "E_RTP_RX_SRV_STOP_REQ";
	case E_RTP_RX_SRV_RELEASE_CHUNK_REQ:
	    return "E_RTP_RX_SRV_RELEASE_CHUNK_REQ";
	case E_RTP_RX_SRV_TERM_REQ:
	    return "E_RTP_RX_SRV_TERM_REQ";
        case E_RTP_RX_SRV_REQ_LAST:
	    return "E_RTP_RX_SRV_REQ_LAST";
    }
    return XNULL;
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/**
 *   @brief return string reperesentation of buffer state
 *
 *   @param state  state
 *   @return the string
 */
PRVFUNC const char *RtpRxSrvFsmStateToString(_in_ RTP_FSM_STATE state)
{
    switch(state)
    {
	case E_RTP_FSM_STATE_INVALID:
	    return "E_RTP_FSM_STATE_INVALID";
	    break;
	case E_RTP_FSM_STATE_STOPPED:
	    return "E_RTP_FSM_STATE_STOPPED";
	    break;
	case E_RTP_FSM_STATE_UNLOCKED:
	    return "E_RTP_FSM_STATE_UNLOCKED";
	    break;
	case E_RTP_FSM_STATE_READING:
	    return "E_RTP_FSM_STATE_READING";
	    break;
	case E_RTP_FSM_STATE_OVERFLOW:
	    return "E_RTP_FSM_STATE_OVERFLOW";
	    break;
	case E_RTP_FSM_STATE_LAST:
	    return "E_RTP_FSM_STATE_LAST";
	    break;
    }
    return XNULL;
}


/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                  */
/*****************************************************************************/


/** @} end addtogroup ipdatagram_rtp_recv_server
 */
