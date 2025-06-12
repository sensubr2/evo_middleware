/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ISSMARTPTR_H
#define ISSMARTPTR_H

#include "CompilerAssertion.h"
#include "MakeType.h"
#include "PortableObjects.h"

namespace detail {

    /**
     * Compile time type selection.
     */
    template<typename T>
    char deduceIsSharedPtr(int, const abr::porting::shared_ptr<T>&);

    /**
     * Catch non-matching fallout without errors.
     */
    int deduceIsSharedPtr(int, ...);


    /**
     * Compile time type selection.
     */
    template<typename T>
    char deduceIsAutoPtr(int, const abr::porting::auto_ptr<T>&);

    /**
     * Catch non-matching fallout without errors.
     */
    int deduceIsAutoPtr(int, ...);
    
    /**
     * Default extraction for non smart_ptr types, just passthrough values
     */
    template<typename T, bool>
    struct GetSmartPtrValue
    {
        typedef T Type;
        static const Type& extract(const T& val) { return val; }
        static const Type* extract_ptr(const T& val) { return &val; }
        static const Type* extract_ptr(const T* val) { return val; }
    };
    /**
     * Extract pointed to type from a shared_ptr or auto_ptr
     */
    template<typename T>
    struct GetSmartPtrValue<T, true>
    {
        typedef typename T::element_type Type;
        static const Type& extract(const T& val) { return *val; }
        static const Type* extract_ptr(const T& val) { return val.get(); }
        static const Type* extract_ptr(const T* val) { return (val != NULL) ? val->get() : static_cast<Type*>(NULL); }
    };
} // namespace detail

/**
 * Determines if a given type is an abr::porting::shared_ptr type.
 * @param T The type to test if it is a shared_ptr type.
 */
template<typename T>
struct IsSharedPtr : CompilerAssertion<(sizeof(char) != sizeof(int))> {
    /// If a type is a shared_ptr, then set VALUE to true.
    static const bool VALUE = (sizeof(::detail::deduceIsSharedPtr(0, ::detail::makeType<T>())) == sizeof(char));
};
/**
 * Determines if a given type is an abr::porting::auto_ptr type.
 * @param T The type to test if it is an auto_ptr type.
 */
template<typename T>
struct IsAutoPtr : CompilerAssertion<(sizeof(char) != sizeof(int))> {
    /// If a type is an auto_ptr, then set VALUE to true.
    static const bool VALUE = (sizeof(::detail::deduceIsAutoPtr(0, ::detail::makeType<T>())) == sizeof(char));
};

/**
 * Allows unwrapping of shared_ptr or auto_ptr types to access element type and value
 * @param T The type to unwrap
 */
template<typename T>
struct GetSmartPtr {
    typedef ::detail::GetSmartPtrValue<T, (IsSharedPtr<T>::VALUE | IsAutoPtr<T>::VALUE)> Helper;
    /// Type is the element type X inside the shared_ptr if T = shared_ptr<X> or is just T
    typedef typename Helper::Type Type;
    
    static const Type& extract(const T& val) { return Helper::extract(val); }

    /**
     * @param val Possibly shared_ptr type
     * @returns contents of shared_ptr or address of input
     * if T = shared_ptr<X> returns X* shared_ptr<X>::get()
     * otherwise returns &val
     */
    static const Type* extract_ptr(const T& val) { return Helper::extract_ptr(val); }

    static const Type* extract_ptr(const T* val) { return Helper::extract_ptr(val); }
};

#endif // ISSMARTPTR_H
