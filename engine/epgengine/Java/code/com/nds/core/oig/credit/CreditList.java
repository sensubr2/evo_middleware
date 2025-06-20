/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig.credit								*
 *  File Name           :  CreditList.java 										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class is list class of different credit .		*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds list of Credit objects.
 * 
 */
public final class CreditList extends OIGResponseList {
	public CreditList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (response & 0x80) >>> 7;
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the next byte (in which last 4 bits) that indicates credit type
		final int creditType = reader.readByte() & 0x0F;

		final int numOfCredits = reader.readByte();
		if (numOfCredits > 0) {
			elements = new Vector(numOfCredits);
		}
		for (int i = 0; i < numOfCredits; i++) {
			// Read classification id
			final short id = reader.readShort();
			if (creditType == OIGConstants.CREDIT_TYPE_PERSON) {
				final PersonCredit credit = new PersonCredit();
				preparePersonCredit(reader, credit, id);
				elements.addElement(credit);
			} else if (creditType == OIGConstants.CREDIT_TYPE_CHARACTER) {
				final CharacterCredit credit = new CharacterCredit();
				prepareCharacterCredit(reader, credit, id);
				elements.addElement(credit);
			} else {
				final OrganisationCredit credit = new OrganisationCredit();
				prepareOrganisationCredit(reader, id, credit);
				elements.addElement(credit);
			}
		}
	}

	private static void prepareOrganisationCredit(ByteReader reader, short id,
			OrganisationCredit credit) {
		credit.setClassificationID(id);
		// Read the length of the organisation name
		final int len = reader.readShort() & 0x1FF;
		// If the length is non zero then read the organisation name and set it
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setOrganisationName(new String(b));
		}
		// Read the private data length
		final int priDataLength = reader.readByte();
		// If the private data length is > 0 then read the private data
		if (priDataLength > 0) {
			final byte b[] = new byte[priDataLength];
			reader.read(b);
			credit.setPrivateData(b);
		}
	}

	private static void preparePersonCredit(ByteReader reader,
			PersonCredit credit, short id) {
		credit.setClassificationID(id);
		// Read length of family name
		int len = reader.readByte();
		// If length is non zero then read family name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setFamilyName(new String(b));
		}
		// Read length of given name
		len = reader.readByte();
		// If length is non zero then read given name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setGivenName(new String(b));
		}
		// Read length of title
		len = reader.readByte() & 0x1F;
		// If length is non zero then read given name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setTitle(new String(b));
		}
		// Read private data
		final int priDataLength = reader.readByte();
		// If the private data length is > 0 then read the private data
		if (priDataLength > 0) {
			final byte b[] = new byte[priDataLength];
			reader.read(b);
			credit.setPrivateData(b);
		}
	}

	private static void prepareCharacterCredit(ByteReader reader,
			CharacterCredit credit, short id) {
		credit.setClassificationID(id);
		// Read length of family name
		int len = reader.readByte();
		// If length is non zero then read family name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setFamilyName(new String(b));
		}
		// Read length of given name
		len = reader.readByte();
		// If length is non zero then read given name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setGivenName(new String(b));
		}
		// Read length of title
		len = reader.readByte() & 0x1F;
		// If length is non zero then read given name
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			credit.setTitle(new String(b));
		}
		// Read private data
		final int priDataLength = reader.readByte();
		// If the private data length is > 0 then read the private data
		if (priDataLength > 0) {
			final byte b[] = new byte[priDataLength];
			reader.read(b);
			credit.setPrivateData(b);
		}
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last Credit as the locator.
	 * 
	 * @return response state
	 */
	public boolean isResponseComplete() {
		return responseComplete;
	}

	/**
	 * Returns the type of response.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_CREDIT_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
