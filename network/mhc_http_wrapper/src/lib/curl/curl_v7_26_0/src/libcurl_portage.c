/*
 * Copyright (c) NDS Limited 2005
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#include "setup.h"
#include <http_dbg.h>
#undef NDS_HTTP_strdup

#if 0
char *getenv(const char *name)
{
    return((char*)0);
}
#endif

#ifdef HTTP_ENABLE_LIBCURL_LOGS
char *NDS_HTTP_strdup_DEBUG(const char *str,const char *file,int line)
{
   CURL_DBG_DECLARE(("NDS_HTTP_strdup_DEBUG"));

   CURL_DBG_PRINT_I(("(F: %s, L: %d) Strdup: %s",file,line,str));

  return NDS_HTTP_strdup(str);
}
#endif
