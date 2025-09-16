/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_vgc ms_vgc
 * @{
 */
/**
 * 
 * @file   ms_vgc.h
 * @author Amiel Fisher
 * @date   Wed Feb  9 19:03:45 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_vgc.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef MS_VGC_HPP
#define MS_VGC_HPP

/*****************************************************************************\
\Include files								    
\*****************************************************************************/

/* project include files */						    
#include "item.hpp"

extern "C"
{
#ifdef ENABLE_SCRAMBLE_ABR
#include "vgc_pec.h"
#endif
}


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

enum MS_VGC_ACTION_DONE_TYPE
{
    MS_VGC_ACTION_TYPE_INVALID,
    MS_VGC_ACTION_TYPE_CREATE_VOD_SESSION_DONE,
    MS_VGC_ACTION_TYPE_START_VOD_SESSION_DONE,
    MS_VGC_ACTION_TYPE_SET_VOD_PLAY_POSITION_DONE,
    MS_VGC_ACTION_TYPE_LAST
};

/* a callback function from MS_vgc to notify action is done */
typedef void (*MS_VGC_NFY_FUNC)(_in_ MSCPP::ITEM   	        *p_item,
				_in_ int                         action_type);

namespace MSCPP
{
    
    class MS_VGC
    
    {
	
    public:

	enum VGC_ABR_INJECTION_MODE
	{
	    E_VGC_ABR_INJECTION_MODE_INVALID,
	    E_VGC_ABR_INJECTION_MODE_CONTINUOUS,
	    E_VGC_ABR_INJECTION_MODE_SINGLE_SHOT,
	    E_VGC_ABR_INJECTION_MODE_LAST
	};

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************/
/* @name VGC ABR related fuinctions */                                      
/*****************************************************************************/
	
	static MS_STATUS AbrInit(void);
/*!<
  \Description: init te VGC componnet in init time (every component that uses VGC should init it).
  \Parameters: 
  \ *=========================================================================== */

	static MS_STATUS AbrCreatAdnConfigureSession(
	    _in_ ITEM   	        *p_item,
	    _in_ VGC_ABR_INJECTION_MODE  mode = E_VGC_ABR_INJECTION_MODE_INVALID);
/*!<
  \Description: ABR session creation per connection).
  \Parameters: 
  \- p_item:  a pointer to the item of the connection (needed in order to save the 
  \- mode:    injection mode to set - single or multiple injection
     VGC session handle and in order to have the MediaCon to be passed to VGC)
  \ *=========================================================================== */

	static MS_STATUS AbrSessionDestrroyObject(_in_ ITEM   	*p_item);
/*!<
  \Description: Destroying the VGC sessiion .
  \Parameters: 
  \- p_item:  a pointer to the item of the connection 
     (needed in order to the handle to this session to be passed to VGC)  
  \ *=========================================================================== */

	static MS_STATUS SetDataBlob(_in_ ITEM    		*p_item, 
				     _in_ ITEM_EVENT_ECM        *p_ecm_event);

/*!<
  \Description: session creation per connection).
  \Parameters: 
  \- p_item:  a pointer to the item of the connection 
     (needed in order to the handle to this session to be passed to VGC)
  \- including all od the needed ECM data to passed to VGC 
  \ *=========================================================================== */

	static MS_STATUS ABRTerm(void);

/*!<
  \Description: termionating the VGC component.
  \Parameters: 
  \ *=========================================================================== */



/*****************************************************************************/
/* @name VGC VOD related fuinctions */                                      
/*****************************************************************************/

	static MS_STATUS AbrVodInit(void);

/*!<
  \Description: termionating the VGC component.
  \Parameters: 
  \ *=========================================================================== */

	static MS_STATUS RegisterNfyFunc(MS_VGC_NFY_FUNC nfy_func);
/*!<
  \Description: termionating the VGC component.
  \Parameters: 
  nfy_func - callback function of the caller
  \ *=========================================================================== */


	static MS_STATUS AbrVodCreateAndConfigureSession(_in_ ITEM   	*p_item);
/*!<
  \Description: ABR VOD session creation per connection).
  \Parameters: 
  \- p_item:  a pointer to the item of the connection (needed in order to save the 
     VGC session handle and in order to have the MediaCon to be passed to VGC)
  \ *=========================================================================== */


	static MS_STATUS StartVodSession(_in_ ITEM   	*p_item,
				  uint32_t 	 abr_vod_locator_handle);
/*!<
  \Description: ABR VOD session creation per connection).
  \Parameters: 
  \- p_item:  a pointer to the item of the connection (needed in order to save the 
     VGC session handle and in order to have the MediaCon to be passed to VGC)
  \ *=========================================================================== */

	static MS_STATUS AbrVodSetPlaySpeedPosition(ITEM   	*p_item,
						    XI64   	*p_position64,
						    uint8_t      speed,
						    uint8_t      play_direction,
						    XBOOL        is_CB_needed);
/*!<
  \Description: ABR VOD session creation per connection).
  \Parameters: 
  \- p_item:  a pointer to the item of the connection (needed in order to save the 
     VGC session handle and in order to have the MediaCon to be passed to VGC)
  \ *=========================================================================== */

	static MS_STATUS AbrVodSessionDestrroyObject(_in_ ITEM   	*p_item);

	static MS_STATUS ABRVodTerm(void);
/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

    private:

/*****************************************************************************/
/**  Private Functions                                                       */
/*****************************************************************************/
	static void MsVgcEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
	
	static void MsVgcFrontEndCallback(FRONTEND_NFY_DATA nfy_data);
	
#ifdef ENABLE_SCRAMBLE_ABR	
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	static VGC_PEC_STATUS MsVgcPecCallback (VGC_PEC_HANDLE obj_handle);
#endif
#endif
	
	static void UlongToFourBytes (unsigned char *bts, 
				       unsigned long *val);
	
	static void Generate5BytesLength (unsigned char *p_5_length_bytes,
					   unsigned long  actual_size);

	static uint32_t TranslateInjectionMode(VGC_ABR_INJECTION_MODE mode);

	static MS_VGC_NFY_FUNC 	 InternalMsVgcNfyFunc;
/* semaphore to be used to make async calls to verifier 
   (e.g  . VGC_PEC_PreEnc_StartSession) synchoronized */
	static void     	*MsVgcSynSem;
	static XBOOL    	 MsVgcSemReleaseNeeded;
	
    };
};

/** @} end addtogroup ms_vgc
 */
#endif /* MS_VGC_H */
