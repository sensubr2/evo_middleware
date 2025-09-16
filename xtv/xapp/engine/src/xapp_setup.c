/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  
 
  ===========================================================================
   File name: xapp_setup.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include "xapp.h"
#include "xapp_scriptgen.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define		DEFAULT_GT	2 * MILLI_PER_SEC * SEC_PER_MIN
#define		DEFAULT_RB	30 * MILLI_PER_SEC * SEC_PER_MIN
#define		DEFAULT_REMINDER 1 * MILLI_PER_SEC * SEC_PER_MIN


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*actual diclaration is in xapp_general.c*/
extern XBOOL stop_rb;


/*****************************************************************************/
/* General definitions section */



/*****************************************************************************\
  \Private Functions Definition
\*****************************************************************************/


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XAPP_SETUP_Init ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return XSTATUS_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetDefault ( void )
/*!<
  \Description: Sets EGT, SGT, RB duration, Riminder, Led Mode, Deletion Mode 
  \Parameters:
      \- service_ref
	  \- service_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSTATUS_OK ;

	status |= XAPP_SETUP_SetStartRecordGuardTime ( DEFAULT_GT ) ;
	status |= XAPP_SETUP_SetEndRecordGuardTime   ( DEFAULT_GT ) ;
	status |= XAPP_SETUP_SetReviewBufferDuration ( DEFAULT_RB ) ;
//JU@NDS added Reminder default
	status |= XAPP_SETUP_SetTimeBeforeReminder (DEFAULT_REMINDER);
	status |= XAPP_SETUP_SetLedMode              ( E_XLED_MODE_NORMAL ) ;
	status |= XAPP_SETUP_SetDeletionMode         ( E_XDEL_MODE_AUTO ) ;

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_SETUP_SetFavoriteAudioLanguage ( _in_out_ XDATA * langs )  
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;
  
    XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteAudioLanguage (&is_main, langs);
	  
	XAPP_PrintMILtoSTB("SETUP_SetFavoriteAudioLanguage",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetFavoriteAudioLanguage ( langs ) ;
	XAPP_Debug ( status, "XSETUP_SetFavoriteAudioLanguage , returned status [%d]" , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}


/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetFavoriteAudioLanguage ( _in_out_ XDATA * langs )  
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteAudioLanguage (&is_main, langs);

	status = XSTATUS_OK ;

	status = XSETUP_GetFavoriteAudioLanguage ( langs ) ;
	XAPP_Debug ( status, "XSETUP_GetFavoriteAudioLanguage, returned status [%d] " , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetFavoriteSubtitleLanguage ( _in_out_ XDATA * langs )  
/*!<
  \Description: 
  \Parameters:
      \- langs 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteSubtitleLanguage (&is_main, langs);

	XAPP_PrintMILtoSTB("SETUP_SetFavoriteSubtitleLanguage",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetFavoriteSubtitleLanguage ( langs ) ;
	XAPP_Debug ( status, "XSETUP_SetFavoriteSubtitleLanguage, returned status [%d] " , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetFavoriteSubtitleLanguage ( _in_out_ XDATA * langs )  
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteSubtitleLanguage (&is_main, langs);

	status = XSTATUS_OK ;

	status = XSETUP_GetFavoriteSubtitleLanguage ( langs ) ;
	XAPP_Debug ( status, "XSETUP_GetFavoriteSubtitleLanguage, returned status [%d] " , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetClosedCaptions ( _in_ XBOOL on  )  
/*!<
  \Description: 
  \Parameters:
      \- on
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetClosedCaptions (&is_main, on);

	status = XSTATUS_OK ;

	status = XSETUP_SetClosedCaptions ( on ) ;
	XAPP_Debug ( status, "XSETUP_SetClosedCaptions: on [%d], returned status [%d]", on , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetClosedCaptions ( _out_ XBOOL * on  )  
/*!<
  \Description: 
  \Parameters:
      \- on
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetClosedCaptions (&is_main, on);
		
	status = XSTATUS_OK ;
	
	status = XSETUP_GetClosedCaptions ( on ) ;
	XAPP_Debug ( status, "XSETUP_GetClosedCaptions: on [%d], returned status [%d]", *on, status ) ; 

	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetShowRedundantSubtitle ( _in_ XBOOL show )  
/*!<
  \Description: 
  \Parameters:
      \- show	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetShowRedundantSubtitle (&is_main, show);

	status = XSTATUS_OK ;

	status = XSETUP_SetShowRedundantSubtitle ( show ) ;
	XAPP_Debug ( status, "XSETUP_SetShowRedundantSubtitle : show [%d], returned status [%d]", show ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_SETUP_GetShowRedundantSubtitle ( _out_ XBOOL * show )  
/*!<
  \Description: 
  \Parameters:
      \- show	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetShowRedundantSubtitle (&is_main, show);

	status = XSTATUS_OK ;

	status = XSETUP_GetShowRedundantSubtitle ( show ) ;
	XAPP_Debug ( status, "XSETUP_GetShowRedundantSubtitle : show [%d], returned status [%d]", *show, status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetTimeBeforeReminder ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetTimeBeforeReminder (&is_main, duration);

	XAPP_PrintMILtoSTB("SETUP_SetTimeBeforeReminder",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetTimeBeforeReminder ( duration ) ;
	XAPP_Debug ( status, "XSETUP_SetTimeBeforeReminder : duration [%d], returned status [%d]", duration,  status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetTimeBeforeReminder ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetTimeBeforeReminder (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetTimeBeforeReminder ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetTimeBeforeReminder : duration [%d], returned status [%d]", *duration ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDiskSizeLimit ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetDiskSizeLimit (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_SetDiskSizeLimit ( duration ) ;
	XAPP_Debug ( status, "XSETUP_SetDiskSizeLimit : duration [%d], returned status [%d]", duration ,  status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDiskSizeLimit ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetDiskSizeLimit (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetDiskSizeLimit ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetDiskSizeLimit : duration [%d], returned status [%d]", *duration ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDefaultAverageBitrate ( _in_ XULONG bitrate )  
/*!<
  \Description: 
  \Parameters:
      \- bitrate 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetDefaultAverageBitrate (&is_main, bitrate);
	
	status = XSTATUS_OK ;

	status = XSETUP_SetDefaultAverageBitrate ( bitrate ) ;
	XAPP_Debug ( status, "XSETUP_SetDefaultAverageBitrate : bitrate [%d], returned status [%d]", bitrate, status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDefaultAverageBitrate ( _out_ XULONG * bitrate )  
/*!<
  \Description: 
  \Parameters:
      \- bitrate	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetDefaultAverageBitrate (&is_main, bitrate);

	status = XSTATUS_OK ;

	status = XSETUP_GetDefaultAverageBitrate ( bitrate ) ;
	XAPP_Debug ( status, "XSETUP_GetDefaultAverageBitrate : bitrate [%d], returned status [%d]", *bitrate , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetAllowedLatency ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetAllowedLatency (&is_main, duration);
	
	status = XSTATUS_OK ;

	status = XSETUP_SetAllowedLatency ( duration ) ;
	XAPP_Debug ( status, "XSETUP_SetAllowedLatency : duration [%d], returned status [%d]", duration , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetAllowedLatency ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetAllowedLatency (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetAllowedLatency ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetAllowedLatency : duration [%d], returned status [%d]", *duration, status  ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDeletionMode ( _in_ XDEL_MODE mode )  
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetDeletionMode (&is_main, mode);

	XAPP_PrintMILtoSTB("SETUP_SetDeletionMode",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetDeletionMode ( mode ) ;
	XAPP_Debug ( status, "XSETUP_SetDeletionMode : mode [%d], returned status [%d]", mode, status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDeletionMode ( _out_ XDEL_MODE * mode )  
/*!<
  \Description: 
  \Parameters:
      \- mode  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetDeletionMode (&is_main, mode);

	status = XSTATUS_OK ;

	status = XSETUP_GetDeletionMode ( mode ) ;
	XAPP_Debug ( status, "XSETUP_GetDeletionMode : mode [%d], returned status [%d]", *mode, status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetLedMode ( _in_ XLED_MODE mode )  
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetLedMode (&is_main, mode);

	status = XSTATUS_OK ;

	status = XSETUP_SetLedMode ( mode ) ;
	XAPP_Debug ( status, "XSETUP_SetLedMode : mode [%d ], returned status [%d]", mode,  status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetLedMode ( _out_ XLED_MODE * mode )  
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetLedMode (&is_main, mode);

	status = XSTATUS_OK ;

	status = XSETUP_GetLedMode ( mode ) ;
	XAPP_Debug ( status, "XSETUP_GetLedMode : mode [%d], returned status [%d]", *mode , status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetLastPlayedProg ( _out_ XPROGRAM_ID * prog_id )  
/*!<
  \Description: 
  \Parameters:
      \- prog_id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSTATUS_OK ;

	status = XSETUP_GetLastPlayedProg ( prog_id ) ;
	XAPP_Debug ( status, "XSETUP_GetLastPlayedProg : prog_id [%d], returned status [%d]", *prog_id,  status  ) ; 

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetEndRecordGuardTime ( _in_ XDURATION duration)  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetEndRecordGuardTime (&is_main, duration);

	XAPP_PrintMILtoSTB("SETUP_SetEndRecordGuardTime",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetEndRecordGuardTime ( duration ) ;
	XAPP_Debug ( status, "XSETUP_SetEndRecordGuardTime : duration [%d], returned status [%d]", duration , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetEndRecordGuardTime ( _out_ XDURATION * duration  )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetEndRecordGuardTime (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetEndRecordGuardTime ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetEndRecordGuardTime : duration [%d], returned status [%d]", *duration , status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetStartRecordGuardTime ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetStartRecordGuardTime (&is_main, duration);

	XAPP_PrintMILtoSTB("SETUP_SetStartRecordGuardTime",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetStartRecordGuardTime ( duration ) ; 
	XAPP_Debug ( status, "XSETUP_SetStartRecordGuardTime : duration [%d], returned status [%d]", duration, status  ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetStartRecordGuardTime ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetStartRecordGuardTime (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetStartRecordGuardTime ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetStartRecordGuardTime : duration [%d], returned status [%d]", *duration, status  ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetGracePeriod ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetGracePeriod  (&is_main, duration);

	XAPP_PrintMILtoSTB("SETUP_SetGracePeriod",3);

	status = XSTATUS_OK ;

	status = XSETUP_SetGracePeriod ( duration ) ;
	XAPP_Debug ( status, "XSETUP_SetGracePeriod : duration [%d], returned status [%d]", duration ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetGracePeriod ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetGracePeriod  (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetGracePeriod ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetGracePeriod : duration [%d], returned status [%d]", *duration ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetReviewBufferDuration ( _in_ XDURATION duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;
    
    XAPP_SCRIPTGEN_XAPP_SETUP_SetReviewBufferDuration (&is_main, duration);
	  
	XAPP_PrintMILtoSTB("SETUP_SetReviewBufferDuration",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetReviewBufferDuration ( duration ) ;

//JU@NDS for duration = 0 we need to check what behavior in this case for other projects - in MOR it stops RB
#ifdef XTVSER_CONFIG_PROJECT_MOR
	//SnigdhaD: Rb was active ,when user has set it to 0
	if (duration ==0 && stop_rb == XFALSE)
	{
		XAPP_RB_Stop ();
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
#endif
	}
#endif
	XAPP_Debug ( status, "XSETUP_SetReviewBufferDuration : duration [%d], returned status [%d]", duration ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetReviewBufferDuration ( _out_ XDURATION * duration )  
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetReviewBufferDuration  (&is_main, duration);

	status = XSTATUS_OK ;

	status = XSETUP_GetReviewBufferDuration ( duration ) ;
	XAPP_Debug ( status, "XSETUP_GetReviewBufferDuration : duration [%d], returned status [%d]", *duration, status ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetNumAvailableTuners ( _in_ XULONG num_tuners )  
/*!<
  \Description: 
  \Parameters:
      \- num_tuners
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_SetNumAvailableTuners  (&is_main, num_tuners);

	XAPP_PrintMILtoSTB("SETUP_SetNumAvaliableTuners",3);


	status = XSTATUS_OK ;

	status = XSETUP_SetNumAvailableTuners ( num_tuners ) ;
	XAPP_Debug ( status, "XSETUP_SetNumAvailableTuners : num_tuners [%d], returned status [%d]", num_tuners,  status  ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetNumAvailableTuners ( _out_ XULONG * num_tuners )  
/*!<
  \Description: 
  \Parameters:
      \- num_tuners
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_SETUP_GetNumAvailableTuners  (&is_main, num_tuners);

	status = XSTATUS_OK ;

	status = XSETUP_GetNumAvailableTuners ( num_tuners ) ;
	XAPP_Debug ( status, "XSETUP_GetNumAvailableTuners : num_tuners [%d], returned status [%d]", *num_tuners ,  status) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}


