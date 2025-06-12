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

namespace legacy_abr {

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
using std::auto_ptr_ref;
using std::auto_ptr;
using std::vector;
using std::list;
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

// Use the std::shared_ptr version if it is available in favour of the boost version.
#if (__cplusplus >= 201103L)
using std::shared_ptr;
#elif (__cplusplus >= 199711L)
using std::tr1::shared_ptr;
#endif

using std::numeric_limits;


/**
 * This class is needed to match erase capability of porting version of map, which is currently broken (see CQ1816054). 
 */
template<typename T1, typename T2>
class map : public std::map<T1, T2> {
protected:
    using std::map<T1, T2>::erase;
public:
    template <class InputIterator>
    map(InputIterator first, InputIterator last) :
        std::map<T1, T2>(first, last) {}

    map(const map& x) : std::map<T1, T2>(x) {}

    map() : std::map<T1, T2>() {}

    void eraseBadly(typename std::map<T1, T2>::iterator i) {
        std::map<T1, T2>::erase(i);
    }
};

} // namespace porting

} // namespace abr

#endif
