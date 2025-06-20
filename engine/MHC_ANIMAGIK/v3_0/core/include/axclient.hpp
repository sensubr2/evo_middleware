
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
*  Description	       :  Client Related Interfacing
*  File Name           :  axclient.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/


#ifndef __CLIENT_HXX__
#define __CLIENT_HXX__

class AXRenderView;
class AXSys;

class AXClient : public AXBase
{
    private:
        AXRenderView* renderView;
        AXRect currentDirtyRect;
        AXRect prevDirtyRect;
        AX_BOOL isActiveAnimAvailable;

    public:
        AXSys *axSys;

        /*Constructor for the client context*/
        AXClient();

        /*Destructor*/
        ~AXClient();

        /*Method to get the render view*/
        AXRenderView* getRenderView();

        /*Method to get the calculated dirty rect*/
        AXRect getCurrentDirtyRect();

        /*Method to get the calculated previous cycle dirty */
        AXRect getPrevDirtyRect();

        /*Method to set the calculated current dirty */
        void setCurrentDirtyRect(AXRect dirtyRect);

        /*Method to set the calculated previous dirty */
        void setPrevDirtyRect(AXRect dirtyRect);

        /*
         * Method to get whether any active animation is available for this client
         * Has to be called after AXHost_AdvanceRefreshCycle()
         */
        AX_BOOL hasActiveAnimation();

        /*Method to set that active animation is available*/
        void setAnimDirty();

        /*Method to reset the active animation status*/
        void resetAnimDirty();
};

#endif /*!__CLIENT_HXX__*/


