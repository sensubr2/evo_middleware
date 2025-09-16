/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:
	@file                    FLM.h
	@author                  Ashish S
	@date                    20 May 2008
	@brief                   Defines for IP.

	@brief               All IP related defines are added here.
****************************************************************************************/

#ifndef __IP_DEFS_H__
#define __IP_DEFS_H__


#ifdef __cplusplus
extern "C" {
#endif

/* Max supported size of http URL */
#ifdef XTVSER_SUPPORT_LONG_URL
#define IP_DEFS_MAX_HTTP_URL_LEN (4096)
#else
#define IP_DEFS_MAX_HTTP_URL_LEN (1024)
#endif

/* Note: All IP errors which will be used by XTV needs to be defined here in later stage. */
/* Currently, they are defined in x37_common.h */

#ifdef __cplusplus
}
#endif

#endif /* __IP_DEFS_H__ */

