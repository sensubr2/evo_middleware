/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  Dv3 3d Framework
*  Description	       :  Mali core functionalities
*  File Name           :  MDECore.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#include "MDECore.hpp"
#include "mde/mde.h"
#include "davincidebug.h"

using namespace MDE;

MDECore :: MDECore()
{
	m_Timer = NULL;
	m_Proxy = NULL;
	m_FileSystem = NULL;
	m_System = NULL;
	m_MaliContext = NULL;
}

MDECore :: ~MDECore()
{
	destroy();
}

DV3D_STATUS MDECore::destroy()
{
	DBG((CVR_API, MOD_DAL, "Inside MDECore::destroy, : Entry \n"));
	DV3D_STATUS status = DV3D_OK;
	if(m_Timer)
		m_Timer->release();
	
	DBG((CVR_API, MOD_DAL, "Inside ~MDECore, deleted timer  \n"));

	if(m_Proxy)
	{
		delete m_Proxy;
		m_Proxy = 0;
	}

	DBG((CVR_API, MOD_DAL, "Inside ~MDECore, deleted proxy \n"));

	if(m_FileSystem)
	{
		delete m_FileSystem;
		m_FileSystem = 0;
	}

	if(m_System)
	{
		delete m_System;
		m_System = 0;
	}

	if(m_MaliContext)
	{
		delete m_MaliContext;
		m_MaliContext = 0;
	}


	DBG((CVR_API, MOD_DAL, "Inside ~MDECore, deleted system\n"));
	return status;

	

}
void MDECore::createSystem()
{
	if(!m_System)
		m_System = create_system_backend();
}

DV3D_STATUS MDECore :: init(char* assetsDirectoryName)
{
         DV3D_STATUS status = DV3D_ERROR;
	//MDECore::createSystem();
	if(!assetsDirectoryName)
		return DV3D_BADPARAM;
	m_System = create_system_backend();
	if(!m_System)
		return status;
	m_FileSystem = m_System->createFileSystem(assetsDirectoryName);
	if(!m_FileSystem)
		return status;
	m_MaliContext = m_System->createContext(640,376);
	if(!m_MaliContext)
		return status;
	m_Timer = m_System->createTimer();
	if(!m_Timer)
		return status;
	m_Proxy = new Proxy(m_FileSystem, m_MaliContext);
	if(!m_Proxy)
		return status;
	status = DV3D_OK;
	return status;
}