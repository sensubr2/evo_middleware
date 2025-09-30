/*
  ===========================================================================
  Copyright (c) NDS Limited 2006

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asmlib_sd_matcher_port.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
 * The following typedefs and definitions belong to group SD_DATATYPES
 *  @{
 */

/** @}
 * End of group belonging
 */

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/
ASM_DEFINE_LOGGING_ID


/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

SYSTEM_STATUS SD_MATCHER_SetMatch(ASMLIB_SD_EVENT *p_event)
{
	SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_MATCHER_SetMatch");

	ASM_LOG_HIGH_REPORT_0("for warning");

	switch (p_event->signaling_data.type_flags) {

		case ASM_SESSION_EVENT_TYPE_SPLICE_EVENT:
            if(!p_event->signaling_data.p_splice_event->num_specific_ids)
			{
				ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
			}
			p_event->signaling_data.match_id = p_event->signaling_data.p_splice_event->specific_id[0].id;
			break;
		case ASM_SESSION_EVENT_TYPE_INDEX_EVENT:
			break;

		case ASM_SESSION_EVENT_TYPE_RULES_EVENT:
			p_event->signaling_data.match_id = p_event->signaling_data.p_rules_event->rules_id.avail_id;
			break;
		case ASM_SESSION_EVENT_TYPE_INTERRUPT_EVENT:
			ASM_LOG_ERROR_0("Not supported currently!");
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		case ASM_SESSION_EVENT_TYPE_UNDEF:
		case ASM_SESSION_EVENT_TYPE_LAST:
			ASM_LOG_ERROR_0("undefined case");
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}

	ASM_EXIT_POINT
	return status;

}
