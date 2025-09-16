/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: xapp_general.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"
#include "xremotemsg.h"
#include "xrpc.h"

#include <stdarg.h>
#include <winsock2.h>
#include <stdio.h>
#include <psapi.h>
#include <tchar.h>


#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XCATHANDLE xapp_cat_handle [NUM_DESTINATIONS] ;
XCLIENT_ID xapp_client_id [NUM_DESTINATIONS] ; 

int xapp_destination = 0 ;                 /* The destination that the xapp refers to, 0 by default */
int xapp_delay_time = 0 ;

unsigned long xapp_process_handle = -1 ; 
unsigned long user_process_handle = -1 ;

WSADATA				wsaData;	
SOCKET log_socket;
static struct sockaddr_in	process_address;
static int addr_len = sizeof(struct sockaddr_in);

#if defined (EzLogTool)	
SOCKET s_socket;
static struct sockaddr_in	service_address;
#endif //EzLogTool

int stb_com_port = 0;
char stb_ip [16] = LOCAL_HOST;
int xapp_log_port=0;
int stb_log_port=0;
 
char image_project [25]="None";
char image_platform [25]="None";
char tree_version [25]="None";
char xtv_version [25]="None";
char xapp_run_date [20]={0};
 
//JU@NDS see explanation in xapp.h
XBOOL stop_rb;
 
//JU@NDS for functions set and get XappConflcitHandle
XRCM_CONFLICT_HANDLE temp_xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
 
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
XBOOL RB_Active_But_Not_Cleaned=XFALSE;//snigdhad: for new 37 API 
XBOOL We_Need_To_Clean=XFALSE;
#endif

/*****************************************************************************\
  \Private functions definitions
\*****************************************************************************/

void SetMsgGroup ( _out_ int * msgGroup ) ;

/* Notifications */
void StartNotificationsProcess ( void ) ;
void XAPP_GetNotification ( _in_ XCLIENT_notifyParams *params ) ;
void Handle_Notification ( XCLIENT_notifyParams * params ) ;
XSTATUS XAPP_InitLogForXProcess ();
XSTATUS XAPP_ActivateXProcess (_in_ char *xapp_path);

void Handle_Led ( void ) ;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */


/*===========================================================================*/
/* XAPP General functions section */


/*===========================================================================*/
XSTATUS XAPP_Infra_Init ( _in_ char * ip, _in_ int com_port, _in_ char *xapp_path )  
/*!<
  \Description: initializes XRPC and xremote_msg, creates folders and inits xprocess
  \Parameters:
      \- stb_ip
      \- com_port            
	  \- xapp_path
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status =XSTATUS_OK;

	stb_com_port = com_port;
	strcpy_s (stb_ip,sizeof (stb_ip),  ip);
	
	//If user run XApp with 'default' as STB name, don't run XProcess
	if (strcmp (stb_name, "default") != 0)
	{
	XAPP_ActivateXProcess (xapp_path);
		XAPP_REMOTE_InitXProcessComm ();
	}
	else
	{
		XAPP_Debug (XSTATUS_OK, "STB Name is 'default', therefore XProcess will ignore this run.");
	}

	//MA@NDS: XProcess doesn't listen to XApp Logs anymore...
	//XAPP_InitLogForXProcess ( );
	
#if defined (XREMOTEMSG_UDP)
	if (strcmp (stb_ip, LOCAL_HOST) != 0)
	{
		status = XRemoteMsg_ConnectionIP_Init(stb_ip, stb_com_port);
		XAPP_Debug ( status, "XRemoteMsg_ConnectionIP_Init [%s, %d], returned status [%d]", stb_ip, stb_com_port , status) ;
		if ( status != X_OK )
			return status;
	}
#endif //(XREMOTEMSG_UDP)

	status = XRemoteMsg_Init_PVR(stb_com_port ) ;
	XAPP_Debug ( status, "XRemoteMsg_Init_PVR [%d], returned status [%d]", stb_com_port , status) ;

	if ( status != X_OK )
	{
		return status;
	}

	status = XRPC_Init_PVR() ;
	XAPP_Debug ( status, "XRPC_Init_pvr , returned status [%d]" , status) ;

	if ( status != X_OK )
	{
		return status;
	}

	status = XRPC_MODULES_Init_PVR();
	if ( status != X_OK )
	{
		return status;
	}

	status = XAPP_GetImageVersions ();

	status = XAPP_CreateXAPPLOGSFolders ();

	//XAPP_REMOTE_InitXProcessComm ();

	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS XAPP_Init (  )  
/*!<
  \Description: opens client and catalog for xapp and inits xapp modules
  \Parameters:
      \- none           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status =XSTATUS_OK;

	StartNotificationsProcess () ;

   	status = XAPP_OpenClientAndCatalog (XAPP_CAT_NAME, XAPP_CLIENT_NAME) ;
	
	/* Init the XAPP different modules */
	status |= XAPP_AUTO_Init () ; 
	status |= XAPP_CTLG_Init () ; 
	status |= XAPP_LIVE_Init () ; 
	status |= XAPP_PLAY_Init () ; 
#if !defined (PROJECT_WITHOUT_XPUSH)
	status |= XAPP_PUSH_Init () ; 
#endif
	status |= XAPP_PVR_Init () ; 
	status |= XAPP_RB_Init () ; 
	status |= XAPP_RCM_Init () ; 
	status |= XAPP_SCHED_Init () ; 
	status |= XAPP_SETUP_Init () ; 
	status |= XAPP_UTIL_Init () ; 
	status |= XAPP_DEVICEMAN_Init (); 
#if defined (XTVSER_CONFIG_PROJECT_MOR)
	status |= MWARE_Init ();
        status |=XAPP_XTVSIGNUP_Init();//Snigdhad:For MR on MOR:
#endif
#if defined(XAPP_USE_DTUNE)
	status |= XAPP_DTune_Init () ;
#endif
	XAPP_SetDelay ( 0 ) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_StopRecordings ( void ) 
/*!<
  \Description: Stop all recordings,
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ; 
	XPROGHANDLE		prog_handle ;
	int				i ; 

	status = XSTATUS_OK ;

	for ( i = 1; i <= XAPP_NUM_TUNERS; i++ )
	{
	        prog_handle = XPROGHANDLE_ILLEGAL ;

		status = XAPP_GetRecordingProgHandle ( i, &prog_handle ) ;

		if ( prog_handle != XPROGHANDLE_ILLEGAL )
		{
			status = XAPP_CTLG_StopRecording ( prog_handle ) ;
		}
	}


	return status ; 

}

/*===========================================================================*/
XSTATUS XAPP_StopXpush ( void ) 
/*!<
  \Description: stop xpush signups 
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ; 

	status = XSTATUS_OK ;

	//The following function is only for FOXTEL!!!!
	SCRIPT_UnRegisterAllCrids();

	return status ; 

}
/*===========================================================================*/
XSTATUS XAPP_DeleteCatalog ( void ) 
/*!<
  \Description: Empty the catalog, 
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ; 
	XULONG			num_items ;
	int try_num;  //number of attemps to delete catalog
	/*XULONG i;
	XPROGHANDLE		prog_handle ;*/

	status = XSTATUS_OK ;
	try_num = 0;

	/* DeleteAll has a bug - to avoid it keep deleting until the catalog is empty */
	status = XAPP_CTLG_GetNumItems ( &num_items ) ; 

	if (status == XSTATUS_ERROR)
		return status;
//JU@NDS I changed it to 3 times - we didn't see that 10 times help but it add a lot of warning prints to scripts
	while ( num_items > 0 && try_num < 3)
    {
        try_num ++;
		status = XAPP_CTLG_DeleteAll () ; 
		status = XAPP_CTLG_GetNumItems ( &num_items ) ; 

		if (status == XSTATUS_ERROR)
			return status;
	}

	/* AG@NDS: move this code to function XAPP_CTLG_DeleteAll
	if (num_items > 0)
	{ //failed to delete catalog 
       	//AG@NDS: status = XAPP_CTLG_SetFilterSort ( E_XFILTER_NONE, E_XSORT_NONE) ;
		status = XAPP_CTLG_SetFilterSort ( E_XFILTER_EPG_ALL, E_XSORT_NONE) ;
		status = XAPP_CTLG_GetNumItems ( & num_items ) ;

			for (i=0; i<num_items; i++)
			{
				status = XAPP_CTLG_GetItem ( i , &prog_handle) ;
				status = XAPP_CTLG_DeleteItem (prog_handle);
			}
		   
			status = XAPP_CTLG_GetNumItems ( & num_items ) ;

			if (num_items !=0){ //still failed to delete catalog 
				return XSTATUS_ERROR;
			}else{
			   return XSTATUS_OK;
			}
	}*/

	return status ; 
  
}
/*===========================================================================*/
//JU@NDS parameter should be XULONG if we want to support long delay
XSTATUS XAPP_Delay ( _in_ XULONG milli ) 
/*!<
  \Description: 
  \Parameters:
      \- milli	the number of milli seconds to delay
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XULONG time ; 

	time = (XULONG)(X_NDS_OS_Time_Tick_Per_Sec() * (milli/1000) ) ;
	
	X_NDS_OS_Time_Delay ( time ) ;

	return XSTATUS_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_GetClient ( _out_ XCLIENT_ID * client_id )  
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ;

	status = XAPP_GetDestination ( &dest ) ; 

	*client_id = xapp_client_id [dest] ;

	return X_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_SetClient ( _in_ XCLIENT_ID client_id )  
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ;

	status = XAPP_GetDestination ( &dest ) ; 

	xapp_client_id [dest] = client_id ;

	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetCatalog ( _out_ XCATHANDLE * cat_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	int		dest ; 

	status = XAPP_GetDestination ( &dest ) ; 

	* cat_handle = xapp_cat_handle [dest] ;

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_SetCatalog ( _in_ XCATHANDLE cat_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	int		dest ; 

	status = XAPP_GetDestination ( &dest ) ; 

	xapp_cat_handle [dest] = cat_handle ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_OpenClientAndCatalog ( _in_ XUCHAR         * cat_name,                                     
							        _in_ XUCHAR         * client_name)  
/*!<
  \Description: 
  \Parameters:
      \- cat_name
	  \- cat_handle
	  \- client_name
	  \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	

	XSTATUS				status = XSTATUS_OK;
    XCLIENT_notifyFUNC	TestAppNotifFunc = XAPP_ReceiveNotification ;    	
    char				catName[8], name[20];
	int					msgGroup;   
	XCLIENT_ID			tempClientId;
	int					avg_time;
	int					calls, delays;
	MWARE_TIME			mw_time1, mw_time2;
	int i;
	int					dest;
	XLOCATOR			xdec;
    status = XAPP_SCHED_GetCurrentTime ( &mw_time1 ) ; 
   
    for ( i = 0; i< NUM_DESTINATIONS; i++ )
    {            
      sprintf_s (name, sizeof (name),"%s%d",client_name,i ) ; 	  

	  calls = delays = 0;

	  /* if the xapp client already exists (from a previous run) - close it first */
	  status = XCLIENT_FindByName ( (XUCHAR*)name ,&tempClientId ) ;
	  XAPP_Debug ( status, "XCLIENT_FindByName:  id [%d], name [%s], returned status [%d]", tempClientId, name, status ) ;		 
	  calls++;
	  
	  if (tempClientId != XCLIENT_ILLEGAL_ID)
	  {
		  /* first set the notifications for the clients to NONE */		    
		  status = XCLIENT_SetPropNumber ( tempClientId, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_NONE); 			
		  XAPP_Debug(status, "XCLIENT_SetPropNumber: client id [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [F_XCLIENT_MSG_GROUP_NONE], returned status [%d]",tempClientId , status ); 	   		    
		  calls++;

		  status = XCLIENT_Close ( tempClientId ) ;
		  XAPP_Debug ( status, "XCLIENT_Close:  id [%d], returned status [%d]", tempClientId , status) ;			  
		  calls++;
	  }

	  status = XCLIENT_Add ( (XUCHAR*)name ,&xapp_client_id[i] ) ;	    
	  XAPP_Debug ( status, "XCLIENT_Add:  id [%d], name [%s], returned status [%d]", xapp_client_id[i], name , status) ;	
	  
	  status = XAPP_GetDestination ( &dest ) ;
	  status = XMW_LOCATOR_MakeDecoder(dest, &xdec); 
	  XPVR_AddDestinationClient(&xdec,xapp_client_id[i]);
	
	  calls++;
   }
  
   if ( (status != XSTATUS_OK) || (xapp_client_id[i] == XCLIENT_ILLEGAL_ID) )
   {	   
	   for ( i = 0; i< NUM_DESTINATIONS; i++ )      
	   {            
		   char name[20];         
		   sprintf_s(name,sizeof (name), "%s%d",client_name,i);	      
		   status = XCLIENT_Add ( (XUCHAR*)name ,&xapp_client_id[i] ) ;
		   XAPP_Debug ( status, "XCLIENT_Add:  id [%d], name [%s] , returned status [%d]", xapp_client_id[i], name, status ) ;	      		   
		   calls++;
	   }       
    
	  /* if XCLIENT_Add failed twice - halt xapp */
	  XAPP_Assert ( (status == XSTATUS_OK && xapp_client_id[i] != XCLIENT_ILLEGAL_ID), "XCLIENT_ADD" ) ;      
   }

   /* open client for the xapp (up to 2 trials ) */
   for ( i = 0; i < NUM_DESTINATIONS; i++ )
   {
	   status = XCLIENT_Open ( xapp_client_id[i], E_XCLIENT_NOTIFY_TYPE_FUNCTION, TestAppNotifFunc ) ;      
	   XAPP_Debug ( status, "XCLIENT_Open: client id [%d], , returned status [%d]", xapp_client_id[i] , status) ;	   
	   calls++;
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
	  status = XCLIENT_RegisterBroadcast((XUCHAR*)name, E_XCLIENT_NOTIFY_TYPE_FUNCTION, TestAppNotifFunc);
#endif
	   if (status != XSTATUS_OK)
	   {
		   status = XCLIENT_Close( xapp_client_id[i] ) ;         
		   XAPP_Debug( status, "XCLIENT_Close: client id [%d], , returned status [%d]", xapp_client_id[i] , status);  
		   calls++;
		
		   status = XCLIENT_Open(xapp_client_id[i],E_XCLIENT_NOTIFY_TYPE_FUNCTION,TestAppNotifFunc);   		   			
		   XAPP_Debug( status, "XCLIENT_Open: client id [%d], , returned status [%d]", xapp_client_id[i], status);            			   
		   calls++;
			
		   XAPP_Assert(status == XSTATUS_OK , "XCLIENT_OPEN");      
	   }
   }

   for ( i = 0; i< NUM_DESTINATIONS; i++)      
   {	
	   status = XCLIENT_SetPropNumber(xapp_client_id[i], E_XCLIENT_PROP_MIN_PRIORITY, 0);         
	   XAPP_Debug( status, "XCLIENT_SetPropNumber: client id [%d], prop [%d], returned status [%d]", xapp_client_id[i], E_XCLIENT_PROP_MIN_PRIORITY, status);      
	   calls++;
		   
	   XAPP_Assert(status == XSTATUS_OK, "XCLIENT_SetPropNumber");      
      
	   status = XCLIENT_SetPropNumber(xapp_client_id[i], E_XCLIENT_PROP_MAX_PRIORITY,  5);         
	   XAPP_Debug( status, "XCLIENT_SetPropNumber: client id [%d], prop[%d], returned status [%d]", xapp_client_id[i], E_XCLIENT_PROP_MAX_PRIORITY, status);         	   
	   calls++;

	   XAPP_Assert(status == XSTATUS_OK, "XCLIENT_SetPropNumber");      

	   status = XCLIENT_SetPropNumber(xapp_client_id[i], E_XCLIENT_PROP_BOOKING_PRIORITY, 5);         
	   XAPP_Debug( status, "XCLIENT_SetPropNumber: client id [%d], prop [%d], returned status [%d]", xapp_client_id[i], E_XCLIENT_PROP_BOOKING_PRIORITY, status);         	   
	   calls++;

	   XAPP_Assert(status == XSTATUS_OK , "XCLIENT_SetPropNumber");    

	   msgGroup =  F_XCLIENT_MSG_GROUP_NONE;
	
	   SetMsgGroup(&msgGroup);

   	   /* set the notifications for F_XCLIENT_MSG_GROUP_NONE */
	   status = XCLIENT_SetPropNumber(xapp_client_id[i], E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, msgGroup); 
	   XAPP_Debug( status, "XCLIENT_SetPropNumber: client id [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [%d], returned status [%d]", xapp_client_id[i], msgGroup, status );  
	   calls++;

	   XAPP_Assert ( status == XSTATUS_OK , "XCLIENT_SetPropNumber" ) ;      
	    
   	   strcpy_s(catName, sizeof (catName), "xappCat");
	   status = XCATALOG_Open ( &xapp_cat_handle[i],(XUCHAR*)catName ) ;   
	   XAPP_Debug( status, "XCATALOG_Open:  cat handle [0x%x], cat name [%s]", xapp_cat_handle[i], catName);   
	   calls++;
  
	   XAPP_Assert(status == XSTATUS_OK , "XCATALOG_Open");      

	   status = XCATALOG_SetClient ( xapp_cat_handle[i], xapp_client_id[i] ) ;      
	   XAPP_Debug( status, "XCATALOG_SetClient: cat [0x%x], client id [%d]", xapp_cat_handle[i], xapp_client_id[i]);        
	   calls++;

	   XAPP_Assert ( status == XSTATUS_OK , "XCATALOG_SetClient" ) ;      
  
	   //AG@NDS: status = XCATALOG_FilterSortType ( xapp_cat_handle[i], E_XFILTER_NONE, E_XSORT_TIME ) ;   
	   status = XCATALOG_FilterSortType ( xapp_cat_handle[i], E_XFILTER_EPG_ALL, E_XSORT_TIME ) ;   
	   calls++;
   
	   XAPP_Assert ( status == XSTATUS_OK , "XCATALOG_FilterSortType" ) ;      
   }
 
   status = MWARE_GetCurrentTime ( &mw_time2 ) ;	
   avg_time =( ( (mw_time2.time *1000 + mw_time2.milli) - (mw_time1.time*1000 + mw_time1.milli) - delays) / calls);
#if ! defined (XTVSER_CONFIG_PROJECT_MOR) && ! defined (XTVSER_CONFIG_PROJECT_DIRECTV)
   RegisterTaskOnOTV();
#endif
   return X_OK;
}


/*===========================================================================*/
XSTATUS XAPP_CloseClientAndCatalog ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS status ; 
	int		i ;

	/* close the xpush catalog if it exists */
#if !defined (PROJECT_WITHOUT_XPUSH)
	status = XAPP_PUSH_Term () ;
#endif
	
	for ( i = 0; i < NUM_DESTINATIONS; i++ )
	{
	   if ( xapp_cat_handle[i] != XCATHANDLE_ILLEGAL )	
	   { 
		   status = XAPP_CTLG_Close ( xapp_cat_handle[i] ) ;					
		   XAPP_Debug ( status, "XCATALOG_Close:  cat handle [0x%x], returned status [%d]", xapp_cat_handle[i] , status) ;		   		   
	   }
   
	   if ( xapp_client_id[i] != XCLIENT_ILLEGAL_ID )
	   {	   		
		   status = XCLIENT_Close ( xapp_client_id[i] ) ;        		
		   XAPP_Debug ( status, "XCLIENT_Close: client id [%d], returned status [%d]", xapp_client_id[i] , status) ;
						
	   	   /* set the notifications for F_XCLIENT_MSG_GROUP_NONE, for the next xapp run not to get notifications */
		   status = XCLIENT_SetPropNumber ( xapp_client_id[i], E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_NONE ) ; 			
		   XAPP_Debug ( status, "XCLIENT_SetPropNumber: client id [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [F_XCLIENT_MSG_GROUP_NONE], returned status [%d]", xapp_client_id[i], status) ; 	   		   
		}
   }

   status = MWARE_Close () ;

   return status ; 
}


/*===========================================================================*/
XSTATUS XAPP_Shut( void )  
/*!<
  \Description:  close the client and catalog, stop listening to notifiactions, etc
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS status ;
	int		i ;
	
	for ( i = 0; i< NUM_DESTINATIONS ; i++ )
	{
		if ( xapp_cat_handle[i] != XCATHANDLE_ILLEGAL )	
			status = XAPP_CTLG_Close ( xapp_cat_handle[i] ) ;					
	
	
		if ( xapp_client_id[i] != XCLIENT_ILLEGAL_ID )   
		{
			/* set the notifications for F_XCLIENT_MSG_GROUP_NONE, for the next xapp run not to get notifications */
			status = XCLIENT_SetPropNumber ( xapp_client_id[i], E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_NONE ) ; 			
			XAPP_Debug ( status, "XCLIENT_SetPropNumber: client id [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [F_XCLIENT_MSG_GROUP_NONE], returned status [%d]", xapp_client_id[i] , status) ; 	    

	   		status = XCLIENT_Close ( xapp_client_id[i] ) ;        
			XAPP_Debug ( status, "XCLIENT_Close: client id [%d], returned status [%d]", xapp_client_id[i], status) ;
		}
	}

   status = MWARE_Close();
   return status;
}

/*===========================================================================*/
XSTATUS XAPP_GetLiveTuner ( _out_ XULONG * tuner_num )  
/*!<
  \Description: 
  \Parameters:
      \- tuner_num            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRecordingProgId ( _in_ XULONG		   tuner_num, 
								  _out_ XPROGRAM_ID * prog_id )   
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num
	  \- channel_key            
	  \- prog_id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status;	
	XPVR_XCON_INFO	xcon_info;
	int				conn_id;
    XCONNECTION		active_xcon ;
    XCONNECTION		pending_xcon ; 
	
	switch ( tuner_num )
	{

	case 1:
		conn_id = E_XCONNID_T1_RECORD ;
		break;

	case 2:
		conn_id = E_XCONNID_T2_RECORD ;
		break;
	default:
		return XSTATUS_ERROR ;
	}

	status = XPVR_GetXconnConnId ( conn_id, &active_xcon, &pending_xcon ) ;
	XAPP_Debug ( status, "XPVR_GetXconnConnId: xconn id [%d], active con [%d], pending con [%d], returned status [%d]", conn_id, active_xcon, pending_xcon, status ) ;

	if ( status != XSTATUS_OK )
		return status ;
        
	if ( active_xcon != XCONNECTION_INVALID )
	{
		status = XPVR_GetXconnInfo ( active_xcon ,&xcon_info ) ;
		XAPP_Debug ( status, "XPVR_GetXconnInfo: active xcon [%d] , returned status [%d]", active_xcon, status) ;
 	
		*prog_id = xcon_info.prog_id ;
	}

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_GetRecordingProgHandle ( _in_ XULONG		   tuner_num, 
								      _out_ XPROGHANDLE  * prog_handle )   
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num
	  \- prog_handle 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ;
	XPROGRAM_ID		prog_id ;
	XCATHANDLE		cat_handle ;
	
	status = XSTATUS_OK ;
	prog_id = XPROGRAM_ID_ILLEGAL;

	status |= XAPP_GetCatalog ( &cat_handle ) ; 
	
	status |= XAPP_GetRecordingProgId ( tuner_num, &prog_id ) ;

	if (prog_id != XPROGRAM_ID_ILLEGAL)
	{
	status |= XCATALOG_FindById ( cat_handle, prog_handle, prog_id ) ;
	XAPP_Debug (status, "XCATALOG_FindById: catHandle [0x%x], progHandle [%d], prog id [%d], returned status [%d]",cat_handle, *prog_handle, prog_id, status ) ;
	}

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRecordingChannel ( _in_ XULONG		  tuner_num, 
	   					           _out_ XULONG     * channel_key ) 
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num
	  \- channel_key 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ;
	XPROGHANDLE		prog_handle ;
	XCATHANDLE		cat_handle ;
	XDATA			data ; 
	XUCHAR			dataBuffer [sizeof(XLOCATOR_EVENT)] ;
	XLOCATOR_EVENT	xloc ;

	status = XSTATUS_OK ;
	prog_handle = XPROGHANDLE_ILLEGAL ;

	data.length = sizeof(XLOCATOR_EVENT);
	data.data = dataBuffer;

	status |= XAPP_GetCatalog ( &cat_handle ) ; 
	
	status |= XAPP_GetRecordingProgHandle ( tuner_num, &prog_handle ) ;

	status |= XCATALOG_GetPropData ( cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data ) ;
    XAPP_Debug (status, "XCATALOG_GetPropData: catHandle[0x%x], progHandle [%d], prop [E_XCATALOG_PROP_LOCATOR_EVENT] , returned status [%d]",cat_handle, prog_handle, status ) ;
	
	memcpy ( &xloc, &data, sizeof(XLOCATOR_EVENT) ) ;
//JU@NDS I didn't check this. This function isn't called
	GetChannelByXlocatorEvent (channel_key, xloc);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_GetPlaybackInfo ( _out_ XBOOL		* is_rb,
							   _out_ XUCHAR     * event_name,  
							   _out_ XULONG     * channel_key ) 
/*!< 
  \Description: 
  \Parameters:
      \- event_name
	  \- channel_key 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ;
	XPROGHANDLE		prog_handle ;
//	XUCHAR			dataBuffer [sizeof(XLOCATOR_EVENT)] ;
	XLOCATOR_EVENT	xloc ;
	XCONNECTION		active_xconn ;
        XCONNECTION		pending_xconn ; 
	XDATA			data ;
	XDATA			data_val ;
	XBOOL			bool_val ;
	XUCHAR			string_val[XAPP_MAX_STRING_PROP] ;  //JU@NDS fix for bug NDSqc00137683 
	XULONG			number_val ;
	XPVR_XCON_INFO	xcon_info ;	
	XCATHANDLE		cat_handle ;

	status = XSTATUS_OK ;

	status |= XAPP_GetCatalog ( &cat_handle ) ; 

	data.length = sizeof(XLOCATOR_EVENT);
//JU@NDS to check!!!!!
	//data.data = dataBuffer;
	data.data =(XUCHAR*)&xloc;


	status = XAPP_PVR_GetXconnConnId ( E_XCONNID_PLAY1, &active_xconn, &pending_xconn ) ;
        
	if ( active_xconn == XCONNECTION_INVALID )
		return XSTATUS_ERROR ;

	status = XAPP_PVR_GetXconnInfo ( active_xconn ,&xcon_info ) ;
						
	status = XAPP_CTLG_FindById ( xcon_info.prog_id, &prog_handle ) ;

	/* Check if this is a RB */
	status = XAPP_CTLG_GetProperty ( prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &data_val, is_rb, string_val, &number_val ) ;

	/* Get the channel key */
	//JU@NDS it doesn't work properlly - need to check!!!
	//status |= XCATALOG_GetPropData ( cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data ) ;
    //XAPP_Debug (status, "XCATALOG_GetPropData: catHandle[0x%x], progHandle [%d], prop [E_XCATALOG_PROP_LOCATOR_EVENT], returned status [%d]",cat_handle, prog_handle,  status ) ;
		
	//memcpy ( &xloc, &data, sizeof(XLOCATOR_EVENT) ) ; 

	//JU@NDS I didn't check this. This function isn't called
	GetChannelByXlocatorEvent (channel_key, xloc);
    //JU@NDS
	channel_key = XAPP_ILLEGAL_CHANNEL;
	status = XAPP_CTLG_GetProperty ( prog_handle, E_XCATALOG_PROP_EVENT_NAME, &data_val, &bool_val, event_name, &number_val  ) ;
		
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRbHandle ( _out_ XPVR_RB_HANDLE * rb_handle )  
/*!<
  \Description: 
  \Parameters:
      \- rb_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetPlaybackConnection ( _out_ XCONNECTION * play_xcon )  
/*!<
  \Description: 
  \Parameters:
      \- play_xcon            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRbPlaybackConnection ( _out_ XCONNECTION * rb_handle )  
/*!<
  \Description: 
  \Parameters:
      \- rb_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetLiveConnection ( _out_ XCONNECTION * live_connection )  
/*!<
  \Description: 
  \Parameters:
      \- live_connection            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
   
	XSTATUS status;
	 int			dest ;
	XLOCATOR	xdec;

	status = XAPP_GetDestination ( &dest ) ;
	status = XMW_LOCATOR_MakeDecoder(dest, &xdec); 
	status = XPVR_GetLiveXconnection ( &xdec, live_connection) ;
	XAPP_Debug (status, "XPVR_GetLiveXconnection: dest [%d], live_connection [%d], returned status [%d]",dest, *live_connection,  status ) ;
	
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRecordingType ( _in_  XULONG           tuner_num, 
						        _out_ XAPP_RECORD_TYPE * recording_type)  
/*!<
  \Description: 
  \Parameters:
      \- tuner_num
	  \- recording_type            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/	  
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetRecordingState ( _in_ XULONG tuner_num, 
						         _out_ XAPP_RECORD_STATE * recording_state ) 
/*!<
  \Description: 
  \Parameters:
      \- tuner_num
	  \- recording_state            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/						  
XSTATUS XAPP_GetFreeDiskSpace ( _out_ XDURATION * duration )   
/*!<
  \Description: 
  \Parameters:
      \- duration            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetTuningState ( _out_ XPVR_TUNING_STATE * tuning_state, 
                              _out_ XDURATION         * duration)  
/*!<
  \Description: 
  \Parameters:
      \- tuning_state
	  \- duration            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
/* Notifications functions section */

/*===========================================================================*/
XSTATUS XAPP_ReceiveNotification ( _in_ XCLIENT_ID client_id ,
								   _in_ XCLIENT_notifyParams *params)
/*!<
  \Description: 
  \Parameters:
      \- params            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XAPP_NOTIFICATION notification;
	
	/*TODO: There is a type mismatch that should be handled */
	memcpy(&notification.notify, params, sizeof(XNOTIFY_PAYLOAD));
	
	X_NDS_OS_Send_MessageEx ( xapp_process_handle, params, sizeof(*params) );

	XAPP_AUTO_Report_Notification ( notification ) ;
	return XSTATUS_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_PrintMsgReport (XSTATUS msg_status ,char *msg)
/*!<
  \Description: write log msg to report file
  \Parameters:
      \- params            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/    
{	
	int i;
	char isStep[8] = "0000000";
	if (!xml_file_exist) //AG@NDS: should we add another flag for file_open?
	{
		return XSTATUS_OK;
	}

	if (msg_status==XSTATUS_OK) //ignore messages with status_ok 
	{
		return XSTATUS_OK;
	}

//JU@NDS workaround for xml's "illigal" characters
	for(i=0; i < strlen(msg); i++){
	if ( msg[i] == '\'' ){
       msg[i]= '_';
        }
	}

	if (msg_status==XSTATUS_ERROR)
	{ 
		fprintf(xml_file,"\n<LOG status='Error'>  %s </LOG>",msg);
	}

	if (msg_status == XAPP_REPORT)
	{
		fprintf(xml_file,"\n %s ",msg);    
	}
	
	if (msg_status!= XAPP_REPORT && msg_status!= XSTATUS_ERROR )
	{     	
		fprintf(xml_file,"\n<LOG status='Warning'> %s </LOG>",msg);
	}  
	
	fflush (xml_file);
	
//#if !defined (MILESTONES)
//	if (msg_status == XAPP_REPORT)
//	{
//		strncpy_s(isStep, sizeof(isStep) , msg, 7);
//			if(strcmp("</STEP>",isStep) == 0){
//				XAPP_PrintToLogOfSTB(msg);
//			}
//	}	
//#endif

	return XSTATUS_OK;
}

	
	
/*===========================================================================*/
XSTATUS XAPP_Debug ( XSTATUS status, char * format, ...) 
/*!<
  \Description: 
  \Parameters:
      \- status
      \- format
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	char 	msg[XAPP_MAX_MSG] ;
	char 	ezlog_msg[XAPP_MAX_MSG] ;
	char 	xprocess_msg[XAPP_MAX_MSG] ;
	va_list	args ; 
	int		trace_level ;
	char error_level[8];
	XSTATUS stat;

	int  bytes_sent;//AG@NDS_LogTool

	va_start ( args, format ) ;
	vsprintf_s ( msg ,sizeof (msg), format, args ) ;
	va_end ( args ) ;

	switch ( status )
	{
	case 0:
	case XAPP_REPORT:
		trace_level = DBNLOG_TRACE0 ;
		strcpy_s (error_level,sizeof (error_level), "MSG");
		break;
	case 1:
		trace_level = DBNLOG_ERR0 ;
		strcpy_s (error_level ,sizeof (error_level), "ERROR");
		break;
	default:
		trace_level = DBNLOG_WARN0 ;
		strcpy_s (error_level,sizeof (error_level), "WARNING");
		break;
	}
	
	sprintf_s((char *)ezlog_msg,sizeof (ezlog_msg), "!%s -%s\n",error_level, msg);
#if defined (EzLogTool)
	bytes_sent = sendto(s_socket,ezlog_msg,(int)strlen(ezlog_msg),0,(struct sockaddr*)&service_address,addr_len);	
#else
      SEND_DBNLog_MsgARGS ( trace_level,1,msg);
#endif //EzLogTool

	  sprintf_s ((char *)xprocess_msg, sizeof (xprocess_msg),"%s,%d,%s", stb_ip, stb_com_port, ezlog_msg);
	  bytes_sent = sendto(log_socket,xprocess_msg,(int)strlen(xprocess_msg),0,(struct sockaddr*)&process_address,addr_len);

        stat = XAPP_PrintMsgReport (status, msg);

	/* delay to ease the RPC calling rate - 0 by default */
	XAPP_Delay ( xapp_delay_time ) ; 
	
	return X_OK ; 
}


/*===========================================================================*/
XSTATUS XAPP_SetDelay ( _in_ int milli ) 
/*!<
  \Description: Sets the xapp delay time accoridng to the given milli seconds
  \Parameters:
      \- milli      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	xapp_delay_time = milli ; 
	return X_OK ; 
}

/*===========================================================================*/
XSTATUS XAPP_Assert ( XBOOL  expression,
					  char * msg ) 
/*!<
  \Description: 
  \Parameters:
      \- expression
	  \- msg           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	if (!expression)
	{
		XAPP_Debug ( XSTATUS_ERROR, msg ) ;
		return XSTATUS_ERROR ;
	}

	return X_OK ;
}



/*===========================================================================*/
XSTATUS XAPP_SetDestination ( _in_ int destination ) 
/*!<
  \Description: 
  \Parameters:
      \- destination	The destination that the xapp should now refer to , 
	                    until next time it is changed	     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	xapp_destination = destination ;

	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_GetDestination ( _out_ int * destination ) 
/*!<
  \Description: 
  \Parameters:
      \- destination	The destination that the xapp is currently refering to.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	*destination = xapp_destination ;

	return X_OK ;
}



/*===========================================================================*/
XSTATUS XAPP_Register ( _in_ unsigned long handle ) 
/*!<
  \Description:  
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	user_process_handle = handle ;

	return XSTATUS_OK ;
}



/*****************************************************************************\
  \Private Functions Implementation
\*****************************************************************************/


/*===========================================================================*/
XSTATUS XAPP_NotifyMsg ( _in_ char * notify_msg ) 
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	XAPP_Debug ( 0, notify_msg ) ;
	
	return X_OK ;
}

/*===========================================================================*/
void SetMsgGroup ( _out_ int * msgGroup )
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	*msgGroup |= F_XCLIENT_MSG_GROUP_CATALOG_RECORD;
	*msgGroup |= F_XCLIENT_MSG_GROUP_CATALOG_REMINDER ;
	*msgGroup |= F_XCLIENT_MSG_GROUP_PVR_RECORD ;
	*msgGroup |= F_XCLIENT_MSG_GROUP_PVR_PLAY ;
	*msgGroup |= F_XCLIENT_MSG_GROUP_PVR_TUNE ;

	*msgGroup |= F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER ;
	*msgGroup |= F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED ;

	*msgGroup |= F_XCLIENT_MSG_GROUP_XPUSH_EVENTS;
	*msgGroup |= F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS;

	*msgGroup |= F_XCLIENT_MSG_GROUP_CATALOG_ADD;//Snigdhad:FOR MR on Mor:added to get the notification E_XCATALOG_NOTIFY_PROGRAM_ADDED

	/*JU@NDS closed */
//	*msgGroup |= F_XCLIENT_MSG_GROUP_XSETUP_EVENTS;
	
}




/*===========================================================================*/
void StartNotificationsProcess ( void )
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
    X_NDS_OS_CreateProcess ( "Notification_wait", 
							  XAPP_GetNotification, 
							  X_NDS_OS_PRIORITY_71, 
							  10000, 
							  40, 
							   sizeof(XCLIENT_notifyParams), 
							  &xapp_process_handle ) ;
	

}

/*===========================================================================*/
void Test_GetNotification ( XCLIENT_notifyParams * params )
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
   	XCLIENT_notifyParams msg ;
	XSTATUS status;
	

	while ( user_process_handle == -1 )
	{	       
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 ) ;
	}

	/* Register callback function for notifications from the XAPP engine */
	XAPP_Register ( user_process_handle ) ;

	while (1)
	{
		X_NDS_OS_Get_MessageEx ( user_process_handle , &msg, sizeof(msg) ) ;

		switch ( msg.reason )
		{

		case E_XPVR_NOTIFY_END_LIVE :
			
			XAPP_LIVE_Stop () ; 
			#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:support for new 37 API
  			status=CleanReviewBuffer();
			#endif
			break ; 
		

		case E_XRCM_NOTIFY_CONFLICT_OPENED: 
			
			XAPP_RCM_ByNotification ( msg.identifier ) ;

			/* activate OnConfDummy to open a conflict dialog */
			//theApp.GetAppWindow()->m_ConfDummy.PostMessage ( BM_CLICK ) ;

			break ; 

		case E_XRCM_NOTIFY_CONFLICT_RESOLVED :
			
			/* activate OnResolvedDummy */
			//theApp.GetAppWindow()->m_ResolvedDummy.PostMessage(BM_CLICK);
			break ;
			
		case E_XRCM_NOTIFY_CONFLICT_UPDATED :

			/* OnUpdateDummy */
			//theApp.GetAppWindow()->m_UpdateDummy.PostMessage(BM_CLICK);
			break ;
		}
	}
}

/*===========================================================================*/
void XAPP_GetNotification ( _in_ XCLIENT_notifyParams *params )
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	   	
	XCLIENT_notifyParams msg ;

	while ( xapp_process_handle == -1 )
	{	       
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 ) ;
	}

	while (1)
	{
		X_NDS_OS_Get_MessageEx ( xapp_process_handle, &msg, sizeof(msg) ) ;
		Handle_Notification ( &msg ) ;
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 ) ;
	}
}

/*===========================================================================*/
void Handle_Notification ( XCLIENT_notifyParams * params )
/*!<
  \Description: JU@NDS please note that if you add new notification to this function you need also to add
  its mask to  SetMsgGroup();
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status=XSTATUS_OK ;
	char notify_str[512] ;
	char notify_msg [512] ;
	
	/* JU@NDS please note that if you add new notification to this function you need also to add
  its mask to  SetMsgGroup(); If you don't have this mask XAPP won't get a new notification */

	switch(params->reason)
	{

	case E_XPVR_NOTIFY_CREATED_LIVE: /* live connection was created */
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_CREATED_LIVE" ) ;
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;

	case E_XPVR_NOTIFY_START_LIVE:   
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_START_LIVE" ) ;
		break;
	
	case E_XPVR_NOTIFY_STOP_LIVE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_STOP_LIVE" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_LIVE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_DESTROYED_LIVE" ) ;
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;

	case E_XPVR_NOTIFY_LIVE_SNATCHED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_LIVE_SNATCHED" ) ;
		break;

	/* this notification is sent by RCM->PSC->EPG to demand from the EPG to stop the current live */
	case E_XPVR_NOTIFY_END_LIVE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_END_LIVE" ) ;		
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;

	case E_XPVR_NOTIFY_CREATED_RECORD:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_CREATED_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_START_RECORD:
		strcpy_s( notify_str, sizeof (notify_str),"E_XPVR_NOTIFY_START_RECORD" ) ;	
		break;

	case E_XPVR_NOTIFY_STOP_RECORD:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_STOP_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_RECORD:
		strcpy_s( notify_str, sizeof (notify_str),"E_XPVR_NOTIFY_DESTROYED_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_CREATED_PLAY:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_CREATED_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_START_PLAY:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_START_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_STOP_PLAY:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_STOP_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_PLAY:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_DESTROYED_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_SPEED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_SPEED" ) ;
		break;

	case E_XPVR_NOTIFY_OFFSET:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_OFFSET" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_BEGIN:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_REACHED_BEGIN" ) ;
		//pause for handling the leds
		Handle_Led ( ); 
		break;

	case E_XPVR_NOTIFY_REACHED_END:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_REACHED_END" ) ;
		//pause for handling the leds
		Handle_Led ( ); 
		break;

	case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_REACHED_INTERRUPTION" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_REACHED_NEW_EVENT" ) ;
		break;

	case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_TUNING_STATE_CHANGED" ) ;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD" ) ;
		stop_rb = XFALSE;
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
        RB_Active_But_Not_Cleaned=XTRUE;
        #endif		
		break;

	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD" ) ;
		stop_rb = XTRUE;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT" ) ;
		break;

	case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_END_REVIEW_BUFFER" ) ;
		break;

	case E_XPVR_NOTIFY_ENABLE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_ENABLE" ) ;
		break;

	case E_XPVR_NOTIFY_LAST :
		strcpy_s( notify_str, sizeof (notify_str),"E_XPVR_NOTIFY_LAST" ) ;
		break;

		/* XCONFLICT NOTIFICATIONS */
	
	case E_XCONFLICT_NOTIFY_OCCURRED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCONFLICT_NOTIFY_OCCURRED" ) ;
		break;

	case E_XCONFLICT_NOTIFY_RESOLVED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCONFLICT_NOTIFY_RESOLVED" ) ;
		break;
		
		/* RCM conflict notifications */
	case E_XRCM_NOTIFY_CONFLICT_OPENED:					
		
		strcpy_s( notify_str,sizeof (notify_str), "E_XRCM_NOTIFY_CONFLICT_OPENED" ) ;			
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;
        
	case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
		
		strcpy_s( notify_str,sizeof (notify_str), "E_XRCM_NOTIFY_CONFLICT_RESOLVED" ) ;
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;
	
	case E_XRCM_NOTIFY_CONFLICT_UPDATED:
	
		strcpy_s( notify_str,sizeof (notify_str), "E_XRCM_NOTIFY_CONFLICT_UPDATED" ) ;				
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;
		
		/* catalog notifications */
	case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		strcpy_s( notify_str, sizeof (notify_str),"E_XCATALOG_NOTIFY_PROGRAM_DELETED" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCATALOG_NOTIFY_PROGRAM_ADDED" ) ;
		//XAPP_SetService_and_channel(params->identifier);
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCATALOG_NOTIFY_PROGRAM_UPDATED" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCATALOG_NOTIFY_PROGRAM_RECORD_START" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
		strcpy_s( notify_str, sizeof (notify_str),"E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
		strcpy_s( notify_str, sizeof (notify_str),"E_XCATALOG_NOTIFY_PROGRAM_REMINDER" ) ;
		X_NDS_OS_Send_MessageEx ( user_process_handle, params, sizeof(*params) );
		break;

		/* XSETUP notifications */
		
	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XSETUP_NOTIFY_VALUE_CHANGED");
		break;
		

		/* the xpush is ready */
	case E_XPUSH_NOTIFY_READY:
		
		strcpy_s( notify_str,sizeof (notify_str), "E_XSETUP_NOTIFY_VALUE_CHANGED");
		break;	

/*! device manager notifications */
	case E_XDEVICE_MANAGER_NOTIFY:
		strcpy_s( notify_str,sizeof (notify_str), "E_XDEVICE_MANAGER_NOTIFY");
		break;
#if !defined(XTVSER_CONFIG_XTV_4_2)
	case E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED");
		break;
#endif
		/* XCLIENT notifications */
		
	case E_XCLIENT_NOTIFY_CLIENT_ADDED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCLIENT_NOTIFY_CLIENT_ADDED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_DELETING:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCLIENT_NOTIFY_CLIENT_DELETING");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_OPENED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XCLIENT_NOTIFY_CLIENT_OPENED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
		strcpy_s( notify_str, sizeof (notify_str),"E_XCLIENT_NOTIFY_CLIENT_CLOSING");
		break;

	case E_XNOTIFY_TYPE_EXTERNAL_LAST:
		strcpy_s( notify_str,sizeof (notify_str), "E_XNOTIFY_TYPE_EXTERNAL_LAST");
		break;
// Snigdhad: to support the new API
#if defined (XTVSER_CONFIG_RB_CLEAN_LATER)
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE");
		Set_RB_Handle();
		break;
#endif
		/* DTune Notifications */ 

#if defined(FOXTEL_IQ2_4SR) || defined(XAPP_USE_DTUNE)

	case E_XPVR_NOTIFY_CREATED_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_CREATED_DTUNE");
		break;

	case E_XPVR_NOTIFY_START_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_START_DTUNE");
		break;

	case E_XPVR_NOTIFY_STOP_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_STOP_DTUNE");
		break;

	case E_XPVR_NOTIFY_ERR_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_ERR_DTUNE");
		break;

	case E_XPVR_NOTIFY_DTUNE_SNATCHED:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_DTUNE_SNATCHED");
		break;

	case E_XPVR_NOTIFY_WARN_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_WARN_DTUNE");
		break;

	case E_XPVR_NOTIFY_DESTROYED_DTUNE:
		strcpy_s( notify_str,sizeof (notify_str), "E_XPVR_NOTIFY_DESTROYED_DTUNE");
		break;
#endif
	default:
		strcpy_s( notify_str, sizeof (notify_str),"UNKNOWN");
		break;
	}

	XAPP_SCRIPTGEN_XAPP_NotifyMsg ( params->reason, notify_str);
	
	sprintf_s ( notify_msg, sizeof (notify_msg),"Type = %s, identifier = %u, reason = %d,"
		" signed_val = %d, unsigned_val = %u, "
		"unsigned_short_val[0] = %u, signed_short_val[0] = %d,"
		"unsigned_short_val[1] = %u, signed_short_val[1]",
		notify_str,
		(unsigned)params->identifier,
		(unsigned)params->reason,
		(signed)params->result.signed_val,
		(unsigned)params->result.unsigned_val,
		(unsigned)params->result.unsigned_short_val[0],
		(signed)params->result.signed_short_val[0],
		(unsigned)params->result.unsigned_short_val[1],
		(signed)params->result.signed_short_val[1]) ;
    //JU@NDS We keep RCM Conflict handle for case if XAPP will miss notification about conflict open in scripts
	if (params->reason == E_XRCM_NOTIFY_CONFLICT_OPENED && script_is_run)
	{
		status = SetXappConflictHandle ((XULONG)params->identifier);
	}

	status = XAPP_NotifyMsg ( notify_msg ) ;
      
	//AG@NDS: remove the check about the print_flag
	//XAPP_UpdatePrintFlag(is_main);
}

//AG@NDS 25/07/07
/*===========================================================================*/
void type2str_xapp_notification ( _in_ XULONG notify_reason, _out_ char* notify_str )
/*!<
  \Description: 
  \Parameters:
      \- notify_reason 
  \Returns:
      
\*===========================================================================*/
{
	/*AG@NDS: Note: sizeof (notify_str) = 100 in all strcpy_s functions below*/

	switch(notify_reason)
	{

	case E_XPVR_NOTIFY_CREATED_LIVE: /* live connection was created */
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_CREATED_LIVE" ) ;
		break;

	case E_XPVR_NOTIFY_START_LIVE:   
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_START_LIVE" ) ;
		break;
	
	case E_XPVR_NOTIFY_STOP_LIVE:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_STOP_LIVE" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_LIVE:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_DESTROYED_LIVE" ) ;
		break;

	case E_XPVR_NOTIFY_LIVE_SNATCHED:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_LIVE_SNATCHED" ) ;
		break;

	case E_XPVR_NOTIFY_END_LIVE:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_END_LIVE" ) ;		
		break;

	case E_XPVR_NOTIFY_CREATED_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_CREATED_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_START_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_START_RECORD" ) ;	
		break;

	case E_XPVR_NOTIFY_STOP_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_STOP_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_DESTROYED_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_CREATED_PLAY:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_CREATED_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_START_PLAY:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_START_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_STOP_PLAY:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_STOP_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_PLAY:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_DESTROYED_PLAY" ) ;
		break;

	case E_XPVR_NOTIFY_SPEED:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_SPEED" ) ;
		break;

	case E_XPVR_NOTIFY_OFFSET:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_OFFSET" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_BEGIN:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_REACHED_BEGIN" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_END:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_REACHED_END" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_REACHED_INTERRUPTION" ) ;
		break;

	case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_REACHED_NEW_EVENT" ) ;
		break;

	case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_TUNING_STATE_CHANGED" ) ;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD" ) ;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT" ) ;
		break;

	case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_END_REVIEW_BUFFER" ) ;
		break;

	case E_XPVR_NOTIFY_ENABLE:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_ENABLE" ) ;
		break;

	case E_XPVR_NOTIFY_LAST :
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_LAST" ) ;
		break;

		/* RCM conflict notifications */
	case E_XRCM_NOTIFY_CONFLICT_OPENED:					
		strcpy_s( notify_str,100, "E_XRCM_NOTIFY_CONFLICT_OPENED" ) ;			
		break;
        
	case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
		strcpy_s( notify_str,100, "E_XRCM_NOTIFY_CONFLICT_RESOLVED" ) ;
		break;
	
	case E_XRCM_NOTIFY_CONFLICT_UPDATED:
		strcpy_s( notify_str,100, "E_XRCM_NOTIFY_CONFLICT_UPDATED" ) ;				
		break;
		
		/* catalog notifications */
	case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_DELETED" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_ADDED" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_UPDATED" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_RECORD_START" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
		strcpy_s( notify_str, 100,"E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL" ) ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
		strcpy_s( notify_str,100, "E_XCATALOG_NOTIFY_PROGRAM_REMINDER" ) ;
		break;

		/* XSETUP notifications */
		
	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		strcpy_s( notify_str,100, "E_XSETUP_NOTIFY_VALUE_CHANGED");
		break;
		/*! device manager notifications */

		/* the xpush is ready */
	case E_XPUSH_NOTIFY_READY:
		strcpy_s( notify_str,100, "E_XSETUP_NOTIFY_VALUE_CHANGED");
		break;	

	case E_XDEVICE_MANAGER_NOTIFY:
		strcpy_s( notify_str,100, "E_XDEVICE_MANAGER_NOTIFY");
		break;
	
		/* XCLIENT notifications */
		
	case E_XCLIENT_NOTIFY_CLIENT_ADDED:
		strcpy_s( notify_str,100, "E_XCLIENT_NOTIFY_CLIENT_ADDED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_DELETING:
		strcpy_s( notify_str,100, "E_XCLIENT_NOTIFY_CLIENT_DELETING");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED:
		strcpy_s( notify_str,100, "E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_OPENED:
		strcpy_s( notify_str, 100,"E_XCLIENT_NOTIFY_CLIENT_OPENED");
		break;

	case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
		strcpy_s( notify_str,100, "E_XCLIENT_NOTIFY_CLIENT_CLOSING");
		break;

	case E_XNOTIFY_TYPE_EXTERNAL_LAST:
		strcpy_s( notify_str, 100,"E_XNOTIFY_TYPE_EXTERNAL_LAST");
		break;
#if !defined(XTVSER_CONFIG_XTV_4_2)
	case E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED:
		strcpy_s( notify_str, 100, "E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED");
		break;
#endif
#if defined(FOXTEL_IQ2_4SR) || defined(XAPP_USE_DTUNE)

	case E_XPVR_NOTIFY_CREATED_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_CREATED_DTUNE");
		break;

	case E_XPVR_NOTIFY_START_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_START_DTUNE");
		break;

	case E_XPVR_NOTIFY_STOP_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_STOP_DTUNE");
		break;

	case E_XPVR_NOTIFY_ERR_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_ERR_DTUNE");
		break;

	case E_XPVR_NOTIFY_DTUNE_SNATCHED:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_DTUNE_SNATCHED");
		break;

	case E_XPVR_NOTIFY_WARN_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_WARN_DTUNE");
		break;

	case E_XPVR_NOTIFY_DESTROYED_DTUNE:
		strcpy_s( notify_str, 100,"E_XPVR_NOTIFY_DESTROYED_DTUNE");
		break;
#endif
	
#if defined (XTVSER_CONFIG_RB_CLEAN_LATER)
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
		strcpy_s( notify_str,100, "E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE");
		break;
#endif

	default:
		strcpy_s( notify_str, 100,"UNKNOWN");
		break;
	}

    

}


/*===========================================================================*/
void Handle_Led ( void )
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*===========================================================================*/
{
	XBOOL is_playback;
	XSTATUS status;

	status = X_OK;

	status = XAPP_PLAY_IsActive ( &is_playback );
	if (is_playback) {
		//pause spinning led when reached the begin/end of playback
		status = XAPP_PLAY_PauseSpeedLed ();
	}
	else {
		//pause spinning led when reached the begin/end of RB
		status = XAPP_RB_PauseSpeedLed ();
	}
}


/*===========================================================================*/						  
XSTATUS 	XAPP_PrintToLogOfSTB ( _in_ XUCHAR * message )   
/*!<
  \Description: 
  \Parameters:
      \- message           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	PrintToLog (message);

	return XSTATUS_OK;
}


/*===========================================================================*/						  
XSTATUS 	XAPP_PrintMILtoSTB ( _in_ XUCHAR * message, int type )   
/*!<
  \Description: 
  \Parameters:
      \- message           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
#if defined (MILESTONES)
	if(script_is_run ==XTRUE)
	PrintMIL (message,type);
#endif

	return XSTATUS_OK;
}


#if defined (EzLogTool)
/*===========================================================================*/
XSTATUS 	XAPP_OpenEZLogTool (  ) 
/*!<
  \Description: Open xapp's connection to EzLogTool
  \Parameters:
      \- None           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

{

	int mode = 1; /* non zero value is non - blocking */


	int iResult = WSAStartup( MAKEWORD(2,2), &wsaData );
	
	if ( iResult != NO_ERROR )
		return (XSTATUS_ERROR);

	s_socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	ioctlsocket(s_socket, FIONBIO, (u_long FAR*) &mode);

	if ( s_socket == INVALID_SOCKET ) 
	{   
		WSACleanup();
		XAPP_Debug(XSTATUS_ERROR, "XAPP_OpenEZLogTool: ioctlsocket() failed %d ",WSAGetLastError());
		return XSTATUS_ERROR;
	}

	service_address.sin_family = AF_INET;
	service_address.sin_addr.s_addr = inet_addr(LOCAL_HOST);
	service_address.sin_port = htons(xapp_log_port);

	return XSTATUS_OK;

}

/*===========================================================================*/
XSTATUS 	XAPP_CloseEZLogTool (  ) 
{
    int err_code;
	err_code= shutdown(s_socket, 2);
	
	if ( err_code <0  ) 
	{   
		WSACleanup();
		XAPP_Debug(XSTATUS_ERROR, "XAPP_CloseEZLogTool:  shutdown() failed %d ",WSAGetLastError());
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;

}

#endif //EzLogTool


/*===========================================================================*/
XSTATUS XAPP_InitLogForXProcess ( ) 
/*!<
  \Description: Send Xapp Log to xprocess (local_host) on port 48000
  \Parameters:
      \- message           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	
	int mode = 1; /* non zero value is non - blocking */

	int iResult = WSAStartup( MAKEWORD(2,2), &wsaData );
	
	if ( iResult != NO_ERROR )
		return (XSTATUS_ERROR);

	log_socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	ioctlsocket(log_socket, FIONBIO, (u_long FAR*) &mode);

	if ( log_socket == INVALID_SOCKET ) 
	{   
		WSACleanup();
		XAPP_Debug(XSTATUS_ERROR, "XAPP_InitLogForXProcess: ioctlsocket() failed %d ",WSAGetLastError());
		return XSTATUS_ERROR;
	}

	process_address.sin_family = AF_INET;
	process_address.sin_addr.s_addr = inet_addr(LOCAL_HOST);
	process_address.sin_port = htons(48000);

	return XSTATUS_OK;

}
/*===========================================================================*/
XSTATUS XAPP_CreateXAPPLOGSFolders ( ) 
/*!<
  \Description: Create the XAPP_LOGS folders for the current STB, if they don't exist
  \Parameters:
      \- None         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	char command [256]={0};
	struct tm t;
	time_t ltime;
	char month_formated [20];
	char day_formated [20];
	char hour_formated [20];

	//Logs folder format: xtv_version\yyyy_mm\yyyy_mm_dd\stb_name\xapp_run_time
	time( &ltime); 
        localtime_s (&t, &ltime);
	strftime(xapp_run_date, 20 ,"%Y%m%d", &t);//"yyyymmdd" for DataBase query
	strftime(month_formated, 20, "%Y_%m", &t);
	strftime(day_formated, 20, "%Y_%m_%d", &t);
	strftime(hour_formated, 20, "%H-%M", &t);
	sprintf_s (log_folder, sizeof (log_folder), "C:\\XAPP_LOGS\\%s\\%s\\%s\\%s\\%s", xtv_version, month_formated, day_formated, stb_name, hour_formated);
	sprintf_s (command,sizeof (command), "mkdir %s", log_folder);
	if (system (command) != 0)
		return XSTATUS_ERROR;
	sprintf_s (command, sizeof (command),"copy ..\\libraries\\report\\*.* %s", log_folder);
	if (system (command) != 0)
		return XSTATUS_ERROR;

	return XSTATUS_OK;

}
/*===========================================================================*/
XSTATUS XAPP_GetImageVersions ( void ) 
/*!<
  \Description:  Get details about the image: project, platform, tree version and xtv version
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status = XSTATUS_OK;
	//TODO: fix this call for xAutomtion for DTV
	status = GetImageVersions (image_project, image_platform, tree_version, xtv_version);
    //JU@NDS for SKIT 
	//strcpy(tree_version, "41.020.E6");
    XAPP_Debug (status, "GetImageVersions: project: %s, platform: %s, tree_version: %s, xtv version: %s", image_project, image_platform, tree_version, xtv_version);
	return status;

}

/*===========================================================================*/
XSTATUS XAPP_ActivateXProcess ( _in_ char *xapp_path ) 
/*!<
  \Description:  Activate XProcess, if it isn't running already on this computer
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status=XSTATUS_OK;
	STARTUPINFO si;
    PROCESS_INFORMATION pi;
	FILE *XProcess_file;
	char XProcess_file_name [150] = "C:\\Program Files\\NDS\\Xapp Monitor\\XProcess\\XProcessPortHandling.txt";
	char sizeLineInput[512];
	char *token;
	XBOOL stb_found = XFALSE;
	XBOOL XProcess_running = XFALSE;
	char server_name [50]="Unknown";
	char line[256];
	char str1[50];
	char *str3;
	char *str2;
	DWORD aProcesses[2048];
	DWORD dwNeeded, cProcesses;
	int i;
	HANDLE hProcess;
	HMODULE hMod;
	TCHAR szProcessName[MAX_PATH] = { 0 };
	int XProcess_id = 0;
	HKEY hKey;
	char Xprocess_path [250];
	char command [300];
	DWORD dwSize = sizeof (Xprocess_path) -1;

	//1. Check if XProcess already running
	//Get the list of process identifiers.
	EnumProcesses( aProcesses, sizeof( aProcesses ) /sizeof( aProcesses[0] ), &dwNeeded );
	//Calculate how many process identifiers were returned.
    cProcesses = dwNeeded / sizeof(DWORD);
	//Get the process name for each process.
	for ( i = 0; i < cProcesses; i++ )
        if( aProcesses[i] != 0 )
		{
			hProcess = OpenProcess( PROCESS_QUERY_INFORMATION |PROCESS_VM_READ,
                                   FALSE, aProcesses[i] );

			// Get the process name.
			if (NULL != hProcess )
			{
				if ( EnumProcessModules( hProcess, &hMod, sizeof(hMod), &dwNeeded) )
				{
					GetModuleBaseName( hProcess, hMod, szProcessName, 
									   sizeof(szProcessName)/sizeof(TCHAR) );
					if (strcmp (szProcessName, "XProcess.exe") == 0)
					{
						XProcess_id = aProcesses[i];
						XProcess_running = XTRUE;
						//XAPP_Debug (XSTATUS_OK, "XProcess pid is %d", XProcess_id);

					}

				}
			}
			CloseHandle( hProcess );
		}

	//2. Check if the XProcessPortHandling.txt includes the currect STB
	//Get the file location from registry

	if(RegOpenKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP Monitor"),NULL,KEY_ALL_ACCESS,&hKey)==ERROR_SUCCESS)
	{
		if (RegQueryValueEx(hKey, TEXT ("XProcess_Path"), NULL, NULL, (LPBYTE)Xprocess_path, &dwSize) != ERROR_SUCCESS)
		{
			XAPP_Debug (XSTATUS_ERROR, "Failed to read XPRocess path from registry, Please install XProcess!!");
			return XSTATUS_ERROR;
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_ERROR, "Failed to open xapp-monitor registry, Please install XProcess!!");
		return XSTATUS_ERROR;
	}

	sprintf_s (XProcess_file_name, sizeof (XProcess_file_name), "%s\\XProcessPortHandling.txt", Xprocess_path);

	if ((fopen_s(&XProcess_file, XProcess_file_name, "r")) !=0)
	{	
		XAPP_Debug (XSTATUS_ERROR, "Failed to open [r] XProcess file [%s].", XProcess_file_name);
		return XSTATUS_ERROR;
	}

	while ((fgets(sizeLineInput, 512, XProcess_file)!=NULL) && (stb_found == XFALSE))
	{
    	token = strtok(sizeLineInput ," |");
    	do 
		{
			token = strtok ('\0'," |");
		    if ((token) && (strcmp(token,stb_name) == 0))
			{ 		
				stb_found = XTRUE;
		    }
		}while ((token) && (stb_found == XFALSE));
	}
	fclose (XProcess_file);

	//3. XProcess running and includes the current STB
	if ((XProcess_running) && (stb_found))
		return XSTATUS_OK;

	//4. Need to kill XProcess and add the current STB
	if (!stb_found)
	{
		if (XProcess_running)
		{
			//Kill XProcess
			hProcess = OpenProcess(PROCESS_ALL_ACCESS,TRUE,XProcess_id);
			if(hProcess != NULL)
				TerminateProcess(hProcess,0);
		}
		//Add STB to file
		if ((fopen_s(&XProcess_file, XProcess_file_name, "a+")) !=0)
		{	
			XAPP_Debug (XSTATUS_ERROR, "Failed to open [a+] XProcess file [%s].", XProcess_file_name);
			return XSTATUS_ERROR;
		}
		//Get the server name (the first word in XProcessPortHandling.txt
		fgets (str1, 50, XProcess_file);
		str3=str1+1;
		str2 = strstr (str3, "#");
		strncpy_s (server_name, sizeof (server_name), str3, str2-str3);
		sprintf_s (line,sizeof (line),  "0 | %s|%s | %s | %d |   | CLOSED |   |   | %s |  |  |  |  |  | %d |\n", server_name, stb_name, stb_ip, stb_com_port, xapp_path, stb_log_port);
		fseek (XProcess_file, 0, SEEK_END);
		if (fprintf (XProcess_file, line) <0)
			XAPP_Debug (XSTATUS_ERROR, "Failed to update the details of STB #%s in XProcessPortHandling.txt", stb_name);
		fclose (XProcess_file);
	}
	
	//5. Activate XProcess
	sprintf_s (command, sizeof (command), "%s\\XProcess.exe", Xprocess_path);

	GetStartupInfo(&si);
	if( !CreateProcess(	NULL, 
						command,
						NULL,           
						NULL,           
						FALSE,          
						DETACHED_PROCESS,  
						NULL,           
						NULL,            
						&si,            
						&pi ) )
	{
		XAPP_Debug( XSTATUS_ERROR, "Failed to activate XProcess!!! Make Sure XProcess is installed!!!" );
		status = XSTATUS_ERROR;
	}

	return status;
}

XSTATUS GetChannelByXlocator (_out_ XUSHORT * channel, _in_ XLOCATOR xloc){
#ifdef XTVSER_CONFIG_PROJECT_MOR
	XTwoBytesToUshort( channel,xloc.type.event.service_id );
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocator: XTVSER_CONFIG_PROJECT_MOR channel [%d] for service_id [%d] ", *channel, xloc.type.event.service_id );
#elif XTVSER_CONFIG_PROJECT_DIRECTV
	*channel = (XUSHORT)xloc.type.event.channel_object_id; //JU@NDS Israel to check!!!
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocator: XTVSER_CONFIG_PROJECT_DIRECTV channel [%d] for channel_object_id [%d] ", *channel, xloc.type.event.channel_object_id);
#elif XTVSER_CONFIG_PROJECT_SKY_PLUS
    XTwoBytesToUshort( channel,xloc.type.event.channel_key);
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocator: XTVSER_CONFIG_PROJECT_SKYPLUS channel [%d] for channel_key [%d] ", *channel, xloc.type.event.channel_key);
#else
	#error "GetChannelByXlocator:  project is not defined!!!!"
#endif

   return XSTATUS_OK;
}


XSTATUS GetChannelByXlocatorEvent (_out_ XUSHORT * channel, _in_ XLOCATOR_EVENT xloc_event){

#ifdef XTVSER_CONFIG_PROJECT_MOR
	XTwoBytesToUshort( channel,xloc_event.service_id );
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocatorEvent: XTVSER_CONFIG_PROJECT_MOR channel [%d] for service_id [%d] ", *channel, xloc_event.service_id );
#elif XTVSER_CONFIG_PROJECT_DIRECTV
	*channel = (XUSHORT)xloc_event.channel_object_id; //JU@NDS Israel to check!!!
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocatorEvent: XTVSER_CONFIG_PROJECT_DIRECTV channel [%d] for channel_object_id [%d] ", *channel, xloc_event.channel_object_id);
#elif XTVSER_CONFIG_PROJECT_SKY_PLUS
    XTwoBytesToUshort( channel,xloc_event.channel_key);
	XAPP_Debug (XSTATUS_OK, "GetChannelByXlocatorEvent: XTVSER_CONFIG_PROJECT_SKYPLUS channel [%d] for channel_key [%d] ", *channel, xloc_event.channel_key);
#else
	#error "GetChannelByXlocatorEvent:  project is not defined!!!!"
#endif

   return XSTATUS_OK;

}

#if defined (XTVSER_CONFIG_PROJECT_MOR)
/*JU@NDS for MOR only but may be it is can be used on streams that have different channel key and servies id */
XSTATUS GetPseudoChannelByXlocator (_out_ XUSHORT * channel, _in_ XLOCATOR xloc)
{
	MWARE_SERVICE_REF service_ref;
	XUSHORT	 service_id, network_id, transport_id_local;
	XULONG channel_num;
	XSTATUS status;

	XTwoBytesToUshort( &service_id,xloc.type.event.service_id  );
	XTwoBytesToUshort( &network_id,xloc.type.event.original_network_id );	
	XTwoBytesToUshort( &transport_id_local,xloc.type.event.transport_stream_id );	
			
	service_ref.transport_id=(XUCHAR)transport_id_local;
	service_ref.network_id=network_id;
	service_ref.service_id=service_id;
	service_ref.channel_key=0; // not releavant for MOR CORE
    
	status = MWARE_ServiceToChannel( &service_ref, &channel_num);
	XAPP_Debug (XSTATUS_OK, "GetPseudoChannelByXlocator: XTVSER_CONFIG_PROJECT_MOR pseudo channel [%d] for service_id [%d] ", *channel, service_id );
	*channel = (XUSHORT)channel_num;
	return XSTATUS_OK;
}

#endif

XSTATUS SetXappConflictHandle (_in_ XULONG conflict_handle)
{
	temp_xapp_conflict_handle = (XRCM_CONFLICT_HANDLE)conflict_handle;
	XAPP_Debug (XSTATUS_OK, "SetXappConflictHandle: set by notification temp_xapp_conflict_handle [%d] ", temp_xapp_conflict_handle);
	return XSTATUS_OK;
}

XSTATUS GetXappConflictHandle (_out_ XRCM_CONFLICT_HANDLE * conflict_handle)
{
	* conflict_handle = temp_xapp_conflict_handle;
	XAPP_Debug (XSTATUS_OK, "GetXappConflictHandle:  conflict_handle [%d] ", *conflict_handle);
	return XSTATUS_OK;
}
/*XSTATUS XAPP_Download_D2D_Files ( _in_ char *log_path ) 
{
	//AL@NDS
	XAPP_Debug( XSTATUS_ERROR, "Calling Init_IP" );
	Init_IP();
	XAPP_Debug( XSTATUS_ERROR, "Calling XDEBUG_Download_D2D_Files" );
	XDEBUG_Download_D2D_Files((XUCHAR) -1);
	XAPP_Debug( XSTATUS_ERROR, "Finished XDEBUG_Download_D2D_Files" );

	return XSTATUS_OK;
}

XSTATUS XAPP_Delete_D2D_Files ( void ) 
{
	
	XAPP_Debug( XSTATUS_ERROR, "Calling XDEBUG_Delete_D2D_Files" );
	XDEBUG_Delete_D2D_Files((XUCHAR) -1);
	XAPP_Debug( XSTATUS_ERROR, "Finished XDEBUG_Delete_D2D_Files" );

	return XSTATUS_OK;
}*/

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER	
void type2str_xapp_Xinitstatus ( _in_ XINIT_PVR_STATUS pvr_status, _out_ char* notify_str ) 
{
switch(pvr_status)
	{

	case E_XINIT_PVR_STATUS_NONE:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_NONE" ) ;
		break;

	case E_XINIT_PVR_STATUS_ACTIVE:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_ACTIVE" ) ;
		break;
		
	case E_XINIT_PVR_STATUS_NON_PVR_DISK:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_NON_PVR_DISK" ) ;
		break;

	case E_XINIT_PVR_STATUS_INITIALIZATION_FAILED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_INITIALIZATION_FAILED" ) ;
		break;
			
	case E_XINIT_PVR_STATUS_ORDERLY_TERMINATED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_ORDERLY_TERMINATED" ) ;
		break;

	case E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED" ) ;
		break;

	case E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED" ) ;
		break;

	case E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED" ) ;
		break;

	case E_XINIT_PVR_STATUS_DISABLED:
		strcpy_s( notify_str,100, "E_XINIT_PVR_STATUS_DISABLED" ) ;
		break;

	default:
		strcpy_s( notify_str,100, "UNKNOWN" ) ;
		break;

}

}
#endif