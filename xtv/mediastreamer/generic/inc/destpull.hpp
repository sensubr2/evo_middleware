/*****************************************************************************	\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The source pull include file

  ===========================================================================
  VSS file:    $Workfile: destpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef DESTPULL_H
#define DESTPULL_H


/*****************************************************************************	\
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
#include "srcpull.hpp"

#ifdef __cplusplus
namespace MSCPP
{
#endif
//struct 	_MS_SRC_PULL;


typedef struct _DEST_PULL_READ_DONE_INFO
{
/*     MS_STATUS      	   ms_status;         /\* indicates Error *\/ */
/*     XBOOL          	   is_cancelled; */ /* specfies that the PreRead request was cancelled.*/
    DEST_CONTENT_HEADER header; /* pointer to the header information
				   with the read result.*/
}
DEST_PULL_READ_DONE_INFO;

/*****************************************************************************	\
  \Class Definitions
\*****************************************************************************/

/* The object definition */
#ifdef __cplusplus

class MS_DEST_PULL
{
public:

    virtual ~MS_DEST_PULL(){};

    virtual void AttachSource(
	_in_ ITEM           *p_item,
	_in_ MS_SRC_PULL    *p_src) = 0;

    virtual void DetachSource(
	_in_ ITEM           *p_item) = 0;
    
    virtual MS_FILTER *DestPullCast2Filter() = 0;
    
    virtual void Command(
	_in_ MS_SRC_PULL 	*p_caller,
	_in_ const DEST_CMD *p_command) = 0;
    
    virtual void ReadDone (
	_in_ MS_SRC_PULL                    *p_caller,
	_in_ MS_STATUS                       ms_status,
	_in_ const DEST_PULL_READ_DONE_INFO *p_info) = 0;
    
    virtual void QueryProp(   _in_ MS_SRC_PULL      	*p_caller,
			      _in_out_   DEST_QUERY 	*p_query) = 0;
    
    virtual void EmptyBuffers(
	_in_ MS_SRC_PULL   	*p_caller) {};
};
};
#endif
#endif /* DESTPULL_H */
