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
*  Description	       :  Rectangle data type
*  File Name           :  Rect.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#ifndef _RECT_HPP
#define _RECT_HPP

class Rect
{
	public:
		int mX;
		int mY;
		int mWidth;
		int mHeight;

		Rect(int x, int y, int width, int height)
			: mX(x),
			mY(y),
			mWidth(width),
			mHeight(height)
		{
			
		}
};


#endif //_RECT_HPP
