/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Bluetooth extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.bluetooth
 *  File Name           :  AdapterProperties.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Adapter Properties Constants for Bluetooth Adapter
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

public interface AdapterProperties {
	static final int ADAPTOR_PROPERTY_FRIENDLY_NAME = 0;
	static final int ADAPTOR_PROPERTY_POWERED = 1;
	static final int ADAPTOR_PROPERTY_DISCOVERABLE = 2;
	static final int ADAPTOR_PROPERTY_PAIRABLE = 3;
	static final int ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT = 4;
	static final int ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT = 5;
}
//[FEATURE_BLUETOOTH_END]//