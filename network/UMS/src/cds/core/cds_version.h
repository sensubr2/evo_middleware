/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef CDS_VERSION_H_
#define CDS_VERSION_H_

#include <stdint.h>
#include <stdbool.h>

#include "systemutil_xml.h"

#include "ums_common.h"

/** Returns CDS server version.
 *
 * @return uint8_t.
 */
uint8_t UMS_CDSS_GetCDSVersion(void);

#endif /* CDS_S_VERSION_H_ */

