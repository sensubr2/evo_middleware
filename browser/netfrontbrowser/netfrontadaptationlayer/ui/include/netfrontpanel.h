/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Browser Menu
*  File Name           :  netfrontpanel.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NETFRONT_PANEL_H_
#define _NETFRONT_PANEL_H_

/* Structure to hold the area (location and size) of the panel & menu */
typedef struct _RECT_AREA
{
    ULONG xpos;
    ULONG ypos;
    ULONG width;
    ULONG height;
} RECT_AREA;

/* Mode of the panel creation */
typedef enum _PANEL_MODE
{
    PANEL_MODE_SD,
    PANEL_MODE_HD
} PANEL_MODE;


/*******************************************************************************
* Function Name :   NetfrontPanel_PreInitialise
* Description   :   Initializes Area of content panel and menu based on the
*                   project configuratio. This has to be done before calling
*                   browser init, so that wave peer should also use same values
*
* Parameters    :   IN: TAG - ONScreen Area Tag
*
* Returns       :   STATUS
*******************************************************************************/
STATUS NetfrontPanel_PreInitialise(_in_ TAG fg_area);

/*******************************************************************************
* Function Name :   NetfrontPanel_DisplayStaticMenu
* Description   :   Displays the static menu content based on the configured
*                   image file
*
* Parameters    :   None
*
* Returns       :   STATUS
*******************************************************************************/
STATUS NetfrontPanel_DisplayStaticMenu(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_GetStaticMenuArea
* Description   :   Get the area (location & dimension) of static menu
*
* Parameters    :   IN: RECT_AREA* - Static Menu Area Rectangle
*
* Returns       :   Void
*******************************************************************************/
void NetfrontPanel_GetStaticMenuArea(_out_ RECT_AREA *static_menu_area);

/*******************************************************************************
* Function Name :   NetfrontPanel_Initialise
* Description   :   Initialise Panel - creates panels for content browsing, menu
*                   and static menu display
*
* Parameters    :   IN: TAG - ONScreen Area Tag
*
* Returns       :   STATUS
*******************************************************************************/
STATUS NetfrontPanel_Initialise(_in_ TAG f_fg_area);

/*******************************************************************************
* Function Name :   NetfrontPanel_Finalize
* Description   :   Finalize the panel by freeing all the resources
*
* Parameters    :   None
*
* Returns       :   STATUS
*******************************************************************************/
void NetfrontPanel_Finalize(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_GetContentBrowserArea
* Description   :   Get the area (location & dimension) of content browser area
*
* Parameters    :   IN: RECT_AREA* - Content Browser Area Rectangle
*
* Returns       :   Void
*******************************************************************************/
void NetfrontPanel_GetContentBrowserArea(_out_ RECT_AREA *content_area);

/*******************************************************************************
* Function Name :   NetfrontPanel_GetContentPanel
* Description   :   Get the content panel reference
*
* Parameters    :   None
*
* Returns       :   NF_ENGINE_DATA_TYPE_EPanel - Content Pane reference
*******************************************************************************/
NF_ENGINE_DATA_TYPE_EPanel NetfrontPanel_GetContentPanel(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_IsContentPanelActive
* Description   :   checks whether content panel is active
*
* Parameters    :   None
*
* Returns       :   BOOLEAN - TRUE if content panel is active
*******************************************************************************/
BOOLEAN NetfrontPanel_IsContentPanelActive(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_IsWidgetApplication
* Description   :   Specifies whether NetFront is starte for widget application
*                   which is different from Overlay Mode. Application can be
*                   full screen but can be started in Overlay Mode. Widget
*                   application are non-full screen applications
*
* Parameters    :   None
*
* Returns       :   BOOLEAN - TRUE if the engine is started for widget app
*******************************************************************************/
BOOLEAN NetfrontPanel_IsWidgetApplication(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_SetContentPanel
* Description   :
*
* Parameters    :   NF_ENGINE_DATA_TYPE_EPanel
*
* Returns       :   void
*******************************************************************************/
void NetfrontPanel_SetContentPanel(NF_ENGINE_DATA_TYPE_EPanel panel);

/*******************************************************************************
* Function Name :   NetfrontPanel_ShowKeyboard
* Description   :   Displays the keyboard by activating keyboard panel
*
* Parameters    :   None
*
* Returns       :   void
*******************************************************************************/
void NetfrontPanel_ShowKeyboard(void);

/*******************************************************************************
* Function Name :   NetfrontPanel_HideKeyboard
* Description   :   Hides the keyboard by deactivating the keyboard panel and
                    activating default panel
*
* Parameters    :   None
*
* Returns       :   void
*******************************************************************************/
void NetfrontPanel_HideKeyboard(void);

/*******************************************************************************
* Function Name :   NETFRONTPANEL_FinalizeKeyboard
* Description   :   Updates the keyboard flag on exit of netfront.
*
*
* Parameters    :   None
*
* Returns       :   void
*******************************************************************************/
void NETFRONTPANEL_FinalizeKeyboard(void);

BOOLEAN NetfrontPanel_IsMenuPanelCreated(void);

NF_ENGINE_DATA_TYPE_EPanel NetfrontPanel_GetMenuPanel(void);

void NetfrontPanel_ShowBrowserMenu(void);

void NetfrontPanel_HideBrowserMenu(void);

BOOLEAN NetfrontPanel_IsMenuDisplayed(void);

slim_int NetfrontPanel_Progress(TBrowserLib *self);

void NetfrontPanel_SetMenuButtonState(NF_ENGINE_DATA_TYPE_EPanel panel, slim_int button_state);

slim_int NetfrontPanel_getMenuButtonState(void);

#endif /* _NETFRONT_PANEL_H_ */
