/**
******************************************************************
* @file mock_ngi_cablelink.h
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#ifndef __NGI_MOCK_MOCKNGICABLELINK_H__
#define __NGI_MOCK_MOCKNGICABLELINK_H__
#include <nds/ngi_common.h>
#include <nds/ngi_cablelink.h>

NGI_STATUS ngi_cablelink_get_capabilities_func(const NGIDevice * dev, NGICableLinkCapabilities * const capabilities);
NGI_STATUS ngi_cablelink_get_info_func(const NGIDevice * dev, NGICableLinkInfo * const info);
NGI_STATUS ngi_cablelink_set_scanlist_func(const NGIDevice * dev, const NGICableLinkFrequency * frequencies, uint8_t nbFreq);

void del_frequencies_list(void);

#endif                          /* 
                                 */
