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
#ifndef PORTABLEOBJECTSSTL_H
#define PORTABLEOBJECTSSTL_H

/**
 * Imports STL libraries into the abr porting namespace to provide the classes
 * and functions required by ABR.
 */

#include "PortableSharedPtrSupport.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <string>
#include <vector>
#include <utility>

#ifdef ABR_HAS_STL_TR1_SHARED_PTR
#include <tr1/memory>
#endif

namespace abr {

namespace porting {

using std::cout;
using std::endl;
using std::equal;
using std::accumulate;
using std::min;
using std::max;
using std::swap;
using std::auto_ptr_ref;
using std::auto_ptr;
using std::vector;
using std::list;
using std::map;
using std::set;
using std::pair;
using std::make_pair;
using std::operator==;
using std::operator!=;
using std::operator<;
using std::string;
using std::fill;
using std::copy;
using std::for_each;
using std::find;
using std::find_if;
using std::ifstream;
using std::numeric_limits;
using std::sort;

// Use the std::shared_ptr version if it is available in favour of the boost version.
#ifdef ABR_HAS_STL_SHARED_PTR
#ifdef ABR_HAS_STL_TR1_SHARED_PTR
using std::tr1::shared_ptr;
#else
using std::shared_ptr;
#endif
#else
// no shared_ptr
#endif

} // namespace porting

} // namespace abr

#endif
