/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef NO_RTTI_HELPERS_H
#define NO_RTTI_HELPERS_H

#include "gtest/gtest.h"

#include "AbrCommon.h"
#include <string>

#define MAKE_NAME(prefix, name) prefix ## name
#define STRINGIFY(name) #name
#define CONST_STRINGIFY(name) ( "const " #name )

#define DEFINE_TO_STANDARD_STRING(type) \
    template<> inline std::string toString<type>(const type &v) { return toStandardString(v); }
#define DEFINE_TO_STANDARD_STRING_CAST(type, cast) \
    template<> inline std::string toString<type>(const type &v) { return toStandardString(cast(v)); }
#define DEFINE_TO_STANDARD_STRING_PTR_DEREF(type, ptr_name) \
    typedef type* MAKE_NAME(str_, ptr_name);\
    template<> inline std::string toString< MAKE_NAME(str_, ptr_name) >(const MAKE_NAME(str_, ptr_name) &v) { return toStringDeref(v); }

#if GTEST_HAS_RTTI
// use rtti for type names
#include <typeinfo>

#define TYPENAME_IMPL(name)
#define DEFINE_TYPE_NAME(type)

namespace abr {
    namespace detail {
        template<typename T>
        struct CheckIfClassType
        {
        private:
            typedef char yes;
            typedef struct { char array[2]; } no;
            template<typename C> static yes test(char C::* p);
            template<typename C> static no test(...);
        public:
            static const bool VALUE = sizeof(test<T>(0)) == sizeof(yes);
        };

        template<typename T>
        struct StaticName {
            static std::string get() { return typeid(T).name(); }
        };

        template<typename T, bool isClass = false>
        struct DynamicName {
            static std::string get(T &v) { return typeid(v).name(); }
        };
        
        // dynamic code to access the runtime type of pointers to base classes, need to dereference

        template<typename T>
        struct DynamicName<T*, true> {
            static std::string get(T *v) {
                // Gcc decorates pointer types differently to VS, better to match raw typeid
#ifdef __GNUC__
                return "P" + std::string(typeid(*v).name());
#else
                return std::string(typeid(*v).name()) + " *";
#endif
            }
        };
    }

    template<typename T>
    std::string TypeName(void) {
        return detail::StaticName<T>::get();
    }

    template<typename T>
    std::string TypeName(const T &v) {
        return detail::DynamicName<const T, detail::CheckIfClassType<T>::VALUE >::get(v);
    }
    template<typename T>
    std::string TypeName(T *v) {
        return detail::DynamicName<T*, detail::CheckIfClassType<T>::VALUE >::get(v);
    }

}
#else // GTEST_HAS_RTTI == 0

// Common interface for all structures with type names
#define TYPENAME_IMPL(name) \
    static std::string typeName_s() { return STRINGIFY(name) ; }\
    virtual std::string typeName() const { return typeName_s(); }

// specific overrides of TypeName<T> for named type
#define DEFINE_TYPE_NAME(type) \
    template<> inline std::string TypeName<type>() { return STRINGIFY(type); }\
    template<> inline std::string TypeName<const type>() { return CONST_STRINGIFY(type); }\
    template<> inline std::string TypeName<type>(const type &) { return STRINGIFY(type); }

namespace abr {

    namespace detail {
        // detect static typeName_s() function on classes
        template<typename T>
        struct CheckForStaticTypenameFunc
        {
        private:
            typedef std::string (*typeNameStaticFunc)();
            typedef char yes;
            typedef struct { char array[2]; } no;
            template<typename U, U> struct type_check;
            template<typename C> static yes test(type_check<typeNameStaticFunc, &C::typeName_s>*);
            template<typename C> static no test(...);
        public:
            static const bool VALUE = sizeof(test<T>(0)) == sizeof(yes);
        };

        template<typename T, bool hasStaticTypenameFunc = false>
        struct StaticTypeName {
            static std::string get() {
                // The following line MUST not be removed to remind us
                // that if TypeName<T>() is not overridden using 
                // DEFINE_TYPE_NAME macro, this won't compile.
                char missingTemplateSpecialisation;
                return "";
            }
        };

        template<typename T>
        struct StaticTypeName<T, true> {
            static std::string get() {
                // get class name from static function
                return T::typeName_s();
            }
        };
    }

    // get static type of T (uses T::typeName_s() if available)
    template<typename T>
    std::string TypeName(void) {
        return detail::StaticTypeName<T, detail::CheckForStaticTypenameFunc<T>::VALUE >::get();
    }

    namespace detail {

        // overrides for pointer types
        template<typename T>
        struct StaticTypeName<T*, false> {
            static std::string get() {
                return TypeName<T>() + "*";
            }
        };
        template<typename T>
        struct StaticTypeName<T*, true> {
            static std::string get() {
                return TypeName<T>() + "*";
            }
        };

        template<typename T>
        struct CheckIfClassType
        {
        private:
            typedef char yes;
            typedef struct { char array[2]; } no;
            template<typename C> static yes test(char C::* p);
            template<typename C> static no test(...);
        public:
            static const bool VALUE = sizeof(test<T>(0)) == sizeof(yes);
        };

        template<typename T>
        struct CheckForTypenameFunc
        {
        private:
            typedef char yes;
            typedef struct { char array[2]; } no;
            template<typename U, U> struct type_check;
            template<typename C> static yes test(type_check<std::string (T::*)() const, &C::typeName>*);
            template<typename C> static no test(...);
        public:
            static const bool VALUE = sizeof(test<T>(0)) == sizeof(yes);
        };

        // overrides for class types
        template<typename T, bool hasTypenameFunc = false>
        struct DynamicClassTypeName {
            static std::string get(const T &) {
                return TypeName<T>();
            }
        };

        template<typename T>
        struct DynamicClassTypeName<T, true> {
            static std::string get(const T &v) {
                return v.typeName();
            }
        };

        // overrides for non-class types
        template<typename T, bool isClassType = false>
        struct DynamicTypeName {
            static std::string get(const T &) {
                return TypeName<T>();
            }
        };

        template<typename T>
        struct DynamicTypeName<T, true> {
            static std::string get(const T &v) {
                return DynamicClassTypeName<T, CheckForTypenameFunc<T>::VALUE >::get(v);
            }
        };

    }

    // get type of v (uses virtual T::typeName() if available)
    template<typename T>
    std::string TypeName(const T &v) {
        return detail::DynamicTypeName<T, detail::CheckIfClassType<T>::VALUE >::get(v);
    }

    namespace detail {
        // unwrap pointer types and check pointed to type
        template<typename T>
        struct DynamicTypeName<T*, true> {
            static std::string get(const T* v) {
                return TypeName<T>(*v) + "*";
            }
        };
        template<typename T>
        struct DynamicTypeName<T*, false> {
            static std::string get(const T* v) {
                return TypeName<T>(*v) + "*";
            }
        };
    }

    DEFINE_TYPE_NAME(short)
    DEFINE_TYPE_NAME(unsigned short)
    DEFINE_TYPE_NAME(int)
    DEFINE_TYPE_NAME(unsigned int)
    DEFINE_TYPE_NAME(long)
    DEFINE_TYPE_NAME(unsigned long)
    DEFINE_TYPE_NAME(unsigned long long)

    DEFINE_TYPE_NAME(bool)

    DEFINE_TYPE_NAME(char)
    DEFINE_TYPE_NAME(unsigned char)
    DEFINE_TYPE_NAME(signed char)

} // namespace abr

#endif //GTEST_HAS_RTTI

#include <iostream>
#include <sstream>

namespace abr {

    inline abr::porting::string toPortingString(const std::string& v) {
        return abr::porting::string(v.begin(), v.end());
    }

    // would be good to reuse paramToStr here instead of reimplementing it

    template<typename T>
    std::string toString(const T &v) {
        return TypeName(v);
    }

    template<typename T>
    std::string toStandardString(const T &v) {
        std::stringstream s;
        s << v;
        return s.str();
    }

    template<typename T>
    std::string toString(const T* v) {
        return toStandardString(reinterpret_cast<const void*>(v));
    }

    template<typename T>
    std::string toStringDeref(const T* v) {
        std::stringstream s;
        if(v != NULL) {
            s << "*(" << static_cast<const void*>(v) << ")=" << toString(*v);
        } else {
           s << "*(" << static_cast<const void*>(v) << ")=null";
        }
        return s.str();
    }

    template<>
    inline std::string toString<bool>(const bool &v) {
        return (v ? "true" : "false");
    }

    DEFINE_TO_STANDARD_STRING(short)
    DEFINE_TO_STANDARD_STRING(unsigned short)
    DEFINE_TO_STANDARD_STRING(int)
    DEFINE_TO_STANDARD_STRING(unsigned int)
    DEFINE_TO_STANDARD_STRING(long)
    DEFINE_TO_STANDARD_STRING(unsigned long)
    DEFINE_TO_STANDARD_STRING(unsigned long long)

    DEFINE_TO_STANDARD_STRING_CAST(char, static_cast<int>)
    DEFINE_TO_STANDARD_STRING_CAST(unsigned char, static_cast<int>)
    DEFINE_TO_STANDARD_STRING_CAST(signed char, static_cast<int>)

    DEFINE_TO_STANDARD_STRING_PTR_DEREF(short, shortPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(unsigned short, ushortintPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(int, intPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(unsigned int, uintPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(long, longPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(unsigned long, ulongPtr)
    DEFINE_TO_STANDARD_STRING_PTR_DEREF(unsigned long long, ulonglongPtr)

    typedef char* str_charPtr;
    template<>
    inline std::string toString<str_charPtr>(const str_charPtr &v) {
        std::stringstream s;
        if(v != NULL) {
            s << "*(" << static_cast<const void*>(v) << ")=\"" << v << "\"";
        } else {
            s << "*(" << static_cast<const void*>(v) << ")=null";
        }
        return s.str();
    }

} // namespace abr


#endif // NO_RTTI_HELPERS_H

