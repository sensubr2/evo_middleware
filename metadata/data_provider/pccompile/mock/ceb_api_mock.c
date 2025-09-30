#include <stdio.h>
#include <stdbool.h>

#include "ceb_api.h"

CEB_API_STATUS CEB_API_GenerateRemoteUri (_in_ uint8_t *p_uri, _in_ CEB_REMOTE_URI_TYPE remote_uri_type,
                                         _out_ uint8_t *p_remote_uri,
	   	     							 _in_out_ uint8_t *p_remote_uri_len)
{
	CEB_API_STATUS status = CEB_API_STATUS_OK;
	if((remote_uri_type == CEB_REMOTE_URI_TYPE_BOOKMARK) && (p_uri != NULL) && (p_remote_uri != NULL) && (p_remote_uri_len > 0) )
	{
		sprintf(p_remote_uri,"RCE/bookmarks/%s",p_uri);
	}

	return status;
	
}

