#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
#include <assert.h>

#include <string.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include "xporting.h"
#include "ms_types.h"
#include "xnsp_server.h"
#include "xnsp_client.h"
#include "sml_api.h"

#ifdef STBS_PROBLEMS
#include "ms_stbs_stubs.h" /* sendmsg and recvmsg */
#endif

/* definitions */
//#define CLIENT_ADDR "10.45.5.102"
#define XNSPSTATUS_2_XSTATUS(status) ((status)==XNSP_STATUS_OK ? XSTATUS_OK : XSTATUS_ERROR);
        
/* declarations */
static void *PuserDataPmt = XNULL;
static void *PuserDataContent = XNULL;
static XULONG SessionId = 0;
static XNSP_HANDLE ServerXnspHandle, ClientXnspHandle;
static SML_FN_RecvContent RecvContentFn = XNULL;
static SML_FN_RecvPMT RecvPmtFn = XNULL;
static char *Pcontent;  /* first pointer given async_read,
			   pmt data will be copied into this position */
static int ContentLength; /* length at first position */
static char *PcontentAux;  /* first pointer given async_read,
			   pmt data will be copied into this position */
static int ContentLengthAux; /* length at first position */

static union
{
    SML_CONTENT_HEADER content_header;
    SML_PMT_HEADER     pmt_header;
} SmlHeaderUnion;

PRVFUNC void XnspPacketNfy  (_in_ XNSP_HANDLE                    handle,
			     _in_ XULONG                         session_id,
			     _in_ const XNSP_DESC                *p_desc,
			     _in_ int                            payload_size,
			     _in_ void                           *user_data);

PRVFUNC void HandleContentReceived(int content_length);
PRVFUNC void HandlePmtReceived(int pmt_length);
PRVFUNC void HandleConnectionClosed(void);
PRVFUNC XSTATUS RequestPacketFromXnsp(void);

/* implementations */
PUBFUNC XSTATUS SML_InitServer()
{
    printf ("*STUB* *STUB* *STUB* SML server initialized... *STUB* *STUB* *STUB* \n");
    return XNSPSTATUS_2_XSTATUS(XNSP_server_init());
}


PUBFUNC XSTATUS SML_OpenSessionServer ( _in_ XCONNECTION xconn,
					_in_ XULONG sessionId,
					_in_ XUCHAR * nodeName,
					_in_ XULONG destResourceId )
{
    if (SessionId != 0)
    {
	assert(SessionId = sessionId);
    }
    SessionId = sessionId; /* keep for future sanity check */
    return XNSPSTATUS_2_XSTATUS(
	XNSP_server_open(sessionId, nodeName, destResourceId, &ServerXnspHandle));
}

PUBFUNC XSTATUS SML_CloseSessionServer(_in_   XCONNECTION         xconn)
{
    return XNSPSTATUS_2_XSTATUS(XNSP_server_close(ServerXnspHandle));
}

PUBFUNC XSTATUS SML_InitClient()
{
    printf("*STUB* *STUB* *STUB* *STUB* SML client initialized...*STUB* *STUB* *STUB* *STUB* \n");
    return XNSPSTATUS_2_XSTATUS(XNSP_client_init());
}

PUBFUNC XSTATUS SML_OpenSessionClient( _in_ XCONNECTION xconn,
				       _in_ XULONG sessionId,
				       _in_ XULONG destResourceId )
{
    if (SessionId != 0)
    {
	assert(SessionId = sessionId);
    }
    SessionId = sessionId;
    return XNSPSTATUS_2_XSTATUS(
	XNSP_client_open(destResourceId, XnspPacketNfy, XNULL, &ClientXnspHandle));
}

PUBFUNC XSTATUS SML_GetMaxPayloadLength(_in_  int    *p_length)
{
/*     return (XNSP_get_max_packet_size() - XNSP_get_header_size() - */
/* 	    sizeof(SML_CONTENT_HEADER)); */

    *p_length = (MTU - XNSP_get_header_size() - sizeof(SML_CONTENT_HEADER));
    return XSTATUS_OK;
}

PUBFUNC XSTATUS SML_CloseSessionClient(_in_   XCONNECTION  xconn)
{
    XSTATUS stat = XSTATUS_OK;
    
    if (RecvPmtFn != XNULL)
    {
	stat = SML_DetachPMT(xconn);
    }
    if (stat == XSTATUS_OK &&
	RecvContentFn != XNULL)  /* automatically detach content */
    {
	stat = SML_DetachContent(xconn);
    }

    return stat;
}


/* server side functions */
PUBFUNC XSTATUS SML_SendContent(_in_   XCONNECTION         xconn,
                                _in_   SML_CONTENT_HEADER  *p_sml_header,
                                _in_   int                 content_len,
                                _in_   char                *p_content,
				_in_   int                 content_aux_len,
				_in_   char                *p_content_aux)
{

    SML_CONTENT_HEADER content_header;
    XNSP_DESC  xnsp_desc;
    XNSP_IO_VEC iovecs[] = {    
	{
	    (char*)&content_header,        /* p_data */
	    sizeof(content_header)  /* length  */
	},
	{
	    p_content,              /* p_data */
	    content_len		    /* length  */
	},
	{
	    p_content_aux,          /* p_data */
	    content_aux_len	    /* length  */
	}
    };

/*     printf("SML_SendContent: sending packets [%lu, %lu]\n", p_sml_header->startPacketNum, */
/* 	   p_sml_header->endPacketNum);     */
    
    /* set xnsp descriptor fields */
    xnsp_desc.xnsp_payload_type = XNSP_PAYLOAD_TYPE_CONTENT;

    /* convert data struct to network byte order */
    content_header.startPacketNum = htonl(p_sml_header->startPacketNum);
    content_header.endPacketNum = htonl(p_sml_header->endPacketNum);
    content_header.keyFrameStart = htonl(p_sml_header->keyFrameStart);
    content_header.keyFrameEnd = htonl(p_sml_header->keyFrameEnd);
    content_header.discontinuity = htonl(p_sml_header->discontinuity);
    content_header.flush = htonl(p_sml_header->flush);
    content_header.smooth = htonl(p_sml_header->smooth);
    content_header.firstTSPacketOffset = htons(p_sml_header->firstTSPacketOffset);
    content_header.speed = htons(p_sml_header->speed);

    return XNSPSTATUS_2_XSTATUS(
	XNSP_server_send(ServerXnspHandle, &xnsp_desc, iovecs,
			 sizeof(iovecs)/sizeof(iovecs[0])));    
}


PUBFUNC XSTATUS SML_SendPMT(_in_   XCONNECTION      xconn,
                            _in_   SML_PMT_HEADER   *p_pmt_header,
                            _in_   int              pmt_length,
                            _in_   char             *p_pmt_data)
{
    SML_CONTENT_HEADER pmt_header;
    XNSP_DESC  xnsp_desc;
    XNSP_IO_VEC iovecs[] = {    
	{
	    (char*)&pmt_header,            /* p_data */
	    sizeof(pmt_header)      /* length  */
	},
	{
	    p_pmt_data,              /* p_data */
	    pmt_length		    /* length  */
	}
    };

/*     printf("SML_SendPMT: sending %d bytes from packet %lu\n", */
/* 	   pmt_length, p_pmt_header->startPacketNum); */

    /* make sure it isn't too big */
    assert(pmt_length <= MAX_PMT_SIZE);
    /* set xnsp descriptor fields */
    xnsp_desc.xnsp_payload_type = XNSP_PAYLOAD_TYPE_PMT;    

    /* convert data struct to network byte order */
    pmt_header.startPacketNum = htonl(p_pmt_header->startPacketNum);
    

    return XNSPSTATUS_2_XSTATUS(
	XNSP_server_send(ServerXnspHandle, &xnsp_desc, iovecs,
			 sizeof(iovecs)/sizeof(iovecs[0])));
}


/* client side functions */
PUBFUNC XSTATUS SML_AttachContent(_in_  XCONNECTION         xconn,
                                  _in_  void               *p_user_data,
                                  _in_  SML_FN_RecvContent  recv_content_fn)
{
    /* we only support single client */
    if (PuserDataContent)
    {	
	assert(p_user_data == PuserDataContent);
    }
    PuserDataContent = p_user_data;
    assert (RecvContentFn == XNULL);	
    RecvContentFn = recv_content_fn;
    return XSTATUS_OK;
}


PUBFUNC XSTATUS SML_DetachContent(_in_  XCONNECTION         xconn)
{
    printf ("detaching content\n");
    return XNSPSTATUS_2_XSTATUS(XNSP_client_async_close(ClientXnspHandle));
}

PUBFUNC XSTATUS SML_AttachPMT(_in_  XCONNECTION         xconn,
			      _in_  void               *p_user_data,
			      _in_  SML_FN_RecvPMT     recv_pmt_fn)
{
    /* we only support single client */
    if (PuserDataPmt)
    {	
	assert(p_user_data == PuserDataPmt);
    }
    PuserDataPmt = p_user_data;
    assert (RecvPmtFn == XNULL);	
    RecvPmtFn = recv_pmt_fn;
    return XSTATUS_OK;
}

PUBFUNC XSTATUS SML_DetachPMT(_in_  XCONNECTION         xconn)
{
    printf ("detaching pmt\n");
    assert (RecvPmtFn != XNULL);
    RecvPmtFn(XNULL, 0,0,PuserDataPmt);
    RecvPmtFn = XNULL;
    PuserDataPmt = XNULL;
    return XSTATUS_OK;
}

PUBFUNC XSTATUS SML_AsyncReadContent(_in_   XCONNECTION         xconn,
                                     _in_   int                 content_len,
                                     _in_   char                *p_content,
				     _in_   int                 content_len_aux,
                                     _in_   char                *p_content_aux)
{
    /* setup client pointers and call xnsp */
    /* for simplicity, we make sure that pmt always fit's into first position given */
    assert(content_len >= MAX_PMT_SIZE);
    Pcontent = p_content;
    ContentLength = content_len;
    PcontentAux = p_content_aux;
    ContentLengthAux = content_len_aux;

    return RequestPacketFromXnsp();
}

PRVFUNC XSTATUS RequestPacketFromXnsp()
{
    XNSP_IO_VEC iovecs[] = {    
	{
	    (char*)&SmlHeaderUnion, /* p_data */
	    sizeof(SmlHeaderUnion)  /* length  */
	},
	{
	    Pcontent,               /* p_data */
	    ContentLength	    /* length */
	},
	{
	    PcontentAux,            /* p_data */
	    ContentLengthAux	    /* length  */
	}
    };
    

/*     assert(content_len >= MAX_PMT_SIZE); */
/*     printf("requesting an async read: len %d, from %p, and len_aux %d, from_aux %p\n", */
/* 	   content_len, p_content, content_len_aux, p_content_aux); */

    return XNSPSTATUS_2_XSTATUS(
	XNSP_client_async_recv(ClientXnspHandle, iovecs, sizeof(iovecs)/sizeof(iovecs[0])));
}

PRVFUNC void XnspPacketNfy  (_in_ XNSP_HANDLE                    handle,
			     _in_ XULONG                         session_id,
			     _in_ const XNSP_DESC                *p_desc,
			     _in_ int                            payload_size,
			     _in_ void                           *user_data)
{
    assert(handle == ClientXnspHandle);
        
    if (p_desc == XNULL)  /* connection has been closed */
    {
	HandleConnectionClosed();
    }
    else
    {
/* 	printf("xnsp packet nfy, payload size = %d\n", payload_size); */

	assert(session_id == SessionId); /* sanity check */

	switch(p_desc->xnsp_payload_type)
	{
	    case XNSP_PAYLOAD_TYPE_CONTENT:
		HandleContentReceived(payload_size - sizeof(SML_CONTENT_HEADER));
		break;
		
	    case XNSP_PAYLOAD_TYPE_PMT:
		HandlePmtReceived(payload_size - sizeof(SML_PMT_HEADER));
		break;
		
	    default:
		printf("Other xnsp payload types, not supported by this stub\n");
		exit(1);
		break;
	}
    }
}

PRVFUNC void HandleConnectionClosed(void)
{
    if (RecvContentFn)
    {
	RecvContentFn(XNULL, 0, XNULL, 0, XNULL, PuserDataContent);
	RecvContentFn = XNULL;
	PuserDataContent = XNULL;
    }
}

PRVFUNC void HandleContentReceived(int content_length)
{
    SML_CONTENT_HEADER *p_sml_header = &SmlHeaderUnion.content_header;
    int first_length, second_length;

/*     printf(" handle sml content received content_length = %d\n", content_length); */

    /* convert back to host byte order */
    p_sml_header->startPacketNum = ntohl(p_sml_header->startPacketNum);
    p_sml_header->endPacketNum = ntohl(p_sml_header->endPacketNum);
    p_sml_header->keyFrameStart = ntohl(p_sml_header->keyFrameStart);
    p_sml_header->keyFrameEnd = ntohl(p_sml_header->keyFrameEnd);
    p_sml_header->discontinuity = ntohl(p_sml_header->discontinuity);
    p_sml_header->flush = ntohl(p_sml_header->flush);
    p_sml_header->smooth = ntohl(p_sml_header->smooth);
    p_sml_header->firstTSPacketOffset = ntohs(p_sml_header->firstTSPacketOffset);
    p_sml_header->speed = ntohs(p_sml_header->speed);

    
    /* divide length between both positions */
    if (content_length > ContentLength)
    {
	second_length = content_length - ContentLength;
	first_length = ContentLength;
    }
    else
    {
	first_length = content_length;
	second_length = 0;
    }

    if (RecvContentFn)
    {
	RecvContentFn(p_sml_header, first_length, Pcontent, second_length,
		      PcontentAux, PuserDataContent);
    }
}

PRVFUNC void HandlePmtReceived(int pmt_length)
{
    SML_PMT_HEADER *p_pmt_header = &SmlHeaderUnion.pmt_header;
    
    /* convert back to host byte order */
    p_pmt_header->startPacketNum = ntohl(p_pmt_header->startPacketNum);

    printf("received pmt: num bytes = %d, start packets  = %lu\n",
	   pmt_length, p_pmt_header->startPacketNum);

    /* make sure it fits in first destinations */
    assert(pmt_length <= ContentLength);
    if (RecvPmtFn)
    {
	RecvPmtFn(p_pmt_header, pmt_length, Pcontent, PuserDataPmt);
    }
    
    /* request another async read from xnsp */
    assert(RequestPacketFromXnsp() == XSTATUS_OK);
}

