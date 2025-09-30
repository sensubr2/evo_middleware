/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef KDG_DCF_CFG_H
#define KDG_DCF_CFG_H

#include "dcf.h"

#define DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ) (0x1000U)

#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_TIMESTAMP	  (1U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY	  (2U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_STRENGTH   (3U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_QUALITY	(4U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_MODULATION	 (5U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_B_SIGNAL_LOG_i_IN_STANDBY			 (6U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_S_EMPTY_STR 							(7U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_TIME_OVER_MAX_TEMP 					(8U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_HDD_FREE_SPACE					  (9U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))

#define VIRTUAL_PARAM_U_DUMMY_VOD_FREQUENCY_i			   (10U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_STANDARD_i		(11U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))
#define VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_ADVANCED_i		(12U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ))

#endif /* #ifndef KDG_DCF_CFG_H */
