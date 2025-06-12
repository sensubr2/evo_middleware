/*
 * Copyright (c) 2013: Cisco Systems Ltd
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef LOGFILENAMES_H
#define LOGFILENAMES_H

/**
 * @param file filename of interest
 * @returns true if filename is on list of Host/Tester files
 */
bool isHostFile(const char * const file);
/**
 * @param file filename of interest
 * @returns true if filename is on list of HttpClient files
 */
bool isHTTPFile(const char * const file);

#endif // LOGFILENAMES_H
