#pragma once
#include <string>
#include <boost/lexical_cast.hpp>

struct py_arg
{
    py_arg(const std::wstring &arg)
        :arg_(arg)
    {}
    template<typename T> operator T() const
    {
        return L"NA"==arg_? T() : boost::lexical_cast<T>(arg_);
    }

    const std::wstring &arg_;
};
