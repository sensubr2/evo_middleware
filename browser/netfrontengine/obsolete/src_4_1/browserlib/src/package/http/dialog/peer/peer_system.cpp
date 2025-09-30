/*
	peer_system.cpp
	Copyright(c) 2005-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  peer_system.cpp
///
/// @brief  Implementation of system peer functions
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include <windows.h>

#include <slim/libcore.h>

static slim_int gsSuspendTickCount = 0;

void slimSystemInitializePeer()
{
}

void slimSystemFinalizePeer()
{
}

slim_int slimGetTickCountPeer()
{
	return (slim_int)(::GetTickCount() - gsSuspendTickCount);
}

#ifdef SLIM_CONFIG_USE_SMIL

static slim_int gsSuspendTime = 0;
static slim_bool gsIsSuspend = slim_false;

void slimSuspendTickCountPeer()
{
	gsSuspendTick = slimGetTickCountPeer();
	gsIsSuspend = slim_true;
}

void slimResumeTickCountPeer()
{
	if (!gsIsSuspend)
	{
		return;
	}

	slim_int tick = slimGetTickCountPeer();
	gsSuspendTickCount += (tick - gsSuspendTick);
	gsIsSuspend = slim_false;
}

#endif // SLIM_CONFIG_USE_SMIL
