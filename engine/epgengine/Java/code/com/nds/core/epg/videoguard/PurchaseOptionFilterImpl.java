/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine 
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  PurchaseOptionFilterImpl.java
 *  Author              :  Latish Gianchandani
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:11:54  $
 *
 ******************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.PurchaseOptionFilter;

/**
 * This filter is used request a PurchaseOptionList of the specified type. The
 * PurchaseOptionList can list options for event viewing, event recording or
 * both. Use setPurchaseOptionType for this. Further the user can specify
 * whether it wants to get the best purchase option to given. If desired the
 * user can use its own logic to determine the best purchase option. Use
 * setBestOptionOnly for this. should be set to false.
 */

public class PurchaseOptionFilterImpl extends PurchaseOptionFilter {
	/**
	 * optionType is used to define the Purchase Option type i.e., whether
	 * purchase option for viewing or recording is desired. The
	 * VIEWING_OPTION_MASK, RECORDING_OPTION_MASK or a combination thereof
	 * should be used. The default value is VIEWING_OPTION_MASK.
	 */
	private int optionType = VIEWING_OPTION_MASK;

	/**
	 * This can be used to mention if the user wants to get the best purchase
	 * option or not. If it is set to false then the user should itself
	 * determine which is the best purchase option.
	 */
	private int bestOption = 0;

	public void setPurchaseOptionType(final int purchaseOptionMask)
			throws InvalidParameterException {
		if ((purchaseOptionMask == VIEWING_OPTION_MASK)
				|| (purchaseOptionMask == RECORDING_OPTION_MASK)
				|| (purchaseOptionMask == (VIEWING_OPTION_MASK | RECORDING_OPTION_MASK))
				|| (purchaseOptionMask == ALL_OPTION_MASK)) {
			optionType = purchaseOptionMask;
		} else {
			throw new InvalidParameterException(0);
		}
	}

	public int getPurchaseOptionType() {
		return optionType;
	}

	public void setBestOptionOnly(final boolean bestOption) {
		if (bestOption) {
			this.bestOption = JNI.TRUE;
		} else {
			this.bestOption = JNI.FALSE;
		}
	}

	public boolean getBestOptionOnly() {
		boolean bestOptionOnly = false;

		if (this.bestOption == JNI.TRUE) {
			bestOptionOnly = true;
		}
		return bestOptionOnly;
	}
}

