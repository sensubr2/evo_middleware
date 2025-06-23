//[FEATURE_HEADEND_PURCHASE_HISTORY_START]// || //[FEATURE_GSA_PURCHASE_HISTORY_START]//
/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.xtvsi                               *
 *  File Name           :  HEPHistoryInfoListImpl.java                          *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.HEPHistoryInfo;

 public class HEPHistoryInfoImpl extends HistoryInfoImpl implements HEPHistoryInfo {

	private String deviceID;
	private String purchaseID;
	private String startDate;
	private String purchaseDate;
	private String expirationDate;
	private String authorizationType;
	private long offerID;
	private int idType;
	private int purchaseStatus;
	private int smsID;
	private int paymentType;

	public HEPHistoryInfoImpl() {
		this.deviceID = null;
		this.purchaseID = null;
		this.startDate = null;
		this.authorizationType = null;
		this.offerID = -1;
		this.idType = 0;
		this.purchaseStatus = 0;
		this.smsID = 0;
		this.paymentType = 0;
	}

	public String getDeviceID(){
		return this.deviceID;
	}

	public String getPurchaseID(){
		return this.purchaseID;
	}

	public String getStartDate(){
		return this.startDate;
	}

	public String getPurchaseDateEx(){
		return this.purchaseDate;
	}

	public String getExpirationDateEx(){
		return this.expirationDate;
	}

	public String getAuthorizationType(){
		return this.authorizationType;
	}

	public long getOfferID(){
		return this.offerID;
	}

	public int getIDType(){
		return this.idType;
	}
	public int getPurchaseStatus(){
		return this.purchaseStatus;
	}

	public int getSmsID(){
		return this.smsID;
	}

	public int getPaymentType(){
		return this.paymentType;
	}
 }

//[FEATURE_HEADEND_PURCHASE_HISTORY_END]// ||  //[FEATURE_GSA_PURCHASE_HISTORY_END]//