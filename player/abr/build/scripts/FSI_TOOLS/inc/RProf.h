/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_H__
#define __RPROF_H__

#define RPROF_CONFIG_ENABLE

#if (defined(RELEASE) && (!defined(RELEASE_DBG)) && defined(CONFIG_RPROF_ENABLE))
#error "this flag must be disabled CONFIG_RPROF_ENABLE"
#endif

#define RPROF_VERSION "5.0"

#define RPROF_POLL_SOCKET_PORT            0x4123 /*!< @brief Port used to respond to poll messages */

#define RPROF_DATA_SOCKET_PORT          0x4124 /*!< @brief Port used to accept profiling connections */

#define RPROF_MAX_CLIENTS_NB 2

#define RPROF_MAX_BUFFER_SIZE 2048

typedef enum
{
	RPROF_STATUS_EXIT=-1,
	RPROF_STATUS_NOTAVAILABLE=0,
	RPROF_STATUS_OK=1	
}rprof_status;

rprof_status RProf_Native_Init(void);

#endif
