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
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  BmailFilter.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $Author:   dipankard  $Date:   Apr 30 2007 18:34:58  $
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

//[FEATURE_BMAIL_START]//
import com.nds.core.epg.videoguard.BmailFilterImpl; 
//[FEATURE_BMAIL_END]//
import com.nds.core.FeatureNotSupportedException;

/**
 * BmailFilter Object will be created by the EPG to specify the filtering
 * criteria to get the filtered list of bmails. Filtering is done on 2 main
 * criteria. <BR>
 * 1.Based on filter flags: This is particularly useful to obtain lists like:
 * a.Only unread bmails b.Only read bmails. c.Only urgent bmails </BR> 2.Based
 * on destination IDs: The filter allows an array of bmail destination to be
 * supplied so that a single list can be created including bmails for various
 * destinations at the same time. <BR>
 * The EPG can also create a filter using both the filter criteria at the same
 * time. </BR>
 * 
 */
public abstract class BmailFilter {
	/**
	 * BmailFilter mask for no FilterFlags applied.
	 */
	public static final int NO_FILTER_MASK = 0x0000;

	/**
	 * BmailFilter mask to filter the unread bmails.
	 */
	public static final int UNREAD_BMAIL_FILTER_MASK = 0x0001;

	/**
	 * BmailFilter mask to filter the urgent bmails
	 */
	public static final int URGENT_BMAIL_FILTER_MASK = 0x0002;

	/**
	 * BmailFilter mask to filter the bmails that have been marked as read.
	 */
	public static final int READ_BMAIL_FILTER_MASK = 0x0004;

    /* BmailSlot mask to filter the bmail. */
	public static final int BMAIL_SLOT_ZERO    = 0x0001;
	public static final int BMAIL_SLOT_ONE     = 0x0002;
	public static final int BMAIL_SLOT_TWO     = 0x0004;
	public static final int BMAIL_SLOT_THREE   = 0x0008;
	public static final int BMAIL_SLOT_FOUR    = 0x0010;
	public static final int BMAIL_SLOT_FIVE    = 0x0020;
	public static final int BMAIL_SLOT_SIX     = 0x0040;
	public static final int BMAIL_SLOT_SEVEN   = 0x0080;
	public static final int ALL_SLOT_MASK      = 0xFFFF;

	public static final boolean featureEnabled = true;

	/**
	 * This API provides the default B-Mail filter with filter mask set to none
	 * and without destinations.
	 * 
	 * @return BmailFilter object
	 * 
	 * @throws FeatureNotSupportedException
	 *             if the feature is not supported.
	 */
	public static BmailFilter getBmailFilter() {
		//[FEATURE_BMAIL_START]//
		if (featureEnabled) {
			return new BmailFilterImpl();
		} else
		//[FEATURE_BMAIL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BMAIL);
		}
	}

	/**
	 * Get the currently set filter mask.
	 * 
	 * @return integer specifying the value of the currently set filter could be
	 *         any one of values specified above.
	 */
	public abstract int getBmailFilterMask();
	
	/**
	 * Get the currently set BmailSlot mask.
	 * 
	 * @return integer specifying the value of the currently set slot could be
	 *         any one of values specified above.
	 */
	public abstract int getBmailSlotMask();

	/**
	 * Get the currently set FilterDestinations
	 * 
	 * @return --- Filter destinations as a character array
	 */
	public abstract char[] getBmailFilterDestinations();

	/**
	 * Set the filter mask to filter the bmail list. The filter criteria could
	 * be one of the values specified above.
	 * 
	 * @param filter_mask
	 *            --- Mask to be set
	 */
	public abstract void setBmailFilterMask(int filter_mask);

	/**
	 * Set the current Filter Destinations
	 * 
	 * @param destination
	 *            --- Destinations to be set
	 */
	public abstract void setBmailFilterDestinations(char[] destination);

	/**
	 * Set the slot mask to filter the bmail list. The slot criteria could
	 * be one of the values specified above.
	 * 
	 * @param slot_mask
	 *            --- Mask to be set
	 */
	public abstract void setBmailSlotMask(int slot_mask);

}
