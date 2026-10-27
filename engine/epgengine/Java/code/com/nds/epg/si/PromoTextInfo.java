/*****************************************************************************
*  Copyright (c) 2026  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : VMEngine
*  Task/Module Name   : com.nds.epg.si
*  File Name          : PromoTextInfo.java
*  Author             :
*  Originated         :
*  Description        : PromoTextInfo interface
*
********************************************************************************/
package com.nds.epg.si;

/**
 * Defines the interface by which clients get the campaign PromoText
 * information (schema-2 PromoText block) applicable for the current profile,
 * box language and active time window.
 */
public interface PromoTextInfo {

	/**
	 * Method to get the promo text string, already resolved to the box
	 * language (or the English fallback) natively.
	 *
	 * @return the promo text string.
	 */
	public String getPromoText();

	/**
	 * Method to get the language code of the returned promo text.
	 *
	 * @return the language code i.e. {@link com.nds.epg.appbase.ISO639Lang}
	 */
	public String getLangCode();

	/**
	 * Method to indicate whether the due-date information should be
	 * displayed along with the promotional message.
	 *
	 * @return true if due-date info is to be displayed, false otherwise.
	 */
	public boolean isPaymentDueDateEnabled();

	/**
	 * Method to indicate whether the account balance information should be
	 * displayed along with the promotional message.
	 *
	 * @return true if balance info is to be displayed, false otherwise.
	 */
	public boolean isBalanceEnabled();
}