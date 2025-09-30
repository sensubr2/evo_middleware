/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* 
    PROJECT      : $project $
    COMPONENT    : $component $ 
    INTERFACE    : $filename.h
    IDENTIFIER   : $Id   $
    CREATION     : $date $
    AUTHOR         $author $ 
    REVISION     : $revision $ 
    MODIFICATION : $Author:  $    $Date:  $    $Modtime:  $  
    DESCRIPTION  : Description of what the file is for.

	TODO - All above fields should be automatically extracted from clear case 
*/
#ifndef DHCP_H_
#define DHCP_H_


#ifdef __cplusplus
extern "C" {
#endif

/**  @brief Return the version string of the component
  *  @param[out] pStaticVersionString null terminated version string.
  *  @retval #DHCP_STATUS_OK
  */
SYSTEM_STATUS DHCP_GetVersionString(char *pStaticVersionString);

#ifdef __cplusplus
}
#endif


#endif /* DHCP_H_ */
