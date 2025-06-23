/******************************************************************************
 *           Copyright (c) 2017       : Cisco Systems                         *
 *                                                                            *
 *          P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ******************************************************************************
 * The copyright of this document is vested in Cisco Systems Ltd.             *
 * without whose prior written permission its contents must not be            *
 * published,  adapted or reproduced in any form or disclosed or              *
 * issued to any third party.                                                 *
 ******************************************************************************
 *
 *  Project Name               :  AppEngine
 *  Task/Module Name           :  netflix util
 *  File Name                  :  netflixutil.h
 *  Author                     :  smarudha
 *  Originated                 :
 *
 *  Description                : App Engine interface for Netflix App Utility
 *                               Functionalities
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  smarudha  $Date: 30-Jun-2017 $
 *
 *****************************************************************************/

#ifndef _NETFLIXUTIL_H_
#define _NETFLIXUTIL_H_

/*********************External Functions exposed******************************/

/*****************************************************************************/

/******************************************************************************
 *  Function    : ENGAPINFXUTIL_GetNetflixSWVersion
 *
 *  Description : Get the Netflix Software Version info
 *
 *  Parameters  : _out_ p_netflix_sw_version
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPINFXUTIL_GetNetflixSWVersion(UBYTE* p_netflix_sw_version);

#endif /*_NETFLIXUTIL_H_*/

