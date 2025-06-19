/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_common.h
 *  \brief this module has common sdbm dclaration
 *
 *  \author Franklin Suvi J
 *
 *  $$Author: Franklin Suvi J $
 */

#ifndef _SDBM_COMMON_H
#define _SDBM_COMMON_H

/**
This is the value held by a Favourite channel's array if the particular index is
empty.
**/
#ifndef ILLEGAL_CHANNEL_NUMBER
    #define ILLEGAL_CHANNEL_NUMBER			(0xfffe)
#endif

#define ALL_USER_ID					(0xfd)
#define SERV_EIT_ENABLED                (0x04)
#define INVALID_ONS_PSUEDO_CHANNEL_NUMBER			(0x7F7F)
#define BASE_ONS_FAV_INDEX			(10000)
#define BASE_ONS_SKIPPED_INDEX      (10000)
#define ONS_SKCH_BASE_OFFSET      (10000)
#define ONS_BLOCKED_BASE_OFFSET			(10000)
#define ILLEGAL_USER_ID 				(0xfe)
#define INVALID_ONS_SERVICE_INDEX 					(0xFFFF)
#define INVALID_TIMER_ID  (0xFFFFFFFF)


/*For DVBS2 Support*/
#define DVB_SYSTEM_DVB_S                    (0)
#define DVB_SYSTEM_DVB_S2                   (1)

#define NVRAM_NUM_SPARE_BYTES               (1)

#define MODULATION_SYSTEM(modulation)       ((modulation >> 2) & 0x01)

#endif /* _SDBM_COMMON_H */

