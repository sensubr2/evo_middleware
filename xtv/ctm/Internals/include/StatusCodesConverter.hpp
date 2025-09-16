#ifndef _INCLUDE_STATUSCODESCONVERTER_HPP_
#define _INCLUDE_STATUSCODESCONVERTER_HPP_

extern "C" {
#include "ms.h"
#include "ms_pdl.h"
}
#include "ft_status.h"
#include "x37_common.h"

#define FT_STATUS_TO_XSTATUS(st) \
	switch (st) { \
		case FT_OK: \
			xst = XSTATUS_OK; \
			break; \
		case FT_ERROR: \
			xst = XSTATUS_ERROR; \
			break; \
		case FT_INTERNAL: \
			xst = XSTATUS_ERROR; \
			break; \
		case FT_NOT_IMPLEMENTED: \
			xst = XSTATUS_NOT_SUPPORTED; \
			break; \
		case FT_HANDLE_NOT_FOUND: \
			xst = XSTATUS_INVALID_HANDLE; \
			break; \
		case FT_OBJ_POOL_IS_FULL: \
			xst = XSTATUS_OVER_SIZE; \
			break; \
		case FT_OBJ_NOT_FOUND: \
			xst = XSTATUS_PARAM_ERROR; \
			break; \
		case FT_OBJ_ALREADY_OPEN: \
			xst = XSTATUS_IN_USE; \
			break; \
		case FT_TRANSFER_ERROR: \
			xst = XSTATUS_IP_ERR_INTERNAL; \
			break; \
		case FT_EVENT_REG_ERROR: \
			xst = XSTATUS_ERROR; \
			break; \
		default: \
			xst = XSTATUS_OK; \
			break; \
	}


#define MS_STATUS_TO_XSTATUS(st) \
	switch (st) { \
		case MS_STATUS_OK: \
			xst = XSTATUS_OK; \
			break; \
		case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE: \
			xst = XSTATUS_IP_IMPORT_BAD_FILE; \
			break; \
		case MS_STATUS_NETWORK_IP_USER_ABORT: \
			xst = XSTATUS_IP_USER_ABORT; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN: \
			xst = XSTATUS_IP_ERR_ACCESS_FORBIDDEN; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST: \
			xst = XSTATUS_IP_ERR_BAD_REQUEST; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED: \
			xst = XSTATUS_IP_ERR_NAME_LOOKUP_FAILED; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_NO_DATA: \
			xst = XSTATUS_IP_ERR_NO_DATA; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR: \
			xst = XSTATUS_IP_ERR_PROTO_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR: \
			xst = XSTATUS_IP_ERR_CONNECTION_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR: \
			xst = XSTATUS_IP_ERR_TCP_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE: \
			xst = XSTATUS_IP_ERR_CONTENT_GONE; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND: \
			xst = XSTATUS_IP_ERR_CONTENT_NOT_FOUND; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_INVALID_URL: \
			xst = XSTATUS_IP_ERR_INVALID_URL; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED: \
			xst = XSTATUS_IP_ERR_OBJECT_REDIRECTED; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_INTERNAL: \
			xst = XSTATUS_IP_ERR_INTERNAL; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR: \
			xst = XSTATUS_IP_ERR_SERVER_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED: \
		case MS_STATUS_NETWORK_ERROR: \
			xst = XSTATUS_IP_ERR_UNSPECIFIED; \
			break; \
		case MS_STATUS_ERROR: \
			xst = XSTATUS_IP_FATAL_DOWNLOAD_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN: \
			xst = XSTATUS_IP_ERR_IP_NETWORK_DOWN; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED: \
			xst = XSTATUS_IP_ERR_CONNECTION_REFUSED; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD: \
			xst = XSTATUS_IP_ERR_CA_BAD_CARD; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR: \
			xst = XSTATUS_IP_ERR_CA_CONTENT_ERROR; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND: \
			xst = XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND; \
			break; \
		case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL: \
			xst = XSTATUS_IP_ERR_CA_INTERNAL; \
			break; \
		case MS_STATUS_NO_SPACE_ON_DISK: \
			xst = XSTATUS_DISK_FULL; \
			break; \
		case MS_STATUS_FILE_ERROR: \
		case MS_STATUS_FILE_WRITE_ERROR: \
			xst = XSTATUS_IP_ERR_FILE_ERROR; \
			break; \
		default: \
			xst = XSTATUS_IP_ERR_INTERNAL; \
			break; \
	}



#endif /* _INCLUDE_STATUSCODESCONVERTER_HPP_ */
