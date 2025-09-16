/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_la_validate.h
 *       Author       : chinnur,
 *       Created      : 10/14/2014 02:50:07 PM
 *       Originated   :
 *       Description  : Pre validation of booking request
 *
 **************************************************************************************/
#ifndef _PPM_LA_VALIDATE_H_
    #define _PPM_LA_VALIDATE_H_

/* brief : Does prevalidaion crieria before triggering booking request to EvoDB Planer */
PPM_INT_STATUS PPM_LA_ValidateBooking(
                                _in_ PPM_INT_PARAMS *int_params);
#ifdef FEATURE_IP_PDL
PPM_INT_STATUS PPM_LA_ValidateIPBooking(_in_ PPM_INT_PARAMS *int_params);
#endif

#endif

