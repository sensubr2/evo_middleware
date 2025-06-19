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
 *  File Name           :  EngineManagerRepositery.java
 *  Author              :  Kumar Vishal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core;

import java.util.Vector;

/*
 * Singleton Class which contains all the Manager classes implementing the {@linkcom.nds.core.IEngineManager}
 * This class should not be used from outside the EPGEngine code as the cleaning & 
 * registration of listeners are intrinsic to the EPGEngine  
 * StreamManagerImpl is the example for this implementation as it add to the repository in the constructor
 * On shutdown the clean method is called on StreamManagerImpl which in-turn call clean
 * where it remove all the listener from the inner class handler & unregister the reference from Core as well 
 * 
 */
public class EngineManagerRepository {

	/*
	 * the instance for {@link com.nds.core.EngineManagerRepository}
	 */
	private static EngineManagerRepository _instance;

	/*
	 * Collection for the IEngineManager
	 */
	private Vector iEngineMgrVector;

	private EngineManagerRepository() {
		iEngineMgrVector = new Vector();
	}

	/*
	 * This is used to retrieve the one-and-only EngineManagerRepositery . Any
	 * invocation of this method will return the same instance
	 */
	public static EngineManagerRepository getInstance() {
		if (_instance == null) {
			_instance = new EngineManagerRepository();
		}
		return _instance;
	}

	/*
	 * This method provides the API to register Manager
	 * @param manager
	 */
	public void add(IEngineManager manager) {
		if (manager != null && !iEngineMgrVector.contains(manager)) {
			iEngineMgrVector.addElement(manager);
		}
	}

	/*
	 * This method calls all the IEngineManager implementor in the collection,
	 * to the clean up activity on ITV launch
	 */
	public void cleanAll() {
		for (int i = 0; i < iEngineMgrVector.size(); i++) {
			IEngineManager manager = (IEngineManager) iEngineMgrVector
					.elementAt(i);
			manager.clean();
		}
	}

}
