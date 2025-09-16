/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "xt_t048.h"
#include "gms_locator.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef GMS_IN_COMPONENT_MODE
XDEBUG_DEFINE_FILE(__FILE__, GMS)
#else
XDEBUG_DEFINE_FILE(__FILE__, STUB)
#endif

#define XLOCATOR_NULL_TAG(pXlocator)	((pXlocator)->type._null.tag)
#define XLOCATOR_EVENT_TAG(pXlocator)	((pXlocator)->type.event.tag)
#define XLOCATOR_FILE_TAG(pXlocator)	((pXlocator)->type.file.tag)
#define XLOCATOR_DECODER_TAG(pXlocator) ((pXlocator)->type.decoder.tag)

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


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef RCM_TESTS
static XBOOL isSameTransportStream = XFALSE;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XTwoBytesToUshort(_out_ XUSHORT *val, _in_	const XUCHAR *bts);
PRVFUNC void XFourBytesToUlong(_out_ XULONG	 *val, _in_	const XUCHAR *bts);
PRVFUNC void XUshortToTwoBytes(_out_ XUCHAR	 *bts, _in_	XUSHORT		 val);
PRVFUNC void XUlongToFourBytes(_out_ XUCHAR	 *bts, _in_	XULONG		 val);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/*********************** General Locator Functions ***************************/
/*****************************************************************************/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                            _out_ XUCHAR      *pLocator_type)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_GetType)

	XERR_GO( (locator != 0) && (pLocator_type != 0) );
	*pLocator_type = locator->locator_type;

	XDEBUG_EXIT_POINT;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_GetMWInfo(_in_  const XLOCATOR    *locator,
                                      _out_ MW_XLOCATOR_INFO  *pMw_locator_info)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_GetMWInfo)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO( (locator != 0) && (pMw_locator_info != 0) );
	XERR_GO_P(locator->locator_type, XLOCATOR_TYPE_EVENT_XSI);

	status = XSTATUS_OK;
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

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IsSame (_in_  const XLOCATOR  *pFirst_locator,
                                    _in_  const XLOCATOR  *pSecond_locator,
                                    _out_ XBOOL     *pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSame)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO( (pFirst_locator != 0) && (pSecond_locator != 0) && (pIs_same != 0) );
	status = XSTATUS_OK;

	if (pFirst_locator->locator_type != pSecond_locator->locator_type)
	{
		*pIs_same = XFALSE;
	}
	else
	{
		*pIs_same = XFALSE;
		switch (pFirst_locator->locator_type)
		{
			case XLOCATOR_TYPE_UNSPECIFIED:
			case XLOCATOR_TYPE_NULL:
				*pIs_same = XTRUE;
				break;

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

			case XLOCATOR_TYPE_IP_PROGRAM:
				status = XMW_LOCATOR_IP_PROGRAM_IsSame(&(pFirst_locator->type.ip_program), 
													   &(pSecond_locator->type.ip_program), 
													   pIs_same);
				break;

			default:
				status = XSTATUS_PARAM_ERROR;
		}
	}

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsLegal)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO( (pLocator != 0) && (pIs_legal != 0) );
	status = XSTATUS_OK;

	*pIs_legal = XFALSE;
	switch (pLocator->locator_type)
	{
		case XLOCATOR_TYPE_UNSPECIFIED:
		case XLOCATOR_TYPE_NULL:
			break;

		case XLOCATOR_TYPE_EVENT_DVB_SI:
		case XLOCATOR_TYPE_EVENT_XSI:
			status = XMW_LOCATOR_EVENT_IsLegal(&(pLocator->type.event), pIs_legal);
			break;

		case XLOCATOR_TYPE_FILE:
			status = XMW_LOCATOR_FILE_IsLegal(&(pLocator->type.file), pIs_legal);
			break;

		case XLOCATOR_TYPE_DECODER:
			status = XMW_LOCATOR_DECODER_IsLegal(&(pLocator->type.decoder), pIs_legal);
			break;

		case XLOCATOR_TYPE_IP_PROGRAM:
			status = XMW_LOCATOR_IP_PROGRAM_IsLegal(&(pLocator->type.ip_program), pIs_legal);
			break;

		default:
			status = XSTATUS_PARAM_ERROR;
	}

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
XSTATUS XMW_LOCATOR_Copy(_out_ XLOCATOR     *pDest_locator,
                         _in_  const XLOCATOR *pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_Copy)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO( (pDest_locator != 0) && (pSource_locator != 0) );
	status = XSTATUS_OK;

	switch (pSource_locator->locator_type)
	{
		case XLOCATOR_TYPE_UNSPECIFIED:
			pDest_locator->locator_type = XLOCATOR_TYPE_UNSPECIFIED;
			break;

		case XLOCATOR_TYPE_NULL:
			status = XMW_LOCATOR_MakeNull(pDest_locator);
			break;

		case XLOCATOR_TYPE_EVENT_DVB_SI:
			pDest_locator->locator_type = XLOCATOR_TYPE_EVENT_DVB_SI;
			status = XMW_LOCATOR_EVENT_Copy(&(pDest_locator->type.event), &(pSource_locator->type.event));
			break;

		case XLOCATOR_TYPE_EVENT_XSI:
			pDest_locator->locator_type = XLOCATOR_TYPE_EVENT_XSI;
			status = XMW_LOCATOR_EVENT_Copy(&(pDest_locator->type.event), &(pSource_locator->type.event));
			break;

		case XLOCATOR_TYPE_FILE:
			pDest_locator->locator_type = XLOCATOR_TYPE_FILE;
			status = XMW_LOCATOR_FILE_Copy(&(pDest_locator->type.file), &(pSource_locator->type.file));
			break;

		case XLOCATOR_TYPE_DECODER:
			pDest_locator->locator_type = XLOCATOR_TYPE_DECODER;
			status = XMW_LOCATOR_DECODER_Copy(&(pDest_locator->type.decoder), &(pSource_locator->type.decoder));
			break;

		case XLOCATOR_TYPE_IP_PROGRAM:
			pDest_locator->locator_type = XLOCATOR_TYPE_IP_PROGRAM;
			status = XMW_LOCATOR_IP_PROGRAM_Copy(&(pDest_locator->type.ip_program), &(pSource_locator->type.ip_program));
			break;

		default:
			status = XSTATUS_PARAM_ERROR;
	}

	XDEBUG_EXIT_POINT;
	return (status);
}

/*****************************************************************************/
/**************************** Event Functions ********************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
                                      _in_ MW_EVENT_REF mw_event_ref,
                                      _out_ XLOCATOR    *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeEvent)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO((pEvent_ref != 0));

	pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;
	status = XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, &(pEvent_ref->type.event));

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadEvent(_in_  const XLOCATOR  *event_ref,
                                      _out_ XBOOL         *pValid_event_id,
                                      _out_ MW_EVENT_REF  *pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadEvent)
  	return (XMW_LOCATOR_EVENT_Read(&(event_ref->type.event), pValid_event_id, pMw_event_ref));
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Make(_in_  XBOOL			valid_event_id,
									   _in_  MW_EVENT_REF	mw_event_ref,
									   _out_ XLOCATOR_EVENT	*pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Make)

	if (mw_event_ref.service_ref.flags == XLOCATOR_FLAGS_XSI_SI_REQUEST)
	{
		XDEBUG_HIGH_REPORT_0(0u, "This locator is a request si/xsi locator\n");
		pEvent_ref->tag = XLOCATOR_TAG_XSI_SI_REQUEST;

		XUshortToTwoBytes(pEvent_ref->event_id, 0);
		XUshortToTwoBytes(pEvent_ref->channel_key, 0);
		XUshortToTwoBytes(pEvent_ref->service_list_id, 0);
	}
	else
	{
		if(valid_event_id == XTRUE)
		{
			pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI;
			XUshortToTwoBytes(pEvent_ref->event_id, mw_event_ref.event_id);
		}
		else
		{
			pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI_SERVICE;
			XUshortToTwoBytes(pEvent_ref->event_id, 0);		/* There is no meaning for the event id */
		}

		if (mw_event_ref.service_ref.svl_id != ASTRA_SVL_ID)
		{
			/* Shlomi: A work around until the 48 will not need this tag */
			pEvent_ref->tag = XLOCATOR_TAG_LIVE_XSI_SVLX;
		}

		XUshortToTwoBytes(pEvent_ref->channel_key,     mw_event_ref.service_ref.channel_key);
		XUshortToTwoBytes(pEvent_ref->service_list_id, mw_event_ref.service_ref.svl_id);
	}
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Read(_in_		const XLOCATOR_EVENT	*event_ref,
                                       _out_	XBOOL					*pValid_event_id,
                                       _out_	MW_EVENT_REF			*pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Read)
	XSTATUS	status = XSTATUS_OK;

	if(event_ref->tag == XLOCATOR_TAG_LIVE_XSI)
	{
        *pValid_event_id = XTRUE;
	}
    else
	{
		if( (event_ref->tag != XLOCATOR_TAG_LIVE_XSI_SERVICE) &&
			(event_ref->tag != XLOCATOR_TAG_LIVE_XSI_EPG_TX) &&
			(event_ref->tag != XLOCATOR_TAG_XSI_SI_REQUEST) &&
			(event_ref->tag != XLOCATOR_TAG_LIVE_XSI_SVLX) )
		{
			status=XSTATUS_PARAM_ERROR;
		}

		*pValid_event_id = XFALSE;
	}

	if(event_ref->tag == XLOCATOR_TAG_XSI_SI_REQUEST)
	{
		pMw_event_ref->service_ref.flags = XLOCATOR_FLAGS_XSI_SI_REQUEST;
	}
	else
	{
		pMw_event_ref->service_ref.flags = XLOCATOR_FLAGS_NONE;
	}

	XTwoBytesToUshort(&(pMw_event_ref->event_id),				event_ref->event_id);
    XTwoBytesToUshort(&(pMw_event_ref->service_ref.channel_key),event_ref->channel_key);
    XTwoBytesToUshort(&(pMw_event_ref->service_ref.svl_id),event_ref->service_list_id);

	return (status);
}

/*===========================================================================*/
PUBFUNC XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_  const XLOCATOR_EVENT *event,
												   _out_ XLOCATOR			  *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorEvent)
	XSTATUS	status;

	pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;
	status = XMW_LOCATOR_EVENT_Copy (&pEvent_ref->type.event, event);	XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
    return (pEvent_ref);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_  const XLOCATOR_EVENT *event,
														  _out_ XLOCATOR			 *pEvent_ref)
{
	XSTATUS	status;

	pEvent_ref->locator_type = XLOCATOR_TYPE_EVENT_XSI;
	status = XMW_LOCATOR_EVENT_Copy (&pEvent_ref->type.event, event);
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_  const XLOCATOR *event,
									              _out_ XLOCATOR_EVENT *pEvent_ref)
{
	XSTATUS	status;

	status = XMW_LOCATOR_EVENT_Copy (pEvent_ref, &event->type.event);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsSame (_in_  const XLOCATOR_EVENT	*pFirst_locator,
										  _in_  const XLOCATOR_EVENT	*pSecond_locator,
										  _out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_IsSame)

	if ( (pFirst_locator->tag == pSecond_locator->tag) &&
	 	 (pFirst_locator->event_id[0] == pSecond_locator->event_id[0]) &&
		 (pFirst_locator->event_id[1] == pSecond_locator->event_id[1]) &&
		 (pFirst_locator->channel_key[0] == pSecond_locator->channel_key[0]) &&
		 (pFirst_locator->channel_key[1] == pSecond_locator->channel_key[1]) &&
		 (pFirst_locator->service_list_id[0] == pSecond_locator->service_list_id[0]) &&
		 (pFirst_locator->service_list_id[1] == pSecond_locator->service_list_id[1]) )
	{
		*pIs_same = XTRUE;
	}
	else
	{
		*pIs_same = XFALSE;
	}

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsLegal(_in_  XLOCATOR_EVENT	*pLocator,
										  _out_ XBOOL			*pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_IsLegal)

	if ( (pLocator->tag == XLOCATOR_TAG_LIVE_XSI) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_SERVICE) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_SVLX) ||
		 (pLocator->tag == XLOCATOR_TAG_XSI_SI_REQUEST) ||
		 (pLocator->tag == XLOCATOR_TAG_LIVE_XSI_EPG_TX) )
	{
		*pIs_legal = XTRUE;
	}
	else
	{
		*pIs_legal = XFALSE;
	}

	return (XSTATUS_OK);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Copy (_out_ XLOCATOR_EVENT		*pDest_locator,
										_in_  const XLOCATOR_EVENT	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Copy)

	pDest_locator->tag = pSource_locator->tag;
	pDest_locator->event_id[0] = pSource_locator->event_id[0];
	pDest_locator->event_id[1] = pSource_locator->event_id[1];
	pDest_locator->channel_key[0] = pSource_locator->channel_key[0];
	pDest_locator->channel_key[1] = pSource_locator->channel_key[1];
	pDest_locator->service_list_id[0] = pSource_locator->service_list_id[0] ;
	pDest_locator->service_list_id[1] = pSource_locator->service_list_id[1];

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IsSameService(_in_	const XLOCATOR_EVENT	*pFirst_locator,
										  _in_	const XLOCATOR_EVENT	*pSecond_locator,
										  _out_ XBOOL					*pIs_same_service)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSameService)
    XSTATUS status = XSTATUS_OK;
    XUSHORT temp1,temp2;

    *pIs_same_service = XFALSE;
    switch (pFirst_locator->tag)
    {
        case XLOCATOR_TAG_LIVE_DVB_SI:
        case XLOCATOR_TAG_LIVE_DVB_SI_SERVICE:
        case XLOCATOR_TAG_LIVE_XSI_EPG_TX:
        case XLOCATOR_TAG_LIVE_XSI:
        case XLOCATOR_TAG_LIVE_XSI_SERVICE:
        case XLOCATOR_TAG_LIVE_XSI_SVLX:
            XTwoBytesToUshort(&temp1,pFirst_locator->channel_key);
            XTwoBytesToUshort(&temp2,pSecond_locator->channel_key);
            if(temp1==temp2)
            {
                XTwoBytesToUshort(&temp1,pFirst_locator->service_list_id);
                XTwoBytesToUshort(&temp2,pSecond_locator->service_list_id);
                if(temp1==temp2)
                   *pIs_same_service = XTRUE;
            }
            break;

        default:
            status = XSTATUS_PARAM_ERROR;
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
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFile)
	XSTATUS	status;

	status = XMW_LOCATOR_FILE_Make(file_name, file_open_type, &pFile_ref->type.file);
	XERR_GO_P(status, XSTATUS_OK);
	pFile_ref->locator_type = XLOCATOR_TYPE_FILE;

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadFile(_in_	const XLOCATOR	*file_ref,
                                     _out_	XUCHAR			*pFile_open_type,
                                     _out_	XDATA			*pFile_name)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadFile)
	XSTATUS	status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(file_ref->locator_type, XLOCATOR_TYPE_FILE);
	status = XMW_LOCATOR_FILE_Read(&file_ref->type.file, pFile_open_type, pFile_name);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Make(_in_  const XCDATA	*file_name,
									  _in_  XUCHAR			file_open_type,
									  _out_ XLOCATOR_FILE	*pFile_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_Make)
	XSTATUS	status = XSTATUS_ERROR;

	XERR_GO(file_name->length < MAX_EVENT_FILE_NAME);
	status = XSTATUS_OK;

	pFile_ref->tag = (XUCHAR)(XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + file_open_type - 1);
	strncpy((XCHAR*)(pFile_ref->file_name), file_name->data, file_name->length);
	pFile_ref->file_name[file_name->length] = '\0';

	XDEBUG_EXIT_POINT;
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Read(_in_  const XLOCATOR_FILE *file_ref,
									   _out_ XUCHAR				 *pFile_open_type,
									   _out_ XDATA				 *pFile_name)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_Read)
	XSTATUS	status = XSTATUS_ERROR;

	pFile_name->length = strlen(pFile_name->data);
	XERR_AB(pFile_name->length <= MAX_EVENT_FILE_NAME);
	status = XSTATUS_OK;

    strncpy(pFile_name->data, (XUCHAR*)(file_ref->file_name), MAX_EVENT_FILE_NAME);
    *pFile_open_type = (XUCHAR)( (file_ref->tag) - XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE + 1);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorFile(_in_  const XLOCATOR_FILE	*pFile,
											    _out_ XLOCATOR				*pXloc)
{
	XSTATUS	status;

	pXloc->locator_type = XLOCATOR_TYPE_FILE;
	status = XMW_LOCATOR_FILE_Copy(&pXloc->type.file, pFile);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_  const XLOCATOR	*pXloc,
										          _out_ XLOCATOR_FILE	*pFile)
{
	XSTATUS	status = XSTATUS_PARAM_ERROR;

	if (pXloc->locator_type == XLOCATOR_TYPE_FILE)
	{
		status = XMW_LOCATOR_FILE_Copy(pFile, &pXloc->type.file);
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_IsSame (_in_  const XLOCATOR_FILE	*pFirst_locator,
										 _in_  const XLOCATOR_FILE	*pSecond_locator,
										 _out_ XBOOL				*pIs_same)
{
	if ( (pFirst_locator->tag == pSecond_locator->tag) &&
		 (strcmp(pFirst_locator->file_name ,pSecond_locator->file_name) == 0) )
	{
		*pIs_same = XTRUE;
	}
	else
	{
		*pIs_same = XFALSE;
	}

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_IsLegal)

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

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Copy(_out_ XLOCATOR_FILE		*pDest_locator,
									  _in_  const XLOCATOR_FILE	*pSource_locator)
{
	pDest_locator->tag = pSource_locator->tag;
	strncpy(pDest_locator->file_name, pSource_locator->file_name, MAX_EVENT_FILE_NAME);

	return (XSTATUS_OK);
}

/*****************************************************************************/
/*************************** Decoder Functions *******************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeDecoder)

	pDecoder_locator->locator_type	   = XLOCATOR_TYPE_DECODER;
	pDecoder_locator->type.decoder.tag = XLOCATOR_TAG_DECODER;
	pDecoder_locator->type.decoder.decoder_id = decoder_id;

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadDecoder(_in_	const XLOCATOR	*decoder_locator,
										_out_	XULONG			*pDecoder_id)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadDecoder)
    XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(decoder_locator->locator_type, XLOCATOR_TYPE_DECODER);
	status = XSTATUS_OK;
	*pDecoder_id = decoder_locator->type.decoder.decoder_id;

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG		decoder_id,
										 _out_ XLOCATOR_DECODER	*pDecoder_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Make)

	pDecoder_locator->tag = XLOCATOR_TAG_DECODER;
	pDecoder_locator->decoder_id = decoder_id;

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Read (_in_  const XLOCATOR_DECODER	*decoder_locator,
								          _out_ XULONG					*pDecoder_id)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Read)

	*pDecoder_id = decoder_locator->decoder_id;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_  const XLOCATOR_DECODER *pDecoder,
												   _out_ XLOCATOR				*pXloc)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorDecoder)

	pXloc->locator_type	    = XLOCATOR_TYPE_DECODER;
	pXloc->type.decoder.tag = XLOCATOR_TAG_DECODER;
	pXloc->type.decoder.decoder_id = pDecoder->decoder_id;

	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_  const XLOCATOR	*pXloc,
													 _out_ XLOCATOR_DECODER	*pDecoder)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_MakeFromLocator)
    XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(pXloc->locator_type, XLOCATOR_TYPE_DECODER);
	status = XSTATUS_OK;
	
	pDecoder->tag = XLOCATOR_TAG_DECODER;
	pDecoder->decoder_id = pXloc->type.decoder.decoder_id;
	
	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_IsSame (_in_  const XLOCATOR_DECODER	*pFirst_locator,
											_in_  const XLOCATOR_DECODER	*pSecond_locator,
											_out_ XBOOL						*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_IsSame)

	*pIs_same = ( (pFirst_locator->decoder_id == pSecond_locator->decoder_id) &&
				  (pFirst_locator->tag == pSecond_locator->tag) ) ? XTRUE : XFALSE;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_IsLegal)

	*pIs_legal = (pLocator->tag == XLOCATOR_TAG_DECODER) ? XTRUE : XFALSE;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_DECODER_Copy(_out_ XLOCATOR_DECODER			*pDest_locator,
										 _in_  const XLOCATOR_DECODER	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Copy)
    XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(pSource_locator->tag, XLOCATOR_TAG_DECODER);
	status = XSTATUS_OK;
	pDest_locator->tag		  = pSource_locator->tag;
	pDest_locator->decoder_id = pSource_locator->decoder_id;

	XDEBUG_EXIT_POINT;
	return (status);
}

/*****************************************************************************/
/**************************** Null Functions *********************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeNull(_out_ XLOCATOR    *pNull_locator)
{
    XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeNull)

	pNull_locator->locator_type		 = XLOCATOR_TYPE_NULL;
	XLOCATOR_NULL_TAG(pNull_locator) = XLOCATOR_TAG_NULL;

    return (XSTATUS_OK);
}

/*****************************************************************************/
/************************** IP Program Functions *****************************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeIpProgram(_in_  MW_IP_PROGRAM_REF mw_ip_program_ref,
										  _out_ XLOCATOR          *pIp_program_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeIpProgram)
	XSTATUS	status;

    pIp_program_ref->locator_type = XLOCATOR_TYPE_IP_PROGRAM;
	status = XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_program_ref, &(pIp_program_ref->type.ip_program));

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_ReadIpProgram(_in_	const XLOCATOR		*pIp_program_ref,
										  _out_ MW_IP_PROGRAM_REF	*pMw_ip_program_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadIpProgram)
	XSTATUS status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(pIp_program_ref->locator_type, XLOCATOR_TYPE_IP_PROGRAM);
	status = XMW_LOCATOR_IP_PROGRAM_Read(&(pIp_program_ref->type.ip_program), pMw_ip_program_ref);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(_in_  MW_IP_PROGRAM_REF		mw_ip_program_ref,
											_out_ XLOCATOR_IP_PROGRAM	*pIp_program_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Make)
	XSTATUS	status = XSTATUS_OK;
    int     length = 0;
	
    pIp_program_ref->tag = mw_ip_program_ref.tag;

    if (mw_ip_program_ref.tag == XLOCATOR_TYPE_IP_PROGRAM_ID)
    {
        XUshortToTwoBytes (pIp_program_ref->data.ip_program_id.catalogue_id,       mw_ip_program_ref.data.ip_program_id.catalogue_id);
        XUlongToFourBytes (pIp_program_ref->data.ip_program_id.group_programme_id, mw_ip_program_ref.data.ip_program_id.group_programme_id);
        XUlongToFourBytes (pIp_program_ref->data.ip_program_id.programme_id,       mw_ip_program_ref.data.ip_program_id.programme_id); 
    }
    else if (mw_ip_program_ref.tag == XLOCATOR_TYPE_IP_PROGRAM_URI)
    {
        length = strlen(mw_ip_program_ref.data.uri);
        if ( length < MAX_URI_LEN)
		{
            strncpy((XCHAR*)(pIp_program_ref->data.uri), mw_ip_program_ref.data.uri, length);
            pIp_program_ref->data.uri[length] = '\0';
        }
        else
        {
            status = XSTATUS_PARAM_ERROR;
        }          
    }
    else
    {
        status = XSTATUS_PARAM_ERROR;
    }

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Read(_in_  const XLOCATOR_IP_PROGRAM	*pIp_program_ref,
											_out_ MW_IP_PROGRAM_REF			*pMw_ip_program_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Read)
    XSTATUS status = XSTATUS_OK;

    pMw_ip_program_ref->tag = pIp_program_ref->tag;
    
	if (pIp_program_ref->tag == XLOCATOR_TYPE_IP_PROGRAM_ID)
	{
		XTwoBytesToUshort (&(pMw_ip_program_ref->data.ip_program_id.catalogue_id),	     pIp_program_ref->data.ip_program_id.catalogue_id);
		XFourBytesToUlong (&(pMw_ip_program_ref->data.ip_program_id.group_programme_id), pIp_program_ref->data.ip_program_id.group_programme_id);
		XFourBytesToUlong (&(pMw_ip_program_ref->data.ip_program_id.programme_id),		 pIp_program_ref->data.ip_program_id.programme_id);
	}
	else if (pIp_program_ref->tag == XLOCATOR_TYPE_IP_PROGRAM_URI)
	{
		if (strlen(pIp_program_ref->data.uri) > MAX_URI_LEN) 
		{
			/* The Xlocator is corrupted */
			status = XSTATUS_ERROR;
		}
		else
		{
			strncpy(pMw_ip_program_ref->data.uri, (XUCHAR*)(pIp_program_ref->data.uri), MAX_URI_LEN);
		}
	}
	else 
	{
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(_in_  const XLOCATOR_IP_PROGRAM	*pIp_program,
													 _out_ XLOCATOR						*pIp_program_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorIpProgram)
    XSTATUS status;

	pIp_program_ref->locator_type	                 = XLOCATOR_TYPE_IP_PROGRAM;
    status = XMW_LOCATOR_IP_PROGRAM_Copy(&pIp_program_ref->type.ip_program, pIp_program);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(_in_  const XLOCATOR	     *pIp_program,
													   _out_ XLOCATOR_IP_PROGRAM *pIp_program_ref)
{
    XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_MakeFromLocator)
	XSTATUS	status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(pIp_program->locator_type, XLOCATOR_TYPE_IP_PROGRAM);
	status = XMW_LOCATOR_IP_PROGRAM_Copy(pIp_program_ref, &pIp_program->type.ip_program);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame(_in_  const XLOCATOR_IP_PROGRAM	*pFirst_ip_program,
											  _in_  const XLOCATOR_IP_PROGRAM	*pSecond_ip_program,
											  _out_ XBOOL						*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_IsSame)
    XSTATUS status = XSTATUS_OK;

	if (pFirst_ip_program->tag == XLOCATOR_TYPE_IP_PROGRAM_URI)
	{
		if ( (pFirst_ip_program->tag == pSecond_ip_program->tag) &&
			(strcmp(pFirst_ip_program->data.uri ,pSecond_ip_program->data.uri) == 0) )
		{
			*pIs_same = XTRUE; 
		}
		else
		{
			*pIs_same = XFALSE; 
		}
	}
	else if (pFirst_ip_program->tag == XLOCATOR_TYPE_IP_PROGRAM_ID)
	{
		if ( (pFirst_ip_program->tag == pSecond_ip_program->tag) &&
			 (pFirst_ip_program->data.ip_program_id.catalogue_id[0]		  == pSecond_ip_program->data.ip_program_id.catalogue_id[0]) &&
			 (pFirst_ip_program->data.ip_program_id.catalogue_id[1]		  == pSecond_ip_program->data.ip_program_id.catalogue_id[1]) &&
			 (pFirst_ip_program->data.ip_program_id.group_programme_id[0] == pSecond_ip_program->data.ip_program_id.group_programme_id[0]) &&
			 (pFirst_ip_program->data.ip_program_id.group_programme_id[1] == pSecond_ip_program->data.ip_program_id.group_programme_id[1]) &&
			 (pFirst_ip_program->data.ip_program_id.group_programme_id[2] == pSecond_ip_program->data.ip_program_id.group_programme_id[2]) &&
			 (pFirst_ip_program->data.ip_program_id.group_programme_id[3] == pSecond_ip_program->data.ip_program_id.group_programme_id[3]) &&
			 (pFirst_ip_program->data.ip_program_id.programme_id[0]       == pSecond_ip_program->data.ip_program_id.programme_id[0]) &&
			 (pFirst_ip_program->data.ip_program_id.programme_id[1]       == pSecond_ip_program->data.ip_program_id.programme_id[1]) &&
			 (pFirst_ip_program->data.ip_program_id.programme_id[2]       == pSecond_ip_program->data.ip_program_id.programme_id[2]) &&
			 (pFirst_ip_program->data.ip_program_id.programme_id[3]       == pSecond_ip_program->data.ip_program_id.programme_id[3]) )  
		{
			*pIs_same = XTRUE; 
		}
		else
		{
			*pIs_same = XFALSE; 
		} 
	}
	else
	{
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal(_in_  const XLOCATOR_IP_PROGRAM	*pIp_program_locator,
											   _out_ XBOOL						*pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_IsLegal)

    *pIs_legal = XTRUE;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy (_out_ XLOCATOR_IP_PROGRAM		    *pDest_locator,
											 _in_  const XLOCATOR_IP_PROGRAM	*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Copy)
	XSTATUS	status = XSTATUS_OK;

    pDest_locator->tag = pSource_locator->tag;

    if (pSource_locator->tag == XLOCATOR_TYPE_IP_PROGRAM_ID)
    {
        pDest_locator->data.ip_program_id.catalogue_id[0]    = pSource_locator->data.ip_program_id.catalogue_id[0];
        pDest_locator->data.ip_program_id.catalogue_id[1]    = pSource_locator->data.ip_program_id.catalogue_id[1];
        pDest_locator->data.ip_program_id.group_programme_id[0] = pSource_locator->data.ip_program_id.group_programme_id[0];
        pDest_locator->data.ip_program_id.group_programme_id[1] = pSource_locator->data.ip_program_id.group_programme_id[1];
        pDest_locator->data.ip_program_id.group_programme_id[2] = pSource_locator->data.ip_program_id.group_programme_id[2];
        pDest_locator->data.ip_program_id.group_programme_id[3] = pSource_locator->data.ip_program_id.group_programme_id[3];
        pDest_locator->data.ip_program_id.programme_id[0]       = pSource_locator->data.ip_program_id.programme_id[0];
        pDest_locator->data.ip_program_id.programme_id[1]       = pSource_locator->data.ip_program_id.programme_id[1];
        pDest_locator->data.ip_program_id.programme_id[2]       = pSource_locator->data.ip_program_id.programme_id[2];
        pDest_locator->data.ip_program_id.programme_id[3]       = pSource_locator->data.ip_program_id.programme_id[3];
    }
    else if (pSource_locator->tag == XLOCATOR_TYPE_IP_PROGRAM_URI)
    {
        strncpy(pDest_locator->data.uri, pSource_locator->data.uri, MAX_URI_LEN);
    }
    else
    {
        status = XSTATUS_PARAM_ERROR;        
    }

	return (status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XMW_LOCATOR_IsSameTransportStream (_in_ const XLOCATOR_EVENT *locator1, 
                                                   _in_ const XLOCATOR_EVENT *locator2, 
                                                   _out_ XBOOL *isSame)
{	
#ifdef RCM_TESTS
	*isSame = isSameTransportStream;
	return X_OK;
#else
	/* TBD */
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSameTransportStream)
	XDEBUG_ASSERT_ZERO("Not supported yet");
	return(0);
#endif
}

#ifdef RCM_TESTS
PUBFUNC void GMS_LOCATOR_SetIsSameTransportStream(XBOOL isSame)
{
	isSameTransportStream = isSame;
}
#endif

/*****************************************************************************/
/***********************	internal functions		   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a two bytes to an unsigned short.
  \Parameters:
      \- val : The unsigned short (output parameter).
      \- bts : The two bytes (input parameter).
  \Returns:  none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTwoBytesToUshort)

    *val = (XUSHORT)((bts[0]<<8) + bts[1]);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a four bytes to an unsigned long.
  \Parameters:
      \- val : The unsigned long (output parameter).
      \- bts : The four bytes (input parameter).
  \Returns:  none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XFourBytesToUlong)

    *val = (XULONG)(((XULONG)bts[0]<<24) +
					((XULONG)bts[1]<<16) +
					((XULONG)bts[2]<<8 ) +
					(XULONG)bts[3]);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val)
/*!<
  \Description: Separate an unsigned short to two bytes
  \Parameters:
      \- bts : The two bytes (output parameter).
      \- val : The unsigned short (input parameter).
  \Returns:  none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUshortToTwoBytes)

	bts[0] = (val & 0xFF00) >> 8;
	bts[1] = (val & 0x00FF);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val)
/*!<
  \Description: Separate an unsigned long to four bytes.
  \Parameters:
      \- bts : The four bytes (output parameter).
      \- val : The unsigned long (input parameter).
  \Returns:  none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUlongToFourBytes)

	bts[0] = (XUCHAR) ((val & 0xFF000000) >> 24);
	bts[1] = (XUCHAR) ((val & 0x00FF0000) >> 16);
    bts[2] = (XUCHAR) ((val & 0x0000FF00) >> 8);
    bts[3] = (XUCHAR)  (val & 0x000000FF) ;
}

