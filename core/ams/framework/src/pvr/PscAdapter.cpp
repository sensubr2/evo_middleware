#include <framework/inc/PscAdapter.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("PscAdapter.cpp");

/******************************************************
*
******************************************************/
XSTATUS PscAdapter::OpenCatalog(XFILTER_FUNC_TYPE filter)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::OpenCatalog");

	if(XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME) != 0){
		AMS_DEBUG_ERROR(("XCATALOG_Open failed\n"));
		return X_ERROR;
	}

	if (filter != E_XFILTER_NONE){
		if (XCATALOG_FilterSortType (catHandle_, filter, E_XSORT_TIME) != 0){
		   AMS_DEBUG_ERROR(("XCATALOG_FilterSortType failed\n"));
		   return X_ERROR;
		}
	}

	if (XCATALOG_SetClient(catHandle_ ,clientId_) != 0){
		AMS_DEBUG_ERROR(("XCATALOG_SetClient failed\n"));
		return X_ERROR;
	}

	AMS_DEBUG_TRACE(("succeed\n"));
	return X_OK;
}

/******************************************************
*
******************************************************/
unsigned char PscAdapter::IsReviewBuffer()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::IsReviewBuffer");

	XBOOL is_review_buffer = XFALSE;

	XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer);
	AMS_DEBUG_TRACE(("IsReviewBuffer = %s\n", ((is_review_buffer==XFALSE)?"false":"true")));

	return (unsigned char)is_review_buffer;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetBookingType()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetBookingType");

	long booking_type = (long)F_AMS_XBOOKING_TYPE_UNDEF;

#ifdef REPORT_BOOKING_TYPE_FEATURE
	XULONG	data = 0;
	XSTATUS	stat = X_OK;

	stat = XCATALOG_GetPropNumber( catHandle_, progHandle_, E_XCATALOG_PROP_BOOKING_TYPE, &data );

	if( X_OK == stat )
	{
		if( data & F_XBOOKING_TYPE_EXPLICIT )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_EPG;
		}
		if( data & F_XBOOKING_TYPE_BOOKABLE_PROMOS )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_BOOKABLE_PROMOS;
		}
		if( data & F_XBOOKING_TYPE_PUSH )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_XPUSH;
		}
		if( data & F_XBOOKING_TYPE_SERIES )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_SERIES_LINK;
		}
		if( data & F_XBOOKING_TYPE_REMBOOK )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_REMOTE_BOOKING;
		}
		if( data & F_XBOOKING_TYPE_IXTV )
		{
			booking_type |= F_AMS_XBOOKING_TYPE_IXTV;
		} 
		/*	F_XBOOKING_TYPE_UNDEF	F_XBOOKING_TYPE_RECURRING	F_XBOOKING_TYPE_PULL
			F_XBOOKING_TYPE_FIND	F_XBOOKING_TYPE_OPTIONAL	F_XBOOKING_TYPE_LAST	*/

		AMS_DEBUG_TRACE(("AMS: PSC booking type = 0X%08x, AMS booking type = %d\n", data, booking_type));
	}
	else
	{
		AMS_DEBUG_TRACE(("AMS: ERROR! Get booking type failed, stat = %d\n", stat));

	} 

#endif /* REPORT_BOOKING_TYPE_FEATURE */

	return booking_type;
}
/******************************************************
*
******************************************************/
unsigned char PscAdapter::IsPDLEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::IsPDLEvent");

	XBOOL is_pdl_event = XFALSE;
	
#ifdef XTVSER_FEATURE_PDL
	XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &is_pdl_event);
	AMS_DEBUG_TRACE(("IsPDLEvent = %s\n", ((is_pdl_event==XFALSE)?"false":"true")));
#endif

	return (unsigned char)is_pdl_event; 
	
}


/******************************************************
*	long PscAdapter::GetCatChannelObjectId() this function moved to separate folder in order to support Core & OTV 
******************************************************/

/******************************************************
*
******************************************************/
long PscAdapter::GetCatRecordedTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatRecordedTime");

	XULONG recTime;

	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_RECORD_TIME, &recTime);
    
	AMS_DEBUG_TRACE(("Recorded Time = %d \n", recTime));
	return recTime;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatProgStartTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatProgStartTime");

	XULONG startTime;

	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_START_TIME, &startTime);

	AMS_DEBUG_TRACE(("Program Start Time = %d \n", startTime));
	return startTime;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatRecordedPosition()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatRecordedPosition");

	XTIME recPosition;

	XPVR_GetRecordTime(xconnection_ , &recPosition );
	AMS_DEBUG_TRACE(("recorded position = %d\n", recPosition.time ));

	return (long)recPosition.time;
	
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatSpeed()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatSpeed");

	long speed;

	XPVR_GetSpeed( xconnection_, &speed);
	AMS_DEBUG_TRACE(("Speed = 0x%08X\n", speed ));

	return getSpeedVal(speed);
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatSpeed(long speed)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatSpeed(long speed)");

	AMS_DEBUG_TRACE(("Speed = 0x%08X\n", speed ));
	
	return getSpeedVal(speed);
}

/******************************************************
*
******************************************************/
long PscAdapter::getSpeedVal(long speed)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::getSpeedVal");

	if ((speed > 120000) || (speed < -120000)) /* wrong value */
		return 0;

	AMS_DEBUG_TRACE(("SpeedVal = 0x%08X\n", speed ));
	return speed;
}

/******************************************************
*using XCONNECTION 
******************************************************/
XPROGRAM_ID PscAdapter::GetCatProgramId(XCONNECTION identifier)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatProgramId");

	progId_ = 0;
	if((XPVR_GetProgramId(identifier, &progId_)) != X_OK)
	{
		AMS_DEBUG_TRACE(("Program Id  not found (xconn %d)\n", identifier));
		return 0;
	}

	AMS_DEBUG_TRACE(("Program Id = %d \n", progId_));
	return progId_;
}

/******************************************************
*
******************************************************/
XSTATUS PscAdapter::SetIpLocatorEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetIpProgId");
	XBOOL is_ip_prog = XFALSE;
	XSTATUS ret = X_ERROR;
#ifdef AMS_WITH_IP_CLIENTS
	XLOCATOR_IP_PROGRAM xlocator;
	XDATA locator;
	locator.data = (XUCHAR *)&xlocator ;
	locator.length = sizeof(XLOCATOR_IP_PROGRAM);

	XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &is_ip_prog);
	if(is_ip_prog == XTRUE){
		XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, &locator);
		XMW_LOCATOR_IP_PROGRAM_Read( (XLOCATOR_IP_PROGRAM*)locator.data, &ip_locator_);
		AMS_DEBUG_TRACE(("ip_program_id = %d catalogue_id = %d group_id = %d\n", ip_locator_.data.ip_program_id.programme_id, ip_locator_.data.ip_program_id.catalogue_id, ip_locator_.data.ip_program_id.group_programme_id));
		ret = X_OK;
	}
#else
	ret = X_OK;
#endif 

	return ret;
}

/******************************************************
*
******************************************************/
XULONG PscAdapter::GetIpCatalogId()
{
#ifdef AMS_WITH_IP_CLIENTS
	return ip_locator_.data.ip_program_id.catalogue_id;
#else
	return 0;
#endif
}

/******************************************************
*
******************************************************/
XSTATUS PscAdapter::FindCatProgHandle(XPROGRAM_ID id)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscClient::FindCatProgHandle");

	progId_ = id;
	if (id == 0) return X_ERROR;

	SetProgramHandle(0);
	if((XCATALOG_FindById(catHandle_ , &progHandle_ , id)!= X_OK) || (progHandle_ == 0))
	{
		AMS_DEBUG_TRACE(("Program handle not found (Program ID %d)\n", id));
		return X_ERROR;
	}

	AMS_DEBUG_TRACE(("Program handle = %d \n", progHandle_));
	return X_OK;
}

/******************************************************
*
******************************************************/
void PscAdapter::FreeProgramHandle()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::FreeProgramHandle");

	XCATALOG_FreeProgramHandle(catHandle_ , progHandle_);
	xconnection_ = 0;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatDuration()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatDuration");

	XULONG Real_duration;
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_DURATION_REAL, &Real_duration);

	AMS_DEBUG_TRACE(("Program Duration = %d \n", Real_duration));

	return Real_duration;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatCimpDuration()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatCimpDuration");

	XULONG cimp_duration;
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_CIMP_DURATION , &cimp_duration);

	AMS_DEBUG_TRACE(("Asset Cimp Duration = %d \n", cimp_duration));

	return cimp_duration;
}
/******************************************************
*
******************************************************/
long PscAdapter::GetCatDownloadSizeInKb()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatCimpDuration");

	XULONG dl_size;
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_PROGRAM_SIZE_KB , &dl_size);

	AMS_DEBUG_TRACE(("Download Size in Kb = %d \n", dl_size));

	return dl_size;
}
/******************************************************
*
******************************************************/
long PscAdapter::GetCatFinalDownloadSizeInKb()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatCimpDuration");

	XLONG final_dl_size_h;
	XULONG final_dl_size_l;
	XI64 pVal, divisor, result;
	XI64SetLong(&divisor, 0, 1024u);

	XCATALOG_GetPropXI64(catHandle_ , progHandle_ , E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES , &pVal);
	XI64Div(&result, &pVal, &divisor);
	XI64GetLong(&result, &final_dl_size_h, &final_dl_size_l);

	if(final_dl_size_h != 0){
		final_dl_size_l = 0xFFFFFFFFU;
	}

	AMS_DEBUG_TRACE(("Final Download Size in Kb = %d \n", final_dl_size_l));

	return final_dl_size_l;
}
/******************************************************
*
******************************************************/
unsigned char PscAdapter::IsRecordBDL()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::IsReviewBuffer");

	XBOOL is_record_BDL = XFALSE;
#ifdef XTVSER_FEATURE_BDL /* tmp, delete ifdef after delivery BDL PVR to main */
	XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_STRATEGY_BDL, &is_record_BDL);
#endif /* XTVSER_FEATURE_BDL */
	AMS_DEBUG_TRACE(("IsRecordBDL( prog_id 0x%08X ) = %s\n", progId_, ((is_record_BDL==XFALSE)?"false":"true")));

	return (unsigned char)is_record_BDL;
}

/******************************************************
*
******************************************************/
unsigned char PscAdapter::IsXadsEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::IsXadsEvent");

unsigned char is_xads = 0;

#ifdef AMS_FEATURE_XADS
	F_XBOOKING_TYPE booking_type = F_XBOOKING_TYPE_UNDEF;

	XCATALOG_GetPropNumber( catHandle_, progHandle_, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type );
	if(booking_type & F_XBOOKING_TYPE_XADS)
		is_xads = 1;
#endif /* AMS_FEATURE_XADS */

	AMS_DEBUG_TRACE(("Program is_xads = %d \n", is_xads));

	return is_xads;

}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatUCRID()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatUCRID");
	
	XULONG UCRID = 0;
	
#ifdef XTVSER_FEATURE_BDL /* tmp, delete ifdef after delivery BDL PVR to main */
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_UCRID, &UCRID);
#endif /* XTVSER_FEATURE_BDL */
	
	AMS_DEBUG_TRACE(("Program UCRID = %d \n", UCRID));
	
	return UCRID;
}

/******************************************************
*
******************************************************/
char PscAdapter::GetCatAssetIdLen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatAssetIdLen");

	XULONG AssetIdLen = 0;
#ifdef DO_NOT_RESET_PDL_VALUES
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH , &AssetIdLen);
#endif	
	AMS_DEBUG_TRACE(("Program AssetIdLen = %d \n", AssetIdLen));

	return (char)AssetIdLen;
}

/******************************************************
*
******************************************************/
void PscAdapter::GetCatAssetId(char* data, char* data_len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatAssetId");

	XULONG AssetIdLen = 0;

	XDATA locator;

	locator.data = (XUCHAR *)data;
#ifdef DO_NOT_RESET_PDL_VALUES

	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH , &AssetIdLen);
	locator.length = AssetIdLen;
	*data_len = (char)AssetIdLen;

	XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_XTV_S_ASSET_ID, &locator);
#endif

	AMS_DEBUG_TRACE(("Asset Length %d Program AssetId = %s \n", AssetIdLen, data ));
}

/******************************************************
*
******************************************************/
char PscAdapter::GetCatGroupIdLen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetGroupIdLen");

	XULONG GroupIdLen = 0;
#ifdef DO_NOT_RESET_PDL_VALUES
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_GROUP_ID_LENGTH, &GroupIdLen);
#endif	
	AMS_DEBUG_TRACE(("Program GroupIdLen = %d \n", GroupIdLen));

	return (char)GroupIdLen;
}


/******************************************************
*
******************************************************/
void PscAdapter::GetGroupId(char* data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetGroupId");

	XULONG GroupIdLen = 0;
	XDATA locator;
	locator.data = (XUCHAR *)data;
#ifdef DO_NOT_RESET_PDL_VALUES
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_GROUP_ID_LENGTH , &GroupIdLen);
	locator.length = GroupIdLen;
	XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_GROUP_ID , &locator);
#endif
	AMS_DEBUG_TRACE(("Group Id Length %d Group Id = %s \n", GroupIdLen, data));
}

/******************************************************
*
******************************************************/
char PscAdapter::GetCatContentIdLen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetGroupIdLen");

	XULONG ContentIdLen = 0;
#ifdef DO_NOT_RESET_PDL_VALUES
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_CONTENT_ID_LENGTH , &ContentIdLen);
#endif	
	AMS_DEBUG_TRACE(("Program ContentIdLen = %d \n", ContentIdLen));

	return (char)ContentIdLen;
}


/******************************************************
*
******************************************************/
void PscAdapter::GetContentId(char* data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetGroupId");

	XULONG ContentIdLen = 0;
	XDATA locator;
	locator.data = (XUCHAR *)data;
#ifdef DO_NOT_RESET_PDL_VALUES
	XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_CONTENT_ID_LENGTH , &ContentIdLen);
	locator.length = ContentIdLen;
	XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_CONTENT_ID , &locator);
#endif
	AMS_DEBUG_TRACE(("Content Id Length %d Content Id = %s \n", ContentIdLen, data));
}


long PscAdapter::GetCatOffset()
{
	long offset;
	XPVR_GetPosition(xconnection_ , &offset );
	return offset; // offset value needs to be sent in milliseconds
}

unsigned long PscAdapter::GetCatLastViewedPosition()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatLastViewedPosition");

	XULONG last_viewed_position = 0;
	XCATALOG_GetPropNumber(catHandle_, progHandle_, E_XCATALOG_PROP_LAST_POSITION, &last_viewed_position);

	return (unsigned long)last_viewed_position;
}

