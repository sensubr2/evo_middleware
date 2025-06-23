/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  CustomService.java                   				*
 *  Author              :  Roshini Hegde                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface provides information of the Data Service.  *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

/**
 * Interface provides information of Custom service. Custom service is the
 * service tuning to which we will meet some purposes.
 */
public interface CustomService {

	/**
	 * By Default,in NVRAM we will store the client defined purposes. If
	 * client does not define any purpose, then it is set as PURPOSE_ILLEGAL
	 */
	byte PURPOSE_ILLEGAL = 0x00;

	/**
	 * Indicates that the purpose of Custom Service is to acquire a service list
	 * through its DSMCC.
	 */
	byte PURPOSE_DSMCC_SVC_LIST_AQUISITION = 0x01;

	/**
	 * Indicates that Service identifier type of the Custom Service is Service ID.
	 */
	byte IDENTIFIER_TYPE_SERVICE_ID = 0x01;

	/**
	 * Indicates that Service identifier type of the Custom Service is
	 * Pseudo Channel Number.
	 */
	byte IDENTIFIER_TYPE_PSEUDO_CH_NUM = 0x02;

	/**
	 * Method to set the service identifier of the Custom Service. Service
	 * Identifier can be Service ID for purpose like
	 * {@link #PURPOSE_DSMCC_SVC_LIST_AQUISITION} or Pseudo Channel number for
	 * some other purposes like DU/Themes etc. Since "svcIdentifier" can be
	 * interpreted as either Service ID or Pseudo Channel number, EPG will have
	 * to mention the identifier type too while setting the Service Identifier.
	 * The identifier types can be {@link #IDENTIFIER_TYPE_SERVICE_ID} or
	 * {@link #IDENTIFIER_TYPE_PSEUDO_CH_NUM}
	 *
	 * @param svcIdentifier
	 * @param type. </br>Service identifier of the Custom service tuning to
	 *            which we will suffice the purpose. Service Identifier type can
	 *            be either {@link #IDENTIFIER_TYPE_SERVICE_ID} or
	 *            {@link #IDENTIFIER_TYPE_PSEUDO_CH_NUM} if the first
	 *            parameter(svcIdentifier) is service ID or pseudo channel
	 *            number respectively.
	 *
	 * @throws IllegalArgumentException. IllegalArgumentException
	 *             When identifier type is {@link #IDENTIFIER_TYPE_SERVICE_ID},
	 *             exception is thrown on passing a svcIdentifier less than or
	 *             equal to 0. </br> When identifier type is
	 *             {@link #IDENTIFIER_TYPE_PSEUDO_CH_NUM}, exception is thrown
	 *             on passing a svcIdentifier less than 0
	 *
	 */
	void setServiceIdentifier(final int svcIdentifier, final byte type);

	/**
	 * Method to get the service identifier set earlier by EPG. ServIdentifer
	 * can be either Service ID for {@link #PURPOSE_DSMCC_SVC_LIST_AQUISITION})
	 * purpose or Pseudo Channel number for other purposes .
	 *
	 * @return servIdentifier
	 */
	int getServiceIdentifier();

	/**
	 * Method to get the locator of the Custom Service. Once EPG sets the service
	 * identifier, Engine will create a locator out of it and EPG can get that
	 * locator with this method.
	 *
	 * @return Locator Locator of the Custom service.
	 * @throws InvalidLocatorException
	 *             When locator is null i.e, when EPG tries to get the locator
	 *             of the Custom Service object without setting the service
	 *             identifier.
	 */
	Locator getLocator() throws InvalidLocatorException;

	/**
	 * Method to get the purpose of the Custom Service. Purpose of the custom
	 * service can be {@link #PURPOSE_ILLEGAL} or
	 * {@link #PURPOSE_DSMCC_SVC_LIST_AQUISITION}
	 *
	 * @return purpose. Returns {@link #PURPOSE_ILLEGAL} or
	 *         {@link #PURPOSE_DSMCC_SVC_LIST_AQUISITION} according to the
	 *         purpose of the Custom service object.{@link #PURPOSE_ILLEGAL}
	 *         will be returned when purpose of the Custom Service object is not
	 *         valid/legal. On creation of a dummy Custom service object, Engine
	 *         will set the purpose to be {@link #PURPOSE_ILLEGAL}.
	 */
	int getPurpose();
}

