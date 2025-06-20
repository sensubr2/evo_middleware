/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.AppBase
 *  File Name           :  Locator.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   preethin  $$Date:   Apr 30 2007 19:11:48  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

/**
 * 
 * <p>
 * <code>Locator</code> interface provides the commmon interfaces for the
 * locator objects of service, event, etc. It also defines several locator
 * types.
 * </p>
 * 
 */
public interface Locator {
	/**
	 * Locator Type represents unknown locator.
	 */
	public static final int LOCATOR_TYPE_UNKNOWN = 0x0000;

	/**
	 * Locator Type represents DVB Service.
	 */
	public static final int LOCATOR_TYPE_DVB_SERVICE = 0x0001;

	/**
	 * Locator Type represents DVB Reference Service.
	 */
	public static final int LOCATOR_TYPE_DVB_REF_SERVICE = 0x0004;

	/**
	 * Locator Type represents DVB Time Shifted Service.
	 */
	public static final int LOCATOR_TYPE_DVB_TS_SERVICE = 0x0005;

	/**
	 * Locator Type repesents DVB Event.
	 */
	public static final int LOCATOR_TYPE_DVB_EVENT = 0x0002;

	/**
	 * Locator Type represents DVB Ref Event.
	 */
	public static final int LOCATOR_TYPE_DVB_REF_EVENT = 0x0006;

	/**
	 * Locator Type represents DVB Time Shifted Event.
	 */
	public static final int LOCATOR_TYPE_DVB_TS_EVENT = 0x0007;

	/**
	 * Locator Type represents XTV Event.
	 */
	public static final int LOCATOR_TYPE_XTV_EVENT = 0x0003;

	/**
	 * Locator Type represent IP Event.
	 */
	public static final int LOCATOR_TYPE_IP_EVENT = 0x0008;

	/**
	 * Locator Type represents Home Network Device Object.
	 */
	public static final int LOCATOR_TYPE_HND_OBJECT = 0x0009;

	/**
	 * Locator Type represent Group Content.
	 */
	public static final int LOCATOR_TYPE_GROUP_CONTENT = 0x000A;

	/**
	 * Locator Type represent LINK PVOD content.
	 */
	public static final int LOCATOR_TYPE_LINK_EVENT = 0x000B;

	/** 
	 *	Locator Type represents a ContentCollection Object.
	*/
	public static final int LOCATOR_TYPE_CONTENT_COLLECTION = 0x000C;
	
	/**
	 * Used to get the locator type information from the locator object.
	 * 
	 * @return the type information of this locator
	 */
	public int getType();

	/**
	 * Used to check the equality of the locator object.
	 * 
	 * @param locator
	 *            object to check for object equivalence
	 * @return <code>true</code> on the same locator object.
	 * @throws InvalidLocatorException
	 * 			when the locator object is invalid or when the
	 * 			locator object type is invalid.
	 */
	public boolean equal(Locator locator) throws InvalidLocatorException;

	/**
	 * Used to compare two non-liked type locators based on what each locator
	 * actually represents. For example comparing an XTVEVENT_LOCATOR type
	 * locator with an EVENT_LOCATOR will will return true if each represents
	 * the same underlying event and false otherwise.
	 * 
	 * <p>
	 * There are some scenarions where the comparison will always fail, for
	 * example comparing a XTVEVENT_LOCATOR type locator with an SERVICE_LOCATOR
	 * will always return false since there is no way to derive an event from a
	 * service.
	 * </p>
	 * 
	 * @param locator
	 *            object to check for equivalence
	 * @return true if the locators
	 * @throws InvalidLocatorException when the locator object is invalid
	 */
	public boolean compareLocator(Locator locator)
			throws InvalidLocatorException;

	/**
	 * Clone the current object.
	 * 
	 * @return <code>Object</code> that is cloned
	 * @throws CloneNotSupportedException when unable to clone the object
	 */
	public Object clone() throws CloneNotSupportedException;

}

