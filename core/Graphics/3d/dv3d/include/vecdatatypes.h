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
*  Description	       :  Base class for vector data types
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _VECDATATYPES_HPP
#define _VECDATATYPES_HPP

class vec4
{
	public:
		float x;
		float y;
		float z;
		float w;

		vec4()
			:x(0), y(0), z(0),w(0)
		{
		}

		vec4(float vx, float vy, float vz, float vw)
			:x(vx),
			 y(vy),
			 z(vz),
			 w(vw)
		{
		
		}
};

class vec3
{
	public:
		float x;
		float y;
		float z;

		vec3()
			:x(0), y(0), z(0)
		{
		}

		vec3(float vx, float vy, float vz)
			:x(vx),
			 y(vy),
			 z(vz)
		{
		
		}
};


class vec2
{
	public:
		float x;
		float y;

		vec2()
			:x(0),y(0)
		{
		}

		vec2(float vx, float vy)
			:x(vx),
			 y(vy)
		{
		
		}
};



#endif //_VECDATATYPES.HPP

