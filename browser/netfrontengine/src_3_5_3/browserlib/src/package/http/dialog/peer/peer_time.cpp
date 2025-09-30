/*
	peer_time.cpp
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  peer_time.cpp
///
/// @brief  Implementation of time peer functions
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include <windows.h>

#include <slim/libcore.h>

slim_int
slimGetCurrentDatePeer(slim_int *out_year, slim_int *out_mon, slim_int *out_mday, 
					   slim_int *out_hour, slim_int *out_min, slim_int *out_sec, slim_int *out_msec)
{
	// Result should be based on region time, and out_year should be Anno Domini.
	// If the target doesn't have Real-Time-Clock, return SLIM_E_GENERIC.

	// Get current time
	SYSTEMTIME time;
	::GetLocalTime(&time);

	*out_year = (slim_int)time.wYear;
	*out_mon = (slim_int)time.wMonth - 1;
	*out_mday = (slim_int)time.wDay;
	*out_hour = (slim_int)time.wHour;
	*out_min = (slim_int)time.wMinute;
	*out_sec = (slim_int)time.wSecond;
	*out_msec = (slim_int)time.wMilliseconds;

	return SLIM_E_OK;
}

slim_int
slimGetTZOffsetPeer(void)
{
	TIME_ZONE_INFORMATION ti;
	DWORD dwResult = ::GetTimeZoneInformation(&ti);

	switch (dwResult)
	{
	case TIME_ZONE_ID_UNKNOWN:
	case TIME_ZONE_ID_STANDARD:
	case TIME_ZONE_ID_DAYLIGHT:
		return (slim_int)ti.Bias;
	case TIME_ZONE_ID_INVALID:
	default:
		return 0;
	}
}
