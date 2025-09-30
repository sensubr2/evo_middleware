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
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-MPL implementation
*  File Name          : iris-impl-data-section.h
*  Author             :
*  Originated         :
*
*  Description        : IRIS-IMPL Internal (package scope) APIs provided by
*                       iris-mpl-data-section.c module.
*
******************************************************************************/

#ifndef _IRIS_IMPL_DATA_SECT_H_
#define _IRIS_IMPL_DATA_SECT_H_

/**
* @addtogroup  IRIS_IMPL_EVO
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/


/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/******************************************************************************
 *!
 *  \brief      Initialise resources needed by iris-mpl-data-section.c
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SECTION_Init(void);

/******************************************************************************
 *!
 *  \brief      Releases all resources allocated by iris-mpl-data-section.c
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SECTION_Term(void);


#ifdef __cplusplus
}
#endif

#endif /* _IRIS_IMPL_DATA_SECT_H_ */
