/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  VMEngine                                            *
 *  Task/Module Name    :  com.nds.epg.videoguard                              *
 *  File Name           :  PurchaseAuxiliaryData.java                          *
 *  Author              :  Gokulakrishnanr		                               *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :                                                      *
 *                      :                                                      *
 *                                                                             *
 *******************************************************************************
 *                                                                             *
 *  Last Modification  (Ref. PVCS for Modification History)                    *
 *  -------------------------------------------------------                    *
 *                                                                             *
 *******************************************************************************/

package com.nds.epg.videoguard;

/**
 * The Interface
 * <code> PurchaseAuxiliaryData <\code> used by Application for Head End Purchase.
 * Application has to set offerID, Purchase entity type, Purchase type and Purchase action type.
 */
public interface PurchaseAuxiliaryData {

	/**
	 * The Constant PURCHASE_TYPE_DOMAIN. The Domain purchase allows user to
	 * purchase from one device, and view the same on other devices which are
	 * belongs to same domain.
	 */
	public static final int PURCHASE_TYPE_DOMAIN = 0x00;

	/**
	 * The Constant PURCHASE_TYPE_DEVICE. The Asset purchase restricts the
	 * purchase and viewing, from purchased device only.
	 */
	public static final int PURCHASE_TYPE_DEVICE = 0x01;

	/**
	 * The Constant PURCHASE_ENTITY_TYPE_PPV. This constant need to be used when
	 * user go for PPV purchase.
	 */
	public static final int PURCHASE_ENTITY_TYPE_PPV = 0x00;

	/**
	 * The Constant PURCHASE_ENTITY_TYPE_PVOD. This constant need to be used
	 * when user go for XPUSH content purchase.
	 */
	public static final int PURCHASE_ENTITY_TYPE_PVOD = 0x01;

	/**
	 * The Constant PURCHASE_ENTITY_TYPE_PDL. This constant need to be used when
	 * user go for PDL purchase.
	 */
	public static final int PURCHASE_ENTITY_TYPE_PDL = 0x02;

	/**
	 * The Constant PURCHASE_ENTITY_TYPE_PACKAGE. This constant need to be used
	 * when user go for combination of more then one entity types.
	 */
	public static final int PURCHASE_ENTITY_TYPE_PACKAGE = 0x03;

	/**
	 * The Constant PURCHASE_ENTITY_TYPE_IAPP. This constant need to be used
	 * when user go for interactive application purchase. This is not supported
	 * now.
	 */
	public static final int PURCHASE_ENTITY_TYPE_IAPP = 0x04;

	/**
	 * Purchase Payment Type Invalid.
	*/
	public static final int PURCHASE_PAYMENT_TYPE_INVALID = 0xFF;

	/**
	 * Purchase Payment type by Credit.
	 */
	public static final int PURCHASE_PAYMENT_TYPE_CREDIT = 0;

	/**
	 * Purchase Payment type by Confirmation.
	 */
	public static final int PURCHASE_PAYMENT_TYPE_CONFIRMATION = 1;

	/**
	 * Purchase Payment type by Debit.
	 */
	public static final int PURCHASE_PAYMENT_TYPE_DEBIT = 2;

	/**
	 * Purchase Payment type by Micro Payment.
	 */
	public static final int PURCHASE_PAYMENT_TYPE_MICRO_PAYMENT = 3;

	/**
	 * Sets the offer id.
	 *
	 * @param offerId
	 *            offer id
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if offerId is less than 0
	 */
	public void setOfferID(long offerId);

	/**
	 * Gets the offer id.
	 *
	 * @return the offer id
	 */
	public long getOfferID();

	/**
	 * Sets the purchase entity type.
	 *
	 * @param entityType
	 *            the entity type. Purchase entity type should be one of
	 *            {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PPV} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PVOD} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PDL} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PACKAGE} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_IAPP}
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if entityType is invalid
	 */
	public void setPurchaseEntityType(int entityType);

	/**
	 * Gets the purchase entity type.
	 *
	 * @return the purchase entity. Purchase entity will be one of
	 *         {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PPV} or
	 *         {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PVOD} or
	 *         {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PDL} or
	 *         {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_PACKAGE} or
	 *         {@link PurchaseAuxiliaryData#PURCHASE_ENTITY_TYPE_IAPP}
	 */
	public int getPurchaseEntityType();

	/**
	 * Sets the purchase type.
	 *
	 * @param purchaseType
	 *            the new purchase type. purchaseType value should be one of.
	 *            {@link PurchaseAuxiliaryData#PURCHASE_TYPE_DEVICE} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_TYPE_DOMAIN}
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if purchaseType is invalid
	 */
	public void setPurchaseType(int purchaseType);

	/**
	 * Gets the purchase type.
	 *
	 * @return the purchase type. values will be one of.
	 *         {@link PurchaseAuxiliaryData#PURCHASE_TYPE_DEVICE} or
	 *         {@link PurchaseAuxiliaryData#PURCHASE_TYPE_DOMAIN}
	 */
	public int getPurchaseType();

	/**
	 * Sets the action type.
	 *
	 * @param actionType
	 *            the action type. actionType value should be one of
	 *            {@link PurchaseActionType#HEAD_END_PURCHASE} or
	 *            {@link PurchaseActionType#VIEW_ONLY} or
	 *            {@link PurchaseActionType#VIEW_AND_TAPE} or
	 *            {@link PurchaseActionType#SILENT_PURCHASE_WHEN_PLAYABLE} or
	 *            {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EMM_RETRY} or
	 *            {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EPG_REQUEST}
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if actionType is invalid
	 */
	public void setPurchaseActionType(int actionType);

	/**
	 * Gets the action type.
	 *
	 * @return the action type. actionType value will be one of
	 *         {@link PurchaseActionType#HEAD_END_PURCHASE} or
	 *         {@link PurchaseActionType#VIEW_ONLY} or
	 *         {@link PurchaseActionType#VIEW_AND_TAPE} or
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_PLAYABLE} or
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EMM_RETRY} or
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EPG_REQUEST}
	 */
	public int getPurchaseActionType();

	/**
	 * Sets the product name in purchase metadata.
	 *
	 * @param productName - OfferTitle or Content title
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if metadata is null
	 */
	public void setProductName(String productName);

	/**
	 * Gets the product name from purchase metadata.
	 *
	 * @return productName - OfferTitle or Content title
	 */
	public String getProductName();

	/**
	 * Sets the product price in purchase metadata.
	 *
	 * @param productPrice
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if metadata is null
	 */
	public void setProductPrice(String productPrice);

	/**
	 * Gets the product price from purchase metadata.
	 *
	 * @return productPrice
	 */
	public String getProductPrice();

	/**
	 * Sets the payment type.
	 *
	 * @param paymentType
	 *            paymentType value should be one of
	 *            {@link PurchaseAuxiliaryData#PURCHASE_PAYMENT_TYPE_CREDIT} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_PAYMENT_TYPE_CONFIRMATION} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_PAYMENT_TYPE_DEBIT} or
	 *            {@link PurchaseAuxiliaryData#PURCHASE_PAYMENT_TYPE_MICRO_PAYMENT}
	 *
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if paymentType is invalid
	 */
	public void setPurchasePaymentType(int paymentType);

}
