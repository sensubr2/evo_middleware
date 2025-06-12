/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef PORTABLESHAREDPTRSUPPORT_H
#define PORTABLESHAREDPTRSUPPORT_H

// clear defines
#undef ABR_HAS_STL_SHARED_PTR
#undef ABR_HAS_STL_TR1_SHARED_PTR

// load a std header to enable libc++ detection
#include <ciso646>

#if (__cplusplus >= 201103L) || defined(_LIBCPP_VERSION)
  // C++11 or Libc++, should have std::shared_ptr
  #define ABR_HAS_STL_SHARED_PTR 1
#elif (__cplusplus >= 199711L) || (defined(__GNUC__) && ((__GNUC__ < 4) || ((__GNUC__ == 4) && (__GNUC_MINOR__ < 7))))
  // GCC has broken C++ version macro implementation before 4.7
  // https://gcc.gnu.org/bugzilla/show_bug.cgi?id=1773
  // C++98, might have tr1
  #if defined(__clang__)
    // if we get here then Clang is not using libc++, but probably using libstdc++
    // unlikely to support std::shared_ptr
    // clang did not implement TR1
  #elif defined(__GNUC__)
    // lots of possiblities here, GCC versions introduce a variety of problems
    #if (__GNUC__ < 4) || ((__GNUC__ ==4) && (__GNUC_MINOR__ < 5))
      // before version 4.5, we can only use std::tr1::shared_ptr if RTTI is available
      #define ABR_STL_TR1_REQUIRES_RTTI 1
      // detecting if RTTI is available or not seems like a good idea, but would change
      // our function signatures depending on the build options
      // generally we build the library without RTTI but can build tests with RTTI enabled 
    #endif
    // check for options -std=c++0x -std=gnu++0x
    #ifdef __GXX_EXPERIMENTAL_CXX0X__
      // we have std::shared_ptr support from version 4.3
      // prefer std::shared_ptr over std::tr1::shared_ptr
      #if (__GNUC__ > 4) || ((__GNUC__ == 4) && (__GNUC_MINOR__ >= 3))
        // GCC has a shared_ptr implementation
        #define ABR_HAS_STL_SHARED_PTR 1
      #else
        // check if we need to have RTTI support
        #ifndef ABR_STL_TR1_REQUIRES_RTTI
          // GCC has only std::tr1::shared_ptr
          #define ABR_HAS_STL_SHARED_PTR 1
          #define ABR_HAS_STL_TR1_SHARED_PTR 1
        #else
          // no RTTI, no shared_ptr
        #endif
      #endif
    #else
      // not in experimental mode, must be C++98 only
      // we should have tr1 support since version 3.2 ? (definitely in 4.0+)
      // check if we need to have RTTI support
      #ifndef ABR_STL_TR1_REQUIRES_RTTI
        // GCC has only std::tr1::shared_ptr
        #define ABR_HAS_STL_SHARED_PTR 1
        #define ABR_HAS_STL_TR1_SHARED_PTR 1
      #else
        // no RTTI, no shared_ptr
      #endif
    #endif
  #elif defined(_MSC_VER)
    #if (_MSC_VER > 1500)
      // MSVC has std::shared_ptr (since VS 2010)
      #define ABR_HAS_STL_SHARED_PTR 1
    #endif
    // VS2008 may have std::tr1::shared_ptr in <memory>
    // Just use Boost
  #else
    // unknown compiler
    // needs investigation
    //#error "Unknown compiler"
  #endif
#else // __cplusplus < 199711L
  // old C++ version
#endif // __cplusplus

#endif // PORTABLESHAREDPTRSUPPORT_H
