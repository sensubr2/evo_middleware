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

#define XLOCATOR_TAG_DECODER            0

#define XLOCATOR_TAG_LIVE_DVB_SI        1
#define XLOCATOR_TAG_LIVE_DVB_SI_SERVICE    2
#define XLOCATOR_TAG_LIVE_XSI         3
#define XLOCATOR_TAG_LIVE_XSI_SERVICE     4

#define XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE   5
#define XLOCATOR_TAG_FILE_CIRCULAR_APPEND     6
#define XLOCATOR_TAG_FILE_LINEAR_TRUNCATE     7
#define XLOCATOR_TAG_FILE_LINEAR_APPEND       8

#define XLOCATOR_TAG_LIVE_XSI_EPG_TX      9
#define XLOCATOR_TAG_LIVE_XSI_SVLX      10

#define XLOCATOR_TAG_NULL                       11

#define XLOCATOR_TAG_XSI_SI_REQUEST     12
#define XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS  13



#define XLOCATOR_NULL_TAG(pXlocator)  (pXlocator)->type._null.tag
#define XLOCATOR_EVENT_TAG(pXlocator) (pXlocator)->type.event.tag
#define XLOCATOR_FILE_TAG(pXlocator)  (pXlocator)->type.file.tag
#define XLOCATOR_DECODER_TAG(pXlocator) (pXlocator)->type.decoder.tag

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


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeNull(_out_ XLOCATOR    *pNull_locator)
{
    XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeNull");


	XDEBUG_TRACE3_0("start. \n");
        pNull_locator->locator_type = XLOCATOR_TYPE_NULL; 
  XLOCATOR_NULL_TAG(pNull_locator) = XLOCATOR_TAG_NULL;
  
    return (XSTATUS_OK);
}


/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                            _out_ XUCHAR      *pLocator_type)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_GetType");

	XSTATUS	status = XSTATUS_OK;

 if (!locator || !pLocator_type){
    status = XSTATUS_PARAM_ERROR;
 	}

  *pLocator_type = locator->locator_type;
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
									  _in_ MW_EVENT_REF	mw_event_ref,
									  _out_ XLOCATOR    *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeEvent");

	XSTATUS	status=XSTATUS_OK;


	if (!pEvent_ref){
		   status = XSTATUS_PARAM_ERROR;
		   return (status);
		}

  pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;

  return XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, &(pEvent_ref->type.event));
	
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL               valid_event_id,
									   _in_ MW_EVENT_REF  		mw_event_ref,
									   _out_ XLOCATOR_EVENT     *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_Make");

	XSTATUS	status=XSTATUS_OK;

	  if (!pEvent_ref){
		   status = XSTATUS_PARAM_ERROR;
		   return (status);
		}
#if defined(XAPP_USE_DTUNE)
	if (mw_event_ref.service_ref.flags > XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS)
  {
	  XDEBUG_TRACE3_1("Illegal MW_EVENT_REF flags value %d", mw_event_ref.service_ref.flags); 
  }

  if ((mw_event_ref.service_ref.flags == XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS) || 
    (mw_event_ref.service_ref.flags == XLOCATOR_FLAGS_XSI_SI_REQUEST))
  {
    XDEBUG_TRACE3_1("This locator is a request xsi locator with flags %d",mw_event_ref.service_ref.flags);
    
     pEvent_ref->tag = (mw_event_ref.service_ref.flags == XLOCATOR_FLAGS_XSI_SI_REQUEST) 
		 ?  XLOCATOR_TAG_XSI_SI_REQUEST : XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS;
    
    XUshortToTwoBytes(pEvent_ref->event_id, 0);
    XUshortToTwoBytes(pEvent_ref->channel_key, 0);
    XUshortToTwoBytes(pEvent_ref->service_list_id, 0xFFFF);
  }
  else
  {
#endif	  

	XDEBUG_TRACE3_0("start. \n");
	if(valid_event_id == XTRUE)
    {
      pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI;
      XUshortToTwoBytes(pEvent_ref->event_id, mw_event_ref.event_id);
    }
    else
    {
      pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI_SERVICE;
      XUshortToTwoBytes(pEvent_ref->event_id, 0);   /* There is no meaning for the event id */
    }
    
    if (mw_event_ref.service_ref.svl_id != ASTRA_SVL_ID)
    {
      /* Shlomi: A work around until the 48 will not need this tag */
      pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI_SVLX;
    }
    
    XUshortToTwoBytes(pEvent_ref->channel_key,     mw_event_ref.service_ref.channel_key);
    XUshortToTwoBytes(pEvent_ref->service_list_id, mw_event_ref.service_ref.svl_id);
#if defined(XAPP_USE_DTUNE)
  }
#endif
return status;

}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeDecoder");

    XSTATUS status = XSTATUS_OK;

	 if (!pDecoder_locator){
	 	   status = XSTATUS_PARAM_ERROR;
		   return (status);
	 	}

     pDecoder_locator->locator_type = XLOCATOR_TYPE_DECODER;
    pDecoder_locator->type.decoder.tag = XLOCATOR_TAG_DECODER;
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


	bts[0] = (XUCHAR) ((val & 0xFF000000) >> 24);
	bts[1] = (XUCHAR) ((val & 0x00FF0000) >> 16);
   bts[2] = (XUCHAR) ((val & 0x0000FF00) >> 8);
   bts[3] = (XUCHAR)  (val & 0x000000FF) ;

  
    return (status);
}


