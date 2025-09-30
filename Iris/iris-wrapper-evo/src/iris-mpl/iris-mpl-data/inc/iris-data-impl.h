/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-data-impl.h
*  Author              :
*  Originated          :
*
*
******************************************************************************/

#ifndef IRIS_DATA_IMPL_H_
#define IRIS_DATA_IMPL_H_

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* Internal interfaces being implemented by this file */

/* External dependencies */
#include "iris-mpl-probe.h"

/* Internal dependencies */


#ifdef __cplusplus
extern "C" {
#endif


/******************************************************************************
 *!
 *  \brief      Get PROBE information of currently tuned IRIS Data Service
 *
 *  \param[out] p_data_serv_info - probe info of tuned data service
 *
 *  \return     IRIS_MPL_STATUS_OK if info retrieved successfully
 *              IRIS_MPL_STATUS_FAILURE if any error occurs
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_DATA_IMPL_GetTunedServiceProbeInfo(
                                IRIS_MPL_PROBE_DATA_SERV_INFO* p_data_serv_info);


#ifdef __cplusplus
}
#endif

#endif /* IRIS_DATA_IMPL_H_ */
