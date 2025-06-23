/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems              *
 *                                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name            :  VMEngine                                         *
 *  Task/Module Name        :  com.nds.core.epg.system                          *
 *  File Name               :  FrontPanelDisplayItemImpl.java                   *
 *  Author                  :  Pradeep R                                        *
 *  Originated              :                                                   *
 *                                                                                              *
 *  Description             :  Class to configure an item for front
 *                             panel display                                    *
 *                                                                              *
 ********************************************************************************
 *                                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.system.FrontPanelDisplayItem;

public class FrontPanelDisplayItemImpl implements FrontPanelDisplayItem {

	private Object displayInfo;

	private int itemType;

	private int itemAlignment;

	public FrontPanelDisplayItemImpl() {
		this.itemType = ITEM_PROPERTY_INVALID;
		this.itemAlignment = ITEM_PROPERTY_INVALID;
	}

	public void setType(final int type) {
		this.itemType = type;
	}

	public int getType() {
		return this.itemType;
	}

	public void setDisplayInfo(final Object info)
			throws IllegalArgumentException {

		if ((null == info) || (ITEM_PROPERTY_INVALID == this.itemType)) {
			throw new IllegalArgumentException();
		}
		/*
		 * If type set is ITEM_TYPE_TEXT then check if info object passed is of
		 * type string; else throw exception
		 */
		if (ITEM_TYPE_TEXT == this.itemType) {
			if (!(info instanceof String)) {
				throw new IllegalArgumentException();
			}
		}
		/*
		 * If type set is ITEM_TYPE_TIME then check if info object passed is of
		 * type integer; else throw exception
		 */
		else if (ITEM_TYPE_TIME == this.itemType) {
			if (!(info instanceof Integer)) {
				throw new IllegalArgumentException();
			}
		}
		displayInfo = info;
	}

	public Object getDisplayInfo() {
		return this.displayInfo;
	}

	public void setAlignment(final int alignment) {
		this.itemAlignment = alignment;
	}

	public int getAlignment() {
		return this.itemAlignment;
	}
}
