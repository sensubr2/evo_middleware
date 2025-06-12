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
#ifndef PORTABLEOBJECTSBOOST_H
#define PORTABLEOBJECTSBOOST_H

/**
 * Imports boost libraries into the abr porting namespace to provide the classes
 * and functions required by ABR.
 */

#include "PortableSharedPtrSupport.h"

#include <boost/algorithm/string/trim.hpp>
#include <boost/algorithm/string/case_conv.hpp>
#include <boost/algorithm/string/replace.hpp>
#include <boost/assign/list_of.hpp>
#include <boost/bind.hpp>
#include <boost/cstdint.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/noncopyable.hpp>
#include <boost/thread.hpp>
#include <boost/thread/condition.hpp>
#include <boost/thread/future.hpp>
#include <boost/version.hpp>

namespace abr {

namespace porting {

    using boost::uint8_t;
    using boost::uint16_t;
    using boost::uint32_t;
    using boost::uint64_t;
    using boost::int32_t;
    using boost::int64_t;

    using boost::noncopyable;
    using boost::thread;

    namespace this_thread {
        using boost::this_thread::get_id;
    }

    template<typename Target, typename Source>
    inline Target lexical_cast(const Source &arg){
        try{
            return boost::lexical_cast<Target,Source>(arg);
        }catch(...){
            return Target();
        }
    }

    using boost::mutex;
    using boost::recursive_mutex;
    using boost::condition;
    using boost::unique_future;
    using boost::shared_future;
    using boost::promise;

    namespace future_state {
        using namespace boost::future_state;
    }

// Use the std::shared_ptr version if it is available in favour of the boost version.
#ifndef ABR_HAS_STL_SHARED_PTR
    using boost::shared_ptr;
#endif
    using boost::ref;
    using boost::bind;
    using boost::assign::list_of;
    using boost::assign::map_list_of;
    using boost::reference_wrapper;
    using boost::algorithm::trim;
    using boost::algorithm::replace_all_copy;
    using boost::algorithm::to_lower_copy;
    using boost::posix_time::milliseconds;
// If we're using STL with VS2012 we will need move
#if (__cplusplus >= 199711L)
    using boost::move;
#endif
    using boost::xtime;
    using boost::xtime_get;
// TIME_UTC is a macro in C11
#if (__cplusplus < 199711L)
#   if BOOST_VERSION >= 105000
    using boost::TIME_UTC_;
#   else
    using boost::TIME_UTC;
#   endif
#endif

} // namespace porting

} // namespace abr

#endif
