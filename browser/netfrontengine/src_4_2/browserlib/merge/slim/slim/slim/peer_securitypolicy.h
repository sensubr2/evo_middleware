/*
	peer_securitypolicy.h
	Copyright(c) 2016 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef PEER_SECURITY_POLICY_H
#define PEER_SECURITY_POLICY_H

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif

SLIM_BEGIN_C_LINKAGE

/*
	Check how to handle cross-origin requests.
	The result may be true (allowing) or false (blocking).

	\param in_source_url source URL as C-String
	\param in_target_url target URL as C-String

	\return slim_true if cross-origin request is allowed. slim_false otherwise.
 */

slim_bool slimCheckCrossOriginRequestPeer(slim_char *in_source_url, slim_char *in_target_url);

SLIM_END_C_LINKAGE

#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */ 

#endif /* PEER_SECURITY_POLICY_H */
