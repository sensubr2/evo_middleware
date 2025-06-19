/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  CAAccountInfoImpl.java
 *  Author              :  Latish Gianchandani
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   latishg  $$Date:   Oct 16 2006 15:41:44  $
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.CASubscriberAccount;
import com.nds.epg.videoguard.VideoGuardException;

public class CASubscriberAccountImpl implements CASubscriberAccount {
	private String limit;

	private String balance;

	private String bonus;

	private String purchased;

	private int accountId;

	public CASubscriberAccountImpl(final int accountId) throws VideoGuardException {
		this.accountId = accountId;
		if (JNI.ERROR == natGetCAAccountInfo(this)) {
			throw new VideoGuardException(
					VideoGuardException.CA_ACCOUNT_INFO_UNAVAILABLE);
		}

	}

	public String getMaxCreditLimit() {
		return limit;
	}

	public String getCurrentCreditLimit() {
		return balance;
	}

	public String getBonusCreditLimit() {
		return bonus;
	}

	public String getCurrentPurchasedAmount() {
		return purchased;
	}

	 private static native int natGetCAAccountInfo(
			CASubscriberAccountImpl accountInfo);

}