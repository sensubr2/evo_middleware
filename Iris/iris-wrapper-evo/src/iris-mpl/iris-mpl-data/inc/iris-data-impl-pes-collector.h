/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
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
*  File Name           : iris-data-impl-pes-collector.h
*  Author              : Karthikeyan
*  Originated          :
*
*
******************************************************************************/

#ifndef IRIS_DATA_IMPL_PES_COLLECTOR_H_
#define IRIS_DATA_IMPL_PES_COLLECTOR_H_

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* Internal interfaces being implemented by this file */

/* Internal dependencies */
#include "iris-mpl-data-internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void IRIS_IMPL_PES_COLLECTOR_HandleDataXconStart(XCONNECTION xconn);
void IRIS_IMPL_PES_COLLECTOR_HandleDataXconStop(XCONNECTION xconn);

#ifdef __cplusplus
}
#endif

#endif /* IRIS_DATA_IMPL_PES_COLLECTOR_H_ */