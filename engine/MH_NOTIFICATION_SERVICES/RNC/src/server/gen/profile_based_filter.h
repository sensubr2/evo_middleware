/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef PROFILE_BASED_FILTER_H_
#define PROFILE_BASED_FILTER_H_

#include <stdbool.h>
#include "rnc_msg.h"

#ifdef __cplusplus
extern "C"
{
#endif
RNC_MSG_STAT RNC_PBF_Init(void);
RNC_MSG_STAT RNC_PBF_Term(void);

RNC_MSG_STAT RNC_PBF_ProfilesUpdate(uint16_t    profile_id,
                                    uint8_t     bit_offset_value,
                                    bool        last_update_mark);

/* RNC_PBF_GetCurrentProfileFlags return pointer to profile bitmask for the #SIM_TMS_ADDRESSING_TYPE_PROFILE type.
 * Array have length SIM_TMS_PROFILE_FLAG_ARRAY_SIZE. The top bit ten (1 byte + 2 MSBs) bits are not used.
 *                                                                                                              */
uint8_t*    RNC_PBF_GetCurrentProfileFlags(void);
bool        RNC_PBF_CheckProfile(uint16_t profile_id);
void        RNC_PBF_EnableFilter(void);
void        RNC_PBF_DisableFilter(void);

#ifdef __cplusplus
};
#endif

#endif /* PROFILE_BASED_FILTER_H_ */

