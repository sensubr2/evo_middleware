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
#include "rcm.h"
#include "xsetup.h"
#include "x37_setup.h"


/** @brief LED operation modes */
//typedef enum XLED_OP_MODE_
//{
  //  E_XLED_OP_MODE_OFF=0, /*!< @brief LED is off */
   // E_XLED_OP_MODE_ON, /*!< @brief LED is on */
   // E_XLED_OP_MODE_FLASH, /*!< @brief LED is flashing */
    //E_XLED_OP_MODE_ANIMATE, /*!< @brief LED is animated */

    /* TBD other LED operation modes */

    //XLED_OP_MODE_LAST /* dummy - last enum value */
//} XLED_OP_MODE;


/**  @brief Gets automatic end guard time value
  *
  *  @param[out] pEnd_auto_guard_time Will return XTRUE if automatic end record 
  *   guard time is on, XFALSE otherwise {SIZECONST(1)}
  *
  *  @see XSETUP_GetStartAutoRecordGuardTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetEndAutoRecordGuardTime (
		_out_ XBOOL *pEnd_auto_guard_time ){
	return 0;
}

/** @brief Returns the LED display mode.
    @param[out] pMode  The LED display mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetLedMode()
*/
PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE *pMode  /* \XRPC OUT */){

	*pMode = E_XLED_OP_MODE_ON;
	printf(" XSETUP_GetLedMode  %d \n",*pMode);
	return 0;
}

/** @brief Returns whether to run in single tuner mode
    @param[out] singleTuner If XTRUE, should run in single tuner mode
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetShowRedundantSubtitle(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_GetSingleTuner( _out_ XBOOL *singleTuner     /* \XRPC OUT */ ){
	return 0;
}

/** @brief Returns the maximum duration of the review buffer file.
    @param[out] pDuration  The maximum duration of the review buffer file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetReviewBufferDuration()
*/
PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION *pDuration  /* \XRPC OUT */ ){
	return 0;
}

/** @brief Retrieves the guard time to add at the end of a recording.
    @param[out] pDuration  The end guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetEndRecordGuardTime(), XSETUP_GetStartRecordGuardTime()

	@note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration                 /* \XRPC OUT */ ){

	*pDuration = 10000;
	return 0;
}

/** @brief Retrieves the guard time to add at the beginning of a recording.
    @param[out] pDuration  The start guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetStartRecordGuardTime(), XSETUP_GetEndRecordGuardTime

    @note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration              /* \XRPC OUT */ ){


	*pDuration = 10000;

	return 0;
}

/**  @brief Gets automatic start guard time value
  *
  *  @param[out] pStart_auto_guard_time Will return XTRUE if automatic start record 
  *   guard time is on, XFALSE otherwise {SIZECONST(1)}
  *
  *  @see XSETUP_GetEndAutoRecordGuardTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetStartAutoRecordGuardTime (
		_out_ XBOOL *pStart_auto_guard_time ){
	return 0;
}

/** @brief Retrieves the maximum latency allowed for a recording.
    @param[out] pDuration  The allowed latency (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetAllowedLatency()

 	Beyond this amount, the recording is considered a partial recording.
*/
PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION *pDuration                  /* \XRPC OUT */ ){
	return 0;
}

/** @brief Returns the default average bitrate.
    @param[out] pBitrate  Pointer to the bitrate (in bits per second).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDefaultAverageBitrate()
*/
PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate ( _out_ XULONG *pBitrate              /* \XRPC OUT */ ){
	return 0;
}

/**  @brief Sets the last played program
  *
  *  @param[in] progId Identifier of program, which was played last
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetLastPlayedProg (_in_ XPROGRAM_ID progId){
	return 0;
}

