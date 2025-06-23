//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  DRMDetailsImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.DRMDetails;

public class DRMDetailsImpl implements DRMDetails {

    /* Price value got from Headend is multiples of 10000, So the price is  
    twice divided by 100 and to accomplish the currency format for two 
    decimal places, the Price conversion factor value is changed to 100 
    instead of 10000 */
	private static final int PRICE_CONVERSION_FACTOR = 100;
	
	private String currencySymbol;
	private long selfHandle;
	private long price;
	private long rentalDuration;
	private boolean isIPPV;
	private boolean isOPPV;
	private boolean isSubscription;
	private boolean isFree;
	private boolean isISU;

	/*
	 * Default constructor
	 */
	protected DRMDetailsImpl() {
		currencySymbol = null;
		selfHandle = 0;
		price = 0;
		rentalDuration = 0;
		isIPPV = false;
		isOPPV = false;
		isSubscription = false;
		isFree = false;
		isISU = false;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#isIPPV()
	 */
	public boolean isIPPV() {
		return this.isIPPV;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#isOPPV()
	 */
	public boolean isOPPV() {
		return this.isOPPV;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#isSubscription()
	 */
	public boolean isSubscription() {
		return this.isSubscription;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#isFree()
	 */
	public boolean isFree() {
		return this.isFree;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#getPrice()
	 */
	public String getPrice() {
		/*Price value got from Headend is multiples of 10000 and 
		the currency format for any assets has to be displayed with only 
		two decimal place, so the price value is divided by 100*/
		this.price = this.price / 100;
		final long wholeVal = this.price / PRICE_CONVERSION_FACTOR;
		final long decVal = this.price % PRICE_CONVERSION_FACTOR;
		String wholeNumber = null;
		String decimalNumber = null;
		final StringBuffer wholeNumberBuff = new StringBuffer(Long.toString(wholeVal));
		StringBuffer decNumberBuff = null;
		
		if ((decVal > 0) && (decVal < 10)) {
			decNumberBuff = new StringBuffer(".0");
			decNumberBuff.append(Long.toString(decVal));
			decimalNumber = new String(decNumberBuff);
		} else if ((decVal >= 10) && (decVal < 100)) {
			decNumberBuff = new StringBuffer(".");
			decNumberBuff.append(Long.toString(decVal));
			decimalNumber = new String(decNumberBuff);
		} else {
			decNumberBuff = new StringBuffer(".00");
			decimalNumber = new String(decNumberBuff);
		}
		
		wholeNumberBuff.append(decimalNumber);
		wholeNumber = new String(wholeNumberBuff);

		return wholeNumber;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#getCurrencySymbol()
	 */
	public String getCurrencySymbol() {
		return this.currencySymbol;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#isISU()
	 */
	public boolean isISU() {
		return this.isISU;
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.DRMDetails#getRentalDuration()
	 */
	public long getRentalDuration() {
		return this.rentalDuration;
	}
}
//[FEATURE_RICH_METADATA_END]//
