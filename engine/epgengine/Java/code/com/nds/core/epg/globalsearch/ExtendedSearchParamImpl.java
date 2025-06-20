//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ExtendedSearchParamImpl.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.globalsearch;

import java.util.StringTokenizer;
import com.nds.epg.globalsearch.ExtendedSearchParam;
import com.nds.epg.globalsearch.DLNASearchItemType;

/**
 * ExtendedSearchParam provides an interface to application to set the search
 * server path and item types.
 */
public class ExtendedSearchParamImpl extends ExtendedSearchParam {
	String[] devUdnUrl;
	String[] relativePath;
	int itemTypeMask;
	int numOfUrl;

	/**
	 * constructor
	 */
	public ExtendedSearchParamImpl() {
		this.devUdnUrl = null;
		this.relativePath = null;
		this.itemTypeMask = DLNASearchItemType.DLNA_ITEM_TYPE_INVALID;
		this.numOfUrl = 0;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.ExtendedSearchParam#setExtendedParam()
	 */
	public void setExtendedParam(final int paramType, final Object searchParam[])
			throws IllegalArgumentException, NullPointerException {
		if (searchParam == null) {
			throw new NullPointerException();
		}

		if ((paramType != PARAM_TYPE_DLNA_ITEM_TYPE)
				&& (paramType != PARAM_TYPE_SEARCH_LOCATION_URL)) {
			throw new IllegalArgumentException();
		}

		if (paramType == PARAM_TYPE_DLNA_ITEM_TYPE) {
			if (searchParam[0] == null) {
				throw new NullPointerException();
			}

			if (!(searchParam[0] instanceof Integer)) {
				throw new IllegalArgumentException();
			}

			this.itemTypeMask = ((Integer) searchParam[0]).intValue();
		} else if (paramType == PARAM_TYPE_SEARCH_LOCATION_URL) {
			boolean validParam = true;
			this.numOfUrl = searchParam.length;
			this.devUdnUrl = new String[this.numOfUrl];
			this.relativePath = new String[this.numOfUrl];

			for (int i = 0; i < this.numOfUrl; i++) {

				if (searchParam[i] == null) {
					this.devUdnUrl = null;
					this.relativePath = null;
					this.numOfUrl = 0;
					throw new NullPointerException();
				}
				if (!(searchParam[i] instanceof String)) {
					validParam = false;
					break;
				}

				final StringTokenizer st = new StringTokenizer(
						(String) searchParam[i], "##");

				if (st.hasMoreTokens()) {
					this.devUdnUrl[i] = st.nextToken();
				} else {
					validParam = false;
					break;
				}

				if (st.hasMoreTokens()) {
					this.relativePath[i] = st.nextToken();
				} else {
					this.relativePath[i] = "";
				}
			}

			if (!validParam) {
				this.devUdnUrl = null;
				this.relativePath = null;
				this.numOfUrl = 0;
				throw new IllegalArgumentException();
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.ExtendedSearchParam#getExtendedParam()
	 */
	public Object[] getExtendedParam(final int paramType) {

		Object[] obj = null;

		if (paramType == PARAM_TYPE_DLNA_ITEM_TYPE) {
			obj = new Integer[] { new Integer(this.itemTypeMask) };
		} else if (paramType == PARAM_TYPE_SEARCH_LOCATION_URL) {
			if (this.numOfUrl > 0) {
				obj = new Object[this.numOfUrl];
				for (int i = 0; i < this.numOfUrl; i++) {
					if (this.devUdnUrl != null) {
						obj[i] = this.devUdnUrl[i] + "##"
								+ this.relativePath[i];
					} else {
						obj = null;
						break;
					}
				}
			}
		}
		return obj;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//