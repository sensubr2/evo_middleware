/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollectionPropertyType.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

/**
 * <code>ContentCollectionPropertyType</code> provides constants describing
 * properties that can be set/retrieved for a content collection.
 * 
 * Application can set retrieve the values for these properties using the
 * {@link ContentCollectionProperty} object.
 */

public interface ContentCollectionPropertyType {

	/**
	 * Property identifier constant for Name of a collection.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int NAME = 1;

	/**
	 * Property identifier constant for specifying the lock option. This is
	 * currently valid only for a {@link Folder} type of content collection.
	 * When enabled, all events in the folder are set to locked state, and
	 * cant be deleted unless it is unlocked.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int LOCK_ENABLED = 2;

	/**
	 * Property identifier constant for specifying the automatic grouping
	 * criteria. This is valid only for a {@link Folder} type of content
	 * collection. When the auto group criteria is set, events satisfying the
	 * criteria will automatically get added to the folder when a new booking is
	 * made or event gets recorded.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link AutoGroupCriteria} object.
	 * </p>
	 */
	public static final int AUTO_GROUP_CRITERIA = 3;

	/**
	 * Property identifier constant for the creation time of the collection.
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object. Note that this is a read only property and cannot
	 * be set/changed.
	 * </p>
	 */
	public static final int CREATION_TIME = 4;

}
