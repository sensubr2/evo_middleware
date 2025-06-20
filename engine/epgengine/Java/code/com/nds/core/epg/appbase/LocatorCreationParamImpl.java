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
 *  Task/Module Name    :  com.nds.core.epg.appbase
 *  File Name           :  LocatorCreationParamImpl.java
 *  Author              :  Shivesh Gupta
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
package com.nds.core.epg.appbase;

import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.LocatorCreationParam;
import com.nds.core.content.ContentOriginType;

/*
 * Implementation class of LocatorCreationParam.
 */
public class LocatorCreationParamImpl extends LocatorCreationParam {

	/*
	 * Represents contentId.
	 */
	private String contentId;

	/*
	 * Represents contentInstanceId.
	 */
	private String contentInstanceId;

	/*
	 * Represents Other Identifier .
	 */
	private String otherIdentifier;
	
	/*
	 * Represents locator type.
	 */
	private int locType;

	/*
	 * Represents the origin type.
	 */
	private int originType;
	
	/*
	 * This method gets content Id.
	 * @return contentId which was earlier set using <code>setContentId()</code> method.
	 * if nothing has was set earlier, null is returned.
	 */
	public String getContentId() {
		return this.contentId;
	}

	/*
	 * This method gets content instance Id.
	 * @return contentInstanceId which was earlier set using <code>setContentInstanceId()</code> method.
	 * if nothing has was set earlier, null is returned.
	 */
	public String getContentInstanceId() {
		return this.contentInstanceId;
	}

	/*
	 * This method gets locator type.
	 * @return locatorType which was earlier set using <code>setLocType()</code> method.
	 * if nothing has was set earlier, 0 is returned.
	 */
	public int getLocType() {
		return this.locType;
	}

	/*
	 * This method gets origin type.
	 * @return originType which was earlier set using <code>setOriginType()</code> method.
	 * if nothing has was set earlier, 0 is returned.
	 */
	public int getOriginType() {
		return this.originType;
	}

	public String getOtherIdentifier() {
		return this.otherIdentifier;
	}

	/*
	 * This method sets content Id.
	 */
	public void setContentId(final String contentId) {
		if (contentId == null) {
			throw new IllegalArgumentException();
		}
		this.contentId = contentId;
	}

	/*
	 * This method sets contentInstanceId.
	 */
	public void setContentInstanceId(final String contentInstanceId) {
		if (contentInstanceId == null) {
			throw new IllegalArgumentException();
		}
		this.contentInstanceId = contentInstanceId;
	}
	
	/*
	 * This method sets locator type.
	 */
	public void setLocType(final int locType) {
		if(locType < Locator.LOCATOR_TYPE_DVB_SERVICE || locType > Locator.LOCATOR_TYPE_CONTENT_COLLECTION) {
			throw new IllegalArgumentException();
		}
		this.locType = locType;
	}

	/*
	 * This method sets origin type.
	 */
	public void setOriginType(final int originType) {
		if(originType < ContentOriginType.LOCAL || originType > ContentOriginType.REMOTE_NETWORK) {
			throw new IllegalArgumentException();
		}
		this.originType = originType;
	}

	public void setOtherIdentifier(final String otherIdentifier) {
		if ((otherIdentifier == null) || (otherIdentifier.length() == 0)) {
			throw new IllegalArgumentException();
		}
		this.otherIdentifier = otherIdentifier;
	}

}
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
