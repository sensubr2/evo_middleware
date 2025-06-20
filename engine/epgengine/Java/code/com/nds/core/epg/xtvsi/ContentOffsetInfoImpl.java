/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.epg.xtvsi
 *  File Name           :  ContentOffsetInfoImpl.java
 *  Author              :  Loganathan Ramdass
 *  Originated          :
 *  Description         :  Interface to deal with content offsets
 *************************************************************************************/

package com.nds.core.epg.xtvsi;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.xtvsi.ContentOffsetInfo;

/* <p>
 * <code>ContentOffsetInfoImpl</code> provides an implmentation for the
 * ContentOffsetInfo interface.
 * </p>
 *
 * <p>
 * It provides methods for the application to get/set the offset info.
 * </p>
 */
public class ContentOffsetInfoImpl extends ContentOffsetInfo {

	/**
	 * Variable to store offset type.
	 */
	public int offsetType = 0x00;

	/**
	 * Variable to store offset value.
	 */
	public int offsetValue = 0x00;

	/**
	 * Constructor
	 */
	public ContentOffsetInfoImpl() {
		this.offsetType = 0x00;
		this.offsetValue = 0x00;
	}

	/**
	 * Method to set the offset type.
	 *
	 * @return void.
	 */
	public void setOffsetType(int offsetType) {
		if((OFFSET_INTRO_START > offsetType) || (OFFSET_CREDIT_INFO_END < offsetType)) {
			throw new IllegalArgumentException();
		}

		this.offsetType = offsetType;
	}

	/**
	 * Method to get the offset type associated.
	 *
	 * @return offset type.
	 */
	public int getOffsetType() {
		return this.offsetType;
	}

	/**
	 * Method to set the offset value in seconds.
	 *
	 * @return void.
	 */
	public void setOffsetValue(int offsetValue) {
		if(0 > offsetValue) {
			throw new IllegalArgumentException();
		}

		this.offsetValue = offsetValue;
	}

	/**
	 * Method to get the offset value.
	 *
	 * @return offset value in seconds.
	 */
	public int getOffsetValue() {
		return this.offsetValue;
	}
}

