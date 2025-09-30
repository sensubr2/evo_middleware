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
*  Project Name       : IRIS-SDK
*  Task/Module Name   : IRIS-MPL
*  File Name          : iris-mpl-xml-parser-impl.h
*  Author             :
*  Originated         :
*
*  Description        :
*
******************************************************************************/


#ifndef _IRIS_MPL_XML_PARSER_IMPL_H_
#define _IRIS_MPL_XML_PARSER_IMPL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"
#include "iris-impl-api.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/******************************************************************************
 *  Function Name : IRIS_MPL_XML_Parser_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL XML parser interface.
 *              All clients should call this before any further XML parser calls
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_XML_Parser_Init (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_XML_PARSER_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL XML parser interface.
 *              No other XML parser calls is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_XML_Parser_Term (void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef _IRIS_MPL_XML_PARSER_IMPL_H_ */

