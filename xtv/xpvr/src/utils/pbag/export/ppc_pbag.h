/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PPC Parameter Bag User include file

  ===========================================================================
  \File       : ppc_pbag.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer 
  ===========================================================================
  \*****************************************************************************/
#ifndef _PPC_PBAG_H_
#define _PPC_PBAG_H_

#include "pvr_common.h"
#include "pbag.h"

/*===========================================================================*/
/** @brief Creates a PPC "Playback Possible" parameters bag.

	@param[out] pHandle The handle to the new parameter bag
    @return #XSTATUS_OK Upon successful completion
    @return Other #XSTATUS value if an error occurred

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Create(
					_out_ PBAG_HANDLE *pHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Copies a PPC "Playback Possible" parameters bag.

	@param[in] source_handle The handle to parameter bag to copy
	@param[out] pHandle The handle to the new parameter bag
    @return #XSTATUS_OK Upon successful completion
    @return Other #XSTATUS value if an error occurred

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Copy(
					_in_ PBAG_HANDLE source_handle,
					_in_ PBAG_HANDLE *pHandle);
/*===========================================================================*/

/********************************************************************/
/*					PPC	Parameter Set Functions						*/
/********************************************************************/

/*===========================================================================*/
/** @brief Clones a PPC "Playback Possible" parameters bag handle.

	@param[in] source_handle The parameter bag handle to copy
	@param[out] pHandle The new handle to the parameter bag
    @return #XSTATUS_OK Upon successful completion
    @return Other #XSTATUS value if an error occurred

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_CloneHandle(
					_in_ PBAG_HANDLE source_handle,
					_in_ PBAG_HANDLE *pHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Destroys a PPC "Playback Possible" parameters bag handle, deleting the bag
	if there are no other handles to the bag.

	@param[in] handle The handle to the parameter bag
    @return #XSTATUS_OK Upon successful completion
    @return Other #XSTATUS value if an error occurred

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Destroy(
					_in_ PBAG_HANDLE handle);
/*===========================================================================*/

/* Verification */
/*===========================================================================*/
/** @brief Verifies the bag is a PPC Playback Possible Bag.

	@param[in] handle Handle of parameter bag to be verified.
	@param[out] isValid Indicates whether the given handle is
				for a PPC Playback Possible bag.
    @return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_ValidateHandle(
					_in_ PBAG_HANDLE handle,
					_out_ XBOOL *isValid);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the PPC mode field of the playback-possible parameters bag

	@param[in] handle Handle of parameter bag to be modified.
	@param[in] mode The mode for the content transfer playback-possible request.
    @return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMode(
					_in_ PBAG_HANDLE handle,
					_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE mode);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the PPC desired play position of the playback-possible parameters bag

	@param[in] handle Handle of parameter bag to be modified.
	@param[in] offset The origin for the content transfer playback-possible request.
	@param[in] position_in_ms The position, relative to #offset for the content transfer playback-possible request.
    @return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
	@see PPC_PlaybackPossible_Pbag_Create
	@see PPC_PlaybackPossible_Pbag_SetMinPlayDuration()

*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetPosition(
					_in_ PBAG_HANDLE handle,
					_in_ XPOSITION_OFFSET origin,
					_in_ XLONG position_in_ms);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the lower bound of total content for PPC Logic to issue an "ENOUGH_CONTENT" recommendation.
	@params[in] handle Handle of the pbag to be modified.
	@params[in] duration Duration of current content required to be on disk.
	@return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
	@see PPC_PlaybackPossible_Pbag_SetMinPlayFutureDuration()
*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinPlaybackDuration(
					_in_ PBAG_HANDLE playConfigPbagHandle,
					_in_ XDURATION duration); /* duration in milliseconds */

/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the lower bound of total future content for PPC Logic to issue an "ENOUGH_CONTENT" recommendation.
	@params[in] handle Handle of the pbag to be modified.
	@params[in] duration Duration of current + future content required to be on disk.
	@return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
	@see PPC_PlaybackPossible_Pbag_SetMinPlayDuration()
*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinPlaybackFutureDuration(
					_in_ PBAG_HANDLE handle,
					_in_ XDURATION duration); /* duration in milliseconds */

/*===========================================================================*/
/** @brief Sets the lower bound of the duration of download for PPC Logic to issue an "ENOUGH_CONTENT" recommendation.
	@params[in] handle Handle of the pbag to be modified.
	@params[in] duration Duration of download required.
	@return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
	@see PPC_PlaybackPossible_Pbag_Create()
*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinDownloadDuration(
					_in_ PBAG_HANDLE handle,
					_in_ XDURATION duration); /* duration in milliseconds */

/*===========================================================================*/

/********************************************************************/
/*					PPC	Parameter Get Functions						*/
/********************************************************************/

/*===========================================================================*/
/** @brief Retrieves the requested PPC playback-possible parameters from the Pbag.
		Null input pointers indicate that the parameter is not needed.
	@params[in] handle					Handle of the pbag to be accessed.
	@params[out] pMode					The PPC mode
	@params[out] pOrigin				Origin for desired play position
	@params[out] pPosition_in_ms		Desired play position, relative to pOrigin
	@params[out] pMinPlayDuration		Minimum resident (on-disk) required content
	@params[out] pMinPlayFutureDuration Minimum future required content
	@params[out] pMinDownloadDuration	Minimum required download time
	@return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_GetAll(
					_in_  PBAG_HANDLE handle,
					_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE *pMode,
					_out_ XPOSITION_OFFSET						*pOrigin,
					_out_ XLONG									*pPosition_in_ms,
					_out_ XDURATION								*pMinPlayDuration,
					_out_ XDURATION								*pMinPlayFutureDuration,
					_out_ XDURATION								*pMinDownloadDuration);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the requested PPC playback-possible parameters from the Pbag.
		Null input pointers indicate that the output parameter is not needed.
	@params[in] handle							Handle of the pbag to be accessed.
	@params[out] pMode							The PPC mode
	@params[out] pMode_flag						Whether the PPC mode was set
	@params[out] pOrigin						Origin for desired play position
	@params[out] pOrigin_flag					Whether the Origin was set
	@params[out] pPosition_in_ms				Desired play position, relative to pOrigin
	@params[out] pPosition_in_ms_flag			Whether the play position was set
	@params[out] pMinPlayDuration				Minimum resident (on-disk) required content
	@params[out] pMinPlayDuration_flag			Whether the MinPlayDuration was set
	@params[out] pMinPlayFutureDuration			Minimum future required content
	@params[out] pMinPlayFutureDuration_flag	Whether the MinPlayFutureDuration was set
	@params[out] pMinDownloadDuration			Minimum required download time
	@params[out] pMinDownloadDuration_flag		Whether the MinownloadDuration was set
	@return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_GetAllSetItems(
			_in_  PBAG_HANDLE							handle,
			_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE	*pMode,
			_out_ XBOOL									*pMode_isSet,
			_out_ XPOSITION_OFFSET						*pOrigin,
			_out_ XBOOL									*pOrigin_isSet,
			_out_ XLONG									*pPosition_in_ms,
			_out_ XBOOL									*pPosition_in_ms_isSet,
			_out_ XDURATION								*pMinPlayDuration,
			_out_ XBOOL									*pMinPlayDuration_isSet,
			_out_ XDURATION								*pMinFuturePlayDuration,
			_out_ XBOOL									*pMinFuturePlayDuration_isSet,
			_out_ XDURATION								*pMinDownloadDuration,
			_out_ XBOOL									*pMinDownloadDuration_isSet);

/*===========================================================================*/
#endif
