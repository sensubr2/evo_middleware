/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The source pull include file

  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef SRCPULL_H
#define SRCPULL_H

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
#include "destpull.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum READ_OPERATION_
{
    E_READ_OPERATION_UNDEF = 0,
    E_READ_OPERATION_COPY,            /* transfer the content to the destination */
    E_READ_OPERATION_DISCARD,        /* discard the content (mark content as if it was used) */
    E_READ_OPERATION_LAST
} READ_OPERATION;

typedef struct _SRC_PULL_READ_INFO
{
    XULONG            num_bytes; /* the number of bytes wanted altogether (at both positions) */
    char              *p_dest; /* The location to begin copying to.  */
    XULONG            max_bytes; /* max space available at first position */
    char              *p_dest_aux; /* The location for auxiliary copying (used for buffer wrap around) */
    XULONG            max_bytes_aux; /* max space available at auxiliary position */
} SRC_PULL_READ_INFO;


typedef enum _SRC_PULL_QUERY_TAG
{
    E_SRC_PULL_QUERY_TAG_INVALID = 0,

    E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE,
    E_SRC_PULL_QUERY_TAG_ALIGNMENT,

    E_SRC_PULL_QUERY_TAG_LAST
} SRC_PULL_QUERY_TAG;

typedef struct _SRC_PULL_QUERY_QUANTUM_DATA
{
    XULONG   num_bytes;     /* _out_ source read block size
			       e.g. XTVFS sector size */
}SRC_PULL_QUERY_QUANTUM_DATA;

typedef struct _SRC_PULL_QUERY_ALIGNMENT_DATA
{
    XULONG   alignment_size;  /* _out_ source memory alignment requirement
			       e.g. ISA DMA alignment requirement */
}SRC_PULL_QUERY_ALIGNMENT_DATA;

typedef struct _SRC_PULL_QUERY
{
    SRC_PULL_QUERY_TAG  tag;
    union
    {
        SRC_PULL_QUERY_QUANTUM_DATA     quantum_data;
	SRC_PULL_QUERY_ALIGNMENT_DATA   alignment_data;
    }data;
}SRC_PULL_QUERY;

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
/* The object definition */
#ifdef __cplusplus
namespace MSCPP
{

class MS_SRC_PULL
{
public:

virtual ~MS_SRC_PULL(){};

virtual void AttachDest(_in_ ITEM         *p_item,
					_in_ MS_DEST_PULL *p_dest) = 0;

virtual void DetachDest(_in_ ITEM        *p_item) = 0;

virtual MS_FILTER *SrcPullCast2Filter() = 0;

virtual void Command(_in_ MS_DEST_PULL   *p_caller,
				     _in_ const SRC_CMD        *p_command) = 0;

virtual void QueryProp(
    _in_     MS_DEST_PULL       *p_caller,
    _in_out_ SRC_PULL_QUERY     *p_query) = 0;

virtual void Read(_in_ MS_DEST_PULL             *p_caller,
				  _in_ const SRC_PULL_READ_INFO *p_info) = 0;

virtual void CancelRead(
    _in_ MS_DEST_PULL *p_caller) = 0;

virtual void EmptyBuffersDone(
    _in_ MS_DEST_PULL *p_caller,
    _in_ MS_STATUS     ms_status) {};
};
};
#endif
#endif /* SRCPULL_H */
