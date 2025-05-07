#pragma once

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#include <boost/python.hpp>
#include <boost/lexical_cast.hpp>
#include <string>

//TODO: find a better way to link bmock
#pragma comment(lib, "libbmock-vc100.lib")
