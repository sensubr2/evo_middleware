/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The source pull include file

  ===========================================================================
  VSS file:    $Workfile: destpush.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef DESTPUSH_H
#define DESTPUSH_H



/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/* system include files */

/* project include files */
#include "destination.hpp"

#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "srcpush.hpp"

#ifdef __cplusplus
namespace MSCPP
{
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum READ_SEVERITY_
{
    READ_SEVERITY_UNDEF = 0,
    READ_SEVERITY_THRESHOLD_REACHED,    /* read is requested based on the threshold specified */
    READ_SEVERITY_CRITICAL,             /* read is requested based on source critical level reached */
    READ_SEVERITY_LAST
} READ_SEVERITY;

typedef struct _DEST_PUSH_READ_NEEDED_INFO
{
    DEST_CONTENT_HEADER header; /* header information of content to read */
    XBOOL               should_consume_all_data; /* destination must fully consume all data */
}
DEST_PUSH_READ_NEEDED_INFO;

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
/* The object definition */
#ifdef __cplusplus
class MS_DEST_PUSH
{
public:

    virtual ~MS_DEST_PUSH(){};

virtual void AttachSource(
    _in_ ITEM         *p_item,
    _in_ MS_SRC_PUSH  *p_src) = 0;

virtual void DetachSource(
    _in_ ITEM         *p_item) = 0;

virtual MS_FILTER *DestPushCast2Filter() = 0;

virtual void Command(
    _in_ MS_SRC_PUSH  *p_caller,
    _in_ const DEST_CMD     *p_command) = 0;

virtual void QueryProp(
    _in_ MS_SRC_PUSH       *p_caller,
    _in_ DEST_QUERY        *p_query) = 0;

virtual void ReadNeeded(
    _in_ MS_SRC_PUSH                *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info) = 0;

virtual void EmptyBuffers(
    _in_ MS_SRC_PUSH   *p_caller) = 0;

virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller) = 0;
};
};
#endif
#endif /* DESTPUSH_H */
