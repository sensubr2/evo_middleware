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
#include "PSCSer_common.h"
//#include "ext_xtrec.h"


/* project include files */
//#include "CorePortingCommon.h"
//#include "ocp.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define	XLOCATOR_TAG_DECODER    		    0

#define	XLOCATOR_TAG_LIVE_DVB_SI		    1
#define	XLOCATOR_TAG_LIVE_DVB_SI_SERVICE    2
#define	XLOCATOR_TAG_LIVE_XSI			    3
#define	XLOCATOR_TAG_LIVE_XSI_SERVICE	    4

#define XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE   5
#define XLOCATOR_TAG_FILE_CIRCULAR_APPEND     6
#define XLOCATOR_TAG_FILE_LINEAR_TRUNCATE     7
#define XLOCATOR_TAG_FILE_LINEAR_APPEND       8

#define	XLOCATOR_TAG_LIVE_XSI_EPG_TX	    9
#define XLOCATOR_TAG_LIVE_XSI_SVLX			10

#define XLOCATOR_TAG_NULL                   11

#define XLOCATOR_TAG_LOCK                   12


#define XLOCATOR_TAG(pXlocator) (pXlocator)->type.file.tag

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_OCP_XlocParser_FILE_ID, "xloc_parser");


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts);
PRVFUNC XSTATUS XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts);
PRVFUNC XSTATUS XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val);
PRVFUNC XSTATUS XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		48 functions	  	   ***********************/
/*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeNull(_out_ XLOCATOR    *pNull_locator)
{
    XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeNull");


	XDEBUG_TRACE3_0("start. \n");
        pNull_locator->locator_type = XLOCATOR_TYPE_NULL; 
	XLOCATOR_TAG(pNull_locator) = XLOCATOR_TAG_NULL;
    return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_GetType(_in_	const XLOCATOR	*locator,
								    _out_	XUCHAR			*locator_type)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_GetType");

	XSTATUS	status = XSTATUS_OK;


/*	XDEBUG_TRACE3_0("start. \n"); */

	switch (XLOCATOR_TAG(locator))
	{
    case XLOCATOR_TAG_NULL:
        *locator_type = XLOCATOR_TYPE_NULL;
        break;

    case XLOCATOR_TAG_LOCK:
        *locator_type = XLOCATOR_TYPE_LOCK;
        break;

	case XLOCATOR_TAG_LIVE_DVB_SI:
	case XLOCATOR_TAG_LIVE_DVB_SI_SERVICE:
		*locator_type = XLOCATOR_TYPE_EVENT_DVB_SI;
		break;

	case XLOCATOR_TAG_LIVE_XSI:
	case XLOCATOR_TAG_LIVE_XSI_SERVICE:
	case XLOCATOR_TAG_LIVE_XSI_EPG_TX:
	case XLOCATOR_TAG_LIVE_XSI_SVLX:
		*locator_type = XLOCATOR_TYPE_EVENT_XSI;
		break;

	case XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE:
	case XLOCATOR_TAG_FILE_CIRCULAR_APPEND:
	case XLOCATOR_TAG_FILE_LINEAR_TRUNCATE:
	case XLOCATOR_TAG_FILE_LINEAR_APPEND:
		*locator_type = XLOCATOR_TYPE_FILE;
		break;

	case XLOCATOR_TAG_DECODER :
		*locator_type = XLOCATOR_TYPE_DECODER;
		break;

	default:
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
									  _in_ MW_EVENT_REF	mw_event_ref,
									  _out_ XLOCATOR    *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeEvent");

	XSTATUS	status=XSTATUS_OK;

	pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;

	XDEBUG_TRACE3_0("start. \n");
	if(valid_event_id==XTRUE)
	{
        XLOCATOR_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI;
        XUshortToTwoBytes(pEvent_ref->type.event.event_id,mw_event_ref.event_id);
	}
	else
	{
        XLOCATOR_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI_SERVICE;
	}
	/*Shlomi: A work around until the 48 will not need this tag*/
	if (mw_event_ref.service_ref.svl_id != ASTRA_SVL_ID)
		XLOCATOR_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI_SVLX;

    XUshortToTwoBytes(pEvent_ref->type.event.channel_key,mw_event_ref.service_ref.channel_key);
    XUshortToTwoBytes(pEvent_ref->type.event.service_list_id,mw_event_ref.service_ref.svl_id);

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL               valid_event_id,
									   _in_ MW_EVENT_REF  		mw_event_ref,
									   _out_ XLOCATOR_EVENT     *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_Make");

	XSTATUS	status=XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");
	if(valid_event_id==XTRUE)
	{
        pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI;
        XUshortToTwoBytes(pEvent_ref->event_id,mw_event_ref.event_id);

	}
	else
	{
        pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI_SERVICE;
	}

    XUshortToTwoBytes(pEvent_ref->channel_key,mw_event_ref.service_ref.channel_key);
    XUshortToTwoBytes(pEvent_ref->service_list_id,mw_event_ref.service_ref.svl_id);

	return status;

}



/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeDecoder");

    XSTATUS status = XSTATUS_OK;

    memset(pDecoder_locator, 0, sizeof(XLOCATOR));


     pDecoder_locator->locator_type = XLOCATOR_TYPE_DECODER;
    XLOCATOR_TAG(pDecoder_locator) = XLOCATOR_TAG_DECODER;

	pDecoder_locator->type.decoder.decoder_id = decoder_id;

	return (status);
}





/*****************************************************************************/
/***********************	internal functions		   ***********************/
/*****************************************************************************/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a two bytes to an unsigned short.
  \Parameters:
      \- val : The unsigned short (output parameter).
      \- bts : The two bytes (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("XTwoBytesToUshort");

	XSTATUS status = XSTATUS_OK;


    *val = (XUSHORT)((bts[0]<<8) + bts[1]);

    return (status);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a four bytes to an unsigned long.
  \Parameters:
      \- val : The unsigned long (output parameter).
      \- bts : The four bytes (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("XFourBytesToUlong");

	XSTATUS status = XSTATUS_OK;


    *val = (XULONG)(((XULONG)bts[0]<<24) +
					((XULONG)bts[1]<<16) +
					((XULONG)bts[2]<<8 ) +
					(XULONG)bts[3]);

    return (status);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val)
/*!<
  \Description: Separate an unsigned short to two bytes
  \Parameters:
      \- bts : The two bytes (output parameter).
      \- val : The unsigned short (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("XUshortToTwoBytes");

	XSTATUS status = XSTATUS_OK;


	bts[0] = (val & 0xFF00) >> 8;
	bts[1] = (val & 0x00FF);

    return (status);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val)
/*!<
  \Description: Separate an unsigned long to four bytes.
  \Parameters:
      \- bts : The four bytes (output parameter).
      \- val : The unsigned long (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("XUlongToFourBytes");

	XSTATUS status = XSTATUS_OK;


//	bts[0] = (XUCHAR) ((val & 0xFF000000) >> 24);
//	bts[1] = (XUCHAR) ((val & 0x00FF0000) >> 16);
   // bts[2] = (XUCHAR) ((val & 0x0000FF00) >> 8);
    //bts[3] = (XUCHAR)  (val & 0x000000FF) ;

 bts[0] = (val & 0xFF00) >> 8;
  bts[1] = (val & 0x00FF);
  
    return (status);
}


