/*Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef __EVO_PAN_EXTERNAL_H__
#define __EVO_PAN_EXTERNAL_H__

/* EXTERNAL API: */
/* 1 for success, 0 for failure */
int PAN_Init(void);
void PAN_Term(void);

int PAN_SetAcsURL(const UBYTE* acs_url); /*Exposed API to set the ACS url to Panorama*/

#endif /* __EVO_PAN_EXTERNAL_H__ */

