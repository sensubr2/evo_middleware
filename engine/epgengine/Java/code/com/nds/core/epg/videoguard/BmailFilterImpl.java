/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  BmailFilterImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   dipankard  $Date:   May 19 2006 12:25:12  $
 *
 ******************************************************************************/

//[FEATURE_BMAIL_START]//
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.BmailFilter;

/**
 * This Class implements the BmailFilter abstract class and provides the
 * behaviour of BmailFilter.
 * 
 */
public class BmailFilterImpl extends BmailFilter {

	private int filterMask;

	private int slotMask;

	private char[] destinations;

	/**
	 * Creates a default BmailFilter to filter the bmails based on FilterFlags masks.
	 * BmailFilter will be created to include all the bmails that is targeted
	 * for any of the destinations .The masks can be OR'ed to combine multiple
	 * FilterFlags criteria. For eg. a mask of UNREAD_BMAIL_FILTER_MASK |
	 * URGENT_BMAIL_FILTER_MASK would create a filter to include all bmails that
	 * are unread OR urgent.
	 */
	public BmailFilterImpl() {
		this.filterMask = BmailFilter.NO_FILTER_MASK;
		this.slotMask = BmailFilter.ALL_SLOT_MASK;
		this.destinations = null;
	}

	/**
	 * Creates a BmailFilter to filter based on filterflags AND destination
	 * array.A destination object null means no destinations filtering. The
	 * filtering will occur according to the order in which the destinations are
	 * supplied.
	 */
	public BmailFilterImpl(final int filterMask, final char[] destinations) {
		this.filterMask = filterMask;
		this.destinations = destinations;
        this.slotMask = BmailFilter.ALL_SLOT_MASK;
	}

	/**
	 * Creates a BmailFilter to filter based on filterflags AND destination
	 * array AND slotmask.A destination object null means no destinations filtering. The
	 * filtering will occur according to the order in which the destinations are
	 * supplied.
	 */
	public BmailFilterImpl(final int filterMask, final char[] destinations,final int slotMask) {
		this.filterMask = filterMask;
		this.destinations = destinations;
		this.slotMask = slotMask;
	}
	
	/**
	 * Get the current Filter Mask
	 */
	public int getBmailFilterMask() {
		return filterMask;
	}
	
	/**
	 * Get the current slot Mask
	 */
	public int getBmailSlotMask() {
		return slotMask;
	}

	/**
	 * Get the current Filter Destinations
	 */
	public char[] getBmailFilterDestinations() {
		return destinations;
	}

	/**
	 * Set the current Filter Mask
	 */
	public void setBmailFilterMask(final int flags) {
		this.filterMask = flags;
	}
	
	/**
	 * Set the current slot Mask
	 */
	public void setBmailSlotMask(final int flags) {
		this.slotMask = flags;
	}

	/**
	 * Set the current Filter Destinations
	 */
	public void setBmailFilterDestinations(final char[] destination) {
		this.destinations = destination;
	}
}
//[FEATURE_BMAIL_END]//
