/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Define the CTM Session parameter bag class.

\*****************************************************************************/

#ifndef _INCLUDE_CTMTRANSFERPARAMBAG_H_
#define _INCLUDE_CTMTRANSFERPARAMBAG_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "HandleBasedStoragePool.h"

namespace CTM_NS {

	/* A CTM Session parameter-bag class. 
	The class provides getter and setter methods for mandatory and optional
	CTM session configuration parameters. */
	class CTMTransferParamBag
	{
	public:
		CTMTransferParamBag();

		/* Setter functions */
		bool setType(CTM_CONTENT_TYPE type);

		/* Getter functions */
		CTM_CONTENT_TYPE getType(void);

		/* Check bag completeness, i.e. are all mandatory parameters set, and 
		are any parameter constraints violated.
		The functions checks that the transfer type was set. */
		bool isBagComplete(void);

	private:
		CTM_CONTENT_TYPE type_;
	};


	CTMTransferParamBag::CTMTransferParamBag() : type_(E_CTM_CONTENT_TYPE_UNDEF)
	{

	}

	bool CTMTransferParamBag::setType(CTM_CONTENT_TYPE type)
	{
		bool res = true;
		if (E_CTM_CONTENT_TYPE_UNDEF != type)
		{
			type_ = type;
			res = true;
		}
		return res;
	}

	bool CTMTransferParamBag::isBagComplete(void)
	{
		return (E_CTM_CONTENT_TYPE_UNDEF != type_);
	}

	CTM_CONTENT_TYPE CTMTransferParamBag::getType(void)
	{
		return type_;
	}

}; /* namespace CTM_NS */

#endif /* _INCLUDE_CTMTRANSFERPARAMBAG_H_ */


