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
/* #include "CorePortingCommon.h"
   #include "xwrapper_l.h"
*/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define	XLOCATOR_TAG_DECODER    		    XLOCATOR_TYPE_DECODER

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

#define XLOCATOR_TAG_XSI_SI_REQUEST     12
#define XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS  13
#define XLOCATOR_NULL_TAG(pXlocator)	(pXlocator)->type.null_locator.tag
#define XLOCATOR_EVENT_TAG(pXlocator)	(pXlocator)->type.event.tag
#define XLOCATOR_FILE_TAG(pXlocator)	(pXlocator)->type.file.tag
#define XLOCATOR_DECODER_TAG(pXlocator)	(pXlocator)->type.decoder.tag


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_OCP,"");
XDEBUG_DEFINE_FILE_INFO(1, "xloc_parser");


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts);
#if 0
PRVFUNC XSTATUS XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts);
PRVFUNC XSTATUS XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val);
PRVFUNC XSTATUS XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val);
#endif /* 0 */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		48 functions	  	   ***********************/
/*****************************************************************************/

/* epeer: Exported from coreporting\opentv\src\pvp_wl.c */

XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info)
{
    XSTATUS             status = XSTATUS_OK;

	pPlatform_info->is_video_HD_capable = XFALSE;

    return status;
}

/* epeer stub */
/*===========================================================================*/
XSTATUS XMW_LOCATOR_Copy(_out_ XLOCATOR			*pDest_locator,
						 _in_  const XLOCATOR	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_Copy");

    XSTATUS status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	/* Copy tag. Without loss of generality, event.tag can be used because of union
	fields, each of which begin with 'tag' */
	pDest_locator->type.event.tag = pSource_locator->type.event.tag;

    switch (pSource_locator->type.event.tag)
    {
		case XLOCATOR_TYPE_UNSPECIFIED:
            break;

        case XLOCATOR_TYPE_NULL:
			status = XMW_LOCATOR_MakeNull(pDest_locator);
            break;

        case XLOCATOR_TYPE_EVENT_DVB_SI:
		case XLOCATOR_TAG_LIVE_XSI:
        case XLOCATOR_TYPE_EVENT_XSI:
			status = XMW_LOCATOR_EVENT_Copy(&(pDest_locator->type.event), 
												&(pSource_locator->type.event));
			break;

        case XLOCATOR_TYPE_FILE:
			status = XMW_LOCATOR_FILE_Copy(&(pDest_locator->type.file), 
											 &(pSource_locator->type.file));
			break;

        case XLOCATOR_TYPE_DECODER:
			status = XMW_LOCATOR_DECODER_Copy(&(pDest_locator->type.decoder), 
												&(pSource_locator->type.decoder));
			break;

        default:
            status = XSTATUS_PARAM_ERROR;
    }
    
    return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Copy (_out_ XLOCATOR_EVENT		*pDest_locator,
										_in_  const XLOCATOR_EVENT	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_Copy");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	pDest_locator->tag = pSource_locator->tag;
	pDest_locator->frequency_index = pSource_locator->frequency_index;
	pDest_locator->network = pSource_locator->network;
	pDest_locator->prog_object_id = pSource_locator->prog_object_id;
	pDest_locator->channel_object_id = pSource_locator->channel_object_id;
	pDest_locator->start_time = pSource_locator->start_time;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Copy(_out_ XLOCATOR_DECODER			*pDest_locator,
										 _in_  const XLOCATOR_DECODER	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_Copy");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	if (pSource_locator->tag == XLOCATOR_TAG_DECODER)
	{
		pDest_locator->tag		  = pSource_locator->tag;
		pDest_locator->decoder_id = pSource_locator->decoder_id;
	}
	else
	{
		XDEBUG_ERR2_0("The Source locator is not a legal decoder locator\n");
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_  const XLOCATOR	*pXloc,
													 _out_ XLOCATOR_DECODER	*pDecoder)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_MakeFromLocator");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	if (pXloc->type.event.tag	== XLOCATOR_TYPE_DECODER)
	{
		pDecoder->tag = XLOCATOR_TAG_DECODER; 
		pDecoder->decoder_id = pXloc->type.decoder.decoder_id; 
	}
	else
	{
		XDEBUG_ERR2_0("The xlocator is not a decoder locator\n");
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsSame (_in_  const XLOCATOR_EVENT	*pFirst_locator,
										  _in_  const XLOCATOR_EVENT	*pSecond_locator,
										  _out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_IsSame");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	if ( (pFirst_locator->tag == pSecond_locator->tag) &&
	 	 (pFirst_locator->frequency_index == pSecond_locator->frequency_index) &&
		 (pFirst_locator->network == pSecond_locator->network) &&
		 (pFirst_locator->prog_object_id == pSecond_locator->prog_object_id) &&
		 (pFirst_locator->channel_object_id == pSecond_locator->channel_object_id) &&
		 (pFirst_locator->start_time == pSecond_locator->start_time) )
	{
		*pIs_same = XTRUE;
	}
	else
	{
		*pIs_same = XFALSE;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_  const XLOCATOR *event,
									              _out_ XLOCATOR_EVENT *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_MakeFromLocator");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	pEvent_ref->tag = event->type.event.tag;
	pEvent_ref->frequency_index = event->type.event.frequency_index;
	pEvent_ref->network = event->type.event.network;
	pEvent_ref->prog_object_id = event->type.event.prog_object_id;
	pEvent_ref->channel_object_id = event->type.event.channel_object_id;
	pEvent_ref->start_time = event->type.event.start_time;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Make(_in_  const XCDATA	*file_name,
									  _in_  XUCHAR			file_open_type,	
									  _out_ XLOCATOR_FILE	*pFile_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_Make");

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");
	pFile_ref->tag = (XUCHAR)(XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + file_open_type - 1);

	//o_strcpy((XCHAR*)(pFile_ref->file_name), file_name->data);
	strcpy((XCHAR*)(pFile_ref->file_name), file_name->data);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_  const XLOCATOR_DECODER *pDecoder,
												   _out_ XLOCATOR				*pXloc)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeFromLocatorDecoder");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	pXloc->type.decoder.tag = XLOCATOR_TAG_DECODER;
	pXloc->type.decoder.decoder_id = pDecoder->decoder_id;

	return (status);
}

/*===========================================================================*/
void XMW_XTVServicesMWShutdownComplete(void *reserve)
{
	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IsSameService(_in_	const XLOCATOR_EVENT	*pFirst_locator,
										  _in_	const XLOCATOR_EVENT	*pSecond_locator,
										  _out_ XBOOL					*pIs_same_service)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_IsSameService");

    XSTATUS status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");
    *pIs_same_service = XFALSE;
    switch (pFirst_locator->tag)
    {
        case XLOCATOR_TAG_LIVE_DVB_SI:
        case XLOCATOR_TAG_LIVE_DVB_SI_SERVICE:
        case XLOCATOR_TAG_LIVE_XSI:
        case XLOCATOR_TAG_LIVE_XSI_SERVICE:
        case XLOCATOR_TAG_LIVE_XSI_EPG_TX:
        case XLOCATOR_TAG_LIVE_XSI_SVLX:
            if(pFirst_locator->channel_object_id==pSecond_locator->channel_object_id)
            {
                if(pFirst_locator->frequency_index==pSecond_locator->frequency_index)
                   *pIs_same_service = XTRUE;
            }
            break;

        default:
            status=XSTATUS_PARAM_ERROR;
    }

    return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_IsSame (_in_  const XLOCATOR_FILE	*pFirst_locator,
										 _in_  const XLOCATOR_FILE	*pSecond_locator,
										 _out_ XBOOL				*pIs_same)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_IsSame");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	if ( (pFirst_locator->tag == pSecond_locator->tag) &&
		 (strcmp(pFirst_locator->file_name ,pSecond_locator->file_name) == 0) )
	{
		*pIs_same = XTRUE;
	}
	else
	{
		*pIs_same = XFALSE;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_IsSame (_in_  const XLOCATOR_DECODER	*pFirst_locator,
											_in_  const XLOCATOR_DECODER	*pSecond_locator,
											_out_ XBOOL						*pIs_same)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_IsSame");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	if ( (pFirst_locator->decoder_id == pSecond_locator->decoder_id) &&
		 (pFirst_locator->tag == pSecond_locator->tag) )
	{
		*pIs_same = XTRUE; 
	}
	else
	{
		*pIs_same = XFALSE; 
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IsSame (_in_	const XLOCATOR	*pFirst_locator,
									_in_	const XLOCATOR	*pSecond_locator,
									_out_	XBOOL			*pIs_same)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_IsSame");

    XSTATUS status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	if (pFirst_locator->type.event.tag != pSecond_locator->type.event.tag)
	{
        *pIs_same = XFALSE;
	}
    else
    {
        *pIs_same = XFALSE;
        switch (pFirst_locator->type.event.tag)
        {
			case XLOCATOR_TYPE_UNSPECIFIED:
            case XLOCATOR_TYPE_NULL:
				*pIs_same = XTRUE;
                break;

			case XLOCATOR_TAG_LIVE_XSI:
            case XLOCATOR_TYPE_EVENT_DVB_SI:
            case XLOCATOR_TYPE_EVENT_XSI:
				status = XMW_LOCATOR_EVENT_IsSame(&(pFirst_locator->type.event), 
												  &(pSecond_locator->type.event), 
												  pIs_same);
				break;

            case XLOCATOR_TYPE_FILE:
				status = XMW_LOCATOR_FILE_IsSame(&(pFirst_locator->type.file), 
												 &(pSecond_locator->type.file), 
												 pIs_same);
				break;

            case XLOCATOR_TYPE_DECODER:
				status = XMW_LOCATOR_DECODER_IsSame(&(pFirst_locator->type.decoder), 
												    &(pSecond_locator->type.decoder), 
												    pIs_same);
				break;

            default:
                status = XSTATUS_PARAM_ERROR;
        }
    }
    return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Read(_in_		const XLOCATOR_EVENT	*event_ref,
                                       _out_	XBOOL					*pValid_event_id,
                                       _out_	MW_EVENT_REF			*pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_Read");

	XSTATUS	status=XSTATUS_OK;
    *pValid_event_id=XFALSE;


	XDEBUG_TRACE3_0("start. \n");
	if(event_ref->tag == XLOCATOR_TAG_LIVE_XSI) 
	{
        *pValid_event_id=XTRUE;
		pMw_event_ref->channel_object_id = event_ref->channel_object_id;
	}
    else 
	{
		if(event_ref->tag != XLOCATOR_TAG_LIVE_XSI_SERVICE)    
		{
			status=XSTATUS_PARAM_ERROR;
		}
	}

    pMw_event_ref->prog_object_id = event_ref->prog_object_id;
    pMw_event_ref->channel_object_id = event_ref->channel_object_id;
    pMw_event_ref->frequency_index = event_ref->frequency_index;
    pMw_event_ref->network = event_ref->network;
    pMw_event_ref->start_time.time = event_ref->start_time;

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Read (_in_  const XLOCATOR_DECODER	*decoder_locator,
								          _out_ XULONG					*pDecoder_id)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_Read");

    XSTATUS status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	*pDecoder_id = decoder_locator->decoder_id;

	return (status);
}

/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                                  _out_ XUCHAR      *pLocator_type)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_GetType");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");
	*pLocator_type = locator->type.event.tag;

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Copy(_out_ XLOCATOR_FILE		*pDest_locator,
									  _in_  const XLOCATOR_FILE	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_Copy");

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");

	pDest_locator->tag = pSource_locator->tag;
	strcpy(pDest_locator->file_name, pSource_locator->file_name);
	
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeNull(_out_ XLOCATOR    *pNull_locator)
{
    XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeNull");

	XDEBUG_TRACE3_0("start. \n");

	pNull_locator->type.event.tag   = XLOCATOR_TYPE_NULL;
	/*XLOCATOR_NULL_TAG(pNull_locator) = XLOCATOR_TAG_NULL;*/

    return (XSTATUS_OK);
}


/*===========================================================================*/
PUBFUNC XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_  const XLOCATOR_EVENT *event,
												   _out_ XLOCATOR			  *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeFromLocatorEvent");

	XDEBUG_TRACE3_0("start. \n");

	pEvent_ref->type.event.tag = event->tag;
	pEvent_ref->type.event.frequency_index = event->frequency_index;
	pEvent_ref->type.event.network = event->network;
	pEvent_ref->type.event.prog_object_id = event->prog_object_id;
	pEvent_ref->type.event.channel_object_id = event->channel_object_id;
	pEvent_ref->type.event.start_time = event->start_time;

    return (pEvent_ref);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeDecoder");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	pDecoder_locator->type.decoder.tag = XLOCATOR_TYPE_DECODER;
	pDecoder_locator->type.decoder.decoder_id = decoder_id;

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadDecoder(_in_	const XLOCATOR	*decoder_locator,
										_out_	XULONG			*pDecoder_id)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_ReadDecoder");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

    if (decoder_locator->type.decoder.tag == XLOCATOR_TYPE_DECODER)
	{
		*pDecoder_id = decoder_locator->type.decoder.decoder_id;
	}
	else
	{
		XDEBUG_ERR2_0("The xlocator is not a decoder locator\n");
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadEvent(_in_	const XLOCATOR	*event_ref,
									  _out_ XBOOL     		*pValid_event_id,
                                      _out_ MW_EVENT_REF	*pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_ReadEvent");

	XSTATUS	status=XSTATUS_OK;
    *pValid_event_id=XFALSE;


	XDEBUG_TRACE3_0("start. \n");
    if(XLOCATOR_EVENT_TAG(event_ref) == XLOCATOR_TAG_LIVE_XSI)    
	{
        *pValid_event_id=XTRUE;
	}
    else 
	{
		if( (XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_SERVICE) &&
			(XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_EPG_TX) &&
			(XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_SVLX) )    
		{
			status=XSTATUS_PARAM_ERROR;
		}
	}

	pMw_event_ref->prog_object_id = event_ref->type.event.prog_object_id;
	pMw_event_ref->channel_object_id = event_ref->type.event.channel_object_id;
	pMw_event_ref->frequency_index = event_ref->type.event.frequency_index;
	pMw_event_ref->network = event_ref->type.event.network;
	pMw_event_ref->start_time.time = event_ref->type.event.start_time;

	return (status);
}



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


/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_IsLegal");

    XSTATUS status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	*pIs_legal = XTRUE;
	
    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
									  _in_ MW_EVENT_REF	mw_event_ref,
									  _out_ XLOCATOR    *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeEvent");

	XSTATUS	status = XSTATUS_OK;

	pEvent_ref->type.event.channel_object_id = mw_event_ref.channel_object_id;
	pEvent_ref->type.event.frequency_index = mw_event_ref.frequency_index;
	pEvent_ref->type.event.network = mw_event_ref.network;
	pEvent_ref->type.event.prog_object_id = mw_event_ref.prog_object_id;
	pEvent_ref->type.event.start_time = mw_event_ref.start_time.time;
	pEvent_ref->type.event.tag = ( valid_event_id ? XLOCATOR_TAG_LIVE_XSI :
		XLOCATOR_TAG_LIVE_XSI_SERVICE );

	return (status);
}

PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Make(_in_  XBOOL			valid_event_id,
									   _in_  MW_EVENT_REF	mw_event_ref,
									   _out_ XLOCATOR_EVENT	*pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_Make");

	XSTATUS	status = XSTATUS_OK;

	pEvent_ref->channel_object_id = mw_event_ref.channel_object_id;
	pEvent_ref->frequency_index = mw_event_ref.frequency_index;
	pEvent_ref->network = mw_event_ref.network;
	pEvent_ref->prog_object_id = mw_event_ref.prog_object_id;
	pEvent_ref->start_time = mw_event_ref.start_time.time;
	pEvent_ref->tag = ( valid_event_id ? XLOCATOR_TAG_LIVE_XSI :
		XLOCATOR_TAG_LIVE_XSI_SERVICE );

	return (status);
}




/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_GetMWInfo(_in_	const XLOCATOR		*locator, 
									  _out_ MW_XLOCATOR_INFO	*pMw_locator_info)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_GetMWInfo");

    XSTATUS status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	/*if (locator->type.event.tag == XLOCATOR_TYPE_EVENT_XSI)
	{*/
		switch (XLOCATOR_EVENT_TAG(locator))
		{
		case XLOCATOR_TAG_LIVE_XSI:
		case XLOCATOR_TAG_LIVE_XSI_SERVICE:
			pMw_locator_info->internal_type = XLOCATOR_TYPE_EVENT_XSI;
			break;

		case XLOCATOR_TAG_LIVE_XSI_EPG_TX:
			pMw_locator_info->internal_type = XLOCATOR_TYPE_EVENT_XSI_EPG_TX;
			break;

		case XLOCATOR_TAG_LIVE_XSI_SVLX:
			pMw_locator_info->internal_type = XLOCATOR_TYPE_EVENT_XSI_SVLX;
			break;

		case XLOCATOR_TAG_XSI_SI_REQUEST:
			pMw_locator_info->internal_type = XLOCATOR_TYPE_EVENT_XSI_SI_REQUEST_;
			break;

		case XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS:
			pMw_locator_info->internal_type = XLOCATOR_TYPE_EVENT_XSI_REQ_PLUS_TUNE_EPGDS;
			break;

		default:
			status = XSTATUS_PARAM_ERROR;
		}
/*	}
	else
	{
		XDEBUG_ERR2_0("The xlocator is not a event xsi locator\n");
		status = XSTATUS_PARAM_ERROR;
	}*/

    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_  const XLOCATOR_EVENT *event,
														  _out_ XLOCATOR			 *pEvent_ref)
{
	
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeFromLocatorEvent_External");

    XSTATUS status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");

	pEvent_ref->type.event.tag = event->tag;
	pEvent_ref->type.event.frequency_index = event->frequency_index;
	pEvent_ref->type.event.network = event->network;
	pEvent_ref->type.event.prog_object_id = event->prog_object_id;
	pEvent_ref->type.event.channel_object_id = event->channel_object_id;
	pEvent_ref->type.event.start_time = event->start_time;

  	return (status);
}

/* epeer */















#if 0


/*****************************************************************************/
/*********************** General Locator Functions ***************************/
/*****************************************************************************/


/*-----------------------------------------------------
XMW_PROGRAM_IsExist - Does the file exist
-----------------------------------------------------*/
XSTATUS XMW_PROGRAM_IsExist (_in_ const XLOCATOR_FILE *pFile,
                             _out_ XBOOL *pIs_exist)
{
	XSTATUS stat=X_OK;
	XULONG size=0;

    *pIs_exist=XFALSE;

	stat = XMW_PROGRAM_GetSize(pFile, &size);
	if ( (stat == X_OK) && (size > 0) )
	{
		*pIs_exist=XTRUE;
	}

	return stat;
}








/*****************************************************************************/
/**************************** Event Functions ********************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
									  _in_ MW_EVENT_REF	mw_event_ref,
									  _out_ XLOCATOR    *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeEvent");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");
	pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;

	if(valid_event_id==XTRUE)	
	{
		XLOCATOR_EVENT_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI;
        XUshortToTwoBytes(pEvent_ref->type.event.event_id,mw_event_ref.event_id);
	}
	else
	{
		XLOCATOR_EVENT_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI_SERVICE;
		pEvent_ref->type.event.event_id[0] = 0;
		pEvent_ref->type.event.event_id[1] = 0;

	}
	/*Shlomi: A work around until the 48 will not need this tag*/
	if (mw_event_ref.service_ref.svl_id != ASTRA_SVL_ID)
	{
		XLOCATOR_EVENT_TAG(pEvent_ref) = XLOCATOR_TAG_LIVE_XSI_SVLX;
	}
    XUshortToTwoBytes(pEvent_ref->type.event.channel_key,mw_event_ref.service_ref.channel_key);
    XUshortToTwoBytes(pEvent_ref->type.event.service_list_id,mw_event_ref.service_ref.svl_id);

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Make(_in_  XBOOL			valid_event_id,
									   _in_  MW_EVENT_REF	mw_event_ref,
									   _out_ XLOCATOR_EVENT	*pEvent_ref)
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
		pEvent_ref->event_id[0] = 0;
		pEvent_ref->event_id[1] = 0;
	}
    XUshortToTwoBytes(pEvent_ref->channel_key,mw_event_ref.service_ref.channel_key);
    XUshortToTwoBytes(pEvent_ref->service_list_id,mw_event_ref.service_ref.svl_id);

	return (status);
}







/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsLegal(_in_  XLOCATOR_EVENT	*pLocator, 
										  _out_ XBOOL			*pIs_legal)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_EVENT_IsLegal");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	if ( (pLocator->tag == XLOCATOR_TAG_LIVE_XSI) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_SERVICE) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_EPG_TX) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_SVLX) )
	{
		*pIs_legal = XTRUE;
	}
	else
	{
		*pIs_legal = XFALSE;
	}

	return (status);
}




/*****************************************************************************/
/***************************** File Functions ********************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFile(_in_	const XCDATA	*file_name,
									 _in_	XUCHAR			file_open_type,
									 _out_	XLOCATOR		*pFile_ref)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeFile");

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");
	pFile_ref->locator_type   = XLOCATOR_TYPE_FILE;
	pFile_ref->type.file.tag = (XUCHAR)(XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + file_open_type - 1);

	o_strcpy((XCHAR*)(pFile_ref->type.file.file_name), file_name->data);

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadFile(_in_	const XLOCATOR	*file_ref,
                                     _out_	XUCHAR			*pFile_open_type,
                                     _out_	XDATA			*pFile_name)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_ReadFile");

	XSTATUS	status=XSTATUS_OK;
	int len = strlen(file_ref->type.file.file_name);


	XDEBUG_TRACE3_0("start. \n");

	pFile_name->length = min(len,MAX_EVENT_FILE_NAME-1);

	o_strncpy(pFile_name->data, (XUCHAR*)(file_ref->type.file.file_name),pFile_name->length);
	pFile_name->data[pFile_name->length] = '\0';

    *pFile_open_type = (XUCHAR)( (file_ref->type.file.tag) - XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + 1);

	if (len >= MAX_EVENT_FILE_NAME) 
	{
		status = XSTATUS_ERROR;
		
	}

	return (status);
}




/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Read(_in_  const XLOCATOR_FILE *file_ref,
									   _out_ XUCHAR				 *pFile_open_type,
									   _out_ XDATA				 *pFile_name)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_Read");

	XSTATUS	status=XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");
    o_strcpy(pFile_name->data, (XUCHAR*)(file_ref->file_name));
	pFile_name->length = strlen(pFile_name->data);

    *pFile_open_type = (XUCHAR)( (file_ref->tag) - XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + 1);

	if (pFile_name->length > MAX_EVENT_FILE_NAME) 
	{
		status = XSTATUS_ERROR;
	}

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorFile(_in_  const XLOCATOR_FILE	*pFile,
											    _out_ XLOCATOR				*pXloc)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_MakeFromLocatorFile");

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");

	pXloc->locator_type = XLOCATOR_TYPE_FILE;
	pXloc->type.file.tag = pFile->tag;
	o_strcpy(pXloc->type.file.file_name, pFile->file_name);

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_  const XLOCATOR	*pXloc,
										          _out_ XLOCATOR_FILE	*pFile)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_MakeFromLocator");

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_TRACE3_0("start. \n");

	if (pXloc->locator_type == XLOCATOR_TYPE_FILE)
	{
		pFile->tag = pXloc->type.file.tag;
		o_strcpy(pFile->file_name, pXloc->type.file.file_name);
	}
	else
	{
		XDEBUG_ERR2_0("The xlocator is not a file locator\n");
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_FILE_IsLegal");

	XSTATUS	status = XSTATUS_OK;


	XDEBUG_TRACE3_0("start. \n");

	if ( (pLocator->tag == XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE) ||
		 (pLocator->tag == XLOCATOR_TAG_FILE_CIRCULAR_APPEND) ||
		 (pLocator->tag == XLOCATOR_TAG_FILE_LINEAR_TRUNCATE) ||
		 (pLocator->tag == XLOCATOR_TAG_FILE_LINEAR_APPEND) )
	{
		*pIs_legal = XTRUE;
	}
	else
	{
		*pIs_legal = XFALSE;
	}

	return (status);
}




/*****************************************************************************/
/*************************** Decoder Functions *******************************/
/*****************************************************************************/




/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG		decoder_id,
										 _out_ XLOCATOR_DECODER	*pDecoder_locator)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_Make");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	pDecoder_locator->tag = XLOCATOR_TAG_DECODER;
	pDecoder_locator->decoder_id = decoder_id;

	return (status);
}




/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_DECODER_IsLegal");

    XSTATUS status = XSTATUS_OK;

	
	XDEBUG_TRACE3_0("start. \n");

	if (pLocator->tag == XLOCATOR_TAG_DECODER)
	{
		*pIs_legal = XTRUE; 
	}
	else
	{
		*pIs_legal = XFALSE; 
	}

	return (status);
}




/*****************************************************************************/
/**************************** Null Functions *********************************/
/*****************************************************************************/



/*****************************************************************************/
/***********************	internal functions		   ***********************/
/*****************************************************************************/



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

#endif /* 0 */



