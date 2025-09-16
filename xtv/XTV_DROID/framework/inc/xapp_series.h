/*****************************************************************************\
  Copyright (C) 2013  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
     


  ===========================================================================
   File name: xapp_series.h   Author: XTV_QC Date: 23/04/13

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifndef __XAPP_SERIES_H__
#define __XAPP_SERIES_H__


#define MIN_RECURRING_PRIORITY		0xb0000000
#define RECURRING_PRIORITY_RANGE	0x10000000

#define CRID_SERIES_START "CRID:///SERIES/"
#define CRID_XPUSH_START		"CRID:///PUSH/"

 typedef struct _CRID_INFO
 {
	 USHORT series_id;
	 USHORT series_exp_date;
	 ULONG upid;
	 USHORT upid_exp_date;
 }CRID_INFO;

 typedef struct
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DVB_EVENT_REF;



XCATHANDLE XAPP_CTLG_BookSeries( _in_  XUSHORT channel_key,_in_  XTIME				   time,							 
							   _in_  XBOOKING_STRATEGY	   strategy,
							 _out_ XPROGHANDLE		   * prog_handle ,
							 _in_ XBOOL is_hd);
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	    \- stratergy
	      \-prog_handle
	        \- is_hd
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


XSTATUS Droid_SignupCreateSignupProperties(XTV_SIGNUP_PROP * signup_prop,_in_ XCATHANDLE catalog_handle,
		_in_ XPROGHANDLE program_handle );
/*!<
  \Description: 
  \Parameters:
      \- sigup_prop
	  \- catalog_handle
	    \-program_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


XSTATUS Droid_CTLG_Series_Recurrence(_in_ XCATHANDLE catalog_handle,
		_in_ XPROGHANDLE program_handle ,_out_ XSIGNUP_HANDLE *signup_handle);
/*!<
  \Description: 
  \Parameters:
      \- catalog_handle
	  \- program_handle	 
	    \- signup_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

XSTATUS Droid_CreateCrid(XPUSH_CRID *crid, ULONG group_id, XTV_COLLECTION_TYPE collection_type);
/*!<
  \Description: 
  \Parameters:
      \- crid
	  \- group_id
	    \- collection_type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


XSTATUS Droid_GetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
	   _in_ XPROGHANDLE program_handle, _out_ CRID_INFO *crid_info);
/*!<
  \Description: 
  \Parameters:
      \- catalog_handle
	  \- program_handle	 
	    \- crid_info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

XSTATUS Droid_SignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: 
  \Parameters:
      \- signup_prop	 
	    \- signup_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

XSTATUS
		   Droid_SetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
			   _in_ XPROGHANDLE program_handle, _in_ CRID_INFO *crid_info);
/*!<
  \Description: 
  \Parameters:
      \- catalog_handle
	  \- program_handle	 
	    \- crid_info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


XSTATUS
	Droid_APIXtvSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ E_XSIGNUP_DELETION_ACTION cancel_option);
	/*!<
	  \Description: 
	  \Parameters:
		  \- signup_id
		  \- cancel_option  
			
	  \Returns:
		  - XSTATUS_OK			   Upon successful completion.
		  - Other XSTATUS value if an error occurred.	
	\*===========================================================================*/

#endif 


