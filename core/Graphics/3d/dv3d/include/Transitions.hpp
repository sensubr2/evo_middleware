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
*  Description	       :  Base class for dynamic effects
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _TRANSITIONS_HPP
#define _TRANSITIONS_HPP

#include "EffectConfig.hpp"

class Transitions
{
	public:
		Transitions()
		{
		}
		virtual ~Transitions()
		{
		}
		virtual void Configure(EffectConfig *config) = 0;
		virtual void Render(float fElapsedTime) = 0;
		void SetTexture(GLuint texID)
		{
			mTexId = texID;
		}

	public:
		GLuint mTexId;
};


#endif //_TRANSITIONS_HPP

