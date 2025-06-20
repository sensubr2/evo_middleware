/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file lps_cse.c
 *  \brief LPS PRIME recording.
 *
 *  This module is responsible for recording events fall in PRIME TIME Slot
 *
 *  \see lpsapi_cse.h
 *  \see lps_cse.h
 *
 *  $$Author: Prabhu S
 */
/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
#include "stdio.h"
#include "string.h"

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apidbm.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_PPVR_SUPPORT

/* cmcf includes */
#include "system_common.h"
#endif

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_cse.h"
#include "lpsapi_list.h"
#include "lpsapi_init.h"
#include "lps_util.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "lps_dp_xctlgser.h"
#else
#include "lps_xctlgser.h"
#endif
#include "lps_init.h"
#include "lps_xsetup.h"
#include "lps_signup.h"
#include "lps_manrec.h"
#include "lps_debug.h"
#include "lps_list.h"
#include "lps_book.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define CRID_CSE_RECORD_PREFIX      "CRID:///CSE/"
#define CRID_END_OF_TYPE            "/"

#define MAX_CRID_SUBSTR             (32)
#define FREQUENCY_START_MANREC_CRID (5)

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
static void    CreateCSERecordCrid(_in_ LOCATOR* service_locator, _in_ XTV_EVENT_BOOKING_OPTION* xtv_booking_option, _in_out_ XPUSH_CRID* crid);

static void    AddServiceReferenceInCSERecordCrid(_in_ SERVICE_REF* srv_ref, _in_out_ XPUSH_CRID* crid);

static void    AddStartTimeInCSERecordCrid(_in_out_ XPUSH_CRID* crid, _in_ CSE_RECORD_BOOKING_OPTION* cse_record_option);

static void    AddDurationInCSERecordCrid(_in_out_ XPUSH_CRID* crid, _in_ CSE_RECORD_BOOKING_OPTION* cse_record_option);

static void    AddGuardTimeInCSERecordCrid(_in_out_ XPUSH_CRID* crid, _in_ CSE_RECORD_BOOKING_OPTION* cse_record_option);

static XSTATUS GetCSERecordBookingState(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XPUSH_CRID* crid, _out_ XTV_BOOKING_STATUS* booking_state);


/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/

XSTATUS LPS_API_CSE_SetExplictBooking(_in_ LOCATOR *event_locator)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;
    F_XBOOKING_TYPE             booking_type            = F_XBOOKING_TYPE_UNDEF ;
    ULONG                       planner_flag            = F_XPLANNER_FLAGS_UNDEF;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CSE_SetExplictBooking", "Entry"));
    LPS_MUTEX_LOCK;

    if(event_locator != NULL)
    {

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                   &program_handle);
    }
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingTypeProperty (catalog_handle, program_handle,
                                                                                      &booking_type);
        /* Set the propery only if it is prime time booking & no other booking type propery is set
           for that perticular event */
        if(booking_type == F_XBOOKING_TYPE_CSER)
        {
            xstatus = LPSXCTLGSER_SetXTVEventBookingTypeProperty(catalog_handle, program_handle,
                                                        (booking_type | F_XBOOKING_TYPE_EXPLICIT) );
            xstatus|= LPSXCTLGSER_GetXTVEventPlannerFlagsProperty(catalog_handle,program_handle,
                                                                                     &planner_flag );
            xstatus|= LPSXCTLGSER_SetXTVEventPlannerFlagsProperty(catalog_handle,program_handle,
                                                         (planner_flag | F_XPLANNER_FLAGS_PLANNER) );
            xstatus|= LPS_API_XCtlgSetXTVEventExpiryDate(event_locator, (ULONG)XCATALOG_EXP_DATE_DEFAULT);
            if (XSTATUS_OK != xstatus)
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CSE_SetExplictBooking: ",
                                                   "Unable to save the content into user space \n"));
            }
        }
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CSE_SetExplictBooking", "Exit"));

}

XSTATUS LPS_API_CSE_BookRecord(_in_ LOCATOR*                    service_locator,
                               _in_ XTV_EVENT_BOOKING_OPTION*   xtv_booking_option,
                               _out_ XTV_BOOKING_STATUS*        booking_state,
                               _out_ XTV_COLLECTION_INFO*       xtv_collection_info)
{
   XSTATUS              xstatus = XSTATUS_ERROR;
   XUCHAR*              title = NULL;
   XULONG               title_length = 0;
   XPUSH_CRID           crid = { { 0 } };
   XSIGNUP_HANDLE       signup_handle = XSIGNUP_ILLEGAL_HANDLE;
   XSIGNUP_LIST_HANDLE  signup_list_handle = XSIGNUP_LIST_ILLEGAL;
   XTV_SIGNUP_PROP      signup_prop = { 0 };
   XULONG               total_signup_booked = 0;

   if((booking_state == NULL) || (service_locator == NULL) || (xtv_booking_option == NULL))
   {
      LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_CSE_BookRecord ", "[ Pre conditions fail ]"));
      return XSTATUS_ERROR;
   }

   LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_CSE_BookRecord ", "Entry"));

   LPS_MUTEX_LOCK;

   xstatus = LPSSIGNUP_GetNumberOfCSRActiveSignups(&total_signup_booked);
   	 
   if(xstatus == XSTATUS_OK)
   {
      if(total_signup_booked >= EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP)
      {
			
         *booking_state = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
         xstatus = XSTATUS_ERROR;
      }
   }

   if(xstatus == XSTATUS_OK)
   {
      CreateCSERecordCrid(service_locator, xtv_booking_option, &crid);

      LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CSE_BookRecord: ", "CreateCSERecordCrid:: %s", &(crid.buf)));


      LPSSIGNUP_GetCleanPrioritizerSignupListHandle();

      signup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_CSER);

      xstatus = GetCSERecordBookingState(signup_list_handle, &crid, booking_state);

      if(xstatus == XSTATUS_OK)
      {
         xstatus = XSIGNUP_Add(signup_list_handle, &crid, &signup_handle);

         if((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
         {
            //title = xtv_booking_option->manual_record_option.manual_record_title;
            //APIStrLen(title, (USHORT*) &title_length);
            //APIStrnCpy((UBYTE*) &(signup_prop.collection_name), (const UBYTE*) title, (USHORT) title_length);
            signup_prop.collection_type = XTV_COLLECTION_TYPE_CSER;

            xstatus = LPS_API_XSignupCreateSignupProperties(service_locator, &signup_prop);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CSE_BookRecord: ", "LPS_API_XSignupCreateSignupProperties:: xstatus:%d", xstatus));

         }

         if(xstatus == XSTATUS_OK)
         {
            xstatus = LPS_API_XSignupProcessSignupAction(&signup_prop, signup_handle);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CSE_BookRecord: ", "LPS_API_XSignupProcessSignupAction:: xstatus:%d", xstatus));


            if((xstatus == XSTATUS_OK) && (xtv_collection_info != NULL))
            {
               xtv_collection_info->signup_id = signup_handle.id;
               xtv_collection_info->collection_type = XTV_COLLECTION_TYPE_CSER;

               xstatus = LPS_API_XSignupGetCollectionInfo(xtv_collection_info);
               LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CSE_BookRecord: ", "LPS_API_XSignupGetCollectionInfo:: xstatus:%d", xstatus));

            }
         }
      }
   }

   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CSE_BookRecord: ", "xstatus:%d", xstatus));
   

   LPS_MUTEX_UNLOCK;
   LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_CSE_BookRecord: ", "Exit"));
   

   return xstatus;
}

/************************* Internal functions to AppEngine ***************************/
/**************************** static function definition **********************/

/*function to create the crid for PRIME SLOT Recordings */
static void CreateCSERecordCrid(_in_ LOCATOR*                    service_locator,
                                _in_ XTV_EVENT_BOOKING_OPTION*   xtv_booking_option,
                                _in_out_ XPUSH_CRID*             crid)
{
   /* Insert the CRID type :: CRID://CSE/ */
   sprintf((char*) crid->buf, "%s", CRID_CSE_RECORD_PREFIX);

   /* Now build up the channel reference ::CRID://CSE/<service_ref>/ */
   AddServiceReferenceInCSERecordCrid(&(service_locator->loc.srv_ref), crid);

   /* Start time in the CRID ::
     * CRID: //CSE/<service_ref>/<start_time> */
   AddStartTimeInCSERecordCrid(crid, &(xtv_booking_option->cse_record_option));

   /* Duration in the CRID ::
     * CRID://CSE/<service_ref>/<start_time>/<duration>*/
   AddDurationInCSERecordCrid(crid, &(xtv_booking_option->cse_record_option));

   /* Guard Duration in the CRID ::
     * CRID://CSE/<service_ref>/<start_time>/<duration>/<start_guard_duration>/<end_guard_duration>*/
   AddGuardTimeInCSERecordCrid(crid, &(xtv_booking_option->cse_record_option));

   /*NULL terminator*/
   crid->buf[CRID_BUF_SIZE - 1] = '\0';
}



/*function to create the crid for PRIME SLOT Update (Start Time/Duration) */
static void CreateCSERecordCridFromCollectionInfo( _in_ XTV_COLLECTION_INFO* xtv_collection_info,
                                _in_out_ XPUSH_CRID*             crid)
{

   CSE_RECORD_BOOKING_OPTION booking_params;
   /* Insert the CRID type :: CRID://CSE/ */
   sprintf((char*) crid->buf, "%s", CRID_CSE_RECORD_PREFIX);

   /* Now build up the channel reference ::CRID://CSE/<service_ref>/ */
   AddServiceReferenceInCSERecordCrid(&(xtv_collection_info->service), crid);

   booking_params.start_time = xtv_collection_info->start_time;
   booking_params.duration   = xtv_collection_info->duration;
   booking_params.start_guard_duration = xtv_collection_info->cser_start_guard_time;
   booking_params.end_guard_duration = xtv_collection_info->cser_end_guard_time;
   /* Start time in the CRID ::
     * CRID: //CSE/<service_ref>/<start_time> */
   AddStartTimeInCSERecordCrid(crid, &(booking_params));

   /* Duration in the CRID ::
     * CRID://CSE/<service_ref>/<start_time>/<duration>*/
   AddDurationInCSERecordCrid(crid, &(booking_params));

   /* Guard Duration in the CRID ::
     * CRID://CSE/<service_ref>/<start_time>/<duration>/<start_guard_duration>/<end_guard_duration>*/
   AddGuardTimeInCSERecordCrid(crid, &(booking_params));

   /*NULL terminator*/
   crid->buf[CRID_BUF_SIZE - 1] = '\0';
}

/*function to add the Service Reference In PRIME TIME Record Crid*/
static void AddServiceReferenceInCSERecordCrid(_in_ SERVICE_REF*       srv_ref,
                                               _in_out_ XPUSH_CRID*    crid)
{
   UBYTE sub_str[MAX_CRID_SUBSTR] = { 0 };

   sprintf((char*) sub_str, "%04hX%04hX%04hX", srv_ref->service_id, srv_ref->original_network_id, srv_ref->transport_stream_id);

   strcat((char*) crid->buf, (char*) sub_str);
   strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

/* function to add the Start time in PRIME TIME Record Crid in following format
 * "month"+" day of month"+"/"+"hours"+"minute" */
static void AddStartTimeInCSERecordCrid(_in_out_ XPUSH_CRID*             crid,
                                        _in_ CSE_RECORD_BOOKING_OPTION*  cse_record_option)
{
   UBYTE sub_str[MAX_CRID_SUBSTR] = { 0 };
   NDS_TIME 	  nds_ansi_tm		  = {0};
   STATUS		   status		   = ERROR		   ;
 
   status = APIAnsiTimeTypeToNdsTime(&(cse_record_option->start_time), &nds_ansi_tm);   
   sprintf((char*) sub_str, "%05ld", nds_ansi_tm.mutc);
   strcat((char*) crid->buf, (char*) sub_str);
   strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

/*function to add the Duration In PRIME TIME Record Crid*/
static void AddDurationInCSERecordCrid(_in_out_ XPUSH_CRID*             crid,
                                       _in_ CSE_RECORD_BOOKING_OPTION*  cse_record_option)
{
   UBYTE sub_str[MAX_CRID_SUBSTR] = { 0 };

   sprintf((char*) sub_str, "%05ld", cse_record_option->duration);
   strcat((char*) crid->buf, (char*) sub_str);
   strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);   
}

static void    AddGuardTimeInCSERecordCrid(_in_out_ XPUSH_CRID* crid,
												_in_ CSE_RECORD_BOOKING_OPTION* cse_record_option)
{
   UBYTE sub_str[MAX_CRID_SUBSTR] = { 0 };

   sprintf((char*) sub_str, "%05ld/%05ld", cse_record_option->start_guard_duration, cse_record_option->end_guard_duration);
   strcat((char*) crid->buf, (char*) sub_str);
}

/*function to Get PRIME TIME Record Booking State*/
static XSTATUS GetCSERecordBookingState(_in_ XSIGNUP_LIST_HANDLE   signup_list_handle,
                                        _in_ XPUSH_CRID*           crid,
                                        _out_ XTV_BOOKING_STATUS*  booking_state)
{
   XSTATUS        xstatus = XSTATUS_ERROR;
   XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;

   xstatus = XSIGNUP_FindByCrid(signup_list_handle, &signup_handle, crid);

   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetCSERecordBookingState:: ", "XSIGNUP_FindByCrid:: xstatus::%d", xstatus));
   

   if((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
   {
	
      *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
      xstatus = XSTATUS_ERROR;
   }
   else if(xstatus == W_XSIGNUP_NO_ITEM)
   {
	
      xstatus = XSTATUS_OK;
   }

   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetCSERecordBookingState:: ", "*booking_state:%d, xstatus:%d", *booking_state, xstatus));
   

   return xstatus;
}

XSTATUS LPS_API_CSE_DeleteRecord(_in_ XSIGNUP_ID signup_id,_in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{

   XSTATUS xstatus = XSTATUS_ERROR;
   XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
   XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;
   
   LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"LPS_API_CSE_DeleteRecord :", "Entry"));
   LPS_MUTEX_LOCK;

   LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
   xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_CSER);

   xstatus = LPSSIGNUP_FindById (xsignup_list_handle,signup_id, &signup_handle);

   if (xstatus == XSTATUS_OK)
   {
     if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
     {   
         xstatus = LPSSIGNUP_Delete(XTV_COLLECTION_TYPE_CSER, signup_handle, cancel_option);
         if (xstatus != XSTATUS_OK)
         {           		 
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_CSE_DeleteRecord :","[LPSSIGNUP_Delete Fails and returns = %d]", xstatus ));		 
         } 			
         LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);		 
     }		 
   }    		
   else
   {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_CSE_DeleteRecord :","[LPSSIGNUP_FindById Fails and returns = %d]", xstatus ));
   }

   LPS_MUTEX_UNLOCK;
   LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CSE_DeleteRecord :", "Exit"));

   return xstatus;
}


/**********************************************************************************************

Description     -   Handles Prime Time configurations (Starttime/Duration) change from user

Input           -   xtv_collection_info->signup_id
                    xtv_collection_info->collection_type                       
                    xtv_collection_info->service
                    xtv_collection_info->start_time duration  
                    xtv_collection_info->duration    
                    xtv_collection_info->start_extension
					xtv_collection_info->end_extension
Output          -   
***********************************************************************************************/

XSTATUS LPS_API_CSE_UpdateSignupCridStr( _in_out_ XTV_COLLECTION_INFO*       xtv_collection_info)
{

    XPUSH_CRID           crid = { { 0 } }; 	
    XPUSH_CRID           crid_tst = { { 0 } }; 		 
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;
    XCATHANDLE 		 cat_handle 	 = XCATHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :", "Entry"));	
    LPS_MUTEX_LOCK;
	
    if(LPSSIGNUP_GetSignUpDBState() != XSIGNUP_READY)
    {
	   LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr:","SignUp DB not ready \n"));
       return xstatus;
    }

    cat_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    CreateCSERecordCridFromCollectionInfo(xtv_collection_info, &crid);
	
    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_CSER);
	 
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        xstatus = LPSSIGNUP_FindById (xsignup_list_handle, xtv_collection_info->signup_id, &signup_handle);
        if(XSTATUS_OK == xstatus)
        {
           xstatus = LPSSIGNUP_GetCrid(&signup_handle,XTV_COLLECTION_TYPE_CSER,crid_tst.buf); 					 
           if(xstatus == XSTATUS_OK)
  	       {
               xstatus = LPSSIGNUP_SetPropString(xsignup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid.buf);
               if(xstatus == XSTATUS_OK)
               {
                    xstatus = LPSSIGNUP_PropagateProperty(xsignup_list_handle,cat_handle,signup_handle,E_XSIGNUP_PROP_CRID);
                    if (xstatus != XSTATUS_OK)
                        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :","[LPSSIGNUP_SetPropString Fails and returns = %d]", xstatus ));													
               }					
           }	 
           else
           {
                LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :","[LPSSIGNUP_GetCrid Fails and returns = %d]", xstatus ));							
           }
        }     
        else
        { 
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :","[LPSSIGNUP_FindById Fails and returns = %d]", xstatus ));			
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);

    } 
	else
    {
        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :","[LPSSIGNUP_LockXSignupDB Fails and returns = %d]", xstatus ));						
    }		
    
    LPS_MUTEX_UNLOCK;	
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CSE_UpdateSignupCridStr :", "Exit"));	
}


   

