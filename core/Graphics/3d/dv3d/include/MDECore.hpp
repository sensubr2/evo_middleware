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
*  File Name           :  MDECore.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _MDECORE_H
#define _MDECORE_H

#include "mde/mde.h"
#include "dv3ddefines.h"

/* Bonnie :- It is better to have a inheritance hierarchy - MDECore inheriting from Core. 
* Where Core offers interfaces to create system backend, rendering context, filesystem, proxy and timer. 
* In future, if there is going to be a different engine, then it can inherit from the Core and override the Core
* interfaces making it easier to expand.
*/


class MDECore
{
	public:
		MDE::System* m_System;
		MDE::Context* m_MaliContext;
		MDE::FileSystem* m_FileSystem;
		MDE::Proxy* m_Proxy;
		MDE::Timer* m_Timer;


		MDECore();
		~MDECore();
		DV3D_STATUS init(char* assetsDirectoryName);
		void createSystem(void);
		DV3D_STATUS destroy();

};

#endif // _MDECORE_H