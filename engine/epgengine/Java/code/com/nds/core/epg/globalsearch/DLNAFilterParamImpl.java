//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  DLNAFilterParamImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import java.util.StringTokenizer;

import com.nds.epg.globalsearch.DLNAFilterParam;
import com.nds.epg.globalsearch.DLNASearchItemType;
import com.nds.epg.globalsearch.ExtendedFilterParam;


public class DLNAFilterParamImpl extends DLNAFilterParam {
	private String[] devUdnUrl;
	private String[] relativePath;
	private int itemTypeMask;
	private int numOfUrl;

	/**
	 * constructor
	 */
	public DLNAFilterParamImpl() {
		this.devUdnUrl = null;
		this.relativePath = null;
		this.itemTypeMask = DLNASearchItemType.DLNA_ITEM_TYPE_INVALID;
		this.numOfUrl = 0;
	}

	protected DLNAFilterParamImpl(final DLNAFilterParamImpl dlnaFilterParams) {
		this.devUdnUrl = new String[dlnaFilterParams.devUdnUrl.length];
		System.arraycopy(dlnaFilterParams.devUdnUrl, 0, this.devUdnUrl,
				0, dlnaFilterParams.devUdnUrl.length);
		
		this.relativePath = new String[dlnaFilterParams.relativePath.length];
		System.arraycopy(dlnaFilterParams.relativePath, 0, this.relativePath,
				0, dlnaFilterParams.relativePath.length);

		this.itemTypeMask = dlnaFilterParams.itemTypeMask;
		this.numOfUrl = dlnaFilterParams.numOfUrl;
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.ExtendedFilterParam#getParamType()
	 */
	public int getParamType() {
		return ExtendedFilterParam.FILTER_PARAM_TYPE_DLNA;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.DLNAFilterParam#setParam(int,
	 * java.lang.Object[])
	 */
	public void setParam(final int paramType, final Object[] searchParam) {
		if ((searchParam == null) || (searchParam.length == 0)) {
			throw new IllegalArgumentException();
		}
		
		for (int i=0; i< searchParam.length; i++) {
			if (searchParam[i] == null) {
				throw new IllegalArgumentException();
			}
		}

		switch (paramType) {
		case PARAM_TYPE_DLNA_ITEM_TYPE:
			if (!(searchParam[0] instanceof Integer)) {
				throw new IllegalArgumentException();
			}

			this.itemTypeMask = ((Integer) searchParam[0]).intValue();
			break;

		case PARAM_TYPE_SEARCH_LOCATION_URL:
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

				final StringTokenizer strTokenizer = new StringTokenizer(
						(String) searchParam[i], "##");

				if (strTokenizer.hasMoreTokens()) {
					this.devUdnUrl[i] = strTokenizer.nextToken();
				} else {
					validParam = false;
					break;
				}

				if (strTokenizer.hasMoreTokens()) {
					this.relativePath[i] = strTokenizer.nextToken();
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
			break;

		default:
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.DLNAFilterParam#getParam(int)
	 */
	public Object[] getParam(final int paramType) {

		Object[] obj = null;

		switch (paramType) {
		case PARAM_TYPE_DLNA_ITEM_TYPE:
			obj = new Integer[] { new Integer(this.itemTypeMask) };
			break;
		case PARAM_TYPE_SEARCH_LOCATION_URL:
			if (this.numOfUrl > 0) {
				obj = new Object[this.numOfUrl];
				for (int i = 0; i < this.numOfUrl; i++) {
					if (this.devUdnUrl == null) {
						obj = null;
						break;
					} else {
						obj[i] = this.devUdnUrl[i] + "##"
								+ this.relativePath[i];
					}
				}
			}
			break;
		default:
			throw new IllegalArgumentException();
		}

		return obj;
	}

}
//[FEATURE_GLOBAL_SEARCH_END]//