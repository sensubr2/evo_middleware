/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core
 *  File Name           :  IEngineManager.java
 *  Author              :  Kumar Vishal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core;


/*
 *Intent of this interface is to create a Hierarchy of classes on which clean method will be called.
 *All the manager classes or the respective Implementation has to be a singleton class
 */
public interface IEngineManager {
	
	/*
	 * The clean method provides the way to unregister the EPG listeners in case of ITV launch
	 *  & any other clean up activity like cleaning the state of internal object , removing the registration from Core.
	 */
	void clean();
}
