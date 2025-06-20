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
 *  File Name           :  ContentCollectionPropertyImpl.java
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
package com.nds.core.epg.content.management;

import com.nds.epg.content.management.AutoGroupCriteria;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;

public class ContentCollectionPropertyImpl extends ContentCollectionProperty {
	private AutoGroupCriteria autoGroup = null;
	private String name = null;
	private Integer creationTime = new Integer(0);
	private Boolean lockEnabled = null;
	private int propertyMask = PROPERTY_MASK_NONE;

	private static final int PROPERTY_MASK_NONE = 0x0000;
	private static final int PROPERTY_MASK_NAME = 0x0001;
	private static final int PROPERTY_MASK_TIME = 0x0002;
	private static final int PROPERTY_MASK_LOCK = 0x0004;
	private static final int PROPERTY_MASK_GROUP = 0x0008;

	/*
	 * default for package level access
	 */
	private int getPropertyMask() {
		return propertyMask;
	}

	/**
	 * set Collection Property.
	 * 
	 * @param property
	 *            corresponds to the property type.
	 * @param value
	 *            Object associated with the property type
	 * @see {@link ContentCollectionPropertyType} for the valid combinations
	 * @throws IllegalArgumentException
	 *             if the property type and object are not a valid combination
	 * 
	 */
	public void setProperty(final int property, final Object value) {
		if (value == null){
			throw new IllegalArgumentException();
		}
		switch (property) {
		case ContentCollectionPropertyType.NAME:
			if (!(value instanceof String)) {
				throw new IllegalArgumentException();
			}
			name = (String) value;
			propertyMask |= PROPERTY_MASK_NAME;
			break;
		case ContentCollectionPropertyType.LOCK_ENABLED:
			if (!(value instanceof Boolean)) {
				throw new IllegalArgumentException();
			}
			lockEnabled = (Boolean) value;
			propertyMask |= PROPERTY_MASK_LOCK;
			break;
		case ContentCollectionPropertyType.AUTO_GROUP_CRITERIA:
			/*
			 * if (!(value instanceof Boolean)) {
			 *	throw new IllegalArgumentException();
			 * }
			 * autoGroup = (AutoGroupCriteria) value;
			 * propertyMask |= PROPERTY_MASK_GROUP;
			 */
			break;
		default:
			throw new IllegalArgumentException();
		}
	}

	/**
	 * Method to get the property information.
	 * 
	 * @param property
	 *            the property type
	 * 
	 * @return Object associated with the property.
	 * @see {@link ContentCollectionPropertyType}
	 */
	public Object getProperty(final int property) {
		Object object = null;
		switch (property) {
		case ContentCollectionPropertyType.NAME:
			object = name;
			break;
		case ContentCollectionPropertyType.LOCK_ENABLED:
			object = lockEnabled;
			break;
		case ContentCollectionPropertyType.AUTO_GROUP_CRITERIA:
			object = autoGroup;
			break;
		case ContentCollectionPropertyType.CREATION_TIME:
			object = creationTime;
			break;
		default:
			throw new IllegalArgumentException();
		}
		return object;
	}

	boolean updateProperty(final ContentCollectionProperty inputProperty) {
		final int mask = ((ContentCollectionPropertyImpl) inputProperty)
				.getPropertyMask();

		if ((mask & PROPERTY_MASK_NAME) == PROPERTY_MASK_NAME) {
			name = ((ContentCollectionPropertyImpl) inputProperty).name;
		}
		if ((mask & PROPERTY_MASK_TIME) == PROPERTY_MASK_TIME) {
			creationTime = ((ContentCollectionPropertyImpl) inputProperty).creationTime;
		}
		if ((mask & PROPERTY_MASK_LOCK) == PROPERTY_MASK_LOCK) {
			lockEnabled = ((ContentCollectionPropertyImpl) inputProperty).lockEnabled;
		}
		if ((mask & PROPERTY_MASK_GROUP) == PROPERTY_MASK_GROUP) {
			autoGroup = ((ContentCollectionPropertyImpl) inputProperty).autoGroup;
		}

		((ContentCollectionPropertyImpl) inputProperty).propertyMask = PROPERTY_MASK_NONE;
		return true;

	}

}
