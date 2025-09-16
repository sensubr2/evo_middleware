/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: implements the net_recv_server api
  (see net_recv_server.h) for use over SML/XNSP.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>  /* for memset */
#include <stddef.h>  /* for offsetof */

/* project include files */
#include "ms_types.h"
#include "item.h"
#include "ms_xdebug.h"
#include "sml_api.h"
#include "event_mgr.h"
#include "xporting.h"
#include "config_mgr.h"
#include "ms_port.h"  /* for gettid() */
#include "net_recv_server.h"
#include "memory_mgr.h"  /* for memory allocation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SML_RX_SRV_FILE_ID, "SML_RX_SRV");

typedef struct _SML_RX_SRV_READ_INFO
{
    int              num_bytes;
    char            *p_dest;
    int              num_bytes_aux;
    char            *p_dest_aux;
    int              max_sml_packets;
} SML_RX_SRV_READ_INFO;

typedef struct _SML_RX_SRV_READ_DONE_INFO
{
    SML_CONTENT_HEADER  sml_header;      /* header describing all the data */
    int                 num_bytes;        /* total number of bytes read */
    int                 num_sml_packets;  /* num of net packets read */
} SML_RX_SRV_READ_DONE_INFO;

typedef struct _STORED_SML_PACKET
{
    SML_CONTENT_HEADER   sml_header;
    int                  content_length;
    char                 content_buff[MS_MTU];
} STORED_SML_PACKET;

typedef struct _SML_RX_SRV_OBJECT
{
    void                      *p_user_data;
    XCONNECTION               xcon;
    int                       max_sml_payload;
    XSHORT                    speed;              /* current speed */
    XBOOL                     smooth;             /* current trick mode */
    SML_RX_SRV_READ_INFO      read_info;          /* data requested to read */
    SML_RX_SRV_READ_DONE_INFO read_done_info;     /* data which has been read */
    XBOOL                     is_packet_stored;   /* is a packet temporarily stored */
    STORED_SML_PACKET         stored_packet;      /* the stored packet */ 
    NET_RX_SRV_NFY_FUNC       nfy_func;           /* notification function to call */
    unsigned int              last_read_time;     /* time last packet was read */
} SML_RX_SRV_OBJECT;

typedef enum _SML_RX_SRV_REQ_TAG
{
    E_SML_RX_SRV_REQ_INVALID = 0,

    E_SML_RX_SRV_READ_REQ,
    E_SML_RX_SRV_CANCEL_READ_REQ,
    E_SML_RX_SRV_DETACH_CONT_REQ,
    E_SML_RX_SRV_DETACH_PMT_REQ,
    
    E_SML_RX_SRV_REQ_LAST
} SML_RX_SRV_REQ_TAG;


/* struct used to convey data to the read_thread */
typedef struct _SML_RX_SRV_REQ
{
    SML_RX_SRV_OBJECT    *p_this;
    SML_RX_SRV_REQ_TAG   tag;
    union
    {
	SML_RX_SRV_READ_INFO  read;
    } info;
} SML_RX_SRV_REQ;

/* struct used to convey data to the event_mgr_thread */
typedef struct _SML_RX_SRV_RESPONSE
{
    SML_RX_SRV_OBJECT   *p_this;
    NET_RX_SRV_NFY_DATA  nfy;
} SML_RX_SRV_RESPONSE;


#define SPEED_HAS_CHANGED(p_sml_header, p_this) \
((p_sml_header)->speed != (p_this)->speed || (p_sml_header)->smooth != (p_this)->smooth)

#define CAN_READ_ANOTHER_SML_PACKET(p_this) \
(((p_this)->read_done_info.num_sml_packets < (p_this)->read_info.max_sml_packets) && \
((p_this)->read_info.num_bytes + (p_this)->read_info.num_bytes_aux >= (p_this)->max_sml_payload))

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* handle used for communicating with thread */
static uint32_t ThreadMsgQhandle = MS_PORT_ILLEGAL_THREAD_HANDLE;

/* semaphore used to signal when the thread is up and running */
static void *ThreadActivationSem = XNULL;

/* time allowed between two consecutive reads */
static XLONG MaxAllowedTimeBetweenSmlReads = 0;

/*****************************************************************************\
  \static function prototypes
\*****************************************************************************/

/* notification function called when data has been received by SML */
PRVFUNC int SmlNfyRecvContent(_in_ SML_CONTENT_HEADER  *p_sml_header,
			      _in_ int               content_len,
			      _in_ char              *p_content,
			      _in_ int               content_len_aux,
			      _in_ char              *p_content_aux,
			      _in_ void              *user_data);

/* notification function called when pmt has been received by SML */
PRVFUNC int SmlNfyRecvPmt(_in_ SML_PMT_HEADER  *p_pmt_header, 
			  _in_ int            pmt_len,
			  _in_ char          *p_pmt,
			  _in_ void          *user_data);

/* thread used for accumalating multiple reads from SML */
PRVFUNC void *SmlRecvServerThread(void *arg);

/* callback function used to change context to the event manager */
PRVFUNC void EventMgrCallback(EVENTMGR_NFY_DATA nfy_data);

PRVFUNC void AddToReadDoneInfo(_in_ SML_RX_SRV_OBJECT   *p_this,
			       _in_ SML_CONTENT_HEADER  *p_sml_header,
			       _in_ int                 num_bytes);

PRVFUNC void RemoveFromReadInfo(_in_ SML_RX_SRV_OBJECT  *p_this,
				_in_ int                content_len);

PRVFUNC void UpdateDataReceived(_in_ SML_RX_SRV_OBJECT       *p_this,
					_in_ SML_CONTENT_HEADER      *p_sml_header,
					_in_ int                     num_bytes);

PRVFUNC void TempStorePacket(_in_ SML_RX_SRV_OBJECT   *p_this,
			     _in_ SML_CONTENT_HEADER  *p_sml_header,
			     _in_ int                 total_nbytes,
			     _in_ int                 content_len,
			     _in_ char                *p_content,
			     _in_ int                 content_aux_len,
			     _in_ char                *p_content_aux);

PRVFUNC void RetrieveStoredPacket(_in_ SML_RX_SRV_OBJECT *p_this);

PRVFUNC void SendEmptyBuffers(_in_ SML_RX_SRV_OBJECT   *p_this);

PRVFUNC void SendSpeedChange(_in_ SML_RX_SRV_OBJECT   *p_this,
			     _in_ XSHORT           speed,
			     _in_ XBOOL            smooth);

PRVFUNC void SendReadDone(_in_ SML_RX_SRV_OBJECT   *p_this);

PRVFUNC void SendContentDetached(_in_ SML_RX_SRV_OBJECT   *p_this);

PRVFUNC void SendErrorMessage(_in_ SML_RX_SRV_OBJECT   *p_this,
			      _in_ MS_STATUS            error_status);

PRVFUNC MS_STATUS RequestPacketFromSml(SML_RX_SRV_OBJECT *p_this);

PRVFUNC void ConvertSmlHeaderToDestHeader(
    _in_ SML_CONTENT_HEADER    *p_sml_header,
    _in_ int                   content_bytes,
    _out_ DEST_CONTENT_HEADER *p_dest_header);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_InitMemory(void)
{   
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_InitMemory");
    MS_STATUS    ms_status = MS_STATUS_OK;
    XLONG max_sml_servers=0;
    /*
      NOTE: currently, all these actions could have been done in NET_RX_SRV_Init
      without any need for double init (InitMemory and Init). 
      But for compatability reasons, done in 2 phases: 
      memory declaration in InitMemory, all the rest in Init
    */

    /* load MaxClientPlayBacks */
    /* TODO: in the future, we need to add also the number of all
       client xconnections, not only playback */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxClientPlaybacks",
					     &max_sml_servers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(max_sml_servers >= 0);

    /* Declare memory needed for the sml receive server objects */
    ms_status = MEMORY_MGR_DeclareNeededMemory(sizeof(SML_RX_SRV_OBJECT),
					  max_sml_servers);
    if(ms_status != MS_STATUS_OK)
    {
       MS_ASSERT_ZERO("Memory declaration failed for SML receive server");
       XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

XDEBUG_EXIT_POINT:
    return ms_status;    
}

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_Init(void)
{

    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    int porting_stat;
            
    /* Create this semaphore locked so we can block the thread until it's
       handle is valid */
    MS_PORT_CreateSemaphore(&ThreadActivationSem, 0);

    /* Create the MDI SERVER Thread */
    MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_SML_RX_WT),
			 SmlRecvServerThread,
			 E_MS_PORT_THREAD_TYPE_SML_RX_WT,
			 &ThreadMsgQhandle);

    /* releasing this semaphore will allow the thread to start running */
    MS_PORT_ReleaseSemaphore(ThreadActivationSem);
   
    /* MaxAllowedTimeBetweenSmlReads */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
	"MaxAllowedTimeBetweenSmlReads", 
	&MaxAllowedTimeBetweenSmlReads);
    MS_XERR_AB(ms_status == MS_STATUS_OK); 

    XDEBUG_TRACE3_0("init complete\n");
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Term");    
    XDEBUG_TRACE3_0("term complete\n");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC NET_RX_SRV_OBJECT *NET_RX_SRV_New(void)
{   
    return (NET_RX_SRV_OBJECT*) MEMORY_MGR_malloc(sizeof(SML_RX_SRV_OBJECT));
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Free(_in_ NET_RX_SRV_OBJECT     *p_net_srv)
{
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
    SML_RX_SRV_OBJECT *p_this = (SML_RX_SRV_OBJECT *)p_net_srv;

    XDEBUG_TRACE3_4("IN p_this= %p, xcon = %ld, p_user_data = %p, nfy_func = %p\n",
		    p_this, xcon, p_user_data, nfy_func);

    /* nullify whole struct */
    memset(p_this, 0, sizeof(SML_RX_SRV_OBJECT));
    
    /* set some members */
    p_this->p_user_data = p_user_data;
    p_this->xcon = xcon;
    p_this->nfy_func = nfy_func;

    if (SML_GetMaxPayloadLength(&p_this->max_sml_payload) != XSTATUS_OK)
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    /* attach the content notify function */
    if (SML_AttachContent(p_this->xcon, p_this,
			  SmlNfyRecvContent) != XSTATUS_OK)
    {
	MS_ASSERT_ZERO("attaching sml content nfy func failed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* attach the pmt notify function */
    if (SML_AttachPMT(p_this->xcon, p_this,
		      SmlNfyRecvPmt) != XSTATUS_OK)
    {
	MS_ASSERT_ZERO("attaching sml pmt nfy func failed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }    

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void NET_RX_SRV_Destruct(NET_RX_SRV_OBJECT *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_Destruct");

    XDEBUG_TRACE3_1("IN p_this= %#x\n", p_this);

    return;
}

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_ReadContent (_in_ NET_RX_SRV_OBJECT   *p_net_srv,
					  _in_ int                  num_bytes,
					  _in_ char                *p_dest,
					  _in_ int                  num_bytes_aux,
					  _in_ char                *p_dest_aux,
					  _in_ int                  max_sml_packets)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_ReadContent");
    MS_STATUS      ms_status = MS_STATUS_OK;
    SML_RX_SRV_REQ req;
    unsigned int current_time = MS_PORT_GetTimeInMilli();
    SML_RX_SRV_OBJECT *p_this = (SML_RX_SRV_OBJECT *)p_net_srv;

    
    if (p_this->last_read_time != 0)
    {   
	XDEBUG_TRACE3_2("p_this = %p, time_diff_between_reads = %d",
			p_this, current_time - p_this->last_read_time);
	if (current_time - p_this->last_read_time >
	    MaxAllowedTimeBetweenSmlReads)
	{
	    XDEBUG_WARN1_2("time between sml reads was %d milli, "
			   "which is larger than %d milli, "
			   "allowed by MaxAllowedTimeBetweenSmlReads",
			   current_time - p_this->last_read_time,
			   MaxAllowedTimeBetweenSmlReads);
	}
    }
    
    
    XDEBUG_TRACE3_7("p_this = %p, p_dest = %p, num_bytes = %d, p_dest_aux = %p "
		    "num_bytes_aux = %d, max_sml_packets = %d, time = %d",
		    p_this, p_dest, num_bytes, p_dest_aux, num_bytes_aux,
		    max_sml_packets, MS_PORT_GetTimeInMilli());      
    		    
    req.p_this = p_this;
    req.tag = E_SML_RX_SRV_READ_REQ;
    req.info.read.num_bytes = num_bytes;
    req.info.read.p_dest = p_dest;
    req.info.read.num_bytes_aux = num_bytes_aux;
    req.info.read.p_dest_aux = p_dest_aux;
    req.info.read.max_sml_packets = max_sml_packets;

    /* send message to SML thread to begin reading */
    MS_PORT_SendMessage(ThreadMsgQhandle, &req, sizeof(req));
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_CancelRead (_in_ NET_RX_SRV_OBJECT   *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_CancelRead");

    /* TODO: implement this function. At the moment it does nothing */
    XDEBUG_WARN1_0("this function not impelmented, "
		   "waiting for regular ReadDone...");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_AddNetSrcs(
    _in_ NET_RX_SRV_OBJECT      *p_this,
    _in_ const MS_NET_SRC 	*p_srcs,
    _in_ int 			 num_srcs)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_UpdateNetSrcs");
    MS_ASSERT_ZERO("This function not implemented for SML");
    return MS_STATUS_NOT_IMPLEMENTED;
}


/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_DetachContent(_in_ NET_RX_SRV_OBJECT   *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_DetachContent");
    MS_STATUS      ms_status = MS_STATUS_OK;
    SML_RX_SRV_REQ req;
    SML_RX_SRV_OBJECT *p_this = (SML_RX_SRV_OBJECT *)p_net_srv;

    
    XDEBUG_TRACE3_1("p_this = %p", p_this);
    
    req.p_this = p_this;
    req.tag = E_SML_RX_SRV_DETACH_CONT_REQ;

    /* send message to SML thread to begin reading */
    MS_PORT_SendMessage(ThreadMsgQhandle, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS NET_RX_SRV_DetachPmt(_in_ NET_RX_SRV_OBJECT   *p_net_srv)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_RX_SRV_DetachPmt");
    MS_STATUS      ms_status = MS_STATUS_OK;
    SML_RX_SRV_REQ req;
    SML_RX_SRV_OBJECT *p_this = (SML_RX_SRV_OBJECT *)p_net_srv;

    
    XDEBUG_TRACE3_1("p_this = %p", p_this);
    
    req.p_this = p_this;
    req.tag = E_SML_RX_SRV_DETACH_PMT_REQ;

    /* send message to SML thread to begin reading */
    MS_PORT_SendMessage(ThreadMsgQhandle, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    return ms_status;
}
			    
/*---------------------------------------------------------------------------*/
PRVFUNC void EventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the event_mgr callback, and passes sml
  data onto the netsrc filter
  \Parameters: 
  \- nfy_data  :  data specific for each request
  \Returns: 
  \*---------------------------------------------------------------------------*/
 {
     XDEBUG_DEFINE_FUNC_INFO("EventMgrCallback");
     SML_RX_SRV_OBJECT      *p_this;
     SML_RX_SRV_RESPONSE    *p_response;
     
     /* sanity checks */
     MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
     MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
		   sizeof(SML_RX_SRV_RESPONSE));
     
     p_response = (SML_RX_SRV_RESPONSE *)nfy_data.data.nfy_requested_data.p_arg;
     p_this = p_response->p_this;
     
     /* make sure that a function is registered */
     MS_ASSERT(p_this->nfy_func != XNULL);
     
     p_this->nfy_func(&p_response->nfy);
 }

/*---------------------------------------------------------------------------*/
PRVFUNC int SmlNfyRecvContent(_in_ SML_CONTENT_HEADER  *p_sml_header,
			      _in_ int               content_len,
			      _in_ char              *p_content,
			      _in_ int               content_aux_len,
			      _in_ char              *p_content_aux,
			      _in_ void              *p_user_data)
/*!<
  \Description: Notify function called by SML whenever an content has been read.
  Is called as a reply to SML_AsyncReadContent().

  If header is NULL (connection has been disconnected), send EOF and exit.

  If packet contains a flush command, store aside, send the flush command
  (if it also contains a speed command it is ignored,and will be dealt with
  when packet is retrieved from temp storage).

  If is discontinuous with previously stored data, store it aside call
     read_done on previously read data, and send speed command if needed.
     
  If have room for more data and have not reached max_sml_packets, request more
     data from SML, else notify call read_done, and send speed command if needed.
  
  \Parameters: 
  \- p_sml_header: pointer to struct describing the content
  \- content_len: length of the content in bytes
  \- p_content: pointer to the address at which the content resides
  \- content_aux_len: length of the additional content in bytes
  \- p_content_aux: pointer to the address at which the additional content resides
  \- p_user_data: pointer to user data given when attaching this function,
  via SML_AttachContent().
  \Returns: ???  
  NOTE: I'm relying on the fact that the callback isn't re-entrant, on a
           per-xconnection basis.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SmlNfyRecvContent");
    SML_RX_SRV_OBJECT     *p_this = (SML_RX_SRV_OBJECT*)p_user_data;
    int                   num_bytes;
    MS_STATUS             ms_status;

    MS_ASSERT(p_this != XNULL);

    /* check if received a NULL pointer == server cancelled */
    if (p_sml_header == XNULL)
    {
	XDEBUG_TRACE2_1("IN content has been detached, p_this = %p", p_this);
	SendContentDetached(p_this);
    }
    else /* header is not NULL */
    {
	/* calculate number of bytes of content (w/o header) received */
	num_bytes = content_len + content_aux_len;
	
	/* sanity checks */
	MS_ASSERT((p_content == p_this->read_info.p_dest) &&      /* check pointers */
		      (p_content_aux == p_this->read_info.p_dest_aux));
	
	MS_ASSERT((content_len <= p_this->read_info.num_bytes) &&  /* check lengths */
		      (content_aux_len <= p_this->read_info.num_bytes_aux));
	
	XDEBUG_TRACE3_9("IN p_this = %p, packets = (%d, %d), key_frame_end = %s,"
			" discontinuity = %s, I-frame mode = %s, speed = %d%s flush = %s",
			p_this, p_sml_header->startPacketNum,
			p_sml_header->endPacketNum,
			XBOOL_TO_STRING(p_sml_header->keyFrameEnd),
			XBOOL_TO_STRING(p_sml_header->discontinuity),
			XBOOL_TO_STRING(!p_sml_header->smooth),
			p_sml_header->speed,		    
			(p_sml_header->smooth?",":"fps,"),
			XBOOL_TO_STRING(p_sml_header->flush));

	XDEBUG_TRACE3_5("IN p_this = %p, p_content = %p, conten_len = %d"
			" p_content_aux = %p, conten_aux_len = %d",
			p_this, p_content, content_len,
			p_content_aux, content_aux_len);       
        
	/* TBD: how will packet numbering work without using XI64 in client? */
	if (p_sml_header->flush)
	{
	    /* NOTE: I'm assuming that flush means "discard all data in buffers",
	       instead of meaning "push all remaining data through the device"
	       that's what these two next lines are for */	
	
	    /* temporarily copy aside the data (and/or commands) */
	    TempStorePacket(p_this, p_sml_header, num_bytes, content_len,
			    p_content, content_aux_len, p_content_aux);
	    /* send command to flush buffers */
	    SendEmptyBuffers(p_this);
	    /* NOTE: speed command is ignored at this stage, it will be called
	       when the packet is retrieved from temporary storage */
	}
	/* check for content discontinuous with previous content */
	else if (p_sml_header->discontinuity &&
		 (p_this->read_done_info.num_sml_packets > 0))
	{
	    /* temporarily copy aside the data */
	    TempStorePacket(p_this, p_sml_header, num_bytes, content_len,
			    p_content, content_aux_len, p_content_aux);
	    /* send read done for previous (discontinuous) data */
	    SendReadDone(p_this);

	    /* send speed change immediately if needed */
	    if (SPEED_HAS_CHANGED(p_sml_header, p_this))
	    {
		SendSpeedChange(p_this,
				p_sml_header->speed, p_sml_header->smooth);
	    }
	}
	else /* data can be added directly to client buffer */
	{
	    /* record the bytes added */
	    UpdateDataReceived(p_this, p_sml_header, num_bytes);

	    /* request more data, if have enough room */
	    if (CAN_READ_ANOTHER_SML_PACKET(p_this))
	    {	
		/* request another read from SML */
		if ((ms_status = RequestPacketFromSml(p_this)) != MS_STATUS_OK)
		{
		    SendErrorMessage(p_this, ms_status);
		    MS_ASSERT_ZERO("RequestPacketFromSml failed");
		}
	    }
	    else
	    {
		/* have reached max capacity, send read done */
		SendReadDone(p_this);
	    }
	
	    /* send speed change immediately if needed */
	    if (SPEED_HAS_CHANGED(p_sml_header, p_this))
	    {
		SendSpeedChange(p_this,
				p_sml_header->speed, p_sml_header->smooth);
	    }	
	}
    }    
    return 0;
}
	

/*---------------------------------------------------------------------------*/
PRVFUNC int SmlNfyRecvPmt(_in_ SML_PMT_HEADER  *p_pmt_header, 
			  _in_ int            pmt_len,
			  _in_ char          *p_pmt,
			  _in_ void          *p_user_data)
/*!<
  \Description: Notify function called by SML whenever a pmt has been received.
  \Parameters: 
  \- p_pmt_header: pointer to struct describing the pmt
  \- pmt_len: length of the pmt in bytes
  \- p_pmt: pointer to the address at which the pmt resides
  \- p_user_data: pointer to user data given when attaching this function,
  via SML_AttachPMT().
  \Returns: ???  
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SmlNfyRecvPmt");
    SML_RX_SRV_OBJECT     *p_this = (SML_RX_SRV_OBJECT*)p_user_data;
    SML_RX_SRV_RESPONSE response;

    XDEBUG_TRACE3_0("about to send a pmt");
    
    MS_ASSERT(p_this != XNULL);

    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;

    /* check if received a NULL pointer == server cancelled */
    if (p_pmt_header == XNULL)
    {
	XDEBUG_TRACE2_1("IN pmt has been detached, p_this = %p", p_this);
	response.nfy.tag = E_NET_RX_SRV_PMT_DETACHED;
    }
    else
    {	    
	response.nfy.tag = E_NET_RX_SRV_PMT;
	response.nfy.info.pmt.start_packet_num = p_pmt_header->startPacketNum;
	response.nfy.info.pmt.pmt_len = pmt_len;
	response.nfy.info.pmt.p_pmt = p_pmt;
    }
    
    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL,
			     &response, sizeof(response))
	== MS_STATUS_OK);
    
    return 0;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void *SmlRecvServerThread(void *arg)
/*!<
  \Description: Thread which is in charge of accumalating multiple SML packets
  into one cunk of data, according to the pre-defined threashold.
  If a packet has been previously stored, check if it consists of a flush or 
  change speed command:
         a. If it has a flush, send the flush command and exit.
         b. If it has a speed change, send the command and retrieve the stored
            packet.
  If there is room for more packets request a read from SML, else send a 
  read_done command to the client.
      
  \Parameters: 
  \- arg : is not used
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SmlRecvServerThread");
    XBOOL               running = XTRUE;
    SML_RX_SRV_REQ      req;
    SML_RX_SRV_OBJECT  *p_this;
    MS_STATUS           ms_status;

    /* block the thread until it's handle is valid */
    MS_PORT_RequestSemaphore(ThreadActivationSem);

    XDEBUG_TRACE1_2("SML receive server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    while (running)
    {
	MS_PORT_GetMessage(ThreadMsgQhandle, &req, sizeof(req));

	p_this = req.p_this;
	
	XDEBUG_TRACE3_1("received message for p_this = %p", p_this);

	switch(req.tag)
	{
	    case E_SML_RX_SRV_READ_REQ:		       	
		XDEBUG_TRACE3_4(
		    "New read request: req.p_dest = %p, req.num_bytes = %d, "
		    "req.p_dest = %p, req.num_bytes_aux = %d",
		    req.info.read.p_dest, req.info.read.num_bytes,
		    req.info.read.p_dest_aux, req.info.read.num_bytes_aux);
				
		/* keep the read info */		
		p_this->read_info = req.info.read;
	
		/* initialize the read_done info */
		memset(&p_this->read_done_info, 0,
		       sizeof(p_this->read_done_info));   		
		/* check that enough room was given */
		MS_ASSERT(CAN_READ_ANOTHER_SML_PACKET(p_this));
		
		/* check if have a packet stored temporarily from last call */
	 	if (p_this->is_packet_stored)
		{		    
		    /* copy the stored packet into destination buffer, also adds to
		       ReadDoneInfo and removesd from ReadInfo */
		    RetrieveStoredPacket(p_this);

		    /* send speed change if needed */
		    if (SPEED_HAS_CHANGED(&p_this->read_done_info.sml_header,
					  p_this))
		    {
			SendSpeedChange(
			    p_this,
			    p_this->read_done_info.sml_header.speed,
			    p_this->read_done_info.sml_header.smooth);
		    }
		}
		 
		/* check if have room for reading more data */
		if ( !CAN_READ_ANOTHER_SML_PACKET(p_this))
		{
		    XDEBUG_TRACE3_0("no room for more data");		    
		    /* call read_done for the one packet */
		    SendReadDone(p_this);
		}		    					
		else
		{
		    /* request async data from the network */
		    if ((ms_status = RequestPacketFromSml(p_this)) != MS_STATUS_OK)
		    {
			SendErrorMessage(p_this, ms_status);
			MS_ASSERT_ZERO("RequestPacketFromSml failed");
		    }
		}
		break;
		
	    case E_SML_RX_SRV_CANCEL_READ_REQ:
		MS_ASSERT_ZERO("cancel read not supported");

		XDEBUG_TRACE3_0("Cancel reading");

		/* set max number of packets to number already read */
		p_this->read_info.max_sml_packets =
		    p_this->read_done_info.num_sml_packets;
		break;

	    case E_SML_RX_SRV_DETACH_CONT_REQ:
		if (SML_DetachContent(p_this->xcon) != XSTATUS_OK)
		{
		    SendErrorMessage(p_this, MS_STATUS_ERROR);
		    MS_ASSERT_ZERO("detach sml content nfy, failed");
		}
		break;

	    case E_SML_RX_SRV_DETACH_PMT_REQ:
		if (SML_DetachPMT(p_this->xcon) != XSTATUS_OK)
		{
		    SendErrorMessage(p_this, MS_STATUS_ERROR);
		    MS_ASSERT_ZERO("detach sml pmt nfy, failed");
		}
		break;

	    default:
		MS_ASSERT_ZERO("unrecongnized mesage to thread");
	}
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void AddToReadDoneInfo(_in_ SML_RX_SRV_OBJECT       *p_this,
			       _in_ SML_CONTENT_HEADER      *p_sml_header,
			       _in_ int                     num_bytes)
/*!<
  \Description: Updates the read_done_info to reflect the given amounts of
  data added.
  \Parameters: 
  \- p_this  :  This server object
  \- p_sml_header: pointer to struct containing data about the newly received
  content.
  \- num_bytes: Number of bytes read.
  \Returns: 

  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{    
    XDEBUG_DEFINE_FUNC_INFO("AddToReadDoneInfo");

    XDEBUG_TRACE3_2("IN adding packets [%d, %d]",
		    p_sml_header->startPacketNum,
		    p_sml_header->endPacketNum);

    if (p_this->read_done_info.num_sml_packets == 0) /* first packet kept */
    {
	p_this->read_done_info.sml_header = *p_sml_header;
    }
    else /* need to append to existing packets */
    {
	/* assert that reads can be merged */
	MS_ASSERT (!p_sml_header->discontinuity &&
		       !p_sml_header->flush);
	/* since they are contigous, can merge them */
	p_this->read_done_info.sml_header.endPacketNum =
	    p_sml_header->endPacketNum;	
	p_this->read_done_info.sml_header.keyFrameEnd = 
	    p_sml_header->keyFrameEnd;
    }
    
    /* increment packet counter */
    if (num_bytes > 0)
    {
	p_this->read_done_info.num_sml_packets++;
    }

    /* add number of bytes read */
    p_this->read_done_info.num_bytes += num_bytes;

    XDEBUG_TRACE3_4(
	"OUT p_this->read_done_info.sml_header.startPacketNum = %d, "
	"p_this->read_done_info.sml_header.endPacketNum = %d, "
	"p_this->read_done_info.num_sml_packets = %d"
	"p_this->read_done_info.num_bytes = %d",
	p_this->read_done_info.sml_header.startPacketNum,
	p_this->read_done_info.sml_header.endPacketNum,
	p_this->read_done_info.num_sml_packets,
	p_this->read_done_info.num_bytes);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void RemoveFromReadInfo(_in_ SML_RX_SRV_OBJECT  *p_this,
				_in_ int                content_len)
/*!<
  \Description: Updates the read_info to reflect the amounts of data already
  received.
  \Parameters: 
  \- p_this  :  This server object
  \- content_len: num bytes received
  \Returns: 
  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveFromReadInfo");

    XDEBUG_TRACE3_1("IN content_len = %d", content_len);

    MS_ASSERT(content_len <=
		  (p_this->read_info.num_bytes +
		   p_this->read_info.num_bytes_aux));

    XDEBUG_TRACE3_4("IN p_this->read_info.p_dest = %p, "
		    "p_this->read_info.num_bytes = %d, "
		    "p_this->read_info.p_dest_aux = %p, "
		    "p_this->read_info.num_bytes_aux = %d",
		    p_this->read_info.p_dest, p_this->read_info.num_bytes,
		    p_this->read_info.p_dest_aux, p_this->read_info.num_bytes_aux);
    
    if (content_len < p_this->read_info.num_bytes)
    {	
	/* used only the first position */
	p_this->read_info.num_bytes -= content_len;
	p_this->read_info.p_dest += content_len;
    }
    else
    {
	/* finished using the first position and started writing in the second
	   position, since it is not normal to request only aux data, will move the aux
	   pointer to the 'first' pointer */	
	p_this->read_info.p_dest = p_this->read_info.p_dest_aux +
	    (content_len - p_this->read_info.num_bytes);

	p_this->read_info.num_bytes = p_this->read_info.num_bytes_aux -
	    (content_len - p_this->read_info.num_bytes);

	p_this->read_info.num_bytes_aux = 0;
    }

    XDEBUG_TRACE3_4("OUT p_this->read_info.p_dest = %p, "
		    "p_this->read_info.num_bytes = %d, "
		    "p_this->read_info.p_dest_aux = %p, "
		    "p_this->read_info.num_bytes_aux = %d",
		    p_this->read_info.p_dest,
		    p_this->read_info.num_bytes,
		    p_this->read_info.p_dest_aux,
		    p_this->read_info.num_bytes_aux);

}

/*---------------------------------------------------------------------------*/
PRVFUNC void UpdateDataReceived(_in_ SML_RX_SRV_OBJECT       *p_this,
					_in_ SML_CONTENT_HEADER      *p_sml_header,
					_in_ int                     num_bytes)
/*!<
  \Description: Updates the read_info and read_done_info to reflect the given
  amounts of data added.
  \Parameters: 
  \- p_this  :  This server object
  \- p_sml_header: pointer to struct containing data about the newly received
  content.
  \- num_bytes: Number of bytes read.
  \Returns: 

  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    AddToReadDoneInfo(p_this, p_sml_header, num_bytes);
    RemoveFromReadInfo(p_this, num_bytes);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void TempStorePacket(_in_ SML_RX_SRV_OBJECT   *p_this,
			     _in_ SML_CONTENT_HEADER  *p_sml_header,
			     _in_ int                 total_nbytes,
			     _in_ int                 src_len,
			     _in_ char                *p_src,
			     _in_ int                 src_aux_len,
			     _in_ char                *p_src_aux)
/*!<
  \Description: Stores the given packet in temporary storage inside the server object,
  to be read next time round.
  \Parameters: 
  \- p_this: pointer to this server object
  \- p_sml_header: pointer to struct describing the content
  \- total_nbytes: total number of bytes to copy
  \- src_len: amount of space at src
  \- p_src: pointer to the address at which the content resides
  \- src_aux_len: amount of additional space
  \- p_src_aux: pointer to the address at which the additional content may reside

  \Returns:  
  NOTE: This function runs on the sml_callback context, I'm relying on the fact
  that the callback isn't re-entrant on a per-xconnection basis.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TempStorePacket");

    XDEBUG_TRACE3_0("");

    p_this->stored_packet.sml_header = *p_sml_header;
    /* lower any raised 'flush' flag, since flush has already been dealt with */
    p_this->stored_packet.sml_header.flush = XFALSE;
    p_this->stored_packet.content_length = total_nbytes;

    /* before copying, make sure we have enough room! */
    MS_ASSERT(p_this->stored_packet.content_length <= 
		  sizeof(p_this->stored_packet.content_buff));

    if (p_this->stored_packet.content_length <= src_len)
    { /* all content is at first position */	
	memcpy(p_this->stored_packet.content_buff, p_src,
	       p_this->stored_packet.content_length);
    }
    else
    { /* content is split between locations */
	memcpy(p_this->stored_packet.content_buff, p_src, src_len);
	memcpy(p_this->stored_packet.content_buff + src_len, p_src_aux,
	       p_this->stored_packet.content_length - src_len);
    }
    /* raise a flag that a packet is temporarily stored */
    p_this->is_packet_stored = XTRUE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void RetrieveStoredPacket(_in_ SML_RX_SRV_OBJECT *p_this)
/*!<
  \Description: copy the stored packet back into the destination buffer.
  \Parameters: 
  \- p_this  :  This server object
  \- p_sml_header : pointer to SML header
  \Returns: XTRUE if speed_change was sent, XFALSE otherwise
  \Note: This function runs on the context of the sml_recv_server thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RetrieveStoredPacket");

    XDEBUG_TRACE3_1("p_this = %p", p_this);

    /* sanity check */
    MS_ASSERT(p_this->stored_packet.content_length <=
		  p_this->read_info.num_bytes +
		  p_this->read_info.num_bytes_aux);

    
    if (p_this->stored_packet.content_length > 0) /* if have someting to copy */
    {
	if (p_this->stored_packet.content_length <=
	    p_this->read_info.num_bytes)
	{	    
	    /* don't need dest_aux */
	    memcpy(p_this->read_info.p_dest,
		   p_this->stored_packet.content_buff,
		   p_this->stored_packet.content_length);
	}
	else
	{
	    /* need to use dest_aux also */
	    memcpy(p_this->read_info.p_dest,
		   p_this->stored_packet.content_buff,
		   p_this->read_info.num_bytes);
	    memcpy(p_this->read_info.p_dest_aux,
		   p_this->stored_packet.content_buff +
		   p_this->read_info.num_bytes,
		   p_this->stored_packet.content_length -
		   p_this->read_info.num_bytes);
	}
    }
    
    /* record the bytes added */
    UpdateDataReceived(p_this, &p_this->stored_packet.sml_header,
		       p_this->stored_packet.content_length);
    
    /* lower a flag that a packet is temporarily stored */
    p_this->is_packet_stored = XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendEmptyBuffers(_in_ SML_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: send an empty_buffers message to the netsrc filter
  \Parameters: 
  \- p_this  :  This server object
  \Returns:
  \Note: This function runs on the context of the sml_callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendEmptyBuffers");
    SML_RX_SRV_RESPONSE response;
    
    XDEBUG_TRACE2_1("p_this = %p, sending a flush command...", p_this);
    
    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;
    response.nfy.tag = E_NET_RX_SRV_EMPTY_BUFFERS;
    
    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL, &response,
			     sizeof(response))
	== MS_STATUS_OK);
    
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendSpeedChange(_in_ SML_RX_SRV_OBJECT   *p_this,
			     _in_ XSHORT           speed,
			     _in_ XBOOL            smooth)
/*!<
  \Description: send a speed_change message to the netsrc filter, and keeps the
  new speed.
  \Parameters: 
  \- p_this  :  This server object
  \- speed : the new speed
  \- smooth : the new trick-mode
  \Returns: XTRUE if speed_change was sent, XFALSE otherwise
  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendSpeedChange");
    SML_RX_SRV_RESPONSE response;

    XDEBUG_TRACE2_2("IN speed is %d, mode is %s", speed,
		    (smooth?"smooth":"I-frames"));
    
    /* keep the new speeds */
    p_this->speed = speed;
    p_this->smooth = smooth;
    
    /* and send message */
    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;
    response.nfy.tag = E_NET_RX_SRV_SPEED_CHANGED;
    
    if (smooth == XTRUE)
    {
	response.nfy.info.speed_change.is_key_frame = XFALSE;
	response.nfy.info.speed_change.new_speed = speed;
    }
    else
    {
	response.nfy.info.speed_change.is_key_frame = XTRUE;
	response.nfy.info.speed_change.key_frame_per_sec = speed;
    }
    
    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL,
			     &response, sizeof(response))
	== MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendReadDone(_in_ SML_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: sends a read_done message to the netsrc filter.
  \Parameters: 
  \- p_this  :  This server object
  \Returns: 
  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadDone");
    SML_RX_SRV_RESPONSE response;

    MS_ASSERT(p_this->read_done_info.num_sml_packets > 0);

    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;
    response.nfy.tag = E_NET_RX_SRV_READ_DONE;
    response.nfy.info.read_done.num_bytes =
	p_this->read_done_info.num_bytes;
    response.nfy.info.read_done.num_net_packets =
	p_this->read_done_info.num_sml_packets;
    ConvertSmlHeaderToDestHeader(&p_this->read_done_info.sml_header,
				 p_this->read_done_info.num_bytes,
				 &response.nfy.info.read_done.dest_header);

    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL,
			     &response, sizeof(response))
	== MS_STATUS_OK);
    
    /* update last read time */
    p_this->last_read_time = MS_PORT_GetTimeInMilli();
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SendContentDetached(_in_ SML_RX_SRV_OBJECT   *p_this)
/*!<
  \Description: sends a read_cancelled message to the netsrc filter.
  \Parameters: 
  \- p_this  :  This server object
  \Returns: 
  \Note: This function runs on the context of the sml_callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendContentDetached");
    SML_RX_SRV_RESPONSE response;

    XDEBUG_TRACE3_1("p_this = %p", p_this);

    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;
    response.nfy.tag = E_NET_RX_SRV_CONTENT_DETACHED;
    
    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL,
			     &response, sizeof(response))
	== MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendErrorMessage(_in_ SML_RX_SRV_OBJECT   *p_this,
			      _in_ MS_STATUS            error_status)
/*!<
  \Description: sends a read_cancelled message to the netsrc filter.
  \Parameters: 
  \- p_this  :  This server object
  \Returns: 
  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendErrorMessage");
    SML_RX_SRV_RESPONSE response;

    XDEBUG_TRACE3_1("p_this = %p", p_this);

    response.p_this = p_this;
    response.nfy.p_user_data = p_this->p_user_data;
    response.nfy.tag = E_NET_RX_SRV_FATAL_ERROR;
    response.nfy.ms_status = error_status;
    
    /* send notification via eventmgr */
    XDEBUG_CHECK_ABORT(
	EVENTMGR_CallNfyFunc(EventMgrCallback, XNULL,
			     &response, sizeof(response))
	== MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS RequestPacketFromSml(SML_RX_SRV_OBJECT *p_this)
/*!<
  \Description: Request another packet from SML via, SML_AsyncRead.
  \Parameters: 
  \- p_this  :  This server object
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \Note: This function runs either on the context of the sml_callback,
  or on the context of the sml_recv_server thread.Since the sml_recv_server
  thread calls it only when requesting a read and the sml_callback calls it
  only when the read has done, there should be no collisions (there should
  not be two concurrent ongoing read requests, this is handles by the netsrc fsm).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestPacketFromSml");
    
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    if (SML_AsyncReadContent(p_this->xcon,
			     p_this->read_info.num_bytes,
			     p_this->read_info.p_dest,
			     p_this->read_info.num_bytes_aux,
			     p_this->read_info.p_dest_aux)
	== XSTATUS_ERROR)
    {
	return MS_STATUS_ERROR;
    }
    return MS_STATUS_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void ConvertSmlHeaderToDestHeader(
    _in_ SML_CONTENT_HEADER    *p_sml_header,
    _in_ int                   content_bytes,
    _out_ DEST_CONTENT_HEADER  *p_dest_header)
/*!<
  \Description: Converts the SML content header, received from SML_RSX_SRV to
  the DEST_CONTENT_HEADER format before sending downstream.
  \Parameters: 
  \- p_sml_header : pointer to the sml header.
  \- packet_size : Number of bytes of content
  \- p_dest_header : pointer to destination header, which was set.
  \Returns: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertSmlHeaderToDestHeader");

    XDEBUG_TRACE3_4("IN p_sml_header->startPacketNum = %d, "
		    "p_sml_header->endPacketNum = %d"
		    "num content_bytes  = %d"
		    "keyFrameEnd = %s",
		    p_sml_header->startPacketNum,
		    p_sml_header->endPacketNum, content_bytes,
		    XBOOL_TO_STRING(p_sml_header->keyFrameEnd));

    /* nullify the dest header */
    memset(p_dest_header, 0, sizeof(*p_dest_header));

    /* TODO: until offset is supported, assert that doesn't exist */
    MS_ASSERT(p_sml_header->firstTSPacketOffset == 0);

    /* fill in only the interesting fields, the rest remain empty */
    XI64SetLong(&p_dest_header->first_packet_number, 0,
		p_sml_header->startPacketNum);
    p_dest_header->packet_bytes_data = content_bytes;
    p_dest_header->is_end_of_key_frame = p_sml_header->keyFrameEnd;
    p_dest_header->is_discontinuity = p_sml_header->discontinuity;
    p_dest_header->is_begin_of_file = XFALSE;
    p_dest_header->is_end_of_file = XFALSE;  
 
    XDEBUG_TRACE3_1("OUT %s", MSUTILS::HeaderToString(p_dest_header));

    XDEBUG_TRACE3_3("OUT p_dest_header->first_packet_number = %d,"
		    "p_dest_header->packet_bytes_data = %d"
		    "is_end_of_key_frame = %s",
		    XI64Low(&p_dest_header->first_packet_number),
		    p_dest_header->packet_bytes_data,
		    XBOOL_TO_STRING(p_dest_header->is_end_of_key_frame));
}
