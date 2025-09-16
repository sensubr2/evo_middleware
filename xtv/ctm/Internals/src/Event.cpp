#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include <string.h>
#include "ndsos.hpp"
#include "config.h"

#include "Queue.hpp"
#include "MsgProcessor.hpp"
#include "Task.hpp"
#include "Event.hpp"

#include <string.h>

using namespace NDS_NS;

/*===========================================================================*/
Event::~Event() {
}

