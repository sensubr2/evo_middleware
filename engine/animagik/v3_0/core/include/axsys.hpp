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
*  Description	       :  Initilisation module of the animagik
*  File Name           :  axinit.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/

/*Forward Declaration*/
class AXAbstractAnimation;
class AXClient;
class AXHost;
/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Pointer Prototype Name : ANIMATION_STATUS_CALLBACK	                                                                *
 *                                                                                                                                  *
 *  Description   : API called by AX, when there is change in Animation object state                                             *
 *  Parameters    :                                                                                                             *
 *                  1>  AX_ANIMATIOM_TAG animation_tag	: Tag to a particular animation object                                     *
 *                  2>  AX_OBJECT_STATE animation_state : Current state of the animation object                                 *
 *                  3>  AX_BOOL auto_status_update      : Flag to determine if status update is done automatically by Animagik  *
 *                                                                                                                                *
 *  Returns       : No return value	                                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/

class AXSys
{
    public:
        /*Host Interface to blit the animation*/
        static AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList;

        /*Callback for the application*/
        static AX_STATUS_CALLBACK pfAnimationStatusUpdate;

        /*Gfx malloc API*/
        static AX_FUNPTR_MALLOC pfMalloc;

        /*Gfx free API*/
        static AX_FUNPTR_FREE pfFree;

        /* Animation objects need to be protected from concurrent access.
         * The protection mechanism should allow mutual exclusion.
         * The function allowes to gain exclusive access of animation instances.
         */
        static AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock;
        static AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock;

        /*Get the current time*/
        static AX_FUNPTR_GET_CURRENT_OS_TIME pfOSTime;

        /*Get the destination output param*/
        static AX_FUNPTR_GET_DESTINATION_PARAMS pfGetDestOutRect;

        /*
         * Instance of the animation engine.
         * Singleton method.
         */
        static AXSys* getInstance();

        /*Set the animation initialisation params*/
        AX_ERROR_CODE setInitParam(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                                    AX_STATUS_CALLBACK pfAnimationStatusUpdate,
                                    AX_FUNPTR_MALLOC pfMalloc,
                                    AX_FUNPTR_FREE pfFree,
                                    AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                                    AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                                    AX_UINT32 maxNoOfClients,
                                    AX_BOOL isSharedSurfaceModel,
                                    AX_BOOL isClearBufRequired);


        AX_ERROR_CODE setInitParam(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                                    AX_STATUS_CALLBACK pfAnimationStatusUpdate,
                                    AX_FUNPTR_MALLOC pfMalloc,
                                    AX_FUNPTR_FREE pfFree,
                                    AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                                    AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                                    AX_UINT32 maxNoOfClients,
                                    AX_BOOL isSharedSurfaceModel,
                                    AX_BOOL isClearBufRequired,
                                    AX_FUNPTR_GET_DESTINATION_PARAMS pfGetDestOutRect);
                            

        /*Host render it depends on the "isSharedSurfaceModel"*/
        AXHost* getHostRender();

        /*Maximum no of client configured by the Host */
        AX_UINT32 getMaxNoOfClientSupported();

        /*
         * Whether to clear previous Animation frames or not.
         * If AX_TRUE, then Animagik will clear the previous Animation frames before rendering the new Animation frame set.
         * If AX_FALSE, then it's the Graphics components responsibility to clear the previous dirty rect area,
         * before requesting for next set of frames to render (i.e before calling "APIAXSys_RenderAnimationObjects()").
         */
        AX_BOOL isClearAnimBufRequired();

        /*Set the animation callback for the user*/
        static AX_ERROR_CODE setAnimStatusCallback(AX_STATUS_CALLBACK pfAnimationStatusUpdate);

        /*Set the animation callback for the user*/
        AX_ERROR_CODE setOSFunctionality(AX_FUNPTR_GET_CURRENT_OS_TIME pfOSTime);

        /*Destructor*/
        ~AXSys();

        /*Method to create the animation client*/
        static AX_CLIENT_HANDLE createClient();

        static void destroyClient(AX_CLIENT_HANDLE clientHndl);
        /*Method to set the animation destination*/
        static AX_ERROR_CODE setAnimDestination(AXImage destination);

        /*Method to get the animation destination*/
        static AXImage getAnimDestination();

    private:
        /*Singleton class*/
        static AXSys animInit;

        /*
         * If the animation plane provided is shared by Application,
         * then Animagik would take care of not to clear areas other than animated area.
         * i.e the optimization of clearing all previous frames with unioned rectangle will be disabled.
         * Note: Animagik will take care of the area where the animation is happening.
         * So Application has to ensure that there is no overlap of Animation object and OSD content.
         */
        AX_BOOL isSharedSurfaceModel;

        /*
         * Whether to clear previous Animation frames or not.
         * If AX_TRUE, then Animagik will clear the previous Animation frames before rendering the new Animation frame set.
         * If AX_FALSE, then it's the Graphics components responsibility to clear the previous dirty rect area,
         * before requesting for next set of frames to render (i.e before calling "APIAXSys_RenderAnimationObjects()").
         */
        AX_BOOL isClearBufReqd;

        /*Render functionality*/
        AXHost *render;

        /*Floating animation plane*/
        AXImage defaultDestination;

        /*Maximum no of client configured by the Host */
        AX_UINT32 maxNoOfClients;

        /*List of client */
        AXClient **clientList;

        /*Private Constuctor to avoid initialisation by user*/
        AXSys();

};

