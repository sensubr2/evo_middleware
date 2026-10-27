/* ***************************************************************************
 *  Copyright (c) 2026  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  package com.nds.core.epg.si;
 *  File Name           :  PromoTextInfoImpl.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si;

import com.nds.epg.appbase.JNI;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.PromoTextInfo;

/**
 * <p>
 * <code>PromoTextInfoImpl</code> is an implementation of
 * <code>PromoTextInfo</code>.
 * </p>
 */
public class PromoTextInfoImpl implements PromoTextInfo {

	/**
	 * Promo text string, already resolved to the box language (or the
	 * English fallback) natively.
	 */
	private String promoText;

	/**
	 * Language code of the returned promo text.
	 */
	private String langCode;

	/**
	 * Due date display status.
	 */
	private boolean isPaymentDueDateEnabled;

	/**
	 * Balance display status.
	 */
	private boolean isBalanceEnabled;

	/**
	 * Create the PromoTextInfo and populate it from the native layer with
	 * the currently applicable campaign promo text.
	 *
	 * @throws DataNotAvailableException
	 *             if no applicable promo text is available.
	 */
	public PromoTextInfoImpl() throws DataNotAvailableException {
		if (natGetPromoTextInfo(this) == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Promo text is not available");
		}
	}

	/**
	 * @see PromoTextInfo for more information.
	 */
	public String getPromoText() {
		return promoText;
	}

	/**
	 * @see PromoTextInfo for more information.
	 */
	public String getLangCode() {
		return langCode;
	}

	/**
	 * @see PromoTextInfo for more information.
	 */
	public boolean isPaymentDueDateEnabled() {
		return isPaymentDueDateEnabled;
	}

	/**
	 * @see PromoTextInfo for more information.
	 */
	public boolean isBalanceEnabled() {
		return isBalanceEnabled;
	}

	/**
	 * Queries the native layer for the currently applicable campaign promo
	 * text and populates the properties of this object.
	 *
	 * @param promoTextInfoImpl
	 *            instance whose fields are to be populated natively.
	 * @return JNI_OK when a matching promo text block is found, or JNI_ERROR
	 *         when no promo text is currently applicable.
	 */
	private static native int natGetPromoTextInfo(
			PromoTextInfoImpl promoTextInfoImpl);
}
