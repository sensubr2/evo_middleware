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
*  File Name          : iris-mpl-infra-sysinfo-impl
*  Author             :
*  Originated         :
*
*  Description        :
*
******************************************************************************/


#ifndef _IRIS_MPL_INFRA_SYSINFO_IMPL_H_
#define _IRIS_MPL_INFRA_SYSINFO_IMPL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"
#include "iris-impl-types.h"
#include "iris-mpl-sysinfo.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

 /*** Card_Status (card_status in PL_CA_CARD_STATUS) ***/
#define IRIS_MPL_CA_CARD_REMOVED                         (0x00)
        /*!< Conditional Access(CA) card is removed */
#define IRIS_MPL_CA_CARD_READY                           (0x01)
        /*!< Conditional Access(CA) is ready */
#define IRIS_MPL_CA_CARD_FAILURE                         (0x02)
        /*!< Conditional Access(CA) card failure */
#define IRIS_MPL_CA_CARD_INVALID                         (0x03)
        /*!< Conditional Access(CA) is invalid */
#define IRIS_MPL_CA_CARD_CLOSED                          (0x04)
        /*!< Conditional Access(CA) is closed  */
#define IRIS_MPL_CA_CARD_IN_TRANSITION                   (0x05)
        /*!< Conditional Access(CA) isin transition  */
#define IRIS_MPL_CA_CARD_INSERTED                        (0x06)
        /*!< Conditional Access(CA) card is inserted */

/*** Card Types ***/
#define IRIS_MPL_CA_VIEWING_CARD                         (0x00)
        /*!< Conditional Access(CA) card for viewing */
#define IRIS_MPL_CA_INTERACTIVE_CARD                     (0x01)
        /*!< Interactive card */
#define IRIS_MPL_CA_AUXILIARY_CARD                       (0x02)
        /*!< Auxiliary card  */
#define IRIS_MPL_CA_OLD_VIEWING_CARD                     (0x03)
        /*!< Conditional Access(CA) old card for viewing */

/******************************************************************************
 *  Function Name : IRIS_MPL_SYSINFO_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL Sysinfo interface.
 *              All clients should call this before any further Sysinfo calls
 *
 *  \params     None
 *
 *  \retval    #IRIS_MPL_NS_STATUS_OK If successful
 *  \retval    #IRIS_MPL_NS_STATUS_NOT_SUPPORTED in case of successful and NS disabled
 *  \retval    #IRIS_MPL_NS_STATUS_FAILURE in case of error.
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_SYSINFO_Init (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_SYSINFO_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL Sysinfo interface.
 *              No other Sysinfo calls is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_MPL_NS_STATUS_OK If successful
 *  \retval     #IRIS_MPL_NS_STATUS_NOT_SUPPORTED in case of successful and NS disabled
 *  \retval     #IRIS_MPL_NS_STATUS_FAILURE in case of error.
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_SYSINFO_Term (void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef _IRIS_MPL_INFRA_SYSINFO_IMPL_H_ */

