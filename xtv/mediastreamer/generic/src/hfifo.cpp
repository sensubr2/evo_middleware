/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  The Pre-Write an Write functions never change the
  content of headers already in the FIFO, rather they always add a new header
  to the end of the FIFO, the read function, on the other hand, will merge
  any two headers that don't have garbage between them. This is to avoid race
  conditions that can occur if a header is being Read at the same time as it
  is written. This design allows concurrent reads and writes with out the
  need for a semaphore to lock the fifo.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
extern "C" {
#include "ms_types.h"
#include "ms_xdebug.h"
#include "destination.hpp"
#include "ms_staticlist.h"
#include "ms_utils.hpp"
}
#include "hfifo.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_hfifo_FILE_ID, "HFIFO");

#define PACKET_SIZE_INV ((unsigned int)-1)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS HFIFO::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HFIFO_Init");
    XDEBUG_TRACE3_0("");

    return MS_STATUS_OK;
}

/*===========================================================================*/
void HFIFO::CommonInit(_in_ unsigned int packet_size)
{
/*     XDEBUG_DEFINE_FUNC_INFO("HFIFO_CommonInit"); */

    /* initialize list of chunk headers */
    m_chunk_headers.bufBegin = (void*)(m_headers_buff);
    m_chunk_headers.elementSize = sizeof(DEST_HEADER_NODE);
    m_chunk_headers.numElements = HFIFO_MAX_HEADERS;
    ms_staticlist_init(&(m_chunk_headers), sizeof(m_headers_buff));
    /* set packet size */
    m_packet_size = packet_size;
}

/*===========================================================================*/
HFIFO::HFIFO()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_Construct (default)");
    XDEBUG_TRACE3_1("IN p_this = 0x%x", this);

    CommonInit(PACKET_SIZE_INV);
}

/*===========================================================================*/
HFIFO::HFIFO(_in_ unsigned int packet_size)

{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_Construct");
    XDEBUG_TRACE3_1("IN p_this = 0x%x", this);

    CommonInit(packet_size);
}

/*===========================================================================*/
HFIFO::~HFIFO()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_Destruct");
    XDEBUG_TRACE3_1("p_this = 0x%x", this);

    ms_staticlist_clear(&(m_chunk_headers));
    return;
}

/*===========================================================================*/
MS_STATUS HFIFO::InitPacketSize(_in_ unsigned int packet_size)
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_InitPacketSize");
    MS_STATUS         ms_status = MS_STATUS_OK;

    if (m_packet_size != PACKET_SIZE_INV)
    {
        MS_ASSERT_ZERO("Packet size already set");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	m_packet_size = packet_size;
	XDEBUG_TRACE2_0("About to empty the hfifo!!!!");
	Empty();
    }
    
    

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void HFIFO::TermPacketSize()
{
    /* set packet size */
    m_packet_size = PACKET_SIZE_INV;
}

/*===========================================================================*/
MS_STATUS HFIFO::AddHeader(_in_ const DEST_CONTENT_HEADER  *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_AddHeader");
    DEST_HEADER_NODE  *p_last_node;
    MS_STATUS         ms_status = MS_STATUS_OK;
    bool              is_add_to_end = false; /* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */

    XDEBUG_TRACE3_2("IN p_this = %p, header = %s", this,
		    MSUTILS::HeaderToString(p_header));
    MS_ASSERT(m_packet_size != PACKET_SIZE_INV);

    /* deal with empty packets first */
    if (DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header) == 0)
    {
        /* get last node */
        p_last_node = GetLastNode();
        /* merge empty header, only if hfifo is not empty and header contains
	   eof or bof flags */
        if (p_last_node &&
                (p_header->is_end_of_file || p_header->is_begin_of_file))
        {
            p_last_node->content_header.is_begin_of_file = p_header->is_begin_of_file;
            p_last_node->content_header.is_end_of_file = p_header->is_end_of_file;
	    p_last_node->content_header.is_virtual_boundary_reached = p_header->is_virtual_boundary_reached ; 

            XDEBUG_TRACE3_2("updated last header with edge of file,"
                    " is_begin_of_file = %s, is_end_of_file = %s",
                    XBOOL_TO_STRING(p_header->is_begin_of_file),
                    XBOOL_TO_STRING(p_header->is_end_of_file));
        }
        else
        {
            /* to add edge of file, at least one header must exist */
            XDEBUG_TRACE1_0("since hfifo is empty or header doesn't "
                    "containg edge of file, it is not added");
        }
    }
    else
    {
    
        /* check if fifo is full */
        if (ms_staticlist_isFull(&(m_chunk_headers)))    /* no more room */
        {
            MS_ASSERT_ZERO("Hfifo is full");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }

        /* get last header, so we can check if it can be merged */
        p_last_node = GetLastNode();

        /* if list is empty or can't merge it with last node, add new node to end of list */
	if (!p_last_node) 
	{
	    is_add_to_end = true;
	}
	else if (!MergeHeaders(&p_last_node->content_header, p_header, m_packet_size))
	{
	    is_add_to_end = true;
	}
	else
	{
	    /* just to suppress MISRA warning */
	}
        

        if (is_add_to_end)
        {
            XDEBUG_TRACE3_0("header was added to end of HFIFO");

            /* add header to end of fifo */
            p_last_node = (DEST_HEADER_NODE*)ms_staticlist_addLast(&(m_chunk_headers), XNULL);
            if (p_last_node != XNULL)
            {
                p_last_node->content_header = *p_header;

            }
            else
            {
                MS_ASSERT_ZERO("Can't add new header to end of HFIFO");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }
        }
    }
    XDEBUG_TRACE3_1("OUT num_headers is now = %d",
            ms_staticlist_getSize(&(m_chunk_headers)));

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS HFIFO::GenerateHeader(_in_  XULONG               nbytes,
        _in_  XULONG               from,
        _out_ DEST_CONTENT_HEADER  *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GenerateHeader");
    MS_STATUS           ms_status = MS_STATUS_OK;
    DEST_HEADER_NODE    *p_node;
    DEST_CONTENT_HEADER good_part;
    DEST_CONTENT_HEADER unused_part;

    XDEBUG_TRACE3_3("IN p_this = 0x%x, from = %d, nbytes = %d",
            this, from, nbytes);

    MS_ASSERT(m_packet_size != PACKET_SIZE_INV);
    MS_ASSERT(from < GetTotalNumOfBytes());

    /* check that fifo isn't empty */
    if (ms_staticlist_isEmpty(&(m_chunk_headers)))   /* fifo is empty */
    {
        memset(p_header, 0, sizeof(*p_header));
        MS_ASSERT_ZERO("Do you really want to get a header from an empty fifo?");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* find the beginning point (the header) from which we shall begin getting a header */
    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            from >= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node))
    {
        from -= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
    }

    if (from == 0)
    {
        good_part = p_node->content_header;
    }
    else
    {
        p_node->content_header.is_secure = p_header->is_secure;
        /* split header at the 'from' point and keep second part */
	MSUTILS::SplitHeader(&p_node->content_header, m_packet_size, from,
                &unused_part, &good_part);
    }

    /* split the resulting header at 'nbytes' and put the first part in the result */
    if (nbytes < DESTINATION_HEADER_GET_TOTAL_BYTES(good_part))
    {
        good_part.is_secure = p_header->is_secure;
	MSUTILS::SplitHeader(&good_part, m_packet_size, nbytes,
                p_header, &unused_part);
    }
    else
    {
        *p_header = good_part;
    }

    /* @hack: erez - invalidate the sublicense index, as it should not be used again */
    p_node->content_header.drm_info.sub_license_info.is_valid = XFALSE;

    XDEBUG_TRACE3_1("OUT header = %s", MSUTILS::HeaderToString(p_header));

    XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
/*In case we are not using MDI to convert time-packet , we can use this interpulation*/
/* uint32_t end_time_of_last_chunk_returned = 0 ;  */

/* MS_STATUS HFIFO_GenerateHeaderByTime(_in_  HFIFO                *p_this, */
/* 					     _in_  XULONG               time_to_push, */
/* 					     _in_  XULONG               from, */
/* 					     _out_ DEST_CONTENT_HEADER  *p_header) */

/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("HFIFO_GenerateHeaderByTime"); */
/*     MS_STATUS           ms_status = MS_STATUS_OK; */
/*     DEST_HEADER_NODE    *p_node; */
/*     XLONG               dummy_high;  */
/*     XLONG               num_packets; */
/*     XULONG              nbytes; */
/*     DEST_CONTENT_HEADER good_part; */
/*     DEST_CONTENT_HEADER unused_part; */
/*     XI64                header_total_time64;  */
/*     XI64                time_to_push64  ;  */
/*     XI64                last_packet_number64;  */
/*     XI64                num_packets64; */
/*     XI64                time_corresponding_packet64;  */

/*     XDEBUG_TRACE3_3("IN p_this = 0x%x, from = %d, time = %d", */
/* 		    p_this, from, time); */

/*     MS_ASSERT(from < HFIFO_GetTotalNumOfBytes(p_this)); */


/*     /\* check that fifo isn't empty *\/ */
/*     if (ms_staticlist_isEmpty(&(m_chunk_headers)))   /\* fifo is empty *\/ */
/*     { */
/*         memset(p_header, 0, sizeof(*p_header)); */
/*         MS_ASSERT_ZERO("Do you really want to get a header from an empty fifo?"); */
/*         XERR_RAISE(ms_status, MS_STATUS_ERROR); */
/*     } */

/*     /\* find the beginning point (the header) from which we shall begin getting a header *\/ */
/*     for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers)); */
/* 	 from >= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header); */
/* 	 p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node)) */
/*     { */
/* 	from -= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header); */
/*     } */
/*     if (from == 0) */
/*     { */
/* 	good_part = p_node->content_header; */
/*     } */
/*     else */
/*     { */
/* 	/\* split header at the 'from' point and keep second part *\/ */
/* 	MSUTILS_SplitHeader(&p_node->content_header, m_packet_size, from, */
/* 				   &unused_part, &good_part); */

/*     } */

/*     /\* retrieve the chunk duration. *\/ */
/*     XI64Sub(&header_total_time64 ,  */
/* 	    &good_part.last_packet_time_stamp, */
/* 	    &good_part.first_packet_time_stamp );  */

/*     /\* find out the last packet number to be used in the interpulation by *\/ */
/*     XI64SetLong(&time_to_push64 , 0 , time_to_push);  */

/*     /\* split header to match the time requested (time_to_push64) *\/ */
/*     if(XI64GE(&header_total_time64 , &time_to_push64)) */
/*     { */
/* 	/\* to interpulate , need to know the last packet number . retrieve it from the sum of packets number  in the */
/* 	   header with the first packet number.   *\/ */
/* 	num_packets = good_part.packet_bytes_data /m_packet_size; */

/* 	/\* move the number to XI64 (it shouldn't have high part) *\/ */
/* 	XI64SetLong(&num_packets64, 0, num_packets); */

/* 	XI64Add(&last_packet_number64 , &good_part.first_packet_number , &num_packets64);  */

/* 	/\* time_to_push64 should equal the time diff added to the start time of the header. *\/ */

/* 	XI64Add(&time_to_push64 , &good_part.first_packet_time_stamp , &time_to_push64);  */

/* 	/\* we have got the first chunk to start with , we need to interpulate the chunk  */
/* 	   according to the time we've calculated.  */
/* 	   S.M TBD : consider using sync call to MDI instead of the below interpulation*\/ */
/* 	MSUTILS_Interpolate(&good_part.first_packet_time_stamp ,  */
/* 			    &good_part.first_packet_number , */
/* 			    &good_part.last_packet_time_stamp, */
/* 			    &last_packet_number64, */
/* 			    &time_to_push64 ,  */
/* 			    &time_corresponding_packet64) ; */

/* 	/\* Split the header accroding to time_corresponding_packet64 . to do that :  */
/* 	   find the number of bytes from begining of the header till the packet number found ,  */
/* 	   convert the results into bytes and request to split (split receives bytes and not packets).  */
/* 	*\/ */
/* 	XI64Sub(&time_corresponding_packet64 , &time_corresponding_packet64 , &good_part.first_packet_number);  */

/* 	XI64GetLong( &time_corresponding_packet64 , &dummy_high , &nbytes ) ; */


/* 	nbytes *= m_packet_size;  */

/* 	XDEBUG_ASSERT(dummy_high == 0 ) ;  */

/* 	MSUTILS_SplitHeader(&good_part, m_packet_size, nbytes, */
/* 			    p_header, &unused_part); */

/*     } */
/*     else */
/*     { */
/* 	XDEBUG_TRACE1_3("C-S: remaining time in header (%ld) is less then time_to_push %ld , diff is %ld \n"  ,  */
/* 	       XI64Low(&header_total_time64), */
/* 	       XI64Low(&time_to_push64 ), */
/* 	       XI64Low(&time_to_push64 )- XI64Low(&header_total_time64) ) ; */
/* 	*p_header = good_part; */
/*     } */

/*     XDEBUG_TRACE1_1("C-S: OUT header = %s\n", MSUTILS_HeaderToString(p_header));  */
/*     /\* In I-Frame this should not be considered as an error.*\/ */
/*     if(end_time_of_last_chunk_returned != 0 ) */
/*     { */
/* 	uint32_t tempTime = XI64Low(&p_header->first_packet_time_stamp);  */
/* 	if(tempTime > (end_time_of_last_chunk_returned+1)) */
/* 	{ */
/* 	    XDEBUG_TRACE1_0("C-S: error , need to understand why ....\n");  */
/* 	    XDEBUG_TRACE1_2("C-S: RES: end time of last chunk %lu   header's first timestamp %lu \n",  */
/* 			    end_time_of_last_chunk_returned+1 , */
/* 			    tempTime); */
/* 	    XDEBUG_TRACE1_2("C-S: received values : time_to_push = %lu , from = %lu \n", */
/* 			    time_to_push , from)  ;  */
/* 	} */
/*     } */
/*     end_time_of_last_chunk_returned = XI64Low(&p_header->last_packet_time_stamp);  */
/* XDEBUG_EXIT_POINT: */
/*     return ms_status; */

/* } */

/*===========================================================================*/
MS_STATUS HFIFO::RemoveData(_in_  XULONG               nbytes,
        _in_  XULONG               from,
        _in_  XBOOL       is_secure)
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_RemoveData");
    MS_STATUS           ms_status = MS_STATUS_OK;
    DEST_HEADER_NODE    *p_node, *p_next;
    DEST_CONTENT_HEADER part_to_keep;
    XBOOL               insert_discontinuity = XFALSE;

    XDEBUG_TRACE3_3("IN p_this = 0x%x, from = %d, nbytes = %d",
            this, from, nbytes);
    MS_ASSERT(m_packet_size != PACKET_SIZE_INV);

    /* there is no point in removing 0 bytes */
    MS_ASSERT(nbytes > 0);

    /* check that fifo isn't empty */
    if (ms_staticlist_isEmpty(&(m_chunk_headers)))   /* fifo is empty */
    {
        MS_ASSERT_ZERO("Do you really want to remove data from an empty fifo?");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* check if we need to insert a discontinuity after removing this chunk */
    if (from != 0)
    {
        insert_discontinuity = XTRUE;
    }

    /* find the beginning point (the header) from which we shall begin removing data */
    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            from >= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node))
    {
        from -= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
    }

    if (from != 0) /* we need to remove last part of header */
    {
        p_node->content_header.is_secure = is_secure;
        /* split header at the 'from' point and leave first part in place */
	MSUTILS::SplitHeader(&p_node->content_header, m_packet_size, from,
                &part_to_keep, (DEST_CONTENT_HEADER*)XNULL);
        p_node->content_header = part_to_keep;
    }

    /* remove all the whole headers that fit into nbytes */
    while (p_node &&
            (nbytes >= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header)))
    {
        nbytes -= DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
        p_next = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node);
        /* remove from list */
        ms_staticlist_remove(&(m_chunk_headers), p_node);
        /* advance iterator */
        p_node = p_next;
    }

    if (p_node != 0)  /* haven't reached end of list */
    {
        if (nbytes != 0) /* need to remove first part of header */
        {
            MS_ASSERT(p_node != 0);
            p_node->content_header.is_secure = is_secure;
            /* split header at the 'nbytes' point and leave first part in place */
	    MSUTILS::SplitHeader(&p_node->content_header, m_packet_size, nbytes,
                    (DEST_CONTENT_HEADER*)XNULL, &part_to_keep);
            p_node->content_header = part_to_keep;
        }
        XDEBUG_TRACE3_1("first header after chop = %s",
			MSUTILS::HeaderToString(&p_node->content_header));

        if (insert_discontinuity == XTRUE)
        {
            /* since data was removed from middle of hfifo, insert a discontinuity flag */
            p_node->content_header.is_discontinuity = XTRUE;
        }
    }
    else
    {
        XDEBUG_TRACE3_0("removed data including last header");
    }


    XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
/* MS_STATUS HFIFO_ReadDone(_in_ HFIFO *p_this, */
/*                                  _in_ XULONG    amount) */
/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("HFIFO_ReadDone"); */
/*     MS_STATUS           ms_status = MS_STATUS_OK; */
/*     DEST_CONTENT_HEADER *p_first_header; */
/*     DEST_CONTENT_HEADER end_of_header; */
/*     DEST_CONTENT_HEADER dummy_begin_header; */
/*     DEST_HEADER_NODE    *p_first_node; */

/*     XDEBUG_TRACE3_2("IN p_this = 0x%x, amount = %d", p_this, amount); */

/*     /\* get first header *\/ */
/*     p_first_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers)); */
/*     /\* double check that fifo isn't empty *\/ */
/*     MS_ASSERT(p_first_node != XNULL); */
/*     p_first_header = &(p_first_node->content_header); */

/*     /\* double check that read wasn't too big *\/ */
/*     MS_ASSERT(amount <= DESTINATION_HEADER_GET_TOTAL_BYTES(*p_first_header)); */

/*     if (amount == DESTINATION_HEADER_GET_TOTAL_BYTES(*p_first_header))  /\* need to remove whole header *\/ */
/*     { */
/*         ms_staticlist_remove(&(m_chunk_headers), p_first_node); */
/* 	XDEBUG_TRACE3_0("removed whole header..."); */
/*     } */
/*     else */
/*     { */
/*         /\* remove begining of header, and keep end *\/ */
/*         MSUTILS_SplitHeader(p_first_header, m_packet_size, amount, */
/*                                       &dummy_begin_header, &end_of_header); */

/*         /\* replace first header with it's end *\/ */
/*         *p_first_header = end_of_header; */

/* 	XDEBUG_TRACE3_0("removed first part of header..."); */
/* 	MSUTILS_TraceHeader("part that is left", p_first_header); */
/*     } */

/* XDEBUG_EXIT_POINT: */
/*     return ms_status; */
/* } */


/*===========================================================================*/
XBOOL HFIFO::IsFull()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_IsFull");
    XBOOL   is_full;

    is_full = ms_staticlist_isFull(&(m_chunk_headers));
    XDEBUG_TRACE3_2("p_this = 0x%x, is_full=%s", this,
            XBOOL_TO_STRING(is_full));
    return is_full;
}

/*===========================================================================*/
void HFIFO::Empty()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_Empty");
    XDEBUG_TRACE3_1("p_this = 0x%x", this);
    ms_staticlist_clear(&(m_chunk_headers));
}


/*===========================================================================*/
unsigned short HFIFO::GetNumHeaders()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GetNumHeaders");
    XDEBUG_TRACE3_2("p_this = %p, num_headers = %d", this,
            ms_staticlist_getSize(&(m_chunk_headers)));
    return ms_staticlist_getSize(&(m_chunk_headers));
}

/*===========================================================================*/
XULONG HFIFO::GetTotalNumOfBytes()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GetTotalNumOfBytes");
    DEST_HEADER_NODE *p_node;
    XULONG           total = 0;
    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            p_node != XNULL;
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node))
    {
        total += DESTINATION_HEADER_GET_TOTAL_BYTES(p_node->content_header);
    }

    XDEBUG_TRACE3_2("p_this = %p, total = %lu", this, total);
    return total;
}

/*===========================================================================*/
XULONG HFIFO::GetTotalContentBytes()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GetTotalContentBytes");
    DEST_HEADER_NODE *p_node;
    XULONG           total = 0;
    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            p_node != XNULL;
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers),
                    p_node))
    {
        total += p_node->content_header.packet_bytes_data;
    }

    XDEBUG_TRACE3_2("p_this = %p, total content bytes = %lu", this, total);
    return total;
}

/*===========================================================================*/
unsigned short HFIFO::GetNumHeadersWithEndOfKeyFrame()
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GetNumHeaders");
    DEST_HEADER_NODE *p_node;
    unsigned short    total = 0;

    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            p_node != XNULL;
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers),
                    p_node))
    {
        if (p_node->content_header.is_end_of_key_frame)
        {
            total++;
        }
    }

    XDEBUG_TRACE3_2("p_this = %p, num_headers with EOKF = %d",
            this, total);
    return total;
}



/*---------------------------------------------------------------------------*/
DEST_HEADER_NODE* HFIFO::GetLastNode()
/*!<
  \Description: Gets a pointer to last header node in FIFO, this node contains
  the data which was written first.
  \Parameters:
  \- p_this : Pointer to this FIFO object
  \Returns: pointer to last node, or XNULL if list is empty
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetLastNode");
    DEST_HEADER_NODE *p_last_node;

    /* get oldest node in FIFO, this is at end of list */
    p_last_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));

    if (p_last_node) /* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
    {
	while (ms_staticlist_getNext(&(m_chunk_headers), p_last_node))
	{
	    p_last_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_last_node);
	}
    }

    if(p_last_node)
    {
        XDEBUG_TRACE3_1("last header = %s",
			MSUTILS::HeaderToString(&p_last_node->content_header));
    }
    return p_last_node;
}


/*---------------------------------------------------------------------------*/
XBOOL HFIFO::MergeHeaders(_in_out_   DEST_CONTENT_HEADER  *p_first_header,
        _in_ const DEST_CONTENT_HEADER  *p_second_header,
        _in_ unsigned int                packet_size)
/*!<
  \Description: Merges two headers if they hold contiguous data. The first header
  will hold the merged result.
  \Parameters:
  \- p_first_header : points to first header to merge, and will hold the merged
  result if the merge is done.
  \- p_second_header : points to second header to merge
  \Returns: MS_STATUS_OK if headers were merged, MS_STATUS_ERROR if headers
  can't be merged.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MergeHeaders");

    XI64 num_packets64, after_prev_packet_num;
    XULONG first_num_bytes, first_num_packets;
    XBOOL  have_merged = XFALSE;

    XDEBUG_TRACE3_0("IN attempting to merge two header...");
    XDEBUG_TRACE3_1("IN first = %s", MSUTILS::HeaderToString(p_first_header));
    XDEBUG_TRACE3_1("IN second = %s", MSUTILS::HeaderToString(p_second_header));

    /* calculate the packet number that should succeed this header */
    first_num_bytes = p_first_header->packet_bytes_data;/* initialize variables */
    first_num_packets = 0;
    if (p_first_header->offset_into_first_packet != 0)  /* partial first packet */
    {
        first_num_packets++; /* add count for first partial packet */
        first_num_bytes -= (packet_size - p_first_header->offset_into_first_packet);
    }
    first_num_packets +=
            (first_num_bytes / packet_size); /* add whole packets */

    XI64SetLong(&num_packets64, 0, first_num_packets);   /* create int64 */
    XI64Add(&after_prev_packet_num, /* after = num_packets + first_packet_num */
            &p_first_header->first_packet_number, &num_packets64);



    if (p_first_header->drm_info.sub_license_info.is_valid == XTRUE)
    {
	XDEBUG_TRACE1_0("p_first_header->drm_info.sub_license_info.is_valid == XTRUE");
    }
    if (p_second_header->drm_info.sub_license_info.is_valid == XTRUE)
    {
	XDEBUG_TRACE1_0("p_second_header->drm_info.sub_license_info.is_valid == XTRUE");
    }

    /* merge is possible if:
       1. (prev->after_last_packet_num == next->first_packet_num)
       2. there is no beginning of file boundary between them (eof may exist
          since files can grow)
       3. there is no discontinuity between them
       4. there is no key-frame boudary crossed between them
       5. there is no reverse-block boundary between them
       6. there is no garbage between them
       7. ((prev->last_packet+next->first_packet)%packet_size == 0) 
       8. The second header does NOT contain a DRM sublicense index (WP1823) 
	   9. The second header contains NO DRM IV (sync-n-go) 
	   10. The second header contains NO transcoding discontinuity (sync-n-go)  */
	
    if (XI64Equal(&p_second_header->first_packet_number,
		  &after_prev_packet_num)                      /* 1 */
	&& (p_second_header->is_begin_of_file == XFALSE)       /* 2 */
	&& (p_second_header->is_discontinuity == XFALSE)       /* 3 */
	&& (p_first_header->is_end_of_key_frame == XFALSE)     /* 4 */
	&& (p_second_header->is_begin_of_key_frame == XFALSE)  /* 4 */
	&& (p_first_header->is_end_of_reverse_block == XFALSE) /* 5 */
	&& (p_first_header->garbage_bytes_after == 0)          /* 6 */
	&& (p_second_header->garbage_bytes_before == 0)        /* 6 */
	&& (((p_first_header->packet_bytes_data +              /* 7 */
	      p_first_header->offset_into_first_packet)
	     % packet_size) == p_second_header->offset_into_first_packet)
		&& (p_second_header->drm_info.sub_license_info.is_valid == XFALSE) /* 8 */
	&& (p_second_header->drm_info.iv_info.is_valid == XFALSE)  /* 9 */
	&& (p_second_header->is_transcode_discontinuity == XFALSE)) /* 10 */
    {
        /* merge second into first */
        p_first_header->packet_bytes_data += p_second_header->packet_bytes_data;
        /* 1. add list of packets
            2. p_packet already points to begining of list. 
            So, adding no of packets from second header will suffice. */
        p_first_header->no_of_packet +=  p_second_header->no_of_packet;
        p_first_header->last_packet_time_stamp = p_second_header->last_packet_time_stamp;
        p_first_header->is_end_of_key_frame = p_second_header->is_end_of_key_frame;
        p_first_header->is_end_of_reverse_block = p_second_header->is_end_of_reverse_block;
        p_first_header->garbage_bytes_after = p_second_header->garbage_bytes_after;
        p_first_header->is_end_of_file = p_second_header->is_end_of_file;
	p_first_header->is_virtual_boundary_reached = p_second_header->is_virtual_boundary_reached ; 
	p_first_header->is_end_of_chunk = p_second_header->is_end_of_chunk;
        /* raise flag */
        have_merged = XTRUE;

        XDEBUG_TRACE1_1("OUT merged = %s", MSUTILS::HeaderToString(p_first_header));
    }
    else
    {
	/* The headers can not be merged. However, if the second-header's data follows the first-header's data (both header's direction is 'forward'),
	   and both header's EOF flag is on, so we can remove the first-header's EOF flag (it is not relevant anymore, since more data arrived) and leave only the second's EOF flag. */
	if ((p_second_header->is_end_of_file == XTRUE)
            && (p_first_header->is_end_of_file == XTRUE))
	{
	    XDEBUG_WARN1_0("removing previous header's EOF flag, since it is no longer relevant");
	    p_first_header->is_end_of_file = XFALSE;
	}	
        XDEBUG_TRACE3_0("headers couldn't be merged");
    }

    return have_merged;
}


/*===========================================================================*/
MS_STATUS HFIFO::GetHeader(_in_ int                  header_number,
        _out_ DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("HFIFO_GetHeader");
    MS_STATUS           ms_status = MS_STATUS_OK;
    DEST_HEADER_NODE    *p_node = NULL;
    XBOOL was_header_found = XFALSE;
    int i = 0;
    unsigned short list_size = 0; /* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
    XDEBUG_TRACE3_1("IN header_number = %d", header_number);

    list_size = ms_staticlist_getSize(&(m_chunk_headers));
    if ((header_number < 0) || (header_number >= list_size))
    {
        memset(p_header, 0, sizeof(*p_header));
        MS_ASSERT_ZERO("header does not exist in hfifo");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Iterating over list to find the given header */
    for (p_node = (DEST_HEADER_NODE*)ms_staticlist_getFirst(&(m_chunk_headers));
            p_node != NULL;
            p_node = (DEST_HEADER_NODE*)ms_staticlist_getNext(&(m_chunk_headers), p_node))
    {
        if(i == header_number)
        {
            was_header_found = XTRUE;
            *p_header = p_node->content_header;
            break;
        }
        ++i;
    }

    /* sanity check: should never happen, as we already checked that header number is
       in the correct range */
    if(!was_header_found)
    {
        memset(p_header, 0, sizeof(*p_header));
        MS_ASSERT_ZERO("given header not found");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE3_1("OUT header = %s", MSUTILS::HeaderToString(p_header));

    XDEBUG_EXIT_POINT:
    return ms_status;
}


