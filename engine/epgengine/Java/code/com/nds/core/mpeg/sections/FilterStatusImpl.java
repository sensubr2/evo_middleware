/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *  Project Name        :  Section Filter                                       *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  FilterStatusImpl.java                                *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>FilterStatus</code> provide information of various filter status
 * including slot number of the section acquired.
 */
    class FilterStatusImpl implements FilterStatus{

	private int status;
	private int slotNumber;

	protected FilterStatusImpl(final int status, final int slotNum) {
		this.status = status;
		this.slotNumber = slotNum;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.FilterStatus#getStatus()
	 */
	public int getStatus() {
		return this.status;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.FilterStatus#getSlotNumber()
	 */
	public int getSlotNumber() {
		return this.slotNumber;
	}
}
