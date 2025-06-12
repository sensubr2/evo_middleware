/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: //depot/_Core/Latest/Streaming/PublishingPoint/Globals.h#1 $
 */

#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#ifdef CURL_STATICLIB

namespace abr {
namespace curl {

/**
 * Used to initialise libcurl, every application should create one of these before calling anything else.
 */
class Globals {
public:
	/**
	 * Constructor initialises libcurl.
	 */
	Globals();
	/**
	 * Destructor releases libcurl.
	 */
	~Globals();
};

} //namespace curl
} //namespace abr

#endif // CURL_STATICLIB

#endif //__GLOBALS_H__
