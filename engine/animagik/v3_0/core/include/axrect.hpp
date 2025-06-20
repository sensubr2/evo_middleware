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
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  To create a rect class
*  File Name           :  axrect.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/
#ifndef __AX_RECT_HPP__
#define __AX_RECT_HPP__

class AXRect : public AXBase
{
    public:
        /*Default constructor to initialize its members to "0"*/
        AXRect()
        {
            this->x = 0;
            this->y = 0;
            this->width = 0;
            this->height = 0;
        }


        /*Parameterized constructor to initialize its members*/
        AXRect(AX_INT32 startX, AX_INT32 startY, AX_INT32 width, AX_INT32 height)
        {
            this->x = startX;
            this->y = startY;
            this->width = width;
            this->height = height;
        }

        /*Constructor to initialize through AX_RECT*/
        AXRect(AX_RECT rect)
        {
            this->x = rect.x;
            this->y = rect.y;
            this->width = rect.width;
            this->height = rect.height;
        }

        AX_INT32 x;
        AX_INT32 y;
        AX_INT32 width;
        AX_INT32 height;
};

#endif /* !__AX_RECT_HPP__ */

