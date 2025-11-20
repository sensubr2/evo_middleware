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
*  Task/Module Name    : IRIS-IMPL
*  File Name           : iris-impl-common.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*
*  Description         : common internal types and utilities used by multiple
*                        modules in this component.
*
******************************************************************************/

#ifndef IRIS_IMPL_COMMON_H_
#define IRIS_IMPL_COMMON_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_COMMON
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define UNUSED_PARAM(x)             (void)(x)
#define ARRAY_SIZE(array)           sizeof(array)/sizeof(array[0])

#define IRIS_IMPL_CONFIG_FILENAME   "iris_impl.cfg"

#define GOTO_EXIT_LABEL             goto _EXIT_LABEL
#define EXIT_POINT                  _EXIT_LABEL

#define IRIS_XERR_GO(expression)                                           \
    do {                                                                    \
        if (!(expression)) {                                                \
            IRIS_LOG_ERROR(("**** XERR_GO: %s failed \n", #expression));   \
            GOTO_EXIT_LABEL;                                                \
        }                                                                   \
    } while(0)

#define IRIS_CHECK_STATUS_AB(stat,msg...)                                  \
    do {                                                                    \
        if (!IRIS_SYSTEM_STATUS_IS_OK(stat))                               \
        {                                                                   \
            IRIS_LOG_ERROR((msg));                                         \
            GOTO_EXIT_LABEL;                                                \
        }                                                                   \
    } while(0)                                                              \

#define IRIS_CHECK_STATUS_E(stat,msg...)                                   \
    do {                                                                    \
        if (!IRIS_SYSTEM_STATUS_IS_OK(stat))                               \
        {                                                                   \
            IRIS_LOG_ERROR((msg));                                         \
        }                                                                   \
    } while(0)                                                              \

#define IRIS_CHECK_STATUS_E_SET(stat, setvar, setvalue, msg...)             \
    do {                                                                    \
        if (!IRIS_SYSTEM_STATUS_IS_OK(stat))                                \
        {                                                                   \
            IRIS_LOG_ERROR((msg));                                          \
            setvar = setvalue;                                              \
        }                                                                   \
    } while(0)                                                              \

#define IRIS_CHECK_STATUS_E_SET_AB(stat, setvar, setvalue, msg...)             \
    do {                                                                    \
        if (!(stat))\
        {                                                                   \
            IRIS_LOG_ERROR((msg));                                          \
            setvar = setvalue;                                              \
            GOTO_EXIT_LABEL;                                                \
        }                                                                   \
    } while(0)                                                              \

#define IRIS_ASSERT(cond)                                                  \
    do {                                                                    \
        if (!(cond))                                                        \
        {                                                                   \
            IRIS_LOG_ERROR(("***ASSERT: [%s] Failed", #cond));             \
        }                                                                   \
    } while(0)                                                              \

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


/** @} IRIS_IMPL_COMMON */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef IRIS_IMPL_COMMON_H_ */

