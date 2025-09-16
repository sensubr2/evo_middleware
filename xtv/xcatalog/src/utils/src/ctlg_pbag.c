#include "x37_ctlg.h"
#include "xt_t048.h"
#include "xdebug_ng.h" 
#include "x37_psched.h"
#include "catalog_common.h"
#include "impexp.h"
#include "xquota.h"


XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define ILLEGAL_XCATALOG_PBAG_ENTRY_HANDLE 0xffffffff
#define ILLEGAL_XCATALOG_PBAG_IP_CTLG_ID   0x0
#define ILLEGAL_XCATALOG_PBAG_IP_PROG_ID   0x0
#define ILLEGAL_XCATALOG_PBAG_IP_GROP_ID   0x0


typedef XULONG XCATALOG_PBAG_ENTRY_HANDLE;
typedef struct
{
	XCATALOG_PBAG_ENTRY_HANDLE entry_handle;
	XUSHORT  ip_catalog_id;
	XULONG 	 ip_program_id;
	XULONG   ip_group_id;

}XCATALOG_PBAG_ENTRY;

static void *XcatalogPbagSem = XNULL;
XUSHORT 	 XcatalogPbagSemCount = 0;
XULONG       XcatalogPbagLockingThreadID = 0xFFFFFFFF;


static XCATALOG_PBAG_ENTRY XCATALOG_PBAG_LIST[XCATALOG_MAX_CONVERT_ITEM_PARAMS];

PRVFUNC XBOOL Catalog_PbagIsValidEvent( _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XCATALOG_CONVERT_ITEM_TYPE from_item_type);
PRVFUNC XSTATUS Catalog_PbagSetPdlProperties(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle);
PRVFUNC XSTATUS Catalog_PbagRequestSem(void);
PRVFUNC XSTATUS Catalog_PbagReleaseSem(void);



PUBFUNC XSTATUS Catalog_PbagInit()
{
	XDEBUG_DEFINE_FUNC(Catalog_PbagInit)

    XSTATUS status = XSTATUS_OK;
    int i=0;

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    if (XcatalogPbagSem == XNULL)
#endif
	/* Initilize the Pbag semaphore */
	status = X_NDS_OS_CreateSemaphore ( &XcatalogPbagSem , 1 );

	if(status != XSTATUS_OK)
	{
		XDEBUG_ASSERT_ZERO(" Pbag Sem creation failed !!!");
	}
	else
	{
	  for(i=0;i<XCATALOG_MAX_CONVERT_ITEM_PARAMS;i++)  /* initialising entries*/
 	  {
	     XCATALOG_PBAG_LIST[i].entry_handle = ILLEGAL_XCATALOG_PBAG_ENTRY_HANDLE ;
		 XCATALOG_PBAG_LIST[i].ip_catalog_id = ILLEGAL_XCATALOG_PBAG_IP_CTLG_ID ;
		 XCATALOG_PBAG_LIST[i].ip_program_id = ILLEGAL_XCATALOG_PBAG_IP_PROG_ID ;
		 XCATALOG_PBAG_LIST[i].ip_group_id = ILLEGAL_XCATALOG_PBAG_IP_GROP_ID ;
	  }	 	
	}
	XDEBUG_LOW_REPORT_1(0u,"Init return status:[%d]",status);
	return(status);

}

PUBFUNC XSTATUS XCATALOG_ConvertItemCreateParams(_in_out_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  *params_handle)
{
 XDEBUG_DEFINE_FUNC(XCATALOG_ConvertItemCreateParams)
 int i=0;
 XSTATUS status = XSTATUS_OK;
 
 if(params_handle == XNULL) /* Invalid I/P: Null Pointer */
 {
  status = XSTATUS_ERROR ;
 }
 else
 {
	 for(i=0;i<XCATALOG_MAX_CONVERT_ITEM_PARAMS;i++)  /* Searching for free entry*/
	 {
	   if(XCATALOG_PBAG_LIST[i].entry_handle == ILLEGAL_XCATALOG_PBAG_ENTRY_HANDLE )
	   {
	    *params_handle = i;
		XCATALOG_PBAG_LIST[i].entry_handle = i;
		break ;
	   }
	 }
	if(i==XCATALOG_MAX_CONVERT_ITEM_PARAMS){
		status = XCATALOG_ERR_CANT_ALLOCATE;
	}
  }

  XDEBUG_LOW_REPORT_1(0u,"Param created status:[%d]",status);

  return(status);
 
}
PUBFUNC XSTATUS XCATALOG_ConvertItemSetLocator(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE params_handle, _in_ XLOCATOR *plocator)
{
   XDEBUG_DEFINE_FUNC(XCATALOG_ConvertItemSetLocator)
   MW_IP_PROGRAM_REF  mw_ip_vod_ref;
   XSTATUS status = XSTATUS_OK;
   XLOCATOR_IP_PROGRAM  pIp_program_ref;
   XERR_GO( Catalog_PbagRequestSem() == X_NDS_OS_STATUS_OK);
  if((XCATALOG_PBAG_LIST[params_handle].entry_handle != params_handle)||(plocator == XNULL)){
  	status = XCATALOG_ERR_INVALID_PARAMS;
  }else{
     /* validate tag is correct */
    status = XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(plocator,&pIp_program_ref);
    if(status == XSTATUS_OK)
	status=XMW_LOCATOR_IP_PROGRAM_Read(&pIp_program_ref,&mw_ip_vod_ref);
   	if ((status == XSTATUS_OK) && (mw_ip_vod_ref.tag != XLOCATOR_TYPE_IP_PROGRAM_ID)){
		XDEBUG_ASSERT_ZERO("XLocator should be type XLOCATOR_TYPE_IP_PROGRAM_ID!");
		status = XSTATUS_ERROR;
	}
	else
	{
	  if(status == XSTATUS_OK)
	  {
        XCATALOG_PBAG_LIST[params_handle].ip_catalog_id = mw_ip_vod_ref.data.ip_program_id.catalogue_id;
		XCATALOG_PBAG_LIST[params_handle].ip_program_id = mw_ip_vod_ref.data.ip_program_id.programme_id;	
		XCATALOG_PBAG_LIST[params_handle].ip_group_id   = mw_ip_vod_ref.data.ip_program_id.group_programme_id;

		XDEBUG_LOW_REPORT_3(0u,"Locator Set: catalogue_id:[%d],programme_id[%lu],group_programme_id[%lu]",
		XCATALOG_PBAG_LIST[params_handle].ip_catalog_id,XCATALOG_PBAG_LIST[params_handle].ip_program_id,
		XCATALOG_PBAG_LIST[params_handle].ip_group_id);
		
	  }
	  else
	  {
	    /* XMW_LOCATOR_IP_PROGRAM_Read returned error */
		status = XSTATUS_ERROR;	  
	  }
		
	}
  }


  
  XDEBUG_EXIT_POINT
  XDEBUG_LOW_REPORT_1(0u,"status:[%d]",status);	
  Catalog_PbagReleaseSem();
  return(status);
}

PUBFUNC XSTATUS XCATALOG_ConvertItemReleaseParams(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle)
{
  XDEBUG_DEFINE_FUNC(XCATALOG_ConvertItemReleaseParams)
  XSTATUS status = XSTATUS_OK;
   XERR_GO( Catalog_PbagRequestSem() == X_NDS_OS_STATUS_OK);
  if((XCATALOG_PBAG_LIST[params_handle].entry_handle != params_handle)){
  	status= XCATALOG_ERR_INVALID_PARAMS; /*Invalid handle */
  }else{
     
     XCATALOG_PBAG_LIST[params_handle].entry_handle = ILLEGAL_XCATALOG_PBAG_ENTRY_HANDLE ;
	 
  }
  XDEBUG_EXIT_POINT
  XDEBUG_LOW_REPORT_1(0u,"status:[%d]",status);		
  Catalog_PbagReleaseSem();

  return(status);
}

PUBFUNC XSTATUS XCATALOG_ConvertItem(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle, _in_ XCATALOG_CONVERT_ITEM_TYPE  from_item_type, _in_ XCATALOG_CONVERT_ITEM_TYPE to_item_type)
{
  XDEBUG_DEFINE_FUNC(XCATALOG_ConvertItem)
  XSTATUS status   = XSTATUS_OK;
  XBOOL   is_recording_allowed = XFALSE ;
  XULONG  event_size = 0;
  XULONG  free_quota_size = 0;
  XERR_GO( Catalog_PbagRequestSem() == X_NDS_OS_STATUS_OK);

  if((XCATALOG_PBAG_LIST[params_handle].entry_handle != params_handle)){
  	status   = XCATALOG_ERR_INVALID_PARAMS; /*Invalid handle */
  }
  else{
	  switch(from_item_type)
	  {
	  case E_XCATALOG_CONVERT_ITEM_TYPE_PUSH:
	  	switch(to_item_type)
	  	{
	  	 case E_XCATALOG_CONVERT_ITEM_TYPE_CIMP :
		 	if( XTRUE == Catalog_PbagIsValidEvent(cat_handle,prog_handle,from_item_type))
		 	{
		 	 status = XQUOTA_IsRecordingAllowed(XQUOTA_ID_USER,&is_recording_allowed);
			 if((status == XSTATUS_OK )&&(XTRUE == is_recording_allowed))
			 {
			 	status = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&event_size);
				if(status == XSTATUS_OK )
				{
				 status = XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER,&free_quota_size);
				 if((status == XSTATUS_OK )&&(free_quota_size > event_size))
				 { 
				    status = Catalog_PbagSetPdlProperties(cat_handle,prog_handle,params_handle);
				
				 }
				 else
				 {
				  	/* User quota does not have enough space  */
	               status = XSTATUS_DISK_FULL ;	
           		   XDEBUG_WARNING_1(0u,"Not Enough Space stat[%d}",status); 
				 }
				}
		 	 }
			 else
			 {
			   /* not enought space or status not OK */ 
			   XDEBUG_WARNING_2(0u,"Recording space availble[%d],status[%d}",is_recording_allowed,status); 
			 }

		 	}

		 	break ;
		 default:
		 	/* invalid parameter assert*/
			status   = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("Invalid parameter:to_item_type!");
		 break;	
	  	}
	  break;
	  default :
	  	/* Invalid from_item_type parameter*/
		status   = XCATALOG_ERR_INVALID_PARAMS;
		XDEBUG_ASSERT_ZERO("Invalid parameter:from_item_type!");
		break;
	  }
  	}  /* Valid handle*/
  XDEBUG_EXIT_POINT
  XDEBUG_LOW_REPORT_1(0u,"status:[%d]",status);			
  Catalog_PbagReleaseSem();
  return(status);
}

PRVFUNC XBOOL Catalog_PbagIsValidEvent( _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XCATALOG_CONVERT_ITEM_TYPE from_item_type)
{	
 XDEBUG_DEFINE_FUNC(Catalog_PbagIsValidEvent)

 XSTATUS 		status   = XSTATUS_OK;
 XULONG         booking_type = F_XBOOKING_TYPE_UNDEF;
 XQUOTA_ID quota_id = XQUOTA_ID_UNASSIGNED;
 XEVENT_STATUS	event_status = E_XEVENT_STAT_ILLEGAL;	
 XBOOL 			is_valid = XFALSE ;
 switch(from_item_type)
 {
   case E_XCATALOG_CONVERT_ITEM_TYPE_PUSH :
   if (status == XSTATUS_OK){
	    status = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE, (XULONG*)&booking_type);
   }
   if((status == XSTATUS_OK )&&( booking_type == (F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING))) /* if push booking */
   {
     status = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	 if((status == XSTATUS_OK)&&(event_status == E_XEVENT_STAT_RECORDED))
	 {
	  status = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
	  if((status == XSTATUS_OK)&&(quota_id == XQUOTA_ID_NETWORK))
	  {
	   	is_valid = XTRUE; 
	  }else{
	   /* Not valid candidate for conversion: not in network quota */
	   XDEBUG_WARNING_0(0u," Invalid event NOT in network quota ");  
	  }

	 }
	 else
	 {
		/* Not valid candidate for conversion: not in E_XEVENT_STAT_RECORDED */
	 }
   }
   else
   {
    /* Not valid candidate for conversion: booking_type != (F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING)*/
     
   }
   break;
   default:
   	/* Invalid from_item_type parameter*/
   break;
 }
 XDEBUG_LOW_REPORT_2(0u,"prog_handle:[%d] Isvalid:[%d]",prog_handle,is_valid);	 

 return(is_valid);
}

PRVFUNC XSTATUS Catalog_PbagSetPdlProperties(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle)
{
	XDEBUG_DEFINE_FUNC(Catalog_SetPdlProperties)
    XSTATUS status   = XSTATUS_OK;
	XSTATUS cat_lock_stat = XSTATUS_OK;
		
	XULONG  event_size = 0;
	XI64    xi64_val;
	XCLIENT_ID	client_id = XCLIENT_ILLEGAL_ID;
    XTIME current_time = XTIME_NULL;

	XDEBUG_LOW_REPORT_1 (0u, "Enter> prog_handle [%d] ",prog_handle);
	
	status = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&event_size);
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,event_size); 
	XERR_GO(status == XSTATUS_OK);

	if (status == XSTATUS_OK) {
		cat_lock_stat  = XCATALOG_Lock (cat_handle);
		status = cat_lock_stat ;
	}
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,XTRUE, XTRUE);

	if (cat_lock_stat == XSTATUS_OK){
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
		status = cat_lock_stat ;
	}
	XERR_GO(status == XSTATUS_OK);

	#ifdef PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT
		/* IPVOD entries should be deleted always after boot- temp for PullVOD 1a version! */
		if(status == XSTATUS_OK){
			status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER,
							XTV_IP_VOD_VERSION_NUMBER+1);
		}
	#else /* not PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */
		/* IPVOD entries should be deleted on previous versions */
		if(status == X_OK){
			status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER,
							XTV_IP_VOD_VERSION_NUMBER);
		}
	#endif /* PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */

    status = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,/*(XUSHORT)*/(XULONG)XCATALOG_PBAG_LIST[params_handle].ip_catalog_id); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,/*(XULONG)*/XCATALOG_PBAG_LIST[params_handle].ip_program_id); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,/*(XULONG)*/XCATALOG_PBAG_LIST[params_handle].ip_group_id); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XTRUE);
	XERR_GO(status == XSTATUS_OK);

    /* CIMP*/
    status = XCATALOG_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP,XTRUE);	
	XERR_GO(status == XSTATUS_OK);

	status   = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,E_XDOWNLOAD_BOOKING_STATUS_ENDED);	
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_ALL);	
	XERR_GO(status == XSTATUS_OK);
	
	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_IMPEXP_STATE_MD,E_IMPEXP_MD_STATE_DONE); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_IMPEXP_STATE_CONT,E_IMPEXP_CONT_STATE_IMPORT_COMPLETE); 
	XERR_GO(status == XSTATUS_OK);
	/* MSP properties are set as default values */
	status = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	/* E_XCATALOG_PROP_XTV_S_ASSET_ID( property type Data) & 
	   E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH is set by Engine */
	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH,0); 
	XERR_GO(status == XSTATUS_OK);
	/* Set to false by impex( IMPEXP_JobTransfer) on download complete */
	status = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_QUOTA_RESERVED,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
    XI64SetLong(&xi64_val, 0xFFFFFFFFL, 0xFFFFFFFFL);
	status = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES,&xi64_val); 
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS ,E_XDOWNLOAD_COMPLETION_NORMAL);        
	XERR_GO(status == XSTATUS_OK);	

	/*Set in (IMPEXP_SessionEnd) on download session completion */
	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME,0);                          
	XERR_GO(status == XSTATUS_OK);
	
	status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CIMP_DURATION,0);                    
	XERR_GO(status == XSTATUS_OK);
	
	status = XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_SRC_URL, (XUCHAR *)"");
	XERR_GO(status == XSTATUS_OK);
		

	status = XCATALOG_SetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,F_XBOOKING_TYPE_EXPLICIT);
	XERR_GO(status == XSTATUS_OK); 

	status=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ID,0);
	XERR_GO(status == XSTATUS_OK); 
	status=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,0);
	XERR_GO(status == XSTATUS_OK); 

	status = XCATALOG_GetClient(cat_handle,&client_id);
	XERR_GO(status == XSTATUS_OK);
    if(client_id != XCLIENT_ILLEGAL_ID)
    {
    	status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id);
        XERR_GO(status == XSTATUS_OK);
    }
	/* move the event to user quota */
	status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID,XQUOTA_ID_USER);	 
	XERR_GO(status == XSTATUS_OK); 

	
    status = TDATE_GetCurrent (&current_time);
    if(status == X_OK)
    {
		
        status = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_START_TIME, current_time.time);                          
		XERR_GO(status == XSTATUS_OK);	

		/*It is not possible to set booking time externally by engine.But since this is conversion,allow setting of booking time*/
		status = CATALOG_SetPropNumberInternal( cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TIME ,current_time.time , XTRUE);
		XERR_GO(status == XSTATUS_OK);	

    }

    
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Exit< prog_handle[%d] status[%d]",prog_handle,status);
	return(status);
  
}

/******************************************************************************
 *
 * Catalog_PbagRequestSem -- requesting Pbag semaphore
 *
 *
 ******************************************************************************/

PRVFUNC XSTATUS Catalog_PbagRequestSem(void)
{
	XDEBUG_DEFINE_FUNC(Catalog_PbagRequestSem)

	XSTATUS stat=X_NDS_OS_STATUS_OK;

	if(XcatalogPbagSem!=XNULL)
	{
		if((XcatalogPbagSemCount == 0)||(XcatalogPbagLockingThreadID!= X_NDS_OS_Get_Task_Handle()))
		{	
     	    if ((stat = X_NDS_OS_RequestSemaphore(XcatalogPbagSem)) == X_NDS_OS_STATUS_OK)
			{
			 XcatalogPbagSemCount++;
			 XcatalogPbagLockingThreadID = X_NDS_OS_Get_Task_Handle();
			}
		}
		else{/* XcatalogPbagSemCount!= 0 && XcatalogPbagLockingThreadID == current task handle*/

			XcatalogPbagSemCount++;
		}	
	}
	else{ /*XcatalogPbagSem == XNULL*/
		stat=X_NDS_OS_STATUS_FAIL ;
	}
	return(stat);

}

/******************************************************************************
 *
 * Catalog_PbagReleaseSem -- releasing Pbag semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XSTATUS Catalog_PbagReleaseSem(void)
{
	XDEBUG_DEFINE_FUNC(Catalog_releaseSem)

	XSTATUS stat=X_NDS_OS_STATUS_OK;;

	if(XcatalogPbagSem!=XNULL)
	{
	    if((XcatalogPbagLockingThreadID != X_NDS_OS_Get_Task_Handle())||( XcatalogPbagSemCount == 0 ))
		{ /* Invalied thread trying to free the semaphore or
		     releasing a unaquired Sem*/
		  stat=X_NDS_OS_STATUS_FAIL;
		}
		else{
			 XcatalogPbagSemCount--;
			 if(XcatalogPbagSemCount == 0)
			 {
			 	XcatalogPbagLockingThreadID = 0xFFFFFFFF;
			    stat = X_NDS_OS_ReleaseSemaphore(XcatalogPbagSem);
			 }
		}
	}
	else{ /*XcatalogPbagSem == XNULL*/
		stat=X_NDS_OS_STATUS_FAIL ;
	}
	return(stat);
}


