/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name             :  Netfront Browser
*  Task/Module Name         :  
*  File Name                :  nfavcomponent.c
*  Author                   :  pialy
*
*  Description         :  This file contain structure and API related to 
*                           AVcomponent,
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFAVCOMP_H_
#define NFAVCOMP_H_

#define AVCOMP_ID_MAX_LEN           (8)
#define NF_AVCOMP_ENCODING_STR_LEN  (4)
#define NF_AVCOMP_LANGUAGE_STR_LEN  (4)
#define COMP_NUMBER_OF_ARG_ONE      (1)
/*  This length is calculated based on audio component JSON String lenth for one
    component, because audio component have max number of properties total six,
    all properties max value is considered, length will be 101 , for allignment
    it kept as 128*/
#define JSON_STR_LEN_FOR_ONE_COMP   (128)

/* Component Type - Matches with NetFront OIPF macro */
typedef enum AVCOMP_TYPE
{
    AVCOMP_TYPE_VIDEO,
    AVCOMP_TYPE_AUDIO,
    AVCOMP_TYPE_SUBTITLE,
    AVCOMP_TYPE_MAX
} AVCOMP_TYPE;

/* Video Component Info */
typedef struct _AVCOMP_VIDEO_INFO
{
    STREAM_ENCODING_TYPE encoding;
    ASPECT_RATIOS aspect_ratio;
} AVCOMP_VIDEO_INFO;

typedef struct COMP_PROP_VALUE {
    AVCOMP_TYPE comp_type; 
    ULONG audio_chnls; 
    double aspect_ratio;
    BOOLEAN audio_desc;
    UBYTE encoding[NF_AVCOMP_ENCODING_STR_LEN];  
    UBYTE language[NF_AVCOMP_LANGUAGE_STR_LEN]; 
    UBYTE comp_id[AVCOMP_ID_MAX_LEN];
} COMP_PROP_VALUE;

/*****************************************************************************
*                           GLOBAL FUNCTIONS
******************************************************************************/

/*****************************************************************************
* Function Name :   NFAVCOMP_GetCompsPropsAndCreateJsonString
* Description   :   For getting component property and creating the JSON string
*                   for the particular component index
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type of the index
*                   _in_ LONG num_of_comp - number of components
*                   _out_ TNDCValue *out_result - Json string output
* Changes       :   
* Returns       :   SLIM_E_OK on success else error type.
*****************************************************************************/
STATUS NFAVCOMP_GetCompsPropsAndCreateJsonString(AVCOMP_TYPE comp_type, 
    LONG num_of_comp, UBYTE *data_buf);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString
* Description   :   For getting Current Active component property and creating the JSON string
*                   for the particular component index
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type of the index
*                   _in_ LONG num_of_comp - number of components
*                   _in_ USHORT comp_index - Comp index
*                   _out_ TNDCValue *out_result - Json string output
* Changes       :
* Returns       :   SLIM_E_OK on success else error type.
*****************************************************************************/
STATUS NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString(_in_ AVCOMP_TYPE comp_type,
    _in_ LONG num_of_comp, _in_ USHORT comp_index, _out_ UBYTE *data_buf);

/*****************************************************************************
* Function Name :   NFAVCOMP_CreateJSONString
* Description   :   To create the JSON string for the particular component index
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type of the index
*                   _in_ LONG num_of_comp - number of components
*                   _in_ COMP_PROP_VALUE *prop - property of the component
*                   _out_ UBYTE* data_buf - Json string output
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_CreateJSONString(AVCOMP_TYPE comp_type, LONG num_of_comp, 
    COMP_PROP_VALUE *prop, UBYTE* data_buf);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetNumAVComponents
* Description   :   To get the component nurber for that particular comonent type
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type for which data 
*                   need to be fetched
* Changes       :   
* Returns       :   LONG - No of components
*****************************************************************************/
LONG NFAVCOMP_GetNumAVComponents(_in_ AVCOMP_TYPE comp_type);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetComponentID
* Description   :   To get the the component ID for the particular component index
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type of the index
*                   _in_ LONG index - index for which component ID need to fetch
*                   _out_ UBYTE *av_component_id - component ID of the 
*                                   given index
*                   _in_ LONG comp_id_max_len - Max lenght of the comp id buffer
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetComponentID(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index, 
    _out_ UBYTE* comp_id, _in_ USHORT comp_id_max_len);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetNumAVActiveComponentsPeer
* Description   :   To get the active component nurber for that particular comonent type
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type for which data 
*                   need to be fetched
* Changes       :   
* Returns       :   LONG - No of components
*****************************************************************************/
LONG NFAVCOMP_GetNumAVActiveComponents(_in_ AVCOMP_TYPE comp_type, _out_ USHORT *active_comp_index);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetActiveComponentID
* Description   :   To get the the active component ID for the particular component index
* Parameters    :   _in_ AVCOMP_TYPE comp_type - component type of the index
*                   _in_ LONG index - index for which component ID need to fetch
*                   _out_ UBYTE *av_component_id - component ID of the 
*                                   given index
*                   _in_ LONG comp_id_max_len - Max lenght of the comp id buffer
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetActiveComponentID(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index, 
    _out_ UBYTE* comp_id, _in_ USHORT comp_id_max_len);

/*****************************************************************************
* Function Name :   NFAVCOMP_ParseComponentId
* Description   :   Parse comp id string and get the type and index
* Parameters    :   _in_  UBYTE *av_component_id - component ID 
*                   _out_ AVCOMP_TYPE comp_type - component type of the index
*                   _out_ LONG index - index for which component ID need to fetch
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_ParseComponentId(_in_ UBYTE* avcomp_id, _out_ AVCOMP_TYPE* avcomp_type, 
    _out_ LONG* comp_index);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetAudioInfo
* Description   :   Get the Audio info for the given component index
* Parameters    :   _in_ LONG comp_index - Audio Component Index
*                   _out_ ENGINE_AUDIO_DESC* audio_desc - Audio info
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetAudioInfo(_in_ LONG comp_index, _out_ ENGINE_AUDIO_DESC* audio_desc);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetVideoInfo
* Description   :   Get the Video info for the given component index
* Parameters    :   _in_ LONG comp_index - Video Component Index
*                   _out_ AVCOMP_VIDEO_INFO* video_info - Video info
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetVideoInfo(_in_ USHORT comp_index, _out_ AVCOMP_VIDEO_INFO* video_info);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetComponentLanguage
* Description   :   Get the component Langauge
* Parameters    :   _in_  AVCOMP_TYPE comp_type - Component Type
*                   _in_  USHORT comp_index - Component Index
*                   _out_ UBYTE* lang - Language string in ISO639 format
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetComponentLanguage(_in_ AVCOMP_TYPE comp_type, _in_ USHORT comp_index, 
    _out_ UBYTE* lang);

/*****************************************************************************
* Function Name :   NFAVCOMP_SelectComponent
* Description   :   To select the given componet ID
* Parameters    :   _in_ slim_char* avcomp_id - component ID, which needs to be selected
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_SelectComponent(UBYTE* avcomp_id);

/*****************************************************************************
* Function Name :   NFAVCOMP_UnselectComponent
* Description   :   To unselect the given componet ID
* Parameters    :   _in_ slim_char* avcomp_id - component ID, which needs to be unselected
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_UnselectComponent(UBYTE* avcomp_id);

/*****************************************************************************
* Function Name :   NFAVCOMP_RestoreUserState
* Description   :   Restore the component state to the user state (Engine value)
* Parameters    :   void
* Changes       :   
* Returns       :   None
*****************************************************************************/
void NFAVCOMP_RestoreUserState(void);

/*****************************************************************************
* Function Name :   NFAVCOMP_ResetState
* Description   :   Reset the component state to the user state in MW while 
*                   exiting the browser
* Parameters    :   void
* Changes       :   
* Returns       :   None
*****************************************************************************/
void NFAVCOMP_ResetState(void);

/*****************************************************************************
* Function Name :   NFAVCOMP_RetainAppState
* Description   :   Retain the component state to the application selected
*                   state on focus change
* Parameters    :   void
* Changes       :   
* Returns       :   None
*****************************************************************************/
void NFAVCOMP_RetainAppState(void);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetVideoEncoding
* Description   :   Get the video encoding info for the given video steam type
* Parameters    :   _in_ STREAM_ENCODING_TYPE stream_type - Video stream type
*                   _out_ UBYTE* encoding - Video encoding info
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetVideoEncoding(_in_ STREAM_ENCODING_TYPE stream_type, 
    _out_ UBYTE* encoding);

/*****************************************************************************
* Function Name :   NFAVCOMP_GetAudioEncoding
* Description   :   Get the audio encoding info for the given audio type
* Parameters    :   _in_ AUDIO_COMPONENT_TYPE audio_type - Audio type
*                   _out_ UBYTE* encoding - Audio encoding info
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFAVCOMP_GetAudioEncoding(_in_ AUDIO_COMPONENT_TYPE audio_type, 
    _out_ UBYTE* encoding);

/*****************************************************************************
* Function Name :   NFAVCOMP_IsAppsSubtitleDisplayEnabled(void);
* Description   :   Returns interactive apps subtitle display is enabled or not
* Parameters    :   void
* Changes       :   
* Returns       :   BOOLEAN
*****************************************************************************/
BOOLEAN NFAVCOMP_IsAppsSubtitleDisplayEnabled(void);

#endif /* NFAVCOMP_H_ */
