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
 * $Id: $
 */
#ifdef ABR_NO_STL

#include "AbrCommon.h"
#include "PortableObjectsNoStl.h"

namespace legacy_abr {

namespace porting {

const char *const string::EMPTY_STRING = "";

bool operator<(const string &l, const string &r) {
	return strcmp(l.c_str(), r.c_str()) < 0;
}

bool operator==(const string &l, const string &r) {
	return l.toVector().operator==(r.toVector());
}

bool operator!=(const string &l, const string &r) {
	return !(operator==(l, r));
}


} // namespace porting

} // namespace legacy_abr

#endif
