/*****************************************************************************
Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgranim.c
*  Author              :  sarathkumars
*  Originated          :
*
*  Description         :  Animation for showing loading icon 
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.45  $$Author:   amits  $$Date:   Feb 06 2007 16:26:10  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "davinciapi.h"
#include "appmgr.h"
#include "apievent.h"
#include "appmgrevent.h"
#include "apiofs.h"
#include "davinciapi_type.h"
#include "api_dvci.h"
#include "applog.h"
#include "tv_core.h"
#include "appbase.h"
#include "appmgr_mutex.h"
#ifdef FEATURE_ANIMAGIK
#ifdef FEATURE_ANIMAGIK_V3
#include "axtype.h"
#include "axaniminterface.h"
#include "davinciapi.h"
#include "dv3animhost.h"
#include "davinciapi_type.h"
#else
#include "davincianimagik.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_APPMGR_DBG(params)
	#define ANIM_DBG
#else
    #define APPMGR_DBG(params)
#endif


#define APPMGR_MAX_ANIMATIONS   1
#define APPMGR_ANIMATION_FPS    24
#define MAX_LIST_SIZE APPMGR_MAX_ANIMATIONS 
#define ANIMATION_BG_COLOR  0x00000000


#ifdef FEATURE_ANIMAGIK_V3
#define ANIMAGIK_INPUT_IMAGE_SIZE   sizeof(AX_IMAGE_STRUCT)
#define ANIMAGIK_INVALID_ANIM_TAG   NULL
#define INVALID_ANIM_CLIENT_HANDLE  NULL
#define INVALID_ANIMATOR    NULL
#define ANIMATION_LOOP_COUNT    0
#else
#define ANIMAGIK_INPUT_IMAGE_SIZE   sizeof(DavinciFrameAniCfgList)
#define ANIMAGIK_INVALID_ANIM_TAG   -1
#endif

typedef LONG APPMGR_ANIM_ID;

typedef struct __AppManagerAnimation
{
#ifdef FEATURE_ANIMAGIK_V3
    AX_IMAGE_STRUCT *frameAniCfgList;
    AX_ANIMATOR tag;
    AX_EFFECT_LIST effectList;
	void *planeID;
#else
    DavinciFrameAniCfgList *frameAniCfgList;
    DavinciAnimTag tag;
#endif
    SHORT nFrames;
}AppManagerAnimation;

typedef struct __Node
{
    struct Node * next;
    OBJ_TAG tag;
    UBYTE *ptr;
    LONG size;
#ifdef ANIM_DBG
    UBYTE *name;
#endif
}Node;

typedef struct __ListHead
{
    SHORT nNodes;
    Node *head;
    SHORT acquired;
    APPMGR_ANIM_ID animID;
}ListHead;


static AppManagerAnimation *f_appmgr_animation[APPMGR_MAX_ANIMATIONS] = {NULL};
static ListHead f_list[APPMGR_MAX_ANIMATIONS] = {{0}};

APPMGR_ANIM_ID f_animated_loading_icon_tag;

/*List*/
static APPMGR_ANIM_ID f_listQ[MAX_LIST_SIZE] = {0};
static SHORT f_qHead = 0;
static SHORT f_qTail = 0;
static SHORT f_qCount = 0;
/**/

extern STATUS CLIENT_GetAnimatedLoadingIconFiles(_out_ APP_ANIMATED_LOADING_ICON_FILES *file_info);

STATUS APPMGRCreateAnimatedLoadingIcon(void);
STATUS APPMGRDestroyAnimatedLoadingIcon(void);
STATUS APPMGRAnimationOFSHandler(ULONG event, void *payload);
#ifdef FEATURE_ANIMAGIK_V3 /*Cursor plane is only for V3*/
static STATUS CreateAnimationPlane(void  **planeID, ULONG x, ULONG y, ULONG planeWidth, ULONG planeHeight );
#endif
static STATUS CreateLoadingIcon(UBYTE **fileNames, SHORT nFiles, APPMGR_ANIM_ID *animID);
static STATUS UpdateFileListForAnimation(UBYTE **fileNames, SHORT nFiles, APPMGR_ANIM_ID animID);
static STATUS CreateAnimationFromFileList(ListHead *fileList);
static STATUS CreateAnimation(APPMGR_ANIM_ID animID, SHORT x, SHORT y, SHORT w, SHORT h);
static STATUS CreateAnimagikAnimation(APPMGR_ANIM_ID animID, SHORT x, SHORT y, SHORT w, SHORT h);

static STATUS ShowAnimation(APPMGR_ANIM_ID animID);
static STATUS ShowAnimagikAnimation(APPMGR_ANIM_ID animID);

static STATUS HideAnimation(APPMGR_ANIM_ID animID);
static STATUS HideAnimagikAnimation(APPMGR_ANIM_ID animID);

static STATUS DestroyAnimation(APPMGR_ANIM_ID animID);
static STATUS DestroyAnimagikAnimation(APPMGR_ANIM_ID animID);

static void AddNodeToList(ListHead *lst, OBJ_TAG tag);
static Node *GetNodeFromList(ListHead *lst, OBJ_TAG tag);
static STATUS EmptyList(ListHead *lst);
static ListHead *GetFileList(APPMGR_ANIM_ID animID);
static STATUS QInsert(APPMGR_ANIM_ID animID);
static ListHead *QDelete(void);
static ListHead *QTail(void);


/*****************************************************************************
*
* Function Name :  APPMGRCreateAnimatedLoadingIcon
*
* Description      : 	Creates an animated loading icons for engine
*
* Argumants       : 	Nil

* Returns           : 	OK - Request registered for configuration. Configuration will be complete only after acquiring all the image files.
*				ERROR - Could not configure animation
*****************************************************************************/

STATUS APPMGRCreateAnimatedLoadingIcon()
{
    STATUS status = ERROR;
    APP_ANIMATED_LOADING_ICON_FILES fileInfo = {0};
    APPMGR_ENTRY_DBG((" APPMGRCreateAnimatedLoadingIcon"));

    status = CLIENT_GetAnimatedLoadingIconFiles(&fileInfo);
//    status = APPMGRInvokeOperation(APPMGR_CB_GET_ANIMATED_LOADING_ICON_FILES, &fileInfo);
    if(status == OK)
    {
        status = CreateLoadingIcon(fileInfo.files, fileInfo.number_of_files, &f_animated_loading_icon_tag);
    }
    APPMGR_EXIT_DBG((" APPMGRCreateAnimatedLoadingIcon "));
    return status;
}

static STATUS CreateLoadingIcon(UBYTE **fileNames, SHORT nFiles, APPMGR_ANIM_ID *animID)
{
    STATUS status = ERROR;
    LONG slot = 0;
    APPMGR_ENTRY_DBG((" CreateLoadingIcon"));
    while(slot  < APPMGR_MAX_ANIMATIONS )
    {
        if(f_appmgr_animation[slot] == NULL)
        {
            f_appmgr_animation[slot] = APIMalloc(sizeof(AppManagerAnimation));
            if(f_appmgr_animation[slot] != NULL)
            {
                memset(f_appmgr_animation[slot], 0, sizeof(AppManagerAnimation));
                f_appmgr_animation[slot]->frameAniCfgList = APIMalloc(ANIMAGIK_INPUT_IMAGE_SIZE * nFiles);
                if(f_appmgr_animation[slot]->frameAniCfgList != NULL)
                {
                    memset(f_appmgr_animation[slot]->frameAniCfgList, 0, ANIMAGIK_INPUT_IMAGE_SIZE);
                    *animID = slot;
                    f_appmgr_animation[slot]->tag = ANIMAGIK_INVALID_ANIM_TAG;
                    f_appmgr_animation[slot]->nFrames = -1;
                    status = UpdateFileListForAnimation(fileNames, nFiles, slot);
                }
            }
            if(status != OK)
            {
                if(f_appmgr_animation[slot]->frameAniCfgList != NULL)
                {
                    APIFree(f_appmgr_animation[slot]->frameAniCfgList);
                }
                if(f_appmgr_animation[slot] != NULL)
                {
                    APIFree(f_appmgr_animation[slot]);
                    f_appmgr_animation[slot] = NULL;
                }
            }
            else
            {
                QInsert(slot);
            }
            break;
        }
        slot ++;
    }
    APPMGR_EXIT_DBG((" CreateLoadingIcon status = %d",status ));
    return status;
}


static STATUS UpdateFileListForAnimation(UBYTE **fileNames, SHORT nFiles, APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    ListHead *lst = NULL;
    LONG i = 0;
    OBJ_TAG  fileTag=0;
#ifdef ANIM_DBG
    Node *node = NULL;
#endif
    APPMGR_ENTRY_DBG((" UpdateFileListForAnimation"));
    lst = GetFileList(animID);
    lst->nNodes = 0;
    lst->animID = animID;
    for (i = 0; i < nFiles; i++)
    {
        if(APIOfsObjectOpen ((UBYTE *)fileNames[i], (UBYTE *)"r", 0, &fileTag) == OK)
        {
            AddNodeToList(lst, fileTag);
        #ifdef ANIM_DBG
            APPMGR_DBG(("Requested for File = %s \n", fileNames[i]));
            node = GetNodeFromList(lst, fileTag);
            node->name = fileNames[i];
        #endif
            status = OK;
        }
        else
        {
            APPMGR_DBG(("APPMGRUpdateFileListForAnimation: Error in reqesting file = %s \n", fileNames[i]));
        }
    }
    if(status == ERROR)
    {
        EmptyList(lst);
    }
    APPMGR_EXIT_DBG((" UpdateFileListForAnimation status = %d",status ));
    return status;
}


STATUS APPMGRAnimationOFSHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    Node *node = NULL;
    ListHead *fileList = NULL;
    PL_OFS_OBJECT_ACQUIRED	*pl = NULL;

    APPMGR_ENTRY_DBG((" APPMGRAnimationOFSHandler"));
    pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    fileList = QTail();	
    if(pl != NULL && fileList != NULL)
    {
        node = GetNodeFromList(fileList, pl->object_tag);
        if(node != NULL)
        {
            fileList->acquired ++;
            switch(event)
            {
                case EV_OFS_OBJECT_ACQUIRED:
                        node->ptr = pl->obj_ptr;
                        node->size = pl->object_size;
                    #ifdef ANIM_DBG
                        APPMGR_DBG(("APPMGROFSHandler: Acquired file = %s \n", node->name));
                    #endif
                        break;

                case EV_OFS_OBJECT_NOT_ACQUIRED:
                        node->ptr = NULL;
                        node->size = 0;
                    #ifdef ANIM_DBG
                        APPMGR_DBG(("APPMGROFSHandler:Not Acquired file = %s \n", node->name));
                    #endif
                        break;
            }
            if(fileList->nNodes == fileList->acquired)
            {
                if(CreateAnimationFromFileList(fileList) == ERROR)
                {
                    APPMGR_DBG(("APPMGROFSHandler: Config failed"));
                    DestroyAnimation(fileList->animID);
                }

		        EmptyList(fileList); 
                QDelete();/*Finished with config*/
            }
        status = OK;
        }
    }

    APPMGR_EXIT_DBG((" APPMGRAnimationOFSHandler status = %d",status ));
    return status;
}



static STATUS CreateAnimationFromFileList(ListHead *fileList)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;
    Node *current = NULL;
    SHORT i = 0;
    LONG height, width = 0;
    LONG slot = -1;
    AppManagerAnimation *appmgr_animation = NULL;

    APPMGR_ENTRY_DBG((" CreateAnimationFromFileList"));
    slot = fileList->animID;
    appmgr_animation = f_appmgr_animation[slot];
    current = fileList->head;
    while(current != NULL)
    {
        if(current->ptr != NULL)
        {
            if(APIDavinci_CreateCanvasFromImageData( (UBYTE*) "DYNAMIC_MEMORY", current->ptr, current->size, &canvas ) == ERR_DAVINCI_OK)
            {
               if(APIDavinci_GetRealCanvasDimensions(canvas, &width, &height) == ERR_DAVINCI_OK)
               {
               #ifdef FEATURE_ANIMAGIK_V3
                    appmgr_animation->frameAniCfgList[i].bitmapWidth = width;
                    appmgr_animation->frameAniCfgList[i].bitmapHeight = height;
                    appmgr_animation->frameAniCfgList[i].pixelFormat=0;
                    appmgr_animation->frameAniCfgList[i].bitmap = canvas;
                    appmgr_animation->frameAniCfgList[i].userData = NULL;
               #else
                    appmgr_animation->frameAniCfgList[i].srcCanvas = canvas;
               #endif
                    appmgr_animation->frameAniCfgList[i].inputRect.height = (SHORT)height;
                    appmgr_animation->frameAniCfgList[i].inputRect.width = (SHORT)width;
                   appmgr_animation->frameAniCfgList[i].inputRect.x = 0;
                    appmgr_animation->frameAniCfgList[i].inputRect.y = 0;
                    i++;
                    status = OK;
               }
            }
        else
        {
            APPMGR_DBG(("ConfigureAnimationFromFileList: Error in creating canvas"));
        }
        APIOfsObjectClose (current->tag);
    }
    current = (Node *)current->next;
    }
    appmgr_animation->nFrames = i; /*No of successfully created canvases*/
    if(status == OK)
    {
        status = CreateAnimation(slot, -1, -1 ,width, height);
    }

    APPMGR_EXIT_DBG((" CreateAnimationFromFileList status = %d",status ));
    return status;
}


static STATUS CreateAnimation(APPMGR_ANIM_ID animID, SHORT x, SHORT y, SHORT w, SHORT h)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" CreateAnimation"));
    if(animID >=0 && animID < APPMGR_MAX_ANIMATIONS &&
        f_appmgr_animation[animID] != NULL && f_appmgr_animation[animID]->nFrames != -1 &&
        f_appmgr_animation[animID]->tag == ANIMAGIK_INVALID_ANIM_TAG)
    {
        if(x < 0 || y < 0)
        {
            /*position at the middle of the screen*/
            x = (APIDavinci_GetCurrentOSDWidth() >> 1) - (w >> 1);
            y = (APIDavinci_GetCurrentOSDHeight() >> 1) - (h >> 1);
        }
        status = CreateAnimagikAnimation(animID, x, y, w, h);
    }
    else
    {
        APPMGR_DBG(("APPMGRCreateAnimation: Invalid animation ID \n"));
    }
    APPMGR_EXIT_DBG((" CreateAnimation status = %d",status ));
    return status;
}


#ifdef FEATURE_ANIMAGIK_V3 

static STATUS CreateAnimationPlane(void  **planeID, ULONG x, ULONG y, ULONG planeWidth, ULONG planeHeight )
{
    STATUS ret = ERROR;
    DavinciPlaneParams planeParam = {NULL};
    
    planeParam.name = "LOADING_PLANE";  
    planeParam.visible = FALSE;
    planeParam.zOrder = 1;
    planeParam.type = PLANE_TYPE_COLOR;
    planeParam.globalAlpha = 255;
    planeParam.size.height = planeHeight;
    planeParam.size.width = planeWidth;

    /*blit the whole image*/
    planeParam.inputWindow.x= 0;
    planeParam.inputWindow.y = 0;
    planeParam.inputWindow.height = planeHeight;
    planeParam.inputWindow.width = planeWidth;

    /*to this viewport on the screen*/
    planeParam.outputWindow.x = x;
    planeParam.outputWindow.y = y;
    planeParam.outputWindow.height = planeHeight;
    planeParam.outputWindow.width = planeWidth;

    planeParam.appID = (void *)DAVINCI_APP_ID_UNFREEZABLE;
    planeParam.color = ANIMATION_BG_COLOR;
    if(APIDavinci_CreatePlane(&planeParam, planeID) == ERR_DAVINCI_OK)
    {
        ret = OK;
    }
    return ret;
}

static STATUS CreateAnimagikAnimation(APPMGR_ANIM_ID animID, SHORT x, SHORT y, SHORT w, SHORT h)
{
    STATUS status = ERROR;
    AX_EFFECT_LIST effectList = {0};
    AX_BASIC_ANIMATION animObj = {0};
    AX_ANIMATION_CONFIGURATION config = {{0}};
    AX_CLIENT_HANDLE clientHandle = INVALID_ANIM_CLIENT_HANDLE;
    AX_ANIMATOR animator = INVALID_ANIMATOR;
    AppManagerAnimation *appmgr_animation = f_appmgr_animation[animID];
	void *planeID;

    APPMGR_ENTRY_DBG((" CreateAnimagikAnimation_3_0"));
	memset(&config, 0 , sizeof(AX_ANIMATION_CONFIGURATION));
	config.outputStartX = 0;
	config.outputStartY = 0;
	config.outputWidth = w;
	config.outputHeight = h;
	config.duration = 1000/(APPMGR_ANIMATION_FPS/(LONG)appmgr_animation->nFrames);
	config.loopPlayMode = AX_LOOP_PLAY_FORWARD;
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.loopCount = ANIMATION_LOOP_COUNT;
	config.retainFrame = AX_FALSE;
	do /*Not a real loop*/
	{
		if(CreateAnimationPlane(&planeID, x, y, w, h) != OK)
		{
			APPMGR_DBG(("CreateAnimation: Creating Animation plane Failed"));
			break;
		}
		config.dstImage = davinciAnimagik_ConvertPlaneToAnimImage(planeID);
		if(AX_CreateEffectList(&effectList) != AX_OK)
		{
			APPMGR_DBG(("CreateAnimation: AX_CreateEffectList Failed"));
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		if(AX_SetMultiFrameEffect(effectList, appmgr_animation->frameAniCfgList, 
		        (AX_UINT32)appmgr_animation->nFrames) != AX_OK)
		{
			APPMGR_DBG(("CreateAnimation: AX_SetMultiFrameEffect Failed"));
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		if(AX_CreateBasicAnimation(&animObj) != AX_OK)
		{
			APPMGR_DBG(("CreateAnimation: AX_CreateBasicAnimation Failed"));
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		config.listEffect = effectList;
		if(AX_ConfigureBasicAnimation(animObj, config) != AX_OK)
		{
			APPMGR_DBG(("CreateAnimation: AX_ConfigureBasicAnimation Failed"));
			
			AX_DisposeAnimObj(animObj);
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		if(daVinci3_GetAnimClient(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &clientHandle) != ERR_DAVINCI_OK)
		{
			APPMGR_DBG(("CreateAnimation: AXHost_CreateAnimationClient Failed"));

			AX_DisposeAnimObj(animObj);
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		if(AX_CreateAnimator(&animator, clientHandle, animObj) != AX_OK)
		{
			APPMGR_DBG(("CreateAnimation: AX_CreateAnimator Failed"));

			AX_DisposeAnimObj(animObj);
			APIDavinci_DestroyPlane(planeID);
			break;
		}
		appmgr_animation->tag = animator;
		appmgr_animation->effectList = effectList;
		appmgr_animation->planeID = planeID;
		status = OK;
    }while(0);
	
    APPMGR_EXIT_DBG((" CreateAnimagikAnimation3_0 status = %d",status ));
    return status;
}


#else /*If animagiK 2_0*/

static STATUS CreateAnimagikAnimation(APPMGR_ANIM_ID animID, SHORT x, SHORT y, SHORT w, SHORT h)
{
    STATUS status = ERROR;
    DavinciAnimCfg animConfig = {0};
    DavinciAnimTag animationTag = -1;
    AppManagerAnimation *appmgr_animation = f_appmgr_animation[animID];

    APPMGR_ENTRY_DBG((" CreateAnimagikAnimation 2_0"));
    animConfig.animationType = ANIMATION_TYPE_MULTIFRAME;
    animConfig.progressionType = ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    animConfig.animationLoopPlay = FORWARD_LOOP_PLAY;
    animConfig.animationStartDelay = 0;
    animConfig.animationRetain = 0;
    animConfig.loopCount = 0;
    animConfig.startAniX = x;
    animConfig.startAniY = y;
    animConfig.outputHeight = h;
    animConfig.outputWidth= w;
    animConfig.animationDuration = 1000/(APPMGR_ANIMATION_FPS/(LONG)appmgr_animation->nFrames);
    animConfig.typeOfAnimation.frameAnimation.frameCfgList = appmgr_animation->frameAniCfgList;
    animConfig.typeOfAnimation.frameAnimation.noOfCanvas = appmgr_animation->nFrames;

    if(daVinciAnimagik_CreateAnimation(&animConfig, &animationTag) == ERR_DAVINCI_OK)
    {
        appmgr_animation->tag = animationTag;
        status = OK;
    }
    else
    {
        APPMGR_DBG(("APPMGRCreateAnimation: Failed \n"));
    }
    APPMGR_EXIT_DBG((" CreateAnimagikAnimation2_0 status = %d",status ));
    return status;
}
#endif /*End of #ifdef FEATURE_ANIMAGIK_V3 */



static STATUS ShowAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" ShowLoadingIcon"));
    if(animID >=0 && animID < APPMGR_MAX_ANIMATIONS &&
        f_appmgr_animation[animID] != NULL && f_appmgr_animation[animID]->nFrames != -1 &&
        f_appmgr_animation[animID]->tag != ANIMAGIK_INVALID_ANIM_TAG)
    {
        status = ShowAnimagikAnimation(animID);
    }
    else
    {
        APPMGR_DBG(("APPMGRCreateAnimation: Invalid animation ID \n"));
    }
    APPMGR_EXIT_DBG((" ShowLoadingIcon status = %d",status ));
    return status;
}

static STATUS ShowAnimagikAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" ShowAnimagikAnimation"));
#ifdef FEATURE_ANIMAGIK_V3
    if(AX_StartAnimator(f_appmgr_animation[animID]->tag) == AX_OK)
#else
    if(	daVinciAnimagik_StartAnimation(f_appmgr_animation[animID]->tag) == ERR_DAVINCI_OK)
#endif
    {
#ifdef FEATURE_ANIMAGIK_V3
		APIDavinci_SetVisibility(f_appmgr_animation[animID]->planeID, TRUE);
#endif
        status = OK;
    }
    APPMGR_EXIT_DBG((" ShowAnimagikAnimation status = %d",status ));
    return status;
}



static STATUS HideAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" HideAnimation"));
    if(animID >=0 && animID < APPMGR_MAX_ANIMATIONS &&
        f_appmgr_animation[animID] != NULL && f_appmgr_animation[animID]->nFrames != -1 &&
        f_appmgr_animation[animID]->tag != ANIMAGIK_INVALID_ANIM_TAG)
    {
        status = HideAnimagikAnimation(animID);
    }
    else
    {
        APPMGR_DBG(("HideAnimation: Invalid animation ID \n"));
    }
    APPMGR_EXIT_DBG((" HideAnimation status = %d",status ));
    return status;
}



static STATUS HideAnimagikAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    AppManagerAnimation *appmgr_animation = f_appmgr_animation[animID];
    
    APPMGR_ENTRY_DBG((" HideAnimagikAnimation"));
#ifdef FEATURE_ANIMAGIK_V3
	APIDavinci_SetVisibility(appmgr_animation->planeID, FALSE); /*FALSe hide*/
    if(AX_StopAnimator(appmgr_animation->tag) == AX_OK)
#else
    if(daVinciAnimagik_StopAnimation(appmgr_animation->tag) == ERR_DAVINCI_OK)
#endif
    {
        status = OK;
    }
    APPMGR_EXIT_DBG((" HideAnimagikAnimation status = %d",status ));
    return status;
}


/*****************************************************************************
*
* Function Name :  APPMGRDestroyAnimation
*
* Description      : 	Remove an animation from engine.This will release all the files and canvases associated with the animation
*
* Argumants       : 	None
*                          
* Returns           : 	OK - The animation has been removed successfully
*				ERROR - If deconfiguring animation failed/ if invalid animation ID
*****************************************************************************/
STATUS APPMGRDestroyAnimatedLoadingIcon()
{
    APPMGR_ENTRY_DBG((" APPMGRDestroyAnimation"));
    return DestroyAnimation(f_animated_loading_icon_tag);
}


static STATUS DestroyAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    LONG i = 0;
    ListHead *lst = NULL;
    AppManagerAnimation *appmgr_animation = NULL;

    APPMGR_ENTRY_DBG((" DestroyAnimation"));
    if(animID >=0 && animID < APPMGR_MAX_ANIMATIONS && 
        f_appmgr_animation[animID] != NULL && f_appmgr_animation[animID]->nFrames != -1)
    {
        appmgr_animation = f_appmgr_animation[animID];
        if(appmgr_animation->tag != ANIMAGIK_INVALID_ANIM_TAG)
        {
            APPMGR_DBG(("APPMGRDeconfigureAnimation: Animation is not destroyed..destroying \n"));
            DestroyAnimagikAnimation(animID);
        }
        if(appmgr_animation->frameAniCfgList != NULL)
        {
            i = appmgr_animation->nFrames;
            while(--i >=0 )
            {
#ifdef FEATURE_ANIMAGIK_V3
                
                APIDavinci_DestroyCanvas((DavinciCanvas **)(&(appmgr_animation->frameAniCfgList[i].bitmap)));
#else
                APIDavinci_DestroyCanvas((DavinciCanvas **)(&(appmgr_animation->frameAniCfgList[i].srcCanvas)));
#endif
            }
            APIFree(appmgr_animation->frameAniCfgList);
        }
        APIFree(appmgr_animation);
        f_appmgr_animation[animID] = NULL;
        lst = GetFileList(animID);
        EmptyList(lst);
        status = OK;
    }
    else
    {
        APPMGR_DBG(("APPMGRDeconfigureAnimation: Invalid animation ID"));
    }
    APPMGR_EXIT_DBG((" DestroyAnimation status = %d",status ));
    return status;
}



static STATUS DestroyAnimagikAnimation(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    AppManagerAnimation *appmgr_animation = f_appmgr_animation[animID];

    APPMGR_ENTRY_DBG((" DestroyAnimagikAnimation"));
    if(animID >=0 && animID < APPMGR_MAX_ANIMATIONS &&
        f_appmgr_animation[animID] != NULL && f_appmgr_animation[animID]->nFrames != -1 &&
        f_appmgr_animation[animID]->tag != ANIMAGIK_INVALID_ANIM_TAG)
    {
#ifdef FEATURE_ANIMAGIK_V3
        AX_StopAnimator(appmgr_animation->tag);
        if(AX_DestroyAnimator(appmgr_animation->tag) == AX_OK)
			if(appmgr_animation->planeID != NULL)
			{
				APIDavinci_DestroyPlane(appmgr_animation->planeID);
				appmgr_animation->planeID = NULL;
				status = OK;
			}
#else
        daVinciAnimagik_StopAnimation(appmgr_animation->tag);
        if(daVinciAnimagik_DestroyAnimation(appmgr_animation->tag, NULL) == ERR_DAVINCI_OK)
        {
	      	status = OK;  
        }
#endif
		if(status == OK)
        {
            appmgr_animation->tag = ANIMAGIK_INVALID_ANIM_TAG;
        }

    }
    APPMGR_EXIT_DBG((" DestroyAnimagikAnimation status = %d",status ));
    return status;
}


static void AddNodeToList(ListHead *lst, OBJ_TAG tag)
{
    Node *current = NULL;
    Node *node = (Node *)APIMalloc(sizeof(Node));

    if(node != NULL)
    {
        node->tag = tag;
        node->next = NULL;
        node->ptr = NULL;
        node->size = 0;
        if(lst->head == NULL)
        {
            lst->head = node;
        }
        else
        {
            current = lst->head;
            while(current->next != NULL)
            {
                current = (Node *)current->next;
            }
            current->next = (struct Node *)node;
        }
        lst->nNodes++;
    }
    return;
}

static Node *GetNodeFromList(ListHead *lst, OBJ_TAG tag)
{
    Node *current  = lst->head;
    Node *node = NULL;
    while(current != NULL)
    {
        if(current->tag == tag)
        {
            node = current;
            break;
        }
        current = (Node *)current->next;
    }
    return node;
}

static STATUS EmptyList(ListHead *lst)
{
    Node *node = NULL;
    STATUS status = ERROR;
    while(lst->head != NULL)
    {
        node = lst->head;
        lst->head = (Node *)lst->head->next;
        APIFree(node);
        status = OK;
    }
    lst->acquired = 0;
    lst->animID = -1;
    lst->nNodes = 0;
    return status;
}

static ListHead *GetFileList(APPMGR_ANIM_ID animID)
{
    return &(f_list[animID]);
}



static STATUS QInsert(APPMGR_ANIM_ID animID)
{
    STATUS status = ERROR;
    if(f_qCount < MAX_LIST_SIZE)
    {
        f_listQ[f_qHead] = animID;
        f_qHead = (f_qHead + 1) % MAX_LIST_SIZE;
        f_qCount ++;
        status = OK;
    }
        
    return status;
}

static ListHead *QDelete(void)
{
    ListHead *lst = NULL;
    LONG slot = -1;
    if(f_qCount != 0)
    {
        slot =  f_listQ[f_qTail];
        lst = &f_list[slot];
        f_qTail = (f_qTail + 1) % MAX_LIST_SIZE;
        f_qCount --;
    }
    return lst;
}


static ListHead *QTail(void)
{
    ListHead *lst = NULL;
    LONG slot = -1;
    if(f_qCount != 0)
    {
        slot =  f_listQ[f_qTail];
    lst = &f_list[slot];
    }
    return lst;
}

#endif

/*****************************************************************************
*
* Function Name :  APPMGRHideLoadingIcon
*
* Description      : 	Hide a currently playing loading icon
*
* Argumants       :
*
* Returns           : 	OK - the loading icon has been hidden successfully
*				        ERROR - in case of error
*****************************************************************************/
STATUS APPMGRHideLoadingIcon(void)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRHideLoadingIcon"));
#ifdef FEATURE_ANIMAGIK
    ret = HideAnimation(f_animated_loading_icon_tag);
#endif
    UNLOCK_APPMGR_MUTEX;
    return ret;
}

/*****************************************************************************
*
* Function Name :  APPMGRShowLoadingIcon
*
* Description      : 	Shows an animated loading Icon
*
* Argumants       : 	None
*
* Returns           : 	OK - if success
*				ERROR - if animation cannot be displayed
*****************************************************************************/
STATUS APPMGRShowLoadingIcon(void)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRShowLoadingIcon"));
#ifdef FEATURE_ANIMAGIK
    ret = ShowAnimation(f_animated_loading_icon_tag);
#endif
    UNLOCK_APPMGR_MUTEX;
    return ret;
}

