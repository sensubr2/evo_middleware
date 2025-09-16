/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: filter functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void XPUSHFILTER_MemcpyToLong (unsigned long * target,unsigned char * src);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_None (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){
	return XTRUE;
}
/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Prioritizer (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	F_XSIGNUP_VISIBILITY_FLAGS vis_flags;
	XULONG temp_long;
	XBOOL is_del=XFALSE;
	XBOOL is_temp=XFALSE;
	XBOOL ret=XFALSE;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	F_XBOOKING_TYPE signup_booking_type;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
	/*set row*/
	stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);

	if (stat==X_OK){
		stat=XSIGNUP_IsDel (signup_list_handle,signup_handle,&is_del);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	/*get vis flags*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,&temp_long);
		if (stat==X_OK){
			vis_flags=(F_XSIGNUP_VISIBILITY_FLAGS)temp_long;
		}
	}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	if(stat == X_OK)
	{
		stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,&signup_booking_type);
		signup_booking_type=(F_XBOOKING_TYPE)temp_long;
		if(signup_booking_type & F_XBOOKING_TYPE_CSER)
		{
			return XFALSE;
		}
	}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
	/*if should be in prioritizer , not deleted or temp*/
	if ((stat==X_OK)&&
		(vis_flags &F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER)&&
		(is_del==XFALSE)&&
		(is_temp==XFALSE)){
		ret=XTRUE;
	}
	return (ret);
}
/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Manrec (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){

	XBOOL ret=XFALSE;
#ifdef XPUSH_CONFIG_MANREC
	XSTATUS		   stat		 = X_OK;
	XBOOL		   is_manrec = XFALSE;
	XSIGNUP_HANDLE signup_handle;

	/*set row*/
	stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);
	/*get vis flags*/

	if (stat==X_OK){
		stat=MANREC_IsManrec (signup_list_handle,signup_handle,&is_manrec);
	}
	if ((stat==X_OK)&&(is_manrec==XTRUE)){
		ret=XTRUE;
	}
#endif /*XPUSH_CONFIG_MANREC*/
	return (ret);
}

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Push (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	XBOOL ret=XFALSE;
	XBOOL is_del=XFALSE;
	XULONG temp_long;
	F_XBOOKING_TYPE type;

	/*set row*/
	stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);
	/*get vis flags*/
	if (stat==X_OK){
		stat=XSIGNUP_IsDel(signup_list_handle,signup_handle,&is_del);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,&temp_long);
	}
	if (stat==X_OK){
		type=(F_XBOOKING_TYPE)temp_long;
	}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	if((stat==X_OK) && (type &F_XBOOKING_TYPE_CSER))
	{
		return XFALSE;
	}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
	if ((stat==X_OK)&&(is_del==XFALSE)&&(type &F_XBOOKING_TYPE_PUSH)){
		ret=XTRUE;
	}
	return (ret);
}
/*===========================================================================*/
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
PKGFUNC XBOOL XPUSHFILTER_NonExplicitDel (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){

	XSTATUS						 stat    = X_OK;
	XBOOL						 ret     = XFALSE;
	XBOOL						 is_temp = XFALSE;
	F_XSIGNUP_DELETION_FLAGS     deletion_flags = F_XSIGNUP_DELETION_FLAGS_NONE;
	F_XSIGNUP_VISIBILITY_FLAGS   vis_flags      = F_XSIGNUP_VISIBILITY_FLAGS_NONE;
	XSIGNUP_HANDLE				 signup_handle;
	XULONG						 temp_long;

	/* Set row */
	stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);

	/* Get visibility flags */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,&temp_long);
	}
	if (stat == X_OK)
	{
		vis_flags = (F_XSIGNUP_VISIBILITY_FLAGS)temp_long;
	}

	/* Get deletion flags */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,&temp_long);
	}
	if (stat == X_OK)
	{
		deletion_flags = (F_XSIGNUP_DELETION_FLAGS)temp_long;
	}
	/* Get Temporary prop */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}

	/* If to show this signup and allow viewer to set signup's properties. For skyLA
	   series are to be shown in a special series screen where the user is able to change
	   the series properties, in case it has not been deleted. i.e. expired or non expired */

	if ( (stat == X_OK) && (is_temp == XFALSE) &&
		 (vis_flags & F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER) &&
		 (!(deletion_flags & F_XSIGNUP_DELETION_FLAGS_EXPLICIT)) )

	{
		ret = XTRUE;
	}

	return (ret);
}
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_NonDel (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	//XULONG temp_long;
	XBOOL is_del=XFALSE;
	XBOOL is_temp=XFALSE;
	XBOOL ret=XFALSE;

	/*set row*/
	stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);

	if (stat==X_OK){
		stat=XSIGNUP_IsDel (signup_list_handle,signup_handle,&is_del);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	/*if should be in prioritizer , not deleted or temp*/
	if ((stat==X_OK)&&
		(is_del==XFALSE)&&
		(is_temp==XFALSE)){
		ret=XTRUE;
	}
	return (ret);
}
/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_FilterActiveSignups (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){
	XSTATUS		   stat   = X_OK;
	XBOOL		   ret    = XFALSE;
	XSIGNUP_HANDLE signup_handle;

	XULONG		   cridres_state = E_XPUSHCRDFSM_STATE_NONE;
	/*set row*/
	stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);

	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,&cridres_state);
	}
	if ( (stat == X_OK) && (cridres_state == E_XPUSHCRDFSM_STATE_IN_CRIDRES) )
	{
		ret = XTRUE;
	}
	return (ret);
}

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_FilterDynamic (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row){

	XDEBUG_DEFINE_FUNC(XPUSHFILTER_FilterDynamic)	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	XBOOL ret=XFALSE;
	XBOOL is_del=XFALSE;
	XULONG temp_ulong,filter_value;
	XSIGNUP_OBJ* this;							/*this object*/

	this=XSIGNUP_GetThis ();/*get our signup object*/

	/*set row*/
	stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row,&signup_handle);
	/*get vis flags*/

	if (stat==X_OK){
		stat=XSIGNUP_IsDel(signup_list_handle,signup_handle,&is_del);
	}
	if (stat==X_OK){
		switch(this->dynamic_filter_settings.prop_num)
		{
			/*Null terminated string*/
		case E_XSIGNUP_PROP_CRID:						/* XSTRING-Null-Terminated STRING STRINGSIZE - disk*/
		case E_XSIGNUP_PROP_SHORT_NAME:					/* XSTRING-string names*/
		case E_XSIGNUP_PROP_LONG_NAME:					/* XSTRING-string names-disk*/
			XDEBUG_ASSERT_ZERO("NOT SUPPORTED PROPERTY!");
			break;

			/*XDATA*/
		case E_XSIGNUP_PROP_PRIV_DATA_RAM:				/* XDATA-data size=XSIGNUP_PRIV_RAM_SIZE*/
		case E_XSIGNUP_PROP_PRIV_DATA_DISK:				/* XDATA-data size=XSIGNUP_PRIV_DISK_SIZE*/
			XDEBUG_ASSERT_ZERO("NOT SUPPORTED PROPERTY!");
			break;

			/*XULONG*/
			/*TODO: need to check for every property if it is a bitmask*/
		case E_XSIGNUP_PROP_BRANDING_ID:					/* XULONG-represnt signup logo*/
		case E_XSIGNUP_PROP_BOOKING_TIME:				/* XULONG - Time this crid was booked by the STB*/
		case E_XSIGNUP_PROP_EXPIRE_TIME:					/* XULONG - Time this entry will be removed from the DB*/
		case E_XSIGNUP_PROP_NUM_CONTENT:					/* XULONG-max num of content- a number*/
		case E_XSIGNUP_PROP_BOOKING_PRIORITY:			/* XULONG-booking priority*/
		case E_XSIGNUP_PROP_START_EXT:					/* XULONG-recording extention start in milli seconds*/
		case E_XSIGNUP_PROP_END_EXT:						/* XULONG-recording extention start in milli seconds*/
		case E_XSIGNUP_PROP_DISK_QUOTA:					/* XULONG-disk quota (user,network etc...)*/
		case E_XSIGNUP_PROP_HISTORY_STATE:				/* XULONG-history state of signup*/
			XDEBUG_ASSERT_ZERO("NOT SUPPORTED PROPERTY!");
			stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,this->dynamic_filter_settings.prop_num,&temp_ulong);
			if ( (stat==X_OK)&&
				(is_del==XFALSE) )
			{
				XPUSHFILTER_MemcpyToLong(&filter_value,this->dynamic_filter_settings.value);

				switch(this->dynamic_filter_settings.action)
				{
				case XSIGNUP_DYNAMIC_FILTER_COMPARE_EQUAL:
					if( filter_value == temp_ulong )
						ret=XTRUE;
					break;

				case XSIGNUP_DYNAMIC_FILTER_COMPARE_SMALLER:
					if( filter_value > temp_ulong )
						ret=XTRUE;
					break;

				case XSIGNUP_DYNAMIC_FILTER_COMPARE_BIGGER:
					if( filter_value < temp_ulong )
						ret=XTRUE;
					break;

				default:
					XDEBUG_ASSERT_ZERO("ACTION NOT FOUND!!!");
					break;
				}
			}
			break;

			/*XULONG bitmask*/
		case E_XSIGNUP_PROP_TYPE:						/* XULONG-one of:series,push,pull,reoccuring*/
			stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,this->dynamic_filter_settings.prop_num,&temp_ulong);
			if ( (stat==X_OK)&&
				(is_del==XFALSE) )
			{
				XPUSHFILTER_MemcpyToLong(&filter_value,this->dynamic_filter_settings.value);

				switch(this->dynamic_filter_settings.action)
				{
				case XSIGNUP_DYNAMIC_FILTER_COMPARE_EQUAL:
					if( filter_value & temp_ulong )
						ret=XTRUE;
					break;

				case XSIGNUP_DYNAMIC_FILTER_COMPARE_SMALLER:
					XDEBUG_ASSERT_ZERO("WRONG ACTION!!!");
					break;

				case XSIGNUP_DYNAMIC_FILTER_COMPARE_BIGGER:
					XDEBUG_ASSERT_ZERO("WRONG ACTION!!!");
					break;

				default:
					XDEBUG_ASSERT_ZERO("ACTION NOT FOUND!!!");
					break;
				}
			}
			break;

			/*XUCHAR*/
		case E_XSIGNUP_PROP_DELETION_ACTION:			/* XUCHAR-one of: delete future,delete all but but viewed ppv,delete all*/
		case E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA:	/* XUCHAR-any of: delete failed, delete partial*/
		case E_XSIGNUP_PROP_DONT_BOOK_CRITERIA:			/* XUCHAR-any of: none, if suppressed*/
		case E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS:	/* XUCHAR-bitmask*/
		case E_XSIGNUP_PROP_PLANNER_VISIBILITY:			/* XUCHAR-bit mask*/
		case E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS:			/* XUCHAR-bitmask*/
		case E_XSIGNUP_PROP_BOOKING_STRATEGY:			/* XUCHAR-bitmask*/
		case E_XSIGNUP_PROP_BOOKING_SAVE:				/* XUCHAR-save bookings*/
			break;

			/*XBOOL*/
		case E_XSIGNUP_PROP_RESOLVE:						/* bool - part of bits*/
#ifdef XPUSH_CONFIG_USE_GT
		case E_XSIGNUP_PROP_IS_GUARD_TIME_ON:			/* XBOOL - is GuardTime used*/
#endif /*XPUSH_CONFIG_USE_GT*/
#ifdef XPUSH_CONFIG_PVOD
		case E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON:		/* XBOOL -is automatic mode of GT is used*/
		case E_XSIGNUP_PROP_IS_RECORD_LED_ON:			/* XBOOL -is record led on when contnent is recorded*/
		case E_XSIGNUP_PROP_IS_ACTIVE:							/* XBOOL -Reserved for future use*/
#endif /*XPUSH_CONFIG_PVOD*/
			XDEBUG_ASSERT_ZERO("NOT SUPPORTED PROPERTY!");
			break;

		default:
			XDEBUG_ASSERT_ZERO("PROPERTY NOT FOUND!!!");
			break;
		}

		/*stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,&temp_ulong);*/
	}

	return (ret);
}

/*----------------------------------------
convert char * buffer to long
------------------------------------*/
PRVFUNC void XPUSHFILTER_MemcpyToLong (unsigned long * target,unsigned char * src)
{
	unsigned long target2;
	*target=0;
	/*first byte=src[0] *8 + second byte src [1]*/
	target2=(((unsigned long)(src [0]) * 0x1000000) + ((unsigned long)(src [1]) * 0x10000) + ((unsigned long)(src [2]) * 0x100) + (unsigned long)(src[3]));
	*target=target2;
}


/*===========================================================================*/
