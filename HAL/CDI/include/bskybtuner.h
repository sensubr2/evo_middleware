/*
Copyright ((c)) NDS Limited 2005-2012

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 4
*/

/*
CDI compatibility header file for legacy BSkyB tuner definitions.
This file is immutable. Do not edit.
*/

#ifndef __BSKYBTUNER_H__
#define __BSKYBTUNER_H__

#include <tuner.h>

/* Definitions and Types */

#define TUNER_EVENT_BSKYB_CARRIER_FOUND    (TUNER_EVENT_SMATV_CARRIER_FOUND)
#define TUNER_EVENT_BSKYB_NO_CARRIER       (TUNER_EVENT_SMATV_NO_CARRIER)

typedef TunerSMATVFindCarrier TunerBSkyBFindCarrier;

/* Ioctls */

#define TUNER_BSKYB_FIND_CARRIER                 (TUNER_SMATV_FIND_CARRIER)


#endif /* __BSKYBTUNER_H__ */

