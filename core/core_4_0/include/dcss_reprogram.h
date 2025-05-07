/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                          *                                   *
*  Project Name        :  DCSS_REPROGRAM                                       *
*  Task/Module Name    :  DCSS_REPROGRAM                                       *
*  File Name           :  dcss_reprogram.h                                     *
*  Author              :  Prabhakaran Ponnuvel                                 *
*  Description         :  Interfaces provided by DCSS REPROGRAM                *
*******************************************************************************/

#ifndef DCSS_REPROGRAM_H
#define DCSS_REPROGRAM_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/


/*******************************************************************************
 *                            Typedef structures                               *
 ******************************************************************************/
/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/

/*******************************************************************************
 *                            Notifications/Callbacks                          *
 ******************************************************************************/

/*******************************************************************************
 *                            Interface Functions                              *
 ******************************************************************************/
 /*DCSS_PROGRAM_DATA and DCSS_VENDOR_TYPE  both structure defined in apitype.h file */
STATUS APIDcssStartReprogram(DCSS_PROGRAM_DATA *dcss_reprogram_data);
STATUS APIDcssStopReprogram( DCSS_VENDOR_TYPE odu_vendor_type);


#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* DCSS_REPROGRAM_H */
