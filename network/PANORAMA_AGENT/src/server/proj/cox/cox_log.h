/*
	Copyright (c) NDS Limited 2011

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/


#ifndef __COX_LOG_H__
#define __COX_LOG_H__

#include <libgen.h>
#include <pthread.h>

#define PAN_CC_MW_ios
#include "panos.h"

#import <Foundation/NSObjCRuntime.h>

#define DBG_PRINT_I(fmt, ...) PANOS_LOG_INFO(fmt, ##__VA_ARGS__); 
#define DBG_PRINT_W(fmt, ...) PANOS_LOG_WARN(fmt, ##__VA_ARGS__); 
#define DBG_PRINT_E(fmt, ...) PANOS_LOG_ERROR(fmt, ##__VA_ARGS__); 
#define DBG_PRINT_F(fmt, ...) PANOS_LOG_FATAL(fmt, ##__VA_ARGS__); 
#define DBG_ENTER()   PANOS_LOG_FN_ENTRY()
#define DBG_EXIT()	PANOS_LOG_INFO("done")


#endif /* __COX_LOG_H__ */
