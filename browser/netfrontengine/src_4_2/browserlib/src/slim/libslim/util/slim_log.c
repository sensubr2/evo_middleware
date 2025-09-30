/*
	slim_log.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#if defined (SLIM_CONFIG_DEBUG_LOG) || defined (SLIM_CONFIG_LOOM_DEBUG)

slim_char*
slimGetPollName(slim_int in_poll)
{
	switch (in_poll) {
	case SLIM_POLL_CONTINUE: return SLIM_T("CONTINUE");
	case SLIM_POLL_DONE: return SLIM_T("DONE");
	case SLIM_POLL_BREAK: return SLIM_T("BREAK");
	case SLIM_POLL_ERROR: return SLIM_T("ERROR");
	case SLIM_POLL_SLEEP: return SLIM_T("SLEEP");
	default:
		break;
	}
	return SLIM_T("Unknown"); /* ugh!; */
}

slim_char*
slimGetErrorName(slim_int in_err)
{
	switch (in_err) {
	case SLIM_E_OK:	return SLIM_T("OK");
	case SLIM_E_GENERIC: return SLIM_T("GENERIC");
	case SLIM_E_WOULDBLOCK: return SLIM_T("WOULDBLOCK");
	case SLIM_E_IOSLEEP: return SLIM_T("IOSLEEP");
	case SLIM_E_TIMEDOUT: return SLIM_T("TIMEDOUT");
	case SLIM_E_NOTFOUND: return SLIM_T("NOTFOUND");
	case SLIM_E_NOMEM: return SLIM_T("NOMEM");
	case SLIM_E_STRPIPE: return SLIM_T("STRIPE");
	case SLIM_E_INVAL: return SLIM_T("INVAL");
	case SLIM_E_EOF: return SLIM_T("EOF");
	case SLIM_E_NOTSUPPORTED: return SLIM_T("NOTSUPPORTED");
	default:
		break;
	}
	return SLIM_T("Unknown");
}

#endif
