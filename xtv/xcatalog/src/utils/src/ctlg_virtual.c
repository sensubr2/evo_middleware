/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog virtual properties module
							handle catalog management of virtual properties

  ===========================================================================
  VSS file:    $Workfile: ctlg_virtual.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 10/26/06 18:04 $    $Modtime: 10/26/06 18:04 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "rb.h"
#include "plugin_ipvod.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef E_XCATALOG_PROP_IS_EPG_VIEWED

PRVFUNC XSTATUS	CATALOG_CalcIsEPGViewed(_in_ XCATHANDLE cat_handle,	
										_in_ XPROGHANDLE prog_handle,
										_out_ XBOOL *val);

#endif /* E_XCATALOG_PROP_IS_EPG_VIEWED */

PRVFUNC XSTATUS	CATALOG_CalcEventBookingStat(_in_ XCATHANDLE cat_handle,	
									   _in_ XPROGHANDLE prog_handle,
									   _out_ XULONG *val);

PRVFUNC XSTATUS CATALOG_CalcEventTotalSize(_in_ XCATHANDLE cat_handle, 
										_in_ XPROGHANDLE prog_handle,
										_out_ XULONG *val);

PRVFUNC XSTATUS CATALOG_CalcIsDownloadEvent(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val);               

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK

PRVFUNC XSTATUS CATALOG_CalcIsReadyForPlayback(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val);               
#endif 

#ifdef E_XCATALOG_PROP_IS_READY_FOR_STREAMING

PRVFUNC XSTATUS CATALOG_CalcIsReadyForStreaming(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val);               
#endif 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropBoolean(_in_ XCATHANDLE cat_handle,	
											_in_ XPROGHANDLE prog_handle,
											_in_ XCATALOG_PROP prop_num,
											_out_ XBOOL *val)
{

	XSTATUS	stat = X_OK;    /* function return status */
	
	if (stat == X_OK) {
		switch (prop_num) {

        case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:                                 
            stat = CATALOG_CalcIsDownloadEvent(cat_handle, prog_handle,val);     
            break;                                                               

#ifdef E_XCATALOG_PROP_IS_EPG_VIEWED
		case E_XCATALOG_PROP_IS_EPG_VIEWED:
			stat = CATALOG_CalcIsEPGViewed(cat_handle,prog_handle,val);
			break;
#endif /* E_XCATALOG_PROP_IS_EPG_VIEWED */

	
#ifdef E_XCATALOG_PROP_IS_REMOTE_BOOKING
		case E_XCATALOG_PROP_IS_REMOTE_BOOKING:
			stat = APPFUNC_CalcIsRembook(cat_handle,prog_handle,val);
			break;
#endif /* E_XCATALOG_PROP_IS_REMOTE_BOOKING */

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK
		case E_XCATALOG_PROP_READY_FOR_PLAYBACK:
			stat = CATALOG_CalcIsReadyForPlayback(cat_handle,prog_handle,val);
			break;
#endif 

#ifdef E_XCATALOG_PROP_IS_READY_FOR_STREAMING
		case E_XCATALOG_PROP_IS_READY_FOR_STREAMING:
			stat = CATALOG_CalcIsReadyForStreaming(cat_handle,prog_handle,val);
			break;
#endif 

		default:
			/* Check if the virtual property calculated in the plug-ins*/
			stat = CTLG_PLUGINS_CalcVirtualProp(cat_handle, prog_handle, prop_num, 
												E_PROPUTILS_PROP_TYPE_BOOLEAN, (void*)val);
			/*stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("prop_num doesn't match any virtual property");*/
			break;
        } /* switch */
    } /* if */

	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropNumber(_in_ XCATHANDLE cat_handle,	
											  _in_ XPROGHANDLE prog_handle,
											  _in_ XCATALOG_PROP prop_num,
											  _out_ XULONG *val)
{

	XSTATUS		stat = X_OK;    /* function return status */

	if (stat == X_OK) {

		switch (prop_num) {

		case E_XCATALOG_PROP_EVENT_BOOKING_STATUS:
			stat = CATALOG_CalcEventBookingStat(cat_handle,prog_handle,val);
			break;
		case E_XCATALOG_PROP_TOTAL_SIZE_KB:
			stat = CATALOG_CalcEventTotalSize(cat_handle,prog_handle,val);
			break;
		default:
			/* Check if the virtual property calculated in the plug-ins*/
			stat = CTLG_PLUGINS_CalcVirtualProp(cat_handle, prog_handle, prop_num, 
												E_PROPUTILS_PROP_TYPE_NUMBER, (void*)val);
			/*stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("prop_num doesn't match any virtual property");*/
			break;
		}
	}

	return stat;

}

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropData(_in_ XCATHANDLE cat_handle,	
											_in_ XPROGHANDLE prog_handle,
											_in_ XCATALOG_PROP prop_num,
											_out_ XDATA *data)
{

	XSTATUS	stat = X_OK;    /* function return status */

	if (stat == X_OK) {

		switch (prop_num) {

		case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:
			if(stat == X_OK){
				stat = CATALOG_CalcIpVodLoc(cat_handle,prog_handle,data);
			}
			break;

		default:
			/* Check if the virtual property calculated in the plug-ins*/
			stat = CTLG_PLUGINS_CalcVirtualProp(cat_handle, prog_handle, prop_num, 
												E_PROPUTILS_PROP_TYPE_DATA, (void*)data);
			/*stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("prop_num doesn't match any virtual property");*/
			break;
		}
	}

	return stat;

}

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropString(_in_ XCATHANDLE cat_handle,	
											  _in_ XPROGHANDLE prog_handle,
											  _in_ XCATALOG_PROP prop_num,
											  _out_ XUCHAR         *str)
{

	XSTATUS		stat = X_OK;    /* function return status */

	if (stat == X_OK) {

		switch (prop_num) {
			/* Currently there is no String virtual property */
		default:
			/* Check if the virtual property calculated in the plug-ins*/
			stat = CTLG_PLUGINS_CalcVirtualProp(cat_handle, prog_handle, prop_num, 
												E_PROPUTILS_PROP_TYPE_STRING, (void*)str);
			/*stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("prop_num doesn't match any virtual property");*/
			break;
		}
	}

	return stat;
}

/*===========================================================================================
 PRIVATE FUNCTIONS
===========================================================================================*/
#ifdef E_XCATALOG_PROP_IS_EPG_VIEWED

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	CATALOG_CalcIsEPGViewed(_in_ XCATHANDLE cat_handle,	
									   _in_ XPROGHANDLE prog_handle,
									   _out_ XBOOL *val)
/*!<
  \Description: calculate if event considered as 'EPG Viewed'
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XBOOL is_ipvod = XFALSE;
	XBOOL is_viewed = XFALSE;
	XBOOL is_ca_viewed = XFALSE;
	XBOOL is_primary_viewed = XFALSE;

	if (stat==X_OK)	{
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_ipvod);
	}
	
	if (stat==X_OK)	{
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,&is_viewed);
	}

	if (stat==X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_CA_VIEWED,&is_ca_viewed);
	}

#ifdef E_XCATALOG_PROP_IS_PRIMARY_VIEWED 
	if (stat==X_OK)	{
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_PRIMARY_VIEWED,&is_primary_viewed);
	}
#endif /* E_XCATALOG_PROP_IS_PRIMARY_VIEWED */

	if (stat==X_OK)	
	{
		if(is_ipvod == XFALSE) 
		{
			if ((is_viewed == XTRUE) || (is_ca_viewed == XTRUE)) 
			{
				*val = XTRUE;
			} 
			else 
			{
				*val = XFALSE;
			}
		}
		else /* it's ipvod item */
		{ 
			*val = is_primary_viewed;
		}
	}

	return stat;
}
#endif /* E_XCATALOG_PROP_IS_EPG_VIEWED */


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	CATALOG_CalcEventBookingStat(_in_ XCATHANDLE cat_handle,	
									   _in_ XPROGHANDLE prog_handle,
									   _out_ XULONG *event_status)
/*!<
  \Description: Calculate event booking status.
				Check if need to refer RB event status or the regular event_status property.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_CalcEventBookingStat)
	XSTATUS			stat = X_OK;
	XBOOL			UseRBStatus = XFALSE;
	XCATALOG_PROP	prop_num = XCATALOG_PROP_ILLEGAL;

	if(stat == X_OK){
		stat = RB_UseRbEventStatus(cat_handle, prog_handle, &UseRBStatus);
	}

	if(stat == X_OK){
		if(UseRBStatus == XTRUE){
			XDEBUG_HIGH_REPORT_0(0u,"Using RB_BOOKING_STATUS");
			prop_num = E_XCATALOG_PROP_RB_BOOKING_STATUS;
		}
		else {
			prop_num = E_XCATALOG_PROP_EVENT_STATUS;
	}
	}
	
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, event_status);
	}

	return stat;	
}

PRVFUNC XSTATUS CATALOG_CalcEventTotalSize(_in_ XCATHANDLE cat_handle, 
										_in_ XPROGHANDLE prog_handle,
										_out_ XULONG *val)
{

	XDEBUG_DEFINE_FUNC(CATALOG_CalcEventTotalSize)
	XSTATUS stat = X_OK;
	XULONG record_content_size = 0;
	XULONG transcode_content_size = 0;

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB, &record_content_size);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
	if(stat == X_OK)
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,&transcode_content_size);
#endif

	*val = record_content_size+transcode_content_size;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CalcIsDownloadEvent(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val)               
/*!<
  \Description: Calculate if the event is a download event,
                i.e. reaches the box by content import.
                Event is considered a Download event, if the property 
                E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS is set 
                (i.e. set to some value diffrent then 'undef')

  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_CalcIsDownloadEvent)

    XSTATUS   stat = X_OK;
    XULONG    downloadBookingStat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;

    *val = XFALSE;

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber( cat_handle,
                                       prog_handle,
                                       E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                       &downloadBookingStat);
    } /* if */

    if ((stat == X_OK) && (downloadBookingStat != E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL)) {
        *val = XTRUE;
    } /* if */

    return stat;
} /* CATALOG_CalcIsDownloadEvent */                                              

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CalcIsReadyForPlayback(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val)                             
/*!<
  \Description: Calculate if a PDL asset is ready for playback.
                The playback ready-ness is calculated by checking the actual size of the
                 file is greater than 25% of the expected size.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	XBOOL is_pdl = XFALSE;
	XULONG size_on_disk = 0;
	XULONG expected_size = 0;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	*val = XFALSE;
	
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT ,&is_pdl);
			
	if ((X_OK == stat) && (XTRUE == is_pdl))
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
		if((stat == X_OK) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED)) 
		{
			*val = XTRUE;
		}
		else
		{
			stat = CATALOG_GetProgramSizeInKB(cat_handle, prog_handle, &size_on_disk);

			if (X_OK == stat)
			{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &expected_size);
			}
		
			if((X_OK == stat) && ((double)size_on_disk > (double)(expected_size * (double) 0.25)))
			{
			*val = XTRUE;	
			}
		}
	}

	/* trying to read playback ready-ness for non PDL item, therefore return status as param_error */	
	else if (X_OK == stat)
	{
		stat = XSTATUS_PARAM_ERROR;
	}
	
	return stat;	
}
#endif /* E_XCATALOG_PROP_READY_FOR_PLAYBACK */


#ifdef E_XCATALOG_PROP_IS_READY_FOR_STREAMING
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CalcIsReadyForStreaming(  _in_ XCATHANDLE cat_handle,     
                                              _in_ XPROGHANDLE prog_handle,   
                                              _out_ XBOOL *val)                             
/*!<
  \Description: Calculate if a content is ready for streaming.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = XSTATUS_OK;
	XBOOL is_rb = XFALSE;
	XBOOL is_pdl = XFALSE;
	XBOOL is_fail = XFALSE;
	XTIME start_time = {0};
	XULONG book_status = 0;
	XULONG duration = 0;
	XTIME current_time = {0};
	
	*val = XFALSE;
	
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_FAILED,&is_fail);
				
	if ((XSTATUS_OK == stat) && (XFALSE == is_fail))
	{
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_pdl);
					
		if ((XSTATUS_OK == stat) && (XFALSE == is_pdl))
		{
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_REVIEW_BUFFER,&is_rb);
					
			if ((XSTATUS_OK == stat) && (XFALSE == is_rb))
			{
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, &book_status);

				if ((XSTATUS_OK == stat) && (E_XRECORD_BOOKING_STATUS_ENDED == book_status))
				{
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
					
					if(XSTATUS_OK == stat)
					{
						stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, &duration);
						
						if(XSTATUS_OK == stat)
						{
							stat = TDATE_GetCurrent(&current_time);

							if(XSTATUS_OK == stat)
							{
								if(1 == TDATE_Compare(current_time,TDATE_Add(start_time,duration)))
								{
									*val = XTRUE;
								}
							}
							else if(XSTATUS_NOT_AVAILABLE==stat)
							{
								/*
								 * Following code will be executed only when the box is booted without RF
								 * Allow to stream blindly
								 */
								*val = XTRUE;
							}
						}
					}
				}
			}
		}
		else if((XSTATUS_OK == stat) && (XTRUE == is_pdl))
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &book_status);
			
			if ((XSTATUS_OK == stat) && (E_XDOWNLOAD_BOOKING_STATUS_ENDED == book_status))
			{
				*val = XTRUE;
			}
		}
	}
	
	return stat;	
}
#endif /* E_XCATALOG_PROP_IS_READY_FOR_STREAMING */


