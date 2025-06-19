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
 *  Task/Module Name    :  com.nds.core.epg.videoguard                         *
 *  File Name           :  PurchaseAuxiliaryDataImpl.java                      *
 *  Author              :  Gokulakrishnanr                                     *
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
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.PurchaseActionType;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;

public class PurchaseAuxiliaryDataImpl implements PurchaseAuxiliaryData {

	private String productName;

	private String productPrice;

	private long offerId;

	private int entityType;

	private int purchaseType;

	private int actionType;

	private int paymentType;

	public PurchaseAuxiliaryDataImpl() {
		this.offerId = -1;
		this.entityType = 0;
		this.purchaseType = 0;
		this.actionType = 0;
		this.productName = null;
		this.productPrice = null;
		this.paymentType = PurchaseAuxiliaryData.PURCHASE_PAYMENT_TYPE_INVALID;
	}

	protected PurchaseAuxiliaryDataImpl(final int actionType) {
		this.offerId = -1;
		this.entityType = 0;
		this.purchaseType = 0;
		this.actionType = actionType;
		this.productName = null;
		this.productPrice = null;
		this.paymentType = PurchaseAuxiliaryData.PURCHASE_PAYMENT_TYPE_INVALID;
	}

	public void setOfferID(final long offerId) {
		if (offerId < 0) {
			throw new IllegalArgumentException();
		}
		this.offerId = offerId;
	}

	public long getOfferID() {
		return offerId;
	}

	public void setPurchaseEntityType(final int entityType) {
		if ((entityType >= PurchaseAuxiliaryData.PURCHASE_ENTITY_TYPE_PPV)
				&& (entityType <= PurchaseAuxiliaryData.PURCHASE_ENTITY_TYPE_IAPP)) {
			this.entityType = entityType;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public int getPurchaseEntityType() {
		return entityType;
	}

	public void setPurchaseType(final int purchaseType) {
		if ((purchaseType >= PurchaseAuxiliaryData.PURCHASE_TYPE_DOMAIN)
				&& (purchaseType <= PurchaseAuxiliaryData.PURCHASE_TYPE_DEVICE)) {
			this.purchaseType = purchaseType;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public int getPurchaseType() {
		return purchaseType;
	}

	public void setPurchaseActionType(final int actionType) {
		if ((actionType >= PurchaseActionType.VIEW_ONLY)
		/* DRM-HEP */
		&& (actionType <= PurchaseActionType.HEP)) {
			this.actionType = actionType;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public int getPurchaseActionType() {
		return actionType;
	}
	
	public void setProductName(String productName){
		if(productName == null || productName.trim().equals("")){
			throw new IllegalArgumentException();
		}else {
			this.productName = productName;
		}
	}

	public String getProductName(){
		return productName;
	}

	public void setProductPrice(String productPrice){
		if(productPrice == null || productPrice.trim().equals("")){
			throw new IllegalArgumentException();
		}else {
			this.productPrice = productPrice;
		}
	}

	public String getProductPrice(){
		return productPrice;
	}

	public void setPurchasePaymentType(int paymentType) {
		if ((paymentType >= PurchaseAuxiliaryData.PURCHASE_PAYMENT_TYPE_CREDIT)
				&& (paymentType <= PurchaseAuxiliaryData.PURCHASE_PAYMENT_TYPE_MICRO_PAYMENT)) {
			this.paymentType = paymentType;
		} else {
			throw new IllegalArgumentException();
		}
	}

}
