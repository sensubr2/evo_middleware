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

enum tXLocatorType
{
XLOCATOR_TAG_DECODER,

XLOCATOR_TAG_LIVE_DVB_SI,
XLOCATOR_TAG_LIVE_DVB_SI_SERVICE,
XLOCATOR_TAG_LIVE_XSI,
XLOCATOR_TAG_LIVE_XSI_SERVICE,

XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE,
XLOCATOR_TAG_FILE_CIRCULAR_APPEND,
XLOCATOR_TAG_FILE_LINEAR_TRUNCATE,
XLOCATOR_TAG_FILE_LINEAR_APPEND,

XLOCATOR_TAG_LIVE_XSI_EPG_TX,
XLOCATOR_TAG_LIVE_XSI_SVLX,

XLOCATOR_TAG_NULL,

XLOCATOR_TAG_XSI_SI_REQUEST,
XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS,

XLOCATOR_TAG_LAST
};


#define XLOCATOR_NULL_TAG(pXlocator)  (pXlocator)->type._null.tag
#define XLOCATOR_EVENT_TAG(pXlocator) (pXlocator)->type.event.tag
#define XLOCATOR_FILE_TAG(pXlocator)  (pXlocator)->type.file.tag
#define XLOCATOR_DECODER_TAG(pXlocator) (pXlocator)->type.decoder.tag

#ifdef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP_PROGRAM XLOCATOR_TYPE_IP_VOD   
#define XMW_LOCATOR_MakeIpProgram XMW_LOCATOR_MakeIpVod
#define XMW_LOCATOR_ReadIpProgram XMW_LOCATOR_ReadIpVod
#define XMW_LOCATOR_IP_PROGRAM_Make XMW_LOCATOR_IP_VOD_Make
#define XMW_LOCATOR_IP_PROGRAM_Read XMW_LOCATOR_IP_VOD_Read
#define XMW_LOCATOR_MakeFromLocatorIpProgram XMW_LOCATOR_MakeFromLocatorIpVod
#define XMW_LOCATOR_IP_PROGRAM_MakeFromLocator XMW_LOCATOR_IP_VOD_MakeFromLocator
#define XMW_LOCATOR_IP_PROGRAM_IsSame XMW_LOCATOR_IP_VOD_IsSame
#define XMW_LOCATOR_IP_PROGRAM_IsLegal XMW_LOCATOR_IP_VOD_IsLegal
#define XMW_LOCATOR_IP_PROGRAM_Copy XMW_LOCATOR_IP_VOD_Copy 

typedef XLOCATOR_IP_VOD XLOCATOR_IP_PROGRAM;
typedef MW_IP_VOD_ID MW_IP_PROGRAM_ID;
typedef MW_IP_VOD_REF MW_IP_PROGRAM_REF;
typedef XLOCATOR_IP_VOD_ID XLOCATOR_IP_PROGRAM_ID;
#define XLOCATOR_TYPE_IP_PROGRAM_ID      XLOCATOR_TYPE_IP_VOD_ID
#define XLOCATOR_TYPE_IP_PROGRAM_URI     XLOCATOR_TYPE_IP_VOD_URI
#define IP_PROGRAM_CATALOGUE_ID_ILLEGAL  IP_VOD_CATALOGUE_ID_ILLEGAL
#define IP_PROGRAM_PROGRAMME_ID_ILLEGAL  IP_VOD_PROGRAMME_ID_ILLEGAL
#define ip_program_id                    ip_vod_id
#define ip_program                       ip_vod
#endif 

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


