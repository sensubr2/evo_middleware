#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#ifdef __cplusplus
extern "C" {
#endif

/*
Copyright (c) NDS Limited Limited 2005-2011
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
** PROJECT      : Fusion
** COMPONENT    : $component $
** INTERFACE    : $filename.h
** IDENTIFIER   : $Id   $
** CREATION     : $date $
** AUTHOR       : $author $
** REVISION     : $revision $
** MODIFICATION : $Author:  $    $Date:  $    $Modtime:  $
** DESCRIPTION  : HTTPSERVER - Http server with uri callback feature.
*/

/**
 * @if STANDALONE_ICD
 *
 * @mainpage HTTPSERVER ICD Main Page
 *
 * @section Description
 * This library handles http request using a callback mechanism
 * that an API client can register,
 * passing some arguments like an URI, a host and the callback.
 *
 * @author Thomas MORIN
 * @version 0.0.3
 * @date Jan 26th, 2011
 *
 * @endif
 */

#include "system_common.h"

/**
 * @defgroup HTTPSERVER_API HTTPSERVER Library API
 * @addtogroup HTTPSERVER_API
 * @{
 */

/*!
 * @brief Returns component version string
 *
 * @param[out] pStaticVersionString null terminated version string
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success
 *
 *  Retrieves the standard component's version string, whose length cannot
 *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
 */

SYSTEM_STATUS HTTPSERVER_GetVersionString(char *pStaticVersionString);

/** @} */


#ifdef __cplusplus
}
#endif
#endif /* HTTPSERVER_H */

