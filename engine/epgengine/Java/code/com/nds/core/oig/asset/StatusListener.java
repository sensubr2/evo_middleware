//[FEATURE_IP_OIG_CLIENT_START]//
/*******************************************************************************
 * PurchaseInitialisationListener.java, Created: Jul 16, 2008, 3:27:33 PM
 *
 * Author abhishekv
 *
 * Part of MHDK OIG
 *
 * Copyright (c) 2005 - 2008 : NDS India Ltd
 * 
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 * 
 * The copyright of this document is vested in NDS India Ltd. without whose
 * prior written permission its contents must not be published, adapted or
 * reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************** 
 * *********     Please Check VSS for revision/modification history    **********
 * ******************************************************************************
 * Known issues:
 * ******************************************************************************
 */


package com.nds.core.oig.asset;


/**
 * This class is used as Listener for Purchase Initialization.
 */
public interface StatusListener {

	/**
	 * Call back with initialization status.
	 * @param status
	 */
	public void initialisationStatus(PurchaseInitialisationStatus status);
}
//[FEATURE_IP_OIG_CLIENT_END]//
