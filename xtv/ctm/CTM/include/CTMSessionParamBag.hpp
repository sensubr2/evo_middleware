/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Define the CTM Session parameter bag class.

\*****************************************************************************/

#ifndef _INCLUDE_CTMSESSIONPARAMBAG_H_
#define _INCLUDE_CTMSESSIONPARAMBAG_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "HandleBasedStoragePool.h"

#include "xtv.h"

namespace CTM_NS {

	typedef unsigned int OLD_CTM_TransferRequestHandle;

	/* A CTM Session parameter-bag class.
	The class provides getter and setter methods for mandatory and optional
	CTM session configuration parameters. */
	class CTMSessionParamBag
	{
	public:

		CTMSessionParamBag();

		/* Setter functions */
		bool setImpExpHandle(IMPEXP_HANDLE ieHandle);
		bool setUrl (char const *url);
		bool setTransferRequestHandle(OLD_CTM_TransferRequestHandle transferRequestHandle);

		/* Getter functions */
		IMPEXP_HANDLE getImpExpHandle(void);
		char const * getUrl(void);
		OLD_CTM_TransferRequestHandle getTransferRequestHandle(void);

		/* Check bag completeness, i.e. are all mandatory parameters set, and
		are any parameter constraints violated.
		The functions checks that the ImpExp handle and url were set. */
		bool isBagComplete(void);

	private:
		IMPEXP_HANDLE ieHandle_;
		char urlStr[IP_DEFS_MAX_HTTP_URL_LEN];
		OLD_CTM_TransferRequestHandle transferRequestHandle_;
	};


	CTMSessionParamBag::CTMSessionParamBag() : ieHandle_(IMPEXP_HANDLE_ILLEGAL), transferRequestHandle_ (0)
	{
		urlStr[0] = '\0';
	}

	bool CTMSessionParamBag::setImpExpHandle(IMPEXP_HANDLE ieHandle)
	{
		bool res = true;
		if (IMPEXP_HANDLE_ILLEGAL != ieHandle)
		{
			ieHandle_ = ieHandle;
			res = true;
		}
		return res;
	}
	bool CTMSessionParamBag::setUrl (char const *url)
	{
		/* Ugh... POSIX subset does not support strncpy :( */
//		strncpy(urlStr, url, MAX_URL_PATH_LENGTH);
		char * thisUrl = urlStr;
		while (*url)
		{
			*thisUrl++ = *url++;
		}
		*thisUrl = '\0';
		return true;
	}
	bool CTMSessionParamBag::setTransferRequestHandle(OLD_CTM_TransferRequestHandle transferRequestHandle)
	{
		transferRequestHandle_ = transferRequestHandle;
		return true;
	}

	bool CTMSessionParamBag::isBagComplete(void)
	{
		return ( (IMPEXP_HANDLE_ILLEGAL != ieHandle_) && 
			(urlStr[0] != '\0') );
	}

	IMPEXP_HANDLE CTMSessionParamBag::getImpExpHandle(void)
	{
		return ieHandle_;
	}

	char const * CTMSessionParamBag::getUrl(void)
	{
		return urlStr;
	}

	OLD_CTM_TransferRequestHandle CTMSessionParamBag::getTransferRequestHandle(void)
	{
		return transferRequestHandle_;
	}

}; /* namespace CTM_NS */

#endif /* _INCLUDE_CTMSESSIONPARAMBAG_H_ */


