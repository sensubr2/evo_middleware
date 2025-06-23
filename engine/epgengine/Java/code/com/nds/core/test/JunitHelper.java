/* **************************************************************************
 *  Copyright (c) 2014  : Cisco(NDS Ltd.)
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.test
 *  File Name           :  JunitHelper.java
 *  Author              :  CHINNU SAMY
 *  Originated          :
 *
 ******************************************************************************/
package  com.nds.core.test;

public class JunitHelper {
	public static void triggerSelfEvent() {
		natJUnitTriggerSelfEvent();
	}

	public static native int natJUnitTriggerSelfEvent();
}