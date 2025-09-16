/********************************************************************************\
 Copyright (C) 2011  : NDS Ltd.
 
 P R O P R I E T A R Y        C O N F I D E N T I A L
 
 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.
 
 ===========================================================================
 \Purpose: SAM Priority Queue Header
 
 ===========================================================================
 
 \*****************************************************************************/

#ifndef _SAM_PQ_H_
#define _SAM_PQ_H_

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define MAX_ELEMENTS 128
#define MAX_PRIORITIES 16
#define SAM_PQ_INVALID_PRIORITY 1
#define SAM_PQ_QUEUE_FULL 2
/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/
XLONG SamPreparePQ(void);
XLONG SamPqPeek(void);
XLONG SamPqGetTopElem(SAM_TASK_MESSAGE *data);
XLONG SamPqAddElem(SAM_TASK_MESSAGE *data, XLONG priority);

#endif
