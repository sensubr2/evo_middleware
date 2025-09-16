/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

    ===========================================================================
    \Implementation details:
    ===========================================================================
    VSS file:    $Workfile: $    $Revision: $
    VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C"
{
#include "ms_xdebug.h"
#include "ms_staticlist.h"
}
#include "splicer_mgr.hpp"
extern "C"
{
#include "config_mgr.h"
}
#include "memory_mgr.hpp"
#include "item_mgr.hpp"
#include "item.hpp"


using namespace MSCPP;
/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define CAST_SPLICER_TO_SPLICER_NODE(p_splicer) \
    ((SPLICER_NODE*) (((char*)(p_splicer))-sizeof(ms_staticlist_header)))

/*****************************************************************************\
\Constants
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SPLICER_MGR_FILE_ID, "SPLICER_MGR");

typedef struct _SPLICER_NODE
{
    ms_staticlist_header    header;      /* used for ms_staticlist */
    SPLICER                 splicer;
} SPLICER_NODE;


/*****************************************************************************\
\Variables
\*****************************************************************************/
ms_staticlist SPLICER_MGR::SplicerList = {XNULL, 0, 0};

/* maximum number of splicer objects allowed in all the media streamer (in total) */
XLONG SPLICER_MGR::MaxSplicers=-1;

/* node in the static list that contains a splicer */
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS SPLICER_MGR::InitMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_MGR_InitMemory");
    MS_STATUS    ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("in initmemory");

    /* load Maxsplicers */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxSplicers",
						&MaxSplicers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxSplicers >= 0);

    /* declare needed memory for the static list holding the splicers */
    ms_status = MEMORY_MGR::DeclareNeededMemory(SplicersBufferSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* call also splicer to init its memory */
    ms_status = SPLICER::InitMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
 MS_STATUS SPLICER_MGR::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_MGR::Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("allocating splicer' static list. max splicers %d.", MaxSplicers);

    /* fill the static_list's detail and allocate its memory */
    SplicerList.bufBegin = MEMORY_MGR::malloc(SplicersBufferSize());
    SplicerList.elementSize = sizeof(SPLICER_NODE);
    SplicerList.numElements = (unsigned short)MaxSplicers;

    if(SplicerList.bufBegin == XNULL)
    {
        MS_ASSERT_ZERO("Failed to allocate memory for splicer manager");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    /* initialize list of splicers */
    ms_staticlist_init(&SplicerList, SplicerBufferSize());
    
    /* init splicer module */
    ms_status = SPLICER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
	MS_STATUS SPLICER_MGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_MGR::Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    if(!ms_staticlist_isEmpty(&SplicerList))
    {
	XDEBUG_ERR1_0("SPLICER_MGR::Term called whilst SplicerList is not empty");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MEMORY_MGR::free(SplicerList.bufBegin);

    /* terminate the splicer */
    SPLICER::Term();

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/

/*===========================================================================*/
 MS_STATUS SPLICER_MGR::NewSplicer(_out_ SPLICER       **pp_splicer)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_MGR::NewSplicer");

    MS_STATUS     ms_status = MS_STATUS_OK;
    SPLICER_NODE *p_node = NULL;

    p_node = (SPLICER_NODE*)ms_staticlist_addFirst(&SplicerList, XNULL);

    if (p_node == NULL)  /* couldn't allocate another splicer */
    {
        XDEBUG_ERR1_0("Can't create new splicer\n");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    *pp_splicer = &p_node->splicer;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("OUT *pp_splicer=0x%x.", (XULONG)*pp_splicer);
    return ms_status;
}


/*===========================================================================*/
MS_STATUS SPLICER_MGR::DeleteSplicer(_in_ SPLICER  *p_splicer)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_MGR::DeleteSplicer");
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("_in_ p_splicer\n", p_splicer);

    ms_staticlist_remove(&SplicerList, (void*)CAST_SPLICER_TO_SPLICER_NODE(p_splicer));

    return ms_status;
}

/*===========================================================================*/
SPLICER* SPLICER_MGR::GetSplicerByXcon(_in_ XCONNECTION  xcon)
{
    SPLICER_NODE *p_node;
    p_node = (SPLICER_NODE*)ms_staticlist_find(&SplicerList, &xcon, CompareIsXconInSplicer);
    if (p_node != NULL)
    {
	return &p_node->splicer;
    }
    return NULL;
}


/*********************  Private Functions    *********************************/

/*---------------------------------------------------------------------------*/
unsigned char SPLICER_MGR::CompareIsXconInSplicer(_in_ const void *p_void_xcon,
						  _in_  const void *p_void_splicer_node)
/*!<
  \Description: Checks if given xcon is in given splicer
  \Parameters:
  \- p_void_xcon : Pointer to xconnection
  \- p_void_splicer_node : Pointer to splicer
  \Returns: 1 if the given xcon is in the given splicer,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    XCONNECTION  	xcon = *(XCONNECTION*)p_void_xcon;
    SPLICER          *p_splicer = &((SPLICER_NODE*)p_void_splicer_node)->splicer;

    return (p_splicer->IsXconInSplicer(xcon));
}

XULONG SPLICER_MGR::SplicersBufferSize(void)
/*!<
  \Description: returns the size (in bytes) of the buffer which is sotring the
  splicers.
  \Returns: the size (in bytes) of the splicers' buffer (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicersBufferSize");

    MS_ASSERT(MaxSplicers >= 0);

    /* array length is MaxSplicers+1 because of static_list implementation */
    return ((MaxSplicers+1) * sizeof(SPLICER_NODE));
}


