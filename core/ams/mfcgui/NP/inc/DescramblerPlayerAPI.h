#ifndef _DESCRAMBLER_PLAYER_API_H_
#define _DESCRAMBLER_PLAYER_API_H_

#include "DescramblerCommon.h"
/*! \file DescramblerPlayerAPI.h
	
    \brief Player <--> Descrambler Interface.
    	  	 
*/
#ifdef  __cplusplus
extern "C" {
#endif

	typedef void* DSCRHANDLE;   /*!< Descrambler Handle */
	typedef CA_INT32 DSCR_STREAM_SESSION; /*!< Unique identifier for session in system scope */

	/*!
		\struct DSCR_DMB_PACKET_INFO
		\brief Packet Info in T-DMB systems
	
		This struct is sent as the extended_data parameter in #DSCR_Descramble function 
		
	*/
	typedef struct{
		CA_INT32 sync_param ;  /*!< sync paramter used to pass the parity bit */
		CA_BYTE iv[16];		/*!< 16 Byte IV */
	} DSCR_DMB_PACKET_INFO;

		/*!
		\fn  DSCRHANDLE DSCR_InitDescrambler(DSCR_STREAM_SESSION session_id, DSCR_MID mid)
		\brief Called by player to init descrambler
		
		\param[in] session_id Unique identifier for session in system scope 
		\param[in] mid Unique identifier for stream being decrypted. This parameter is shared by the CA system and the player and defined in SDP file. 
				#DSCR_CLEAR_MID may be used for clear streams. In this case descrambler will return the packet as is.. 
		\return #DSCRHANDLE Upon success, the function returns handle to descrambler. Otherwise, it returns NULL.
	*/
	DSCRHANDLE DSCR_InitDescrambler(DSCR_STREAM_SESSION session_id, DSCR_MID mid);

	
	/*!
		\fn DSCRSTATUS DSCR_Descramble(DSCRHANDLE handle,CA_BYTE* in, CA_UINT32 in_len,
								CA_BYTE* out,CA_UINT32* out_len)
		\brief This function descrambles content and returns clear data.
		
		\param[in] handle  same handle received from call DSCR_InitDescrambler 
		\param[in] in Pointer to scrambled data 
		\param[in] in_len  Scrambled data length 
		\param[in,out] out Pointer to store descrambled data 
		\param[in] out_len Length of descrambled data 
		\return #DSCRSTATUS Upon success the function returns DSCR_OK.
				Returns DSCR_INVALID_KEY if current key is invalid.
				Returns DSCR_KEY_NOT_FOUND if there is no key.
				Returns DSCR_ERROR in case of general error.
	*/	
	DSCRSTATUS DSCR_Descramble(DSCRHANDLE handle,
		CA_BYTE* in, CA_UINT32 in_len,
		CA_BYTE* out,CA_UINT32* out_len	
		);



		/*!
		\fn DSCRSTATUS DSCR_DeInitDescrambler(DSCRHANDLE handle)
		\brief This function closes the descrambler and releases all allocated resources.
		
		\param[in] handle  same handle received from call DSCR_InitDescrambler 
		\return #DSCRSTATUS Upon success the function return #DSCR_OK, otherwise it returns #DSCR_ERROR.

	*/
	DSCRSTATUS DSCR_DeInitDescrambler(DSCRHANDLE handle);
#ifdef  __cplusplus
}
#endif
#endif /*_DESCRAMBLER_PLAYER_API_H_*/
