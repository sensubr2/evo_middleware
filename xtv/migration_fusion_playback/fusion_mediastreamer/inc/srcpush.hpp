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

#ifndef SRCPUSH_H
#define SRCPUSH_H

/** @addtogroup srcpush srcpush
 * @{
 */
/**
 *
 * @file   srcpush.h
 * @author Ariel Zentner
 * @date   Mon Dec 31 11:41:43 2007
 *
 * @brief  The srcpush interface include file.
 *
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/* system include files */

/* project include files */
#include "source.h"

#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "destpush.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/**
 * @brief info for the data_was_read function
 */
typedef struct _SRC_PUSH_DATA_WAS_READ_INFO
{
    XULONG       bytes_read; /*!< @brief  amount of content (in bytes) that
			       was read. */
    XBOOL        processing_done; /*!< @brief  This flag specifies whether the
				    destination stopped processing the chunk
				    or intends to continue reading data. */
}SRC_PUSH_DATA_WAS_READ_INFO;

/**
 * @brief types of Src Push queries.
 */
typedef enum _SRC_PUSH_QUERY_TAG
{
    E_SRC_PUSH_QUERY_TAG_INVALID = 0,
    E_SRC_PUSH_QUERY_TAG_BUFFER,
    E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET,
    E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS,
    E_SRC_PUSH_QUERY_TAG_LAST
}SRC_PUSH_QUERY_TAG;

/**
 * @brief data for src push queries
 */
typedef struct _SRC_PUSH_QUERY_BUFFER_DATA
{
    XULONG  buffer_size;        /* buffer size in bytes, taken into account
				   when defining threshold value */
}SRC_PUSH_QUERY_BUFFER_DATA;

typedef struct _SRC_PUSH_QUERY_NEXT_PACKET
{
    XI64   	next_packet_number64; /* the next packet which the next 
			  RN will start with */
}SRC_PUSH_QUERY_NEXT_PACKET;

typedef struct _SRC_PUSH_QUERY_READ_REQUIREMENTS
{
    XULONG alignment;
    XULONG quantum;
}SRC_PUSH_QUERY_READ_REQUIREMENTS;

/**
 * @brief the generic query
 */
typedef struct _SRC_PUSH_QUERY
{
    SRC_PUSH_QUERY_TAG  tag;
    union
    {
        SRC_PUSH_QUERY_BUFFER_DATA  buffer_data;
	SRC_PUSH_QUERY_NEXT_PACKET  read_needed_data; 
	SRC_PUSH_QUERY_READ_REQUIREMENTS read_requirements;
    }data;
}SRC_PUSH_QUERY;

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/


/**
 * @brief The Src Push object
 */
#ifdef __cplusplus

namespace MSCPP
{

class MS_SRC_PUSH
{
public:

virtual ~MS_SRC_PUSH(){};

virtual void AttachDest(_in_ ITEM         *p_item,
					_in_ MS_DEST_PUSH *p_dest) = 0;

virtual void DetachDest(_in_ ITEM        *p_item) = 0;

virtual MS_FILTER *SrcPushCast2Filter() = 0;

virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			     _in_ const SRC_CMD      *p_command) = 0;

virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query) = 0;

virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes) = 0;

virtual void DataWasRead(
    _in_ MS_DEST_PUSH                		*p_caller,
    _in_ MS_STATUS                  		 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info) = 0;

virtual void EmptyBuffersDone(
    _in_ MS_DEST_PUSH   *p_caller,
    _in_ MS_STATUS       ms_status) {};
};
};
#endif
#endif /* SRCPUSH_H */
