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

/** @addtogroup ms_test_hooks ms_test_hooks
 * @{
 */
/**
 * 
 * @file   ms_test_hooks.h
 * @author Gal Moshitch
 * @date   Mon Aug 30 08:52:04 2010
 * 
 * @brief  
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    


#ifndef _MS_TEST_HOOKS_H_
#define _MS_TEST_HOOKS_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */
    
#include "xtvtypes.h"
    
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _MS_TEST_HOOKS_VAR_NAME {
    E_MS_TEST_HOOKS_VAR_NAME_INVALID = 0,
    E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED,
    E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED,
    E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION,
    E_MS_TEST_HOOKS_VAR_NAME_HIJACK_RECORD_CONNECTION,
    E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK,
    E_MS_TEST_HOOKS_VAR_NAME_URL,    
    E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
    E_MS_TEST_HOOKS_VAR_NAME_SHOULD_OVERRIDE_PIDS,
    E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID,
    E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID,
    E_MS_TEST_HOOKS_VAR_NAME_VIDEO_ENCODING,
    E_MS_TEST_HOOKS_VAR_NAME_AUDIO_ENCODING,
    E_MS_TEST_HOOKS_VAR_NAME_IS_ABR_VOD,
    E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX,
    E_MS_TEST_HOOKS_VAR_NAME_CM_ID,
    E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PATH,
    E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PORT,
    E_MS_TEST_HOOKS_VAR_NAME_FORCE_NO_DRN,
    E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH,
    E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED,
    E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK,
    E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION,
    E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY,
    E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE,
    E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT,
    E_MS_TEST_HOOKS_VAR_NAME_LAST
} MS_TEST_HOOKS_VAR_NAME;
    
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
    

/**   
      @brief Notifies the test that an assert has occured. The test
      will enter the assert to the test report and will fail the test.

      @param[in] file				: file name where assert occured
      @param[in] line				: line number where assert occured
      @param[in] condition		: condition that evaluated to FALSE

      *===========================================================================*/
    void MS_TEST_HOOKS_NotifyAssert(const char *file, int line, const char *message); 

/**   
      @brief Notifies the test that an error has occured. The test
      will enter the error to the test report and will fail the test.

      @param[in] file				: file name where assert occured
      @param[in] line				: line number where assert occured
      @param[in] condition		: condition that evaluated to FALSE

      *===========================================================================*/
    void MS_TEST_HOOKS_NotifyError(const char *file, int line, const char *message); 

/**   
      @brief Allows notifying the test of values of parameters. This can 
      change the behavior of the test and tune it to the component under test.

      @param[in] var_name : name of the variable to set
      @param[in] value : integer value of the variable.

      *===========================================================================*/
    void MS_TEST_HOOKS_NotifyValue(MS_TEST_HOOKS_VAR_NAME var_name, int value); 

/**   
      @brief Allows updating a value for tweaking parameters for the test purpose
      The test is in charge of tweaking the value before running the test and 
      restoring the old value after the test completes
      @pre The name of the value should start with p_<variable-name>
      

      @param[in] var_name : name of the variable to set. 
      @param[in] p_value : integer value of the variable.

      *===========================================================================*/
    void MS_TEST_HOOKS_UpdateValue(MS_TEST_HOOKS_VAR_NAME var_name, int *p_value); 

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _MS_TEST_HOOKS_H_ */

/** @} end addtogroup ms_test__hooks
 */
