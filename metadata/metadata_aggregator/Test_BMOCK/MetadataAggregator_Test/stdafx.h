#pragma once

#include "targetver.h"

#include <stdio.h>
#include <tchar.h>



#pragma once
#define WIN32_LEAN_AND_MEAN //Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE
#pragma warning (push)
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (pop)

#undef IN
#undef OUT
#define BMOCK_USE_MOCKS
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>