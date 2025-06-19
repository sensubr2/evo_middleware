//[FEATURE_IP_SUPPORT_START]//
/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  
 *  Task/Module Name    :  com.nds.core.impl.ip
 *  File Name           :  OQTPRequestImpl.java 
 *  Author              :  Senapathyt
 *  Originated          :
 *  Description         : Interface to OQTPRequest
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/
package com.nds.core.ip;


/**
 * The implemenation of <code>OQTPRequest</code> interface.
 */

class OQTPRequestImpl extends IPRequestImpl implements OQTPRequest {

	protected OQTPRequestImpl() {

		super();

		// System.out.println("Inside the OQTP constrictor");
		this.protocolType = IPManager.REQUEST_TYPE_OQTP;
		// System.out.println("Insied OQTPIMPL" + this.protocolType); // debug
	}

	protected OQTPRequestImpl(String reqString, long timeOut, int numOfRetry,
			String url) throws IllegalArgumentException {
		super(reqString, timeOut, numOfRetry, url);
		this.protocolType = IPManager.REQUEST_TYPE_OQTP;
	}
}
//[FEATURE_IP_SUPPORT_END]//
