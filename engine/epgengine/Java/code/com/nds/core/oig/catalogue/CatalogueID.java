//[FEATURE_IP_OIG_CLIENT_START]//

/*******************************************************************************
 * CatalogueIDResponse.java, bharathm Sep 24, 2007,3:24:52 PM
 *
 * Copyright (c) 2005 - 2007 : NDS India Ltd
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS India Ltd. without whose
 * prior written permission its contents must not be published, adapted or
 * reproduced in any form or disclosed or issued to any third party.
 *
 ******************************************************************************/
package com.nds.core.oig.catalogue;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Response;
import com.nds.core.oig.util.ByteReader;

/**
 * @author bharathm
 *
 */
public class CatalogueID implements Response{
	private static short catalogueID;
	
	public CatalogueID(byte[] responseBytes) {
			parse(responseBytes);
	}
	private void parse(byte[] data){
		final ByteReader reader = new ByteReader(data, 0);
		catalogueID = reader.readShort();
	}
	
	public short getCatalogueID(){
		return catalogueID;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_CATALOGUE_ID;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//

