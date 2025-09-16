/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Manage a FIFO of packet headers that corresponds to actual packets
      in a packet FIFO.

  \Description:

  ===========================================================================
  file:    $Workfile: buffer.h $    $Revision: 1 $
  last change:    $Author: gmoshitc $    $Date: 10/13/04 5:00p $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef HFIFO_H
#define HFIFO_H

/*****************************************************************************\
  \Include files

\*****************************************************************************/

/* project include files */
#include "ms_utils.hpp"
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_staticlist.h"
#ifdef __cplusplus
}
namespace MSCPP
{
#endif

//#ifdef ENABLE_DYNAMIC
//typedef struct {double inplace_buffer[233];} HFIFO;
//#else /*ENABLE_DYNAMIC*/
//typedef struct {double inplace_buffer[167];} HFIFO;
//#endif /*ENABLE_DYNAMIC*/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Please note that defining MS_HFIFO_MAX_HEADERS would have the following memory impact :
 * The total amount of Heap memory required would be ( MS_HFIFO_MAX_HEADERS * 3(number of 
 * buffer pumps) * 304(size of the structure))
 */ 
#ifdef MS_HFIFO_MAX_HEADERS
#define  HFIFO_MAX_HEADERS  MS_HFIFO_MAX_HEADERS  
#else
#define HFIFO_MAX_HEADERS 10
#endif

/* ms_staticlist node for holding the dest headers */
typedef struct _DEST_HEADER_NODE
{
    ms_staticlist_header    list_header;
    DEST_CONTENT_HEADER  content_header;
} DEST_HEADER_NODE;

/* header fifo object, all sizes are in packets */
#ifdef __cplusplus

class HFIFO : private virtual NonCopyable
{
public:
    static MS_STATUS Init(void);
    HFIFO();
    HFIFO(_in_ unsigned int packet_size);
    ~HFIFO();
    MS_STATUS InitPacketSize(_in_ unsigned int packet_size);
    void TermPacketSize();
    MS_STATUS AddHeader(_in_ const DEST_CONTENT_HEADER  *p_header);
    MS_STATUS GenerateHeader(_in_  XULONG               nbytes,
            _in_  XULONG               from,
            _out_ DEST_CONTENT_HEADER  *p_header);
    MS_STATUS RemoveData(_in_  XULONG               nbytes,
            _in_  XULONG               from,
            _in_ XBOOL   is_secure = XFALSE);
    XBOOL IsFull();
    void Empty();
    unsigned short GetNumHeaders();
    XULONG GetTotalNumOfBytes();
    XULONG GetTotalContentBytes();
    unsigned short GetNumHeadersWithEndOfKeyFrame();
    MS_STATUS GetHeader(_in_ int                  header_number,
            _out_ DEST_CONTENT_HEADER *p_header);

private:
    static XBOOL MergeHeaders(_in_out_   DEST_CONTENT_HEADER  *p_first_header,
            _in_ const DEST_CONTENT_HEADER  *p_second_header,
            _in_ unsigned int                packet_size);

    DEST_HEADER_NODE *GetLastNode();

    DEST_HEADER_NODE    m_headers_buff[HFIFO_MAX_HEADERS+1]; /* buffer to hold
								 chunk headers */
    ms_staticlist       m_chunk_headers;	/* static list of chunk headers */
                    /* implementation of queue:
						Enqueue()-> ms_staticlist_addLast()
						Dequeue()-> ms_staticlist_getFirst() */
    unsigned int        m_packet_size;	/* size of transport packet */

    void CommonInit(_in_ unsigned int packet_size);
};
};
#endif
#endif /* HFIFO_H */
