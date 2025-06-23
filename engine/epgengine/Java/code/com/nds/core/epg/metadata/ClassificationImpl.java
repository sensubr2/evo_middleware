//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ClassificationImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.RequestInfo;

public class ClassificationImpl implements Classification {

	private MetadataList mediaList;
	private MetadataDescriptorList subClassifDescriptorList;
	private MetadataDescriptorImpl metadataDescriptor;
	private String classificationKey; // Field: id
	private String classificationName; // Field: name
	private String shortClassificationName; // Field: shortName
	private String recAttributes; // Field: rengAttributes
	private long selfHandle; // MDM generated Parent/object Handle
	private int classificationType; // Field: type
	private int parentalRating; // Field: parentalRating
	private int requestType; // Meta data Request type
	private boolean isAdult; // Field: adult
	private boolean isHidden; // Field: hidden
	private boolean isDefault; // Field: default

	/*
	 * Default constructor
	 */
	protected ClassificationImpl(final MetadataDescriptorImpl mdDesc) {
		mediaList = null;
		subClassifDescriptorList = null;
		classificationKey = null;
		classificationName = null;
		recAttributes = null;
		classificationType = 0;
		parentalRating = 0;
		this.requestType = mdDesc.getRequestType();
		isAdult = false;
		isHidden = false;
		isDefault = false;
		selfHandle = 0;
		shortClassificationName = null;
		metadataDescriptor = mdDesc;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getClassificationKey()
	 */
	public String getClassificationKey() {
		return this.classificationKey;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getType()
	 */
	public int getType() {
		return this.classificationType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#isAdult()
	 */
	public boolean isAdult() {
		return this.isAdult;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getName()
	 */
	public String getName() {
		return this.classificationName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#isHidden()
	 */
	public boolean isHidden() {
		return this.isHidden;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#isDefault()
	 */
	public boolean isDefault() {
		return this.isDefault;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getParentalRating()
	 */
	public int getParentalRating() {
		return this.parentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.metadata.Classification#getMediaList()
	 */
	public MetadataList getMediaList() throws MetadataException {
		if (this.mediaList == null) {
			// List is not created previously. Create it now.
			this.mediaList = new MetadataListImpl(
					MetadataPropertyType.PROPERTY_MEDIA_LIST,
					this.selfHandle, this.metadataDescriptor.getResponseHandle(), this.requestType);
		}
		return this.mediaList;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.metadata.Classification#getSubClassificationList()
	 */
	public MetadataDescriptorList getSubClassificationList()
			throws MetadataException {
		if (this.subClassifDescriptorList == null) {
			// List is not created previously. Create it now.
			if ((MetadataDescriptorImpl.OPERATION_TYPE_SYNCH == this.metadataDescriptor
					.getOperationType())
					&& (RequestInfo.CLASSIFICATION_HIERARCHY == this.metadataDescriptor
							.getRequestType())) {
				final RequestInfo reqInfo = new RequestInfoImpl();

				Hashtable reqTable = copyPreviousRequestData();

				updateParameters(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID,reqTable);
				
				reqInfo.setRequestData(
						((MetadataDescriptorImpl) this.metadataDescriptor)
								.getRequestType(), reqTable);

				this.subClassifDescriptorList = new MetadataDescriptorListImpl(
						reqInfo, this.metadataDescriptor.getPropertyArray());
			} else {

				this.subClassifDescriptorList = new MetadataDescriptorListImpl(
						MetadataPropertyTypeEx.PROPERTY_CLASSIFICATION_OBJECT,
						this.selfHandle, this.metadataDescriptor.getResponseHandle(), this.requestType);
			}
		}
		return this.subClassifDescriptorList;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getShortName()
	 */
	public String getShortName() {
		return this.shortClassificationName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Classification#getRecommendationAttributes()
	 */
	public String getRecommendationAttributes() {
		return this.recAttributes;
	}
	
	/**
	 * Method to update the property passed to the hashtable
	 * 
	 * @param id
	 * @param reqTable
	 * @throws MetadataException
	 */
	private void updateParameters(int id, Hashtable reqTable)
			throws MetadataException {
		switch (id) {
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_ID:
			updateClassificationId(reqTable);
			break;

		default:
			break;
		}

	}

	/**
	 * @param reqInfo
	 * @return Hashtable with previous requestData
	 */
	private Hashtable copyPreviousRequestData() {
		Hashtable reqTable = new Hashtable();

		RequestInfo previousInfo = this.metadataDescriptor.getRequestInfo();

		if (previousInfo != null) {
			Hashtable previousRequestData = previousInfo.getRequestData();
			Enumeration enumeartor = previousRequestData.keys();
			while (enumeartor != null && enumeartor.hasMoreElements()) {
				Integer key = (Integer) enumeartor.nextElement();
				Object value = previousRequestData.get(key);
				reqTable.put(key, value);
			}
		}
		return reqTable;
	}

	/**
	 * Method to copy the classification ID
	 * 
	 * @param reqInfo
	 * @param reqTable
	 * @throws MetadataException
	 */
	private void updateClassificationId(Hashtable reqTable)
			throws MetadataException {

		final String classificationId = (String) this.metadataDescriptor
				.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);

		reqTable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				classificationId);

	}
}
//[FEATURE_RICH_METADATA_END]//
