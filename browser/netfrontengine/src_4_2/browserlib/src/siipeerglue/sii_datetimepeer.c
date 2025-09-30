/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */


#include <slim/slim.h>


sii_int
sii_peer_datetime_get_current_datetime(sii_int *out_year, sii_int *out_mon, sii_int * out_mday,
    sii_int *out_hour, sii_int *out_min, sii_int *out_sec, sii_int *out_msec)
{
    /* Result should be based on region, and out_year should be Anno Domini. */
    return slimGetCurrentDatePeer(out_year, out_mon, out_mday, out_hour, out_min, out_sec, out_msec);
}

sii_int
sii_peer_datetime_get_tzoffset(void)
{
	return slimGetTZOffsetPeer();
}
