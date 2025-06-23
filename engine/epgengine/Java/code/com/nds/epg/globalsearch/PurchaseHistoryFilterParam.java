//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  PurchaseHistoryFilterParam.java
 *  Author              :  Roshini Hegde
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import java.util.Hashtable;

import com.nds.core.epg.globalsearch.PurchaseHistoryFilterParamImpl;

/**
 * <code>PurchaseHistoryFilterParam</code> provides interfaces to Application to
 * set the Purchase History specific filter parameters like
 * {@link PurchaseHistoryFilterTypes#DEVICE_ID},
 * {@link PurchaseHistoryFilterTypes#START_DATE}
 * 
 * @see PurchaseHistoryFilterTypes
 */
public abstract class PurchaseHistoryFilterParam implements ExtendedFilterParam {

	/**
	 * Method to return the instance of <code>PurchaseHistoryFilterParam</code>.
	 * 
	 * @return PurchaseHistoryFilterParam instance.
	 */
	public static PurchaseHistoryFilterParam getPurchaseHistoryFilterParam() {
		return new PurchaseHistoryFilterParamImpl();
	}

	/**
	 * Method to set the filter parameters related to Purchase History.
	 * 
	 * @param filterParam
	 *            : A HashTable taking the filter request parameters.
	 *            <p>
	 *            This hash table will be a set of filter types where
	 *            {@link PurchaseHistoryFilterTypes} provides the filter
	 *            constants and {@link Object} provides the corresponding data.
	 *            </p>
	 *            <b>Example:</b>
	 *            <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" width="100%" summary="This table gives mapping between the propertyType that if passed by application, would result in the the corresponding object">
	 *            <CAPTION><EM>This table gives mapping between the
	 * Filter Type and the corresponding value/object to be set in the Hashtable.</EM>
	 *            </CAPTION>
	 *            <tr>
	 *            <th bgcolor="#cccccc">Filter Type</th>
	 *            <th bgcolor="#cccccc">Value/Object to be set</th>
	 *            </tr>
	 *            <tr>
	 *            <td>{@link PurchaseHistoryFilterTypes#DEVICE_ID}<br>
	 *            </td>
	 *            <td>A {@link Long} value</td>
	 *            </tr>
	 *            <tr>
	 *            <td> {@link PurchaseHistoryFilterTypes#START_DATE}</td>
	 *            <td>A {@link Long} value</td>
	 *            </tr>
	 *            </table>
	 * 
	 * 
	 * @throws IllegalArgumentException
	 *             Exception will be thrown on the following cases.
	 *             <ol>
	 *             <li>If the input parameter is NULL</li>
	 *             <li>If the value of the Key in the HashTable is not a
	 *             instance of mentioned Class as described in
	 *             {@link PurchaseHistoryFilterTypes}</li>
	 *             </ol>
	 *             Example,If device ID passed is not an instance of
	 *             {@link Long}.
	 */
	public abstract void setParam(final Hashtable filterParam);

	/**
	 * Method to get the filter param set previously using
	 * {@link PurchaseHistoryFilterParam#setParam(HashTable filterParam)}
	 * 
	 * @return Hashtable - the hashtable of filter parameters will be returned
	 *         and NULL will be returned if not set previously.
	 */
	public abstract Hashtable getParam();
}

//[FEATURE_GLOBAL_SEARCH_END]//

