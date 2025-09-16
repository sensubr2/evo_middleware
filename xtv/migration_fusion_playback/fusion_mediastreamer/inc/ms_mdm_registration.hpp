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

/**
 *
 * @file   ms_mdm_registration.hpp
 * @author Itay Harush
 * @date   Mon Mar 12 11:00:00 2012
 *
 * @brief  MDMRegistration header file.
 *
 */ 

#ifndef MS_MDM_REGISTRATION_HPP_
#define MS_MDM_REGISTRATION_HPP_

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

#ifdef __cplusplus
extern "C"{
#endif	/*__cplusplus */
#include "ms_types.h"
    /* CDI headers */
#include "cdi_server.h"
#ifdef __cplusplus
} /* extern "C" */
#endif	/*__cplusplus */

#include "event_mgr.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
namespace MSCPP
{
    class MDMRegistration : private virtual NonCopyable
    {
    public:

        /**
	   @brief       Initialization procedure for the MDMRegistration device manager.
	   The function will call the cdi_server in order to register all the devices within the MDM.
	   @return  	void
	   @temporal static, asynchronously
	*/
        static void Init(void);

        /**
          @brief    Termination procedure for the MDMRegistration device manager.
                    At the current, there are no actions upon termination.
          @return   void
          @temporal static, Asynchronous

	  NOTE: Term will currently not be called .
         */
        static void Term(void);
                
	
    private:
	
        /**
	   @brief constructor. should not be called.
	*/
        MDMRegistration(void);
	
        /**
	   @brief destructor. should not be called.
	*/
        ~MDMRegistration(void);
	
        /**
	   @brief    The function will be called upon init.
	   @return   void
	   @temporal
	*/
        static void IPTVInputInit(void);
	
        /**
	   @brief    This function will be called by the EVENTMGR thread upon init.
	   @param    nfy_data
	   @return   void
	   @temporal
	*/
        static void IPTVInputInitEventManagerCallback(
	    _in_ EVENTMGR_NFY_DATA nfy_data);
	
        /**
	   @brief    The function will be called upon term.
	   @return   void
	   @temporal
	*/
        static void IPTVInputTerm(void);
	
        /**
	   @brief    This function will be called by the EVENTMGR thread upon termination.
	   @param    nfy_data
	   @return   void
	   @temporal
	*/
        static void IPTVInputTermEventManagerCallback(
	    _in_ EVENTMGR_NFY_DATA nfy_data);
	
        static void RegisterIPTVInputCallback(
	    _in_ CDISERVER_NFY_DATA *p_data);
    };
};
#endif 	//MS_MDM_REGISTRATION_HPP_
