#ifndef ABR_PCH_H
#define ABR_PCH_H

#include "AbrCommon.h"
#include "SystemCounter.h"

#ifdef WIN32
#include <Windows.h>
#include <mmsystem.h>
#else
#include <sys/stat.h>
#include <strings.h>
#include <iostream> // For making pretty colours.
#include <cstdlib>

#define _strnicmp strncasecmp
#endif

#include <cerrno>
#include <memory>
#include <string>
#include <fstream>
#endif
