//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;

/**
 *
 * This class holds the attributes that are required to form credit list request
 * to OIG server.
 *
 */
public final class CreditListRequest extends ListRequest {

	// Credit classification to filter responses. If zero, then no
	// classification filtering.
	private int creditClassificationId;

	private byte creditType = OIGConstants.CREDIT_TYPE_PERSON;

	// Reference to locator
	private Credit locator;

	// ISO 639 language code - used to filter keyword text data by language.
	private String languageCode = "eng";

	/**
	 * Resets all attributes to default.
	 *
	 */
	public void reset() {
		creditClassificationId = 0;
		creditType = OIGConstants.CREDIT_TYPE_PERSON;
		locator = null;
		skipCount = 0;
		privateData = null;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.oig.vod.Request#getRequestBytes()
	 */
	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write Classification ID
		writer.writeShort((short) creditClassificationId);
		// direction 1 bit (MSB) , credit type 4 bits and 3 bits RFU.
		// So left shift the direction by seven bits.
		final byte d = (byte) (direction << 7 & 0x80);
		// Left shift the creditType by 3 bits
		final byte c = (byte) (creditType << 3 & 0x7F);
		// Last three bits should be RFU and set to 1 so 'OR' with 7 (111)
		final byte b = (byte) (d | c | 0x07);
		writer.writeByte(b);
		// If locator is null then write the locator classification id to 0.
		if (locator == null) {
			writer.writeShort((short) 0);
		} else {
			// First write locator classification id
			writer.writeShort(locator.getClassificationID());
			// Check the credit type and write data accordingly
			if (creditType == OIGConstants.CREDIT_TYPE_PERSON) {
				writePersonCreditData(writer);
			} else if (creditType == OIGConstants.CREDIT_TYPE_CHARACTER) {
				writeCharacterCreditData(writer);
			} else if (creditType == OIGConstants.CREDIT_TYPE_ORGANISATION) {
				writeOrganisationCreditData(writer);
			}
		}
		// Write language code - 3 bytes
		writer.writeBytes(languageCode.getBytes(), 3);
		// Write the skip count
		writer.writeByte((byte) skipCount);
		// Write the count
		writer.writeByte((byte) getCount());
		// write private data length and private data
		if (privateData != null && privateData.length > 0) {
			writer.writeByte((byte) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeByte((byte) 0);
		}
		final byte bytes[] = writer.getBytes();
		writer.close();
		return bytes;
	}

	// This method converts the person credit data into bytes and writes to the
	// writer
	private void writePersonCreditData(ByteWriter writer) {
		final PersonCredit pCredit = (PersonCredit) locator;
		// Person family name
		if (pCredit.getFamilyName() != null
				&& pCredit.getFamilyName().length() > 0) {
			// One bit is rfu and 7-bits are length of the family name
			writer.writeByte((byte) pCredit.getFamilyName().length());
			writer.writeBytes(pCredit.getFamilyName().getBytes(), pCredit
					.getFamilyName().length());
		} else {
			// One bit is rfu and rest zero bits
			writer.writeByte((byte) 0);
		}
		// Person given name
		if (pCredit.getGivenName() != null
				&& pCredit.getGivenName().length() > 0) {
			// One bit is rfu and 7-bits are length of the name
			writer.writeByte((byte) pCredit.getGivenName().length());
			writer.writeBytes(pCredit.getGivenName().getBytes(), pCredit
					.getGivenName().length());
		} else {
			// One bit is rfu and rest zero bits
			writer.writeByte((byte) 0);
		}

		// Title
		if (pCredit.getTitle() != null && pCredit.getTitle().length() > 0) {
			// 0xE0 is equivalent to 1110 0000 (first 3 bits are set
			final byte byteRFU = (byte) 0xE0;
			// 3 bits are rfu and 5-bits are length of the title name
			writer.writeByte((byte) (byteRFU | (byte) pCredit.getTitle()
					.length()));
			writer.writeBytes(pCredit.getTitle().getBytes(), pCredit.getTitle()
					.length());
		} else {
			// 3 bits are rfu and 5-bits are length of the title name
			writer.writeByte((byte) (0xE0));
		}
	}

	// This method converts the character credit data into bytes and writes to
	// the writer
	private void writeCharacterCreditData(ByteWriter writer) {
		final CharacterCredit cCredit = (CharacterCredit) locator;
		// Person family name
		if (cCredit.getFamilyName() != null
				&& cCredit.getFamilyName().length() > 0) {
			// One bit is rfu and 7-bits are length of the family name
			writer.writeByte((byte) cCredit.getFamilyName().length());
			writer.writeBytes(cCredit.getFamilyName().getBytes(), cCredit
					.getFamilyName().length());
		} else {
			// One bit is rfu and rest zero bits
			writer.writeByte((byte) 0);
		}
		// Person given name
		if (cCredit.getGivenName() != null
				&& cCredit.getGivenName().length() > 0) {
			// One bit is rfu and 7-bits are length of the name
			writer.writeByte((byte) cCredit.getGivenName().length());
			writer.writeBytes(cCredit.getGivenName().getBytes(), cCredit
					.getGivenName().length());
		} else {
			// One bit is rfu and rest zero bits
			writer.writeByte((byte) 0);
		}

		// Title
		if (cCredit.getTitle() != null && cCredit.getTitle().length() > 0) {
			// 0xE0 is equivalent to 1110 0000 (first 3 bits are set
			final byte byteRFU = (byte) 0xE0;
			// 3 bits are rfu and 5-bits are length of the title name
			writer.writeByte((byte) (byteRFU | (byte) cCredit.getTitle()
					.length()));
			writer.writeBytes(cCredit.getTitle().getBytes(), cCredit.getTitle()
					.length());
		} else {
			// 3 bits are rfu and 5-bits are length of the title name
			writer.writeByte((byte) (0xE0));
		}
	}

	// This method converts the organisation credit data into bytes and writes
	// to the writer
	private void writeOrganisationCreditData(ByteWriter writer) {
		// 7 - bits are RFU and 9 bits are organisation name length
		// 0xFE00 is equivalent to 1111 1110 0000 0000
		final short shortRFU = (short) 0xFE00;
		final OrganisationCredit oCredit = (OrganisationCredit) locator;
		if (oCredit.getOrganisationName() != null
				&& oCredit.getOrganisationName().length() > 0) {
			writer.writeShort((short) (shortRFU | (short) oCredit
					.getOrganisationName().length()));
			writer.writeBytes(oCredit.getOrganisationName().getBytes(), oCredit
					.getOrganisationName().length());
		} else {
			// Write 7 bits RFU and 9 bits 0
			writer.writeShort((short) (0xFE00));
		}
	}

	/**
	 * <p>Returns the credit type filter</p>
	 * 0 = person<br>
	 * 1 = character<br>
	 * 2 = organisation<br>
	 *
	 * @return credit type
	 */
	public byte getCreditType() {
		return creditType;
	}

	/**
	 * <p>Sets the credit type filter</p>
	 * 0 = person<br>
	 * 1 = character<br>
	 * 2 = organisation<br>
	 *
	 * @param creditType
	 */
	public void setCreditType(byte creditType) {
		this.creditType = creditType;
	}

	/**
	 * Returns the ISO 639 language code - used to filter keyword text data by
	 * language.
	 *
	 * @return languageCode
	 */
	public String getLanguageCode() {
		return languageCode;
	}

	/**
	 * Sets the ISO 639 language code - used to filter keyword text data by
	 * language.
	 *
	 * @param languageCode
	 */
	public void setLanguageCode(String languageCode) {
		this.languageCode = languageCode;
	}

	/**
	 * Returns the locator that will be used as seed for search.
	 *
	 * @return locator
	 */
	public Credit getLocator() {
		return locator;
	}

	/**
	 * Sets the seed to start search from
	 *
	 * @param locator
	 */
	public void setLocator(Credit locator) {
		this.locator = locator;
	}

	/**
	 * Returns the private data
	 *
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Returns Credit classification that will be used to filter responses. If
	 * zero, then no classification filtering.
	 *
	 * @return credit classification id
	 */
	public int getclassificationID() {
		return creditClassificationId;
	}

	/**
	 * Sets the Credit classification to filter responses. If zero, then no
	 * classification filtering.
	 *
	 * @param creditClassificationId
	 */
	public void setClassificationID(int creditClassificationId) {
		this.creditClassificationId = creditClassificationId;
	}

	/** Gives type.
	 *
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_CREDIT_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
