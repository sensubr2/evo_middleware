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
 * @file   cdlca.h
 * @author Ariel Zentner
 * @date   Mon Feb  5 21:15:48 2007
 * 
 * @brief  interface for test application to access the Verifier
 * 
 * 
 */


#ifndef _CDLCA_H_
#define _CDLCA_H_

#include <stdint.h>
#include "n3t008.h"

/** 
 * @brief callback function to notify client about changes in CA status {ASYNC}
 * 
 * @param[in] xcon xcon id
 * @param[in] view_is_valid 1 if CA authorized viewing, false 0 if not.
 * @param[in] rec_is_valid 1 if CA authorized record to disk, false 0 if not.
 * 
 * @return void
 */
typedef void (*CDLCA_STATUS_UPDATE)(uint32_t xcon,
				    int view_is_valid,
				    int rec_is_valid);

/** 
 * @brief Initialize the CDLCA module
 * 
 * @param p_callback pointer to callback function for updating status
 * 
 * @return 0 on success, -1 on failure
 */
int CDLCA_Init(CDLCA_STATUS_UPDATE p_callback);

/** 
 * @brief Add new scrambled stream components (pids).
 * 
 * @param xcon xcon id
 *
 * @param stream_op stream operation
 *
 * @return 0 on success, -1 on failure
 */
int CDLCA_AddComponents(uint32_t xcon, STREAM_OPERATION stream_op);

/** 
 * @brief Update existing scrambled stream components (pids).
 * 
 * @param xcon xcon id
 *
 * @param stream_op stream operation
 * 
 * @return 0 on success, -1 on failure
 */
int CDLCA_UpdateComponents(uint32_t xcon, STREAM_OPERATION stream_op);

/** 
 * @brief Remove all scrambled stream components (pids).
 * 
 * @param xcon xcon id
 *
 * @param stream_op stream operation
 *
 * @return 0 on success, -1 on failure
 */
int CDLCA_RemoveAllComponents(uint32_t xcon, STREAM_OPERATION stream_op);

/** 
 * @brief This function is called by the verifier to notify of CA status change
 * 
 * @param xcon xcon id
 * @param view_cw_valid 1 if viewing is authorized, 0 if not
 * @param rec_cw_valid  1 if recording on magnetic tape is authorized, 0 if not
 */
void CDLCA_CwStatusUpdated(uint32_t xcon,
			   int view_cw_valid, 
			   int rec_cw_valid);

#endif /* _CDLCA_H_ */
