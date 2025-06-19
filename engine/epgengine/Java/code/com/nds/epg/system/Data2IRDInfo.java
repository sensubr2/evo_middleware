/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  Data2IRDInfo.java             				            *
 *  Author              :  Arunkumar C                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to define payload for Data2IRD				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.system;

import java.util.Hashtable;

import com.nds.epg.si.service.ServiceLocator;

/**
 * Data2IRDInfo is the interface to get the Data2IRD action type
 * and the payload.
 */
public interface Data2IRDInfo {

	/**
	 * Action type for forcetune.
	 */
	public static final int DATA2IRD_NCP_FORCE_TUNE = (0x00);

	/**
	 * Action type for Dynamic updates.
	 */
	public static final int DATA2IRD_DU = (0x01);

	 /**
	 * Action type for STB Reset.
	 */
	public static final int DATA2IRD_STB_RESET_REQUEST = (0x02);

	/**
	 * Action type for Auto Favourite Configuration update via EMM.
	 */
	public static final int DATA2IRD_AUTOFAV_CONFIG_UPDATE = (0x04);

	/**
	 * Action type for OSD Language update via EMM.
	 */
	public static final int DATA2IRD_OSD_LANGUAGE_UPDATE = 0x05;
	/**
	 * Action type for EPG Data via EMM.
	 */
	public static final int DATA2IRD_EPG_DATA_UPDATE = 0x06;
	/**
	 * Action type for HDD format via EPG Parameters EMM.
	 */
	public static final int DATA2IRD_EPG_DISK_FORMAT = 0x07;
        /**
         * Action type for Factory Reset via EPG Parametrs EMM.
         */
        public static final int DATA2IRD_FACTORY_RESET = 0x08;
	/**
	 * Method returns a Service Locator object for forcetune.
	 *
	 * @return a ServiceLocator object for forcetune.
	 */
	public ServiceLocator getServiceLocator() throws Data2IRDException;

	 /**
	 * Method returns a byte to indicate the Data2IRD
        * actiontype.
	 *
	 * @return a byte for Action type.
	 */
	public byte getActionType();

	/**
	 * Method to get the payload for DATA2IRD_EPG_DATA_UPDATE action type.
	 *
	 * @return a Hashtable which has action type as key and value as payload
	 *         which bytearray.
	 *
	 * @throws Data2IRDException
	 *             1. If action type is not DATA2IRD_EPG_DATA_UPDATE
	 *             2. If there is no matching info found in Native
	 *             3. or if any error happen during fetching the payload
	 *
	 */
	public Hashtable getEPGData() throws Data2IRDException;
}

