/*****************************************************************************
*  Project Name        : Core
*  Task/Module Name    : PMT parsing
*  File Name           : comp_info.h
*  Author              : Goutam Hegde
*  Originated          : 10/10/2013
*
*  Description         : PMT Component informations
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef PMTCOMP_INCLUDED
#define PMTCOMP_INCLUDED

#define AUDIO_IN_ES_LOOP_EQUALS_1 ( 0x01 )
#define AUDIO_IN_ES_LOOP_EQUALS_2 ( 0x02 )

typedef struct _audio_comp_info
{
    AUDIO_COMPONENT_TYPE audio_type;
    UBYTE                no_of_audio_in_es;
}AUDIO_COMP_INFO;

typedef struct _selected_component_info
{
    USHORT         es_pid;
    ISO639         language;
    UBYTE          component_tag;
    COMPONENT_TYPE type;
    union
    {
        AUDIO_COMP_INFO audio_info;
        SUBTITLE_INFO   sub_info;
    }info;
}SELECTED_COMPONENT_INFO;

STATUS ExtractSelectedComponentInfo(USHORT service_id, XCONNECTION xconnection,
                                    SELECTED_COMPONENT_INFO *comp_info);

#endif
