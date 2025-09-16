/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  crid
*  Author              :
*  Originated          :  01/02/02 5:50p
*
*  Description         : CRID API
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 19 $$Author: Mfriedma $$Date: 7/28/04 7:40p $
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xpushcommon_common.h"
#include "xpushutil.h"
#include "xclient.h"
#include "xsignup.h"
#include "x37_common.h"

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#include "xsignup.h"
#include "suppress_p.h"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
XUCHAR deleted_profiles[MAX_TRANSCODE_PROFILES];
#endif

signup_instance signup_dellist[XSIGNUP_DEL_LIST_MAX];

#define SECONDS_PER_DAY (60L * 60L * 24L)

/* [SY@NDS, 30/06/05] Added for SkyLA */
/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_DEBUG_ON
PRVFUNC void XPUSHUTIL_ContentRefDisplay (_in_ XPUSH_CONTENT_REF *content_ref);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
/*---------------------------------------------------------------------------*/
/*****************************************************************************\
  \Functions Bodies:
\*****************************************************************************/

/*===========================================================================*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
/* Crid size, as received from the headend, is not equal to the crid's size in the signup's
 * databse. As the following functions are not in use for the time being, in order to avoid
 * future malfunction - they arecommented out */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_DEBUG_ON
PKGFUNC XSTATUS XPUSHUTIL_CutCrid(XPUSH_CRID *crid _in_,XUCHAR *partial_crid _out_)
{
	int partial_crid_length;
	/*retrieve the minimal among CRID_BUF_SIZE and XPUSH_PARTIAL_CRID_LENGTH*/
	partial_crid_length = (XPUSH_CRID_BUF_SIZE > XPUSH_PARTIAL_CRID_LENGTH)?
	   					   XPUSH_PARTIAL_CRID_LENGTH : XPUSH_CRID_BUF_SIZE;
	strncpy((char*)partial_crid,(const char*)crid->buf,partial_crid_length-1);
	partial_crid[partial_crid_length-1] = '\0';

	return X_OK;
}
#endif /*XPUSH_CONFIG_DEBUG_ON*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHUTIL_CridToUpperCase  (XPUSH_CRID *crid1 _in_,XPUSH_CRID *crid2 _out_){

	XDEBUG_DEFINE_FUNC(XPUSHUTIL_CridToUpperCase)
	XSTATUS stat=X_OK;
	int i,len;
	XCHAR c;

	len=(int)strlen ((const char*)crid1->buf);
	for (i=0;i<len;i++){
		c=crid1->buf [i];
		if ((c>='a')&&(c<='z')){
			c=c+'A'-'a';
		}
		crid2->buf[i]=c;
	}
	crid2->buf[len]='\0';
	XDEBUG_HIGH_REPORT_3(0u, "<%32s><%32s>,%d\n",crid1->buf,crid2->buf,len);
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHUTIL_CridToLowerCase  (XPUSH_CRID *crid1 _in_,XPUSH_CRID *crid2 _out_){
	XSTATUS stat=X_OK;
	int i,len;
	XCHAR c;

	XDEBUG_DEFINE_FUNC(XPUSHUTIL_CridToLowerCase)
	len=(int)strlen ((const char*)crid1->buf);
	for (i=0;i<len;i++){
		c=crid1->buf [i];
		if ((c>='A')&&(c<='Z')){
			c=c+'a'-'A';
		}
		crid2->buf[i]=c;
	}
	crid2->buf[len]='\0';
	XDEBUG_HIGH_REPORT_3(0u, "<%32s><%32s>,%d\n",crid1->buf,crid2->buf,len);
	return stat;
}
/*---------------------------------------------------------------------------*/
/*-----------------
compare Ucrids
--------------------*/
/*NA@NDS and YS@NDS add ESPN series support 7/8/2005*/
PKGFUNC XBOOL XPUSHUTIL_UcridIsEqual  (_in_ XPUSH_UCRID target ,_in_ XPUSH_UCRID source ){


	XBOOL is_equal = XFALSE;

    if ( (target != XPUSH_NO_UCRID) && (source != XPUSH_NO_UCRID)  )
    {
		is_equal = (target == source)? XTRUE : XFALSE ;
    }

	return is_equal;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XPUSHUTIL_ContentRefIsEqual  (_in_ XPUSH_CONTENT_REF *target,
										   _in_ XPUSH_CONTENT_REF *source)
{
	XDEBUG_DEFINE_FUNC(XPUSHUTIL_ContentRefIsEqual)
	XSTATUS status         = X_OK;
	XTIME   xcurrent_time   = {0,0};  /* XTIME_ZERO */
	XBOOL   is_same_locator = XFALSE;
	XBOOL   is_equal		= XFALSE; /* [Sternbach Yaron, 30/06/05] Added for SkyLA */
	int		target_cmp      = 0;
	int		source_cmp      = 0;


	/* Get current xtime */
	if (status == X_OK)
	{
		status = TDATE_GetCurrent(&xcurrent_time);
	}

	/* If both UCRIDS are available, verify that they have not expired and compare between
	 * the UCRIDS. Otherwise, check if the locators' expiration date is not due and compare
	 * their LOCATORS. */

	if (status == X_OK)
	{
		if ( (target->ucrid != XPUSH_NO_UCRID) &&
			 (source->ucrid != XPUSH_NO_UCRID)  )
		{
            target_cmp = TDATE_Compare(target->ucrid_exp,xcurrent_time);
		    source_cmp = TDATE_Compare(source->ucrid_exp,xcurrent_time);
            if( (target_cmp != (-1)) && (source_cmp != (-1)) )
            {
                is_equal = XPUSHUTIL_UcridIsEqual(target->ucrid,source->ucrid);
            }

		}
		else
		{
			target_cmp = TDATE_Compare(target->locator_exp,xcurrent_time);
			source_cmp = TDATE_Compare(source->locator_exp,xcurrent_time);
			if ((target_cmp != (-1)) && (source_cmp != (-1)) )
			{
				status == XMW_LOCATOR_IsSame(&(target->locator),&(source->locator),&(is_same_locator));
				if ((status == X_OK) && is_same_locator)
				{
					is_equal = XTRUE;
				}
			}
		}
	}

	return is_equal;
}

/*End of change*/
/*---------------------------------------------------------------------------*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PKGFUNC XSTATUS XPUSHUTIL_MakeContentRefFromUCRID (_in_  XPUSH_UCRID       ucrid,
											   _out_ XPUSH_CONTENT_REF *content_ref)
/*!<
\Description: build the XPUSH_CONTENT_REF structure from a ucrid
\Parameters:
	\- ucrid : the ucrid
\Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XPUSHUTIL_MakeContentRefFromUCRID)
	XSTATUS  status = X_OK;
	XTIME    ucrid_exp   = {0,0};
	XTIME    locator_exp = {0,0};
	XLOCATOR locator;

	XMW_LOCATOR_MakeNull(&locator); 	/*memset(&locator,0,sizeof(XLOCATOR));*/

	status = XSIGNUP_MakeContentRef(ucrid, XPUSHUTIL_GetMaxTimeValue(&ucrid_exp),&locator,
								   XPUSHUTIL_GetMaxTimeValue(&locator_exp),content_ref);

	return status;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHUTIL_MakeContentRefFromContentInfo (_in_  XCONTENT_INFO     *info,
													 _in_  int				 loc_index,
													 _out_ XPUSH_CONTENT_REF *content_ref)
/*!<
\Description: build the XPUSH_CONTENT_REF structure from a content info
\Parameters:
	\- info :
\Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XPUSHUTIL_MakeContentRefFromContentInfo)	XSTATUS status = X_OK;
	XTIME	locator_exp = {0,0};
	XTIME	ucrid_exp   = {0,0};
	XTIME   start_time  = {0,0};
	XLONG   duration;

#ifdef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON
	ucrid_exp = info->ucrid_info.exp_time;
#else
	 XPUSHUTIL_GetMaxTimeValue(&ucrid_exp);
#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/

		/* Note: In DirecTV LOCATOR_EXPIRATION was set to XTIME max value.
		 * We decided to change it since in DirecTV Locators are also a function of event's
		 * start time and are not supposed to reappear. This new conception did not pass
		 * QC and must be rechecked when this code is introduced into DirecTV */

	/* set locator expiration */
	if (info->loc_info_size > 0){
	start_time  = info->loc_info[loc_index].start_time;
	duration    = info->loc_info[loc_index].duration;
	locator_exp	= TDATE_Add(start_time, duration + XPUSH_LOCATOR_EXPIRATION_RANGE);

		status = XSIGNUP_MakeContentRef(info->ucrid_info.ucrid,&ucrid_exp,
							      &(info->loc_info[loc_index].locator),&locator_exp,
							      content_ref);
	}
	else
	{
		memset (content_ref,0,sizeof (*content_ref));
        content_ref->ucrid              = info->ucrid_info.ucrid;
        content_ref->ucrid_exp.time     = ucrid_exp.time;
        content_ref->ucrid_exp.milli    = ucrid_exp.milli;
	}

#ifdef XTVSER_FEATURE_BDL
	content_ref->bdl_content_last_transmission_time = info->loc_info[loc_index].bdl_content_last_transmission_time ;
#endif
	return status;
}
#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHUTIL_RestoreUCRID (_in_out_ XPUSH_UCRID *ucrid1,
									_in_out_ XPUSH_UCRID *ucrid2)
{

	XSTATUS status = X_OK;

	if ( (*ucrid1 == XPUSH_NO_UCRID) && (*ucrid2 != XPUSH_NO_UCRID) )
	{
		*ucrid1 = *ucrid2;
	}

	if ( (*ucrid1 != XPUSH_NO_UCRID) && (*ucrid2 == XPUSH_NO_UCRID) )
	{
		*ucrid2 = *ucrid1;
	}

	return status;
}
#endif /*XPUSH_CONFIG_RESTORE_UCRIDS*/

/*---------------------------------------------------------------------------*/
PKGFUNC XTIME *XPUSHUTIL_GetMaxTimeValue (_out_ XTIME *max_time)
/*!<
\Description: return the max XTIME value
\Parameters:
	-\max_time:
\Returns:
\- XTIME :The max time value in XTIME structure

\*---------------------------------------------------------------------------*/
{
	/* the following value is approximately year 2029.  assigning a larger value
	 * might create problems */
	max_time->time  = 0x6fffffff;
	max_time->milli = 0; /* ignored */

	return max_time;
}
/*---------------------------------------------------------------------------*/
/*NA@NDS add ESPN series support 8/8/2005*/
PUBFUNC XSTATUS XSIGNUP_MakeContentRef (_in_  XPUSH_UCRID       ucrid,
									  _in_  XTIME                 *ucrid_expiration_time,
									  _in_  XLOCATOR              *locator,
									  _in_  XTIME                 *locator_expiration_time,
									  _out_ XPUSH_CONTENT_REF     *content_ref)
/*!<
\Description: build the XPUSH_CONTENT_REF structure
\Parameters:
\- ucrid : the ucrid
\- ucrid_expiration_time : the ucrid expiration time as come from the CRIDRES
\- locator : the locator
\- locator_expiration_time : the locator expiration day=> start_time+duration+ (1 DAY)
\- content_ref : returns the XPUSH_CONTENT_REF structure
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_MakeContentRef)
    XSTATUS stat = X_OK;

/* MSCQ 796308: remove unecessary prints
	XDEBUG_APIENTER_5(0u, "(XPUSH_UCRID:%d, XTIME*:[time:&d, milli:%d], XLOCATOR*:[-], XTIME*:[time:&d, milli:%d])",
							ucrid, ucrid_expiration_time->time, ucrid_expiration_time->milli,
							locator_expiration_time->time, locator_expiration_time->milli);
*/
	content_ref->ucrid = ucrid;
	if (ucrid_expiration_time != XNULL)
	{
		content_ref->ucrid_exp.time		=ucrid_expiration_time->time;
		content_ref->ucrid_exp.milli	=ucrid_expiration_time->milli;
	}
	else
	{
		XPUSHUTIL_GetMaxTimeValue(&(content_ref->ucrid_exp));
	}
	/* The following ifdef is temporary, until XMW_LOCATOR_Copy is
	 * implemented in the XT-T048 in all projects */
#ifdef  XPUSH_CONFIG_SKY_FAMILY
    stat= XMW_LOCATOR_Copy (&(content_ref->locator),locator);
#else
	memcpy (&(content_ref->locator),locator,sizeof (XLOCATOR));
#endif /*XPUSH_CONFIG_SKY_FAMILY*/

    if(stat != XSTATUS_OK)
    {
        XDEBUG_ASSERT_ZERO("THE LOCATOR IS CORRUPTED!!!");
		XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_:(XPUSH_CONTENT_REF*:[-])", X_ERROR);
        return X_ERROR;
    }
	if (locator_expiration_time != XNULL)
	{
		content_ref->locator_exp.time	=locator_expiration_time->time;
		content_ref->locator_exp.milli  =locator_expiration_time->milli;
	}
	else
	{
		XPUSHUTIL_GetMaxTimeValue(&(content_ref->locator_exp));
	}
#ifdef XPUSH_CONFIG_DEBUG_ON
	XPUSHUTIL_ContentRefDisplay(content_ref);
#endif /*XPUSH_CONFIG_DEBUG_ON*/

/* MSCQ 796308: remove unecessary prints
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_:(XPUSH_CONTENT_REF*:[-])", X_OK);
*/
	return X_OK;
}


/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_DEBUG_ON

PRVFUNC void XPUSHUTIL_ContentRefDisplay (_in_ XPUSH_CONTENT_REF *content_ref)
/*!<
\Description: displays the content ref structure
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XPUSHUTIL_ContentRefDisplay)
	XSTATUS status = X_OK;
	XUCHAR  ucrid_exp_str [TIME_STR_SIZE]; /*string to display expiration time*/
	XUCHAR  locator_exp_str [TIME_STR_SIZE]; /*string to display expiration time*/
	XUCHAR  event_ref_str [XPUSH_MAX_LOCATOR_STRING_LEN]; /*event ref str*/

	/* ---- Start of debug content_ref information ----- */
	if (status == X_OK)
	{
		status = TYPE2STR_Xtime (content_ref->ucrid_exp,(XUCHAR *)ucrid_exp_str);
	}
	/*get event ref string*/
	if (status == X_OK)
	{
		status = TYPE2STR_Xlocator (&(content_ref->locator), event_ref_str);
	}
	if (status == X_OK)
	{
		status = TYPE2STR_Xtime (content_ref->locator_exp,(XUCHAR*)locator_exp_str);
	}
	if (status == X_OK)
	{
		XDEBUG_HIGH_REPORT_4(0u, "<%d,%15s>,<%15s,%15s> \n",content_ref->ucrid,ucrid_exp_str,event_ref_str,locator_exp_str);
	}
	else
	{
		XDEBUG_HIGH_REPORT_1(0u, "Error in building content ref 0x%x-- \n",status);
	}
	/* ---- End of Debug content_ref information ----- */
}
#endif /*XPUSH_CONFIG_DEBUG_ON*/


/*---------------------------------------------------------------------------*/
#if defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)

PKGFUNC XSTATUS XPUSHUTIL_GetDelReason (_in_ E_XSIGNUP_DELETION_REASON del_reason,
										_out_ XUCHAR *reason_str){
/*!<
  \Description: get the name of the state
  \Parameters:
      \- del_reason :
      \- reason_str :
  \Returns:
\*---------------------------------------------------------------------------*/

	XSTATUS stat = X_OK;

	switch (del_reason)
	{
		case E_XSIGNUP_DELETION_REASON_NEW_IS_LOWER:
			strcpy ((char*)reason_str,"New Program Is Lower");
			break;
		case E_XSIGNUP_DELETION_REASON_TO_DEL_BY_CRITERIA:
			strcpy ((char*)reason_str,"New Program Fail By Criteria");
			break;
		case E_XSIGNUP_DELETION_REASON_CONTENT_CONF:
			strcpy ((char*)reason_str,"Content Conflict");
			break;
		case E_XSIGNUP_DELETION_REASON_OVER_LIMIT:
			strcpy ((char*)reason_str,"Over Limit");
			break;
		case E_XSIGNUP_DELETION_REASON_BEST_EVENT:
			strcpy ((char*)reason_str,"Old Program Not Best");
			break;
		case E_XSIGNUP_DELETION_REASON_VIA_CAP:
			strcpy ((char*)reason_str,"Remote Deletion Via CAP");
			break;
		case E_XSIGNUP_DELETION_REASON_DEL_CRITERIA:
			strcpy ((char*)reason_str,"By Deletion Criteria");
			break;
		case E_XSIGNUP_DELETION_REASON_DISK_CONF:
			strcpy ((char*)reason_str,"Disk Conflict");
			break;
		case E_XSIGNUP_DELETION_REASON_MAX_CONTENT:
			strcpy ((char*)reason_str,"Max Num Content");
			break;
		case E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED:
			strcpy ((char*)reason_str,"signup deleted");
			break;
		case E_XSIGNUP_DELETION_REASON_POLICY:
			strcpy ((char*)reason_str,"Delete by policy");
			break;
		case E_XSIGNUP_DELETION_REASON_EVENT_UPDATE:
			strcpy ((char*)reason_str,"Updated event replacement");
			break;
		case E_XSIGNUP_DELETION_REASON_MID_UPDATE:
			strcpy ((char*)reason_str,"Material_id version update");
			break;
		case E_XSIGNUP_DELETION_REASON_FAILED_LOCATOR:
			strcpy ((char*)reason_str,"Rebook failed locator");
			break;
		default:
			strcpy ((char*)reason_str,"Unknown deletion reason");
			break;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHUTIL_GetRejectReason (_in_ E_XSIGNUP_REJECTION_REASON reject_reason,
										   _out_ XUCHAR *reason_str)
/*!<
  \Description: get the name of the state
  \Parameters:
      \- del_reason :
      \- reason_str :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	switch (reject_reason)
	{
		case E_XSIGNUP_REJECTION_REASON_NONE:
			strcpy ((char*)reason_str,"event was successfully booked");
			break;
		case E_XSIGNUP_REJECTION_REASON_OLD_IS_BEST:
			strcpy ((char*)reason_str,"reject: old booking is better");
			break;
		case E_XSIGNUP_REJECTION_REASON_SUPPRESSED:
			strcpy ((char*)reason_str,"reject: ucrid is suppressed");
			break;
		case E_XSIGNUP_REJECTION_REASON_SERIES_FILTER:
			strcpy ((char*)reason_str,"reject: series filter");
			break;
		case E_XSIGNUP_REJECTION_REASON_CRID_FLAGS:
			strcpy ((char*)reason_str,"reject: signup's flags");
			break;
		case E_XSIGNUP_REJECTION_REASON_ALREADY_BOOKED:
			strcpy ((char*)reason_str,"reject: locator already booked");
			break;
		case E_XSIGNUP_REJECTION_REASON_CANCELED_LOCATOR:
			strcpy ((char*)reason_str,"reject: locator is cancelled");
			break;
		case E_XSIGNUP_REJECTION_REASON_SFRB_LOCATOR:
			strcpy ((char*)reason_str,"reject: locator is SFRB");
			break;
		case E_XSIGNUP_REJECTION_REASON_RB_LOCATOR:
			strcpy ((char*)reason_str,"reject: locator is RB");
			break;
		case E_XSIGNUP_REJECTION_REASON_CONTENT_CONFLICT:
			strcpy ((char*)reason_str,"reject: content conflict");
			break;
		case E_XSIGNUP_REJECTION_REASON_DEL_CRITERIA:
			strcpy ((char*)reason_str,"reject: deletion criteria");
			break;
		case E_XSIGNUP_REJECTION_REASON_CRID_EXP:
			strcpy ((char*)reason_str,"reject: crid expiration");
			break;
		case E_XSIGNUP_REJECTION_REASON_UCRID_EXIST:
			strcpy ((char*)reason_str,"reject: ucrid already exists");
			break;
		case E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST:
			strcpy ((char*)reason_str,"reject:old BDL booking better");
			break;
		default:
			strcpy ((char*)reason_str,"Unknown reject reason");
			break;
	}

	return stat;
}
#endif /*defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)*/

XSTATUS XPUSHUTIL_GetSignupInfo( _in_ XCHAR * signup_buffer,
									   			_out_ signup_info * signupInfo)
{
	XSTATUS status = X_OK;
	XCHAR * ptr ;
	XULONG series_id =0;
	XSIGNUP_ID signup_id =0 ;
	XSIGNUP_ROW signup_row =0;

	if (strlen(signup_buffer)<XSIGNUP_MIN_SIGNUP_INFO_STRING)/* minimum string type series_id:///[1]*/
	 {
	   return(XSTATUS_PARAM_ERROR);
	 }
	 /* format > "series_id:///[value of series_id  in string]" */
	 if(strncmp(signup_buffer,"series_id",9)==0)
	 {
	   /* signup information is in form of series id */
	   signupInfo->signup_info_type = XSIGNUP_INFOTYPE_SERIES_ID;
	   ptr=&signup_buffer[14]; /* "series_id:///[series_id in string]" */
	   while(*ptr != ']')
	   {
	   		series_id = series_id + (*ptr - '0');
			ptr++;
			if(*ptr != ']'){ series_id = series_id*10 ;}

	   }
	   signupInfo->signup_info_value.signup_series_id = series_id ;


	 }else
	 if(strncmp(signup_buffer,"signup_handle",13)==0)
	 {
	   /* format > "signup_handle:///[signup_id]//[signup_row]" */
	   signupInfo->signup_info_type = XSIGNUP_INFOTYPE_SIGNUP_HANDLE;
	   ptr=&signup_buffer[18]; /* move ptr to id"signup_handle:///[signup_id]//[signup_row]" */
	   while(*ptr != ']')
	   {
	   		signup_id = signup_id + (*ptr - '0');
			ptr++;
			if(*ptr != ']'){ signup_id = signup_id*10 ;}

	   }
	   signupInfo->signup_info_value.signup_handle.id = signup_id ;
	   ptr=ptr+4; /* move ptr to first row digit in "signup_handle:///[signup_id]//[signup_row]" */
	   while(*ptr != ']')
	   {
	   		signup_row = signup_row + (*ptr - '0');
			ptr++;
			if(*ptr != ']'){ signup_row = signup_row*10 ;}

	   }
   	   signupInfo->signup_info_value.signup_handle.row = signup_row;
	 }
	 else
	 {
		   /* invalid i/p  */
	   status = XSTATUS_PARAM_ERROR;
 	 }

	 return(status);

}

XSTATUS XPUSHUTIL_GetSeriesidFromCrid(_in_ XCHAR * signup_buffer,XULONG * series_id)
{
  	XSTATUS status = X_OK;
	char * 	ptr    = NULL;

    /*	#define CRID_SERIES_START   "CRID:///SERIES/seriesid"*/
	ptr = signup_buffer;
	if(ptr[8]== 'S')
	{
	  *series_id =0;
	  ptr= ptr + 15 ; /* moving pointer to start of seriesid value*/
	  while(*ptr !='\0')
	  {
	   *series_id = *series_id + (*ptr -'0'); /* ASCII to integer */
	   ptr++;
	   if(*ptr != '\0'){
	   	*series_id= (*series_id) *10; /* left position shifting by unit of 10 */
	   	}

	  }

	}
	else{
		status=XSTATUS_PARAM_ERROR;
	}
 return(status);
}

XSTATUS XPUSHUTIL_GetPropgateProp(_in_ const XCHAR * propbuffer , E_XSIGNUP_PROP *prop_num,XULONG *prop_value)
{
  XDEBUG_DEFINE_FUNC(XPUSHUTIL_GetPropgateProp)

  XSTATUS status = X_OK;

  /*format: "property:///[prop name]///[prop value]" */
  *prop_num = 0;
  if(strncmp(propbuffer,"property:///[",13)== 0)
  {
    propbuffer = propbuffer + 13;/* move the ptr to the first letter of the property name */
	/*	 E_XSIGNUP_PROP_NUM_CONTENT
		 E_XSIGNUP_PROP_START_EXT
		 E_XSIGNUP_PROP_END_EXT
		 E_XSIGNUP_PROP_BOOKING_SAVE
		 E_XSIGNUP_PROP_EXPIRE_TIME
		 E_XSIGNUP_PROP_IS_PARENTAL_LOCK
		 */

	if(strncmp(propbuffer,"E_XSIGNUP_PROP_IS_PARENTAL_LOCK",strlen("E_XSIGNUP_PROP_IS_PARENTAL_LOCK"))==0)
	{
		*prop_num = E_XSIGNUP_PROP_IS_PARENTAL_LOCK;
	}else if(strncmp(propbuffer,"E_XSIGNUP_PROP_BOOKING_SAVE",strlen("E_XSIGNUP_PROP_BOOKING_SAVE"))==0)
	{
	    *prop_num = E_XSIGNUP_PROP_BOOKING_SAVE;
	}else if(strncmp(propbuffer,"E_XSIGNUP_PROP_NUM_CONTENT",strlen("E_XSIGNUP_PROP_NUM_CONTENT"))==0)
	{
		*prop_num = E_XSIGNUP_PROP_NUM_CONTENT;
	}else if(strncmp(propbuffer,"E_XSIGNUP_PROP_EXPIRE_TIME",strlen("E_XSIGNUP_PROP_EXPIRE_TIME"))==0)
	{
		*prop_num = E_XSIGNUP_PROP_EXPIRE_TIME;
	}
	#ifdef XPUSH_CONFIG_RECORD_EXTENSIONS
	else if(strncmp(propbuffer,"E_XSIGNUP_PROP_START_EXT",strlen("E_XSIGNUP_PROP_START_EXT"))==0)
	{
		*prop_num = E_XSIGNUP_PROP_START_EXT;
	}else if(strncmp(propbuffer,"E_XSIGNUP_PROP_END_EXT",strlen("E_XSIGNUP_PROP_END_EXT"))==0)
	{
		*prop_num = E_XSIGNUP_PROP_END_EXT;

	}
	#endif

	if(*prop_num == 0){
	   status=XSTATUS_PARAM_ERROR;
	}
     /*format: "property:///[prop name]///[prop value]" */
	if(status == X_OK){
	   while(*propbuffer !='[' )
			propbuffer++ ;

	   propbuffer++ ;/*moving the ptr to first digit of prop value*/
	   *prop_value = 0 ;
	   while(*propbuffer != ']')
	   {
   		*prop_value = *prop_value + (*propbuffer - '0');
		propbuffer++;
		if(*propbuffer != ']'){ *prop_value = ((*prop_value)*10) ;}
	   }
	}

  }else{
   status=XSTATUS_PARAM_ERROR;
  }

	return( status);
}

XSTATUS XPUSHUTIL_AddEntryIntoSuppressionDB(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE prog_handle,
    _in_ E_XSIGNUP_DELETION_ACTION del_action)
{
    XDEBUG_DEFINE_FUNC(UpdateSuppressDB)
    XBOOL should_delete=XFALSE;                         /*should program be deleted*/
    XSTATUS stat=X_OK;                                  /*function status*/
    XSIGNUP_OBJ *this;                              /*this object*/
    XULONG upid = 0;
    XTIME expiry_time = {0};

    this = XSIGNUP_GetThis ();

    /*check if program can be deleted*/
    stat = this->table.should_program_delete_func (cat_handle,prog_handle,del_action,&should_delete);
    XDEBUG_LOW_REPORT_2(0," prog_handle[%d] should_delete[%d]", prog_handle, should_delete);
    if ((stat == X_OK) && (should_delete == XTRUE)){
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UCRID, &upid);
        stat |= XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UCRID_EXPIRY_DATE, &expiry_time.time);
        XDEBUG_LOW_REPORT_3(0," upid[%d] expiry_time[%u] status[%d]", upid, expiry_time.time, stat);
        if (X_OK == stat)
        {
            /* Only MJD value is filled from HE, since expiry of the event should be EOD,
               23:59:59 is set into MUTC*/
            expiry_time.time += (SECONDS_PER_DAY - 1);
            stat = SUPPRESS_Add(upid, &expiry_time);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0,"Fetching E_XCATALOG_PROP_UCRID/E_XCATALOG_PROP_UCRID_EXPIRY_DATE failed.");
        }
    }

    XDEBUG_LOW_REPORT_1(0," Return status[%d]", stat);
    return stat;
}

XSTATUS XPUSHUTIL_SynchDeleteItem()
{
    XDEBUG_DEFINE_FUNC(XPUSHUTIL_SynchDeleteItem)

    XSTATUS status = X_OK;
    XBOOL consider_explicit_bookings = XFALSE;
    XULONG num = 0;
    XULONG temp_num = 0;
    XUCHAR k = 0;
    XUSHORT i = 0;
    XPROGHANDLE prog_handle ;
    XULONG series_id = 0;
    XULONG temp_series_id = 0;
    XULONG signup_row = 0 ;
    XULONG signup_id = 0 ;

    XPUSH_CRID signup_crid;
    XUCHAR crid_buf [CRID_BUF_DB_SIZE];
    XSIGNUP_OBJ* this;
    signup_info signupInfo ; /* Structure to store signup info recvd from handle_buffer */
    signup_info signup_seriesInfo ; /* Structure to store signup info recvd from handle_buffer */
    E_XSIGNUP_DELETION_ACTION  signup_deletion_action = E_XSIGNUP_DELETION_ACTION_NONE ;
    void *contextPtr =0;
    XSTATUS lock_stat=X_ERROR;              /*lock status*/

    this = XSIGNUP_GetThis();
    status = XSIGNUP_GetFatalError();

    if( status != X_OK)
    {
      status = XSTATUS_PARAM_ERROR;
    }

    for(k=0;k<XSIGNUP_DEL_LIST_MAX;k++)
    {
       if((status == X_OK)&&(signup_dellist[k].is_allocated == XTRUE))
       {
            signup_deletion_action = signup_dellist[k].del_action;
            consider_explicit_bookings = signup_dellist[k].consider_explicit_booking;
            contextPtr = signup_dellist[k].contextPtr ;

            memset((void*)&signupInfo,0,sizeof(signupInfo));
            memcpy((void*)&signupInfo,(void*)&signup_dellist[k].signupinfo,sizeof(signupInfo));

            memset((void*)&signup_seriesInfo,0,sizeof(signup_seriesInfo));
            memcpy((void*)&signup_seriesInfo,(void*)&signup_dellist[k].signupinfo,sizeof(signup_seriesInfo));

            signup_dellist[k].is_allocated = XFALSE;
               XDEBUG_LOW_REPORT_1(0," signup info type[%d]",signupInfo.signup_info_type );

               if (status==X_OK){
                   lock_stat=XSIGNUP_WriteLock (this->psc_signup_handle);
               }
               if ((lock_stat!=X_OK)&&(status==X_OK)){
                   status=lock_stat;
               }

               if(( signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SERIES_ID) &&
                  ( signupInfo.signup_info_value.signup_series_id !=0) && (status==X_OK))   /* i/p as series id */
                {
                  XDEBUG_LOW_REPORT_1(0,"Series id[%lu]",signupInfo.signup_info_value.signup_series_id);
                  /* create the signup handle from series id */
                  memset(signup_crid.buf,'\0',XPUSH_CRID_BUF_SIZE);
                  sprintf((char*)signup_crid.buf,"%s%lu",XSIGNUP_CRID_SERIES_START,signupInfo.signup_info_value.signup_series_id);
                  signupInfo.signup_info_value.signup_handle.id = XSIGNUP_ILLEGAL_ID;
                  signupInfo.signup_info_value.signup_handle.row = XSIGNUP_ILLEGAL_ROW;
                  XDEBUG_LOW_REPORT_1(0,"Crid to search[%s]",signup_crid.buf);
                  status =XSIGNUP_FindByCrid (this->psc_signup_handle,
                                              &signupInfo.signup_info_value.signup_handle,
                                              &signup_crid);
                  XDEBUG_LOW_REPORT_3(0,"Signup handle[%d,%d] status %d",signupInfo.signup_info_value.signup_handle.id,
                   signupInfo.signup_info_value.signup_handle.row,status);
                }

                if((signupInfo.signup_info_value.signup_handle.row != XSIGNUP_ILLEGAL_ROW )&&
                    (signupInfo.signup_info_value.signup_handle.id != XSIGNUP_ILLEGAL_ID) && (status==X_OK))
                {
                    if (( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY ) &&
                         ( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP))
                    {
                      /* follow the legacy deletion flow */
                      status=XSIGNUP_SetPropNumber(this->psc_signup_handle,signupInfo.signup_info_value.signup_handle, E_XSIGNUP_PROP_DELETION_ACTION, signup_deletion_action);
                      if(status == X_OK)
                      {
                        status=XSIGNUP_CommitDeleteItem(this->psc_signup_handle,signupInfo.signup_info_value.signup_handle);
                      }
                    }
                    else
                    {
                         /* Deletion action is recorded only
                         /* Delete the  entries from catalog (this->pvr_cat_handle) only */
                        status=XCATALOG_GetNumItems (this->pvr_cat_handle,&num);
                        i=0;
                        XDEBUG_LOW_REPORT_1(0,"1> Total item num[%d]",num);
                        while((status == X_OK)&& (i < num))
                        {
                            status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
                            if((prog_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
                            {
                                status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, &signup_row);
                                if(status==X_OK)
                                    status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &signup_id);

                                if ((status==X_OK)&&(signupInfo.signup_info_value.signup_handle.id == signup_id)
                                                  &&(signupInfo.signup_info_value.signup_handle.row == signup_row)){
                                    /*ULive02382729: [Astro] [US65482] Add the User deleted UPIDs
                                       in Suppression DB when a GROUP is getting deleted. */
                                    /* Before deleting the catalog entry, add the entry
                                       in Suppression DB if the entry justifies to be
                                       deletable. This is the Product behaviour and
                                       the Suppression DB entry will not expire till
                                       the UPID expiry. */
                                    status = XPUSHUTIL_AddEntryIntoSuppressionDB(this->pvr_cat_handle,
                                        prog_handle, signup_deletion_action);

                                    XDEBUG_LOW_REPORT_1(0,"XPUSHUTIL_AddEntryIntoSuppressionDB() status [%d]",status);
                                    status = XSIGNUP_DeleteProgramByPolicy(this->pvr_cat_handle,
                                                                          prog_handle,
                                                                          signup_deletion_action,
                                                                          E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);

                                }
                            }
                            /* Fetch the number of items again to track any CATALOG changes
                               while performing the current operation. */
                            XCATALOG_GetNumItems (this->pvr_cat_handle,&temp_num);

                            if (temp_num != num)
                            {
                                /* Since the item is deleted and CATALOG is updated,
                                   hence all CATALOG entries have been shifted up.
                                   Thus, no need to update the index, just update the
                                   number of entries to be iterated. */
                                num = temp_num;
                            }
                            else
                            {
                                i++ ;
                            }
                        }
                    }

                    if(consider_explicit_bookings == XTRUE)
                    {
                      if(signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SIGNUP_HANDLE)
                      {
                        memset(crid_buf,'\0',CRID_BUF_DB_SIZE);
                        status = XSIGNUP_GetPropStringInternal(this->psc_signup_handle,signupInfo.signup_info_value.signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
                        XDEBUG_LOW_REPORT_1(0,"Crid buf[%s]",crid_buf);
                        if(status == X_OK)
                        {
                            status = XPUSHUTIL_GetSeriesidFromCrid(crid_buf,&series_id);
                            XDEBUG_LOW_REPORT_2(0,"series_id[%d] status %d",series_id,status);
                        }
                      }
                      else
                      {
                       series_id=signup_seriesInfo.signup_info_value.signup_series_id;
                      }
                      /* Delete the  entries from catalog (this->pvr_cat_handle) only */
                      if(series_id != 0){

                        status=XCATALOG_GetNumItems (this->pvr_cat_handle,&num);

                      i=0;
                      XDEBUG_LOW_REPORT_1(0,"Del explicit> Total item num[%d]",num);
                        while((status == X_OK)&& (i < num))
                        {
                            status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
                            if((prog_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
                            {
                                status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
                                if ((status==X_OK)&&(temp_series_id == series_id)){
                                    status = XSIGNUP_DeleteProgramByPolicy (this->pvr_cat_handle,
                                                                          prog_handle,
                                                                          signup_deletion_action,
                                                                          E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);

                                }
                            }

                            /* Fetch the number of items again to track any CATALOG changes
                               while performing the current operation. */
                            XCATALOG_GetNumItems (this->pvr_cat_handle,&temp_num);

                            if (temp_num != num)
                            {
                                /* Since the item is deleted and CATALOG is updated,
                                   hence all CATALOG entries have been shifted up.
                                   Thus, no need to update the index, just update the
                                   number of entries to be iterated. */
                                num = temp_num;
                            }
                            else
                            {
                                i++ ;
                            }
                        }

                      }
                      else{
                          XDEBUG_LOW_REPORT_1(0,"No explicit deletion as series id is [%d] !!!",series_id);
                        }

                    }
                    else
                    {
                      /* consider_explicit_bookings == XFALSE Nothing to do*/
                    }


                }
                else if((signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SERIES_ID) &&
                    (signupInfo.signup_info_value.signup_handle.row == XSIGNUP_ILLEGAL_ROW )&&
                    (signupInfo.signup_info_value.signup_handle.id == XSIGNUP_ILLEGAL_ID)
                    && (signup_seriesInfo.signup_info_value.signup_series_id != 0))
                {
                    series_id = signup_seriesInfo.signup_info_value.signup_series_id;

                    if(consider_explicit_bookings == XTRUE)
                    {
                        /* Delete XTV Group items with Matching Series ID */
                        status=XCATALOG_GetNumItems (this->pvr_cat_handle,&num);
                        i=0;
                        while((status == X_OK)&& (i < num))
                        {
                            status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
                            if((prog_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
                            {
                                status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
                                if ((status==X_OK)&&(temp_series_id == series_id))
                                {
                                    status = XSIGNUP_DeleteProgramByPolicy (this->pvr_cat_handle,
                                                                              prog_handle,
                                                                              signup_deletion_action,
                                                                              E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                                }
                            }
                            /* Fetch the number of items again to track any CATALOG changes
                               while performing the current operation. */
                            status= XCATALOG_GetNumItems (this->pvr_cat_handle,&temp_num);

							if(status ==  X_OK){
	                            if (temp_num != num)
	                            {
	                                /* Since the item is deleted and CATALOG is updated,
	                                   hence all CATALOG entries have been shifted up.
	                                   Thus, no need to update the index, just update the
	                                   number of entries to be iterated. */
	                                num = temp_num;
	                            }
	                            else
	                            {
	                                i++ ;
	                            }
							}
                        }
                    }
                    else
                    {
                        /* consider_explicit_bookings == XFALSE Nothing to do*/
                    }
                }
                else
                {
                    status = XSTATUS_PARAM_ERROR ;
                }
#ifdef DELETE_PDL_GROUP_WITH_SERIES_ID
                /* Delete the  entries from Downlaod catalog (this->pvr_download_handle) only  for Mixed group deletion based on series ID*/
                XDEBUG_LOW_REPORT_2(0,"series id  [%d] ,consider_explicit_bookings [%d] !!!",series_id,consider_explicit_bookings);
                if((series_id != 0) && (consider_explicit_bookings == XTRUE))
                {
                    num =0;
                    status=XCATALOG_GetNumItems (this->pvr_download_handle,&num);
                    i=0;
                    while((status == X_OK)&& (i < num))
                    {
                        temp_series_id = 0;
                        prog_handle =0;
                        status=XCATALOG_GetItem (this->pvr_download_handle,&prog_handle,i);
                        if((prog_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
                        {
                            status = XCATALOG_GetPropNumber (this->pvr_download_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
                            if ((status==X_OK)&&(temp_series_id == series_id))
                            {
                                status = XSIGNUP_DeleteProgramByPolicy (this->pvr_download_handle,
                                                                              prog_handle,
                                                                              signup_deletion_action,
                                                                              E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                            }
                        }
                        /* Fetch the number of items again to track any CATALOG changes
                            while performing the current operation. */
                        XCATALOG_GetNumItems (this->pvr_download_handle,&temp_num);

                        if (temp_num != num)
                        {
                            /* Since the item is deleted and CATALOG is updated,
                            hence all CATALOG entries have been shifted up.
                            Thus, no need to update the index, just update the
                            number of entries to be iterated. */
                            num = temp_num;
                        }
                        else
                        {
                            i++ ;
                        }
                    }
                }
#endif
             if (lock_stat==X_OK){
                 lock_stat=XSIGNUP_WriteUnlock(this->psc_signup_handle);
             }
             if ((lock_stat!=X_OK)&&(status==X_OK)){
                 status=lock_stat;
             }
             /* xclient notification*/
                if((status ==  X_OK) )
                {
                   status=XCLIENT_NotifyEvent(E_XPUSH_NOTIFY_SIGNUP_UPDATED,
                                             signupInfo.signup_info_value.signup_handle.id,
                                             (XULONG)contextPtr,
                                             XCLIENT_ILLEGAL_ID );
                   if(status != X_OK)
                   {
                     XDEBUG_LOW_REPORT_1(0u, "Xclient Notification Failed status = %d\n",status);
                   }

                }


        }

     }/* For to loop  the  signup_dellist */
     return (status);

}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
XSTATUS XPUSHUTIL_InitDelProfileList()
{
  XSTATUS status = X_OK;
  memset(deleted_profiles,0xff,sizeof(deleted_profiles));
  return (status);
}

XSTATUS XPUSHUTIL_GroupTranscodeProfileDel(XUCHAR ctlg_profileID)
{
  XSTATUS status = X_OK;
  XUCHAR k = 0;
  for(k=0;k<MAX_TRANSCODE_PROFILES;k++)
  {
  	if( ctlg_profileID == deleted_profiles[k]){
		break ;
		/* the profile is already in the deleted list*/
		}
  }
  if(k == MAX_TRANSCODE_PROFILES)
  {
    /* new entry to be added to list*/
	for(k=0;k<MAX_TRANSCODE_PROFILES;k++)
	{
	 if(deleted_profiles[k] == 0xff){
	 	deleted_profiles[k]= ctlg_profileID ;
		break ;
		}
	}
  }
 return (status);
}

XSTATUS XPUSHUTIL_NotifyDelProfiles(XSIGNUP_HANDLE signup_handle)
{
  XSTATUS status = X_OK;
  XUCHAR k = 0;

  for(k=0;k<MAX_TRANSCODE_PROFILES;k++)
  {
    if(deleted_profiles[k] != 0){
		status=XCLIENT_NotifyEvent(E_XPUSH_NOTIFY_DELETED_TRANSCODE,
                                 signup_handle.id,
                                 deleted_profiles[k],
                                 XCLIENT_ILLEGAL_ID );
	}
  }

  return (status);
}

#endif

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO

PUBFUNC XSTATUS XPUSHUTIL_SuppressEventsInfo(_in_ _out_ char* data,int max_entries)
{
	XSTATUS stat=X_OK;
	XTIME exp_time     = {0,0};			/*expiration time of ucrid*/
	XPUSH_UCRID ucrid;					/*ucrid*/
	XUCHAR exp_str [TIME_STR_SIZE];		/*string to display expiration time*/
	XULONG bytes_written=0;
	int count = 0;

	bytes_written = sprintf(data,"**************** SUPPRESSIONDB DIAGNOSTICS INFO START *****\n");
	bytes_written+= sprintf((data+bytes_written),"\t[Suppression UCRID, Expiry]\n");

	stat=SUPPRESS_FindFirst();

	while ((stat==X_OK) && (count<max_entries))
	{
		count++;
		stat=SUPPRESS_GetInfo (&ucrid,&exp_time);

		if (stat==X_OK)
		{
			stat=TYPE2STR_Xtime (exp_time,(XUCHAR*)exp_str);
		}

		if (stat==X_OK)
		{
			bytes_written+= sprintf((data+bytes_written),"\t[%lu, %s]\n",ucrid,exp_str);
			stat=SUPPRESS_FindNext ();
		}
	}

	bytes_written+= sprintf((data+bytes_written),"\tTotal Events:%d\n",count);
	bytes_written+= sprintf((data+bytes_written),"**************** SUPPRESSIONDB DIAGNOSTICS INFO END *******\n");

	if (stat==W_SUPP_NO_ITEM)
	{
		stat=X_OK;
	}
	return (stat);
}

PUBFUNC XSTATUS XPUSHUTIL_PushEventsInfo(_in_ _out_ char *data,XUSHORT *bytes_written,XULONG type,int max_entries)
{

	XSIGNUP_OBJ *this = NULL;
	XSTATUS stat = X_OK;
	XSIGNUP_HANDLE new_handle = XSIGNUP_ILLEGAL_HANDLE;				/*for iteration*/
	XSIGNUP_HANDLE old_handle = XSIGNUP_ILLEGAL_HANDLE;				/*for iteration*/
	XSIGNUP_HANDLE temp_handle = XSIGNUP_ILLEGAL_HANDLE;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XTIME signup_exp_time={0,0};
	XBOOL 	IsLast=XFALSE,IsDel;
	XULONG 	signup_type;
	XUCHAR  name [64];
	XUCHAR exp_time_str[TIME_STR_SIZE];
	XULONG bookings,recordings;
	int i =0,count=0;
	XULONG num=0;
	XPROGHANDLE prog_handle;
	XRECORD_BOOKING_STATUS recordStatus = E_XRECORD_BOOKING_STATUS_ILLEGAL;


	this = XSIGNUP_GetThis();
	cat_handle = this->pvr_xpush_client_handle;
	if(this->queue_signup_handle != 0)
	{

		stat=XSIGNUP_FindFirst(this->queue_signup_handle,&new_handle);

		while((stat==X_OK)&&(IsLast==XFALSE))
		{

			if (stat==X_OK)
			{
				stat=XSIGNUP_DB_SetHandle (this->queue_signup_handle,new_handle);
			}

			if (stat==X_OK)
			{
				old_handle=new_handle;
				stat=XSIGNUP_FindNextInternal(this->queue_signup_handle,old_handle,&new_handle);
			}

			if ((stat == X_OK)|| (stat == W_XSIGNUP_NO_ITEM))
			{
            	if ((stat == W_XSIGNUP_NO_ITEM) || (count == (max_entries-1))) //75 series info(or) 25 xpush info to be displayed. To accomodate both 11k buffer is needed(Approved by Satosh for Astro).
				{
					IsLast=XTRUE;
                    stat = X_OK ;
                }

				stat=XSIGNUP_IsDel(this->queue_signup_handle,old_handle,&IsDel);

			    if((stat==X_OK)&& (IsDel== XFALSE))
			    {

					stat = XSIGNUP_GetPropNumberInternal(this->queue_signup_handle,old_handle,E_XSIGNUP_PROP_TYPE,&signup_type);


					if(signup_type & type)
					{
						count++;
						bookings = 0;
						recordings = 0;
						recordStatus = E_XRECORD_BOOKING_STATUS_ILLEGAL;

						stat = XSIGNUP_GetPropStringInternal(this->queue_signup_handle,old_handle,E_XSIGNUP_PROP_SHORT_NAME,(XSTRING)name);
						stat = XSIGNUP_GetPropNumberInternal(this->queue_signup_handle,old_handle,E_XSIGNUP_PROP_EXPIRE_TIME,&(signup_exp_time.time));
						if (stat==X_OK)
						{
							stat=TYPE2STR_Xtime (signup_exp_time,exp_time_str);
						}
						else
						{
							exp_time_str[0]= '\0';
						}

						stat=XCATALOG_GetNumItems (cat_handle,&num);
						i = (int)(num - 1);

						while ( (stat == X_OK) && (i >= 0) )
						{
							stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);

							/*check signup ref*/
							if (stat==X_OK){
								stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
							}

							if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,old_handle)==0))
							{

								stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG*)&recordStatus);

								if((recordStatus >= E_XEVENT_STAT_RECORDING) && (recordStatus <= E_XEVENT_STAT_PARTIAL_RECORDED))
								{
									recordings++;
								}
								else if(recordStatus == E_XEVENT_STAT_RECORD)
								{
									bookings++;
								}

							}

							 --i;
						} /*end of loop*/

						(*bytes_written)+= sprintf((data+(*bytes_written)),"\t[%s, %d, %d, %s]\n",name,bookings,recordings,exp_time_str);
						/*Sample format: [Ice Age 4 48 20140521.07.50,36,1,22/5/2014 7:59:59]*/

					}

				}
			}

		}
	}

	return (stat);

}


#endif
