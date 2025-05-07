/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        CORE
*  Task/Module Name    :        Service Monitor & DVBSI
*  File Name           :        svmdvbsi.h
*  Author              :        Pandurang Mahind
*  Creation Date       :        02/06/2010
*
*  Description         :        For communcation between servmon & Dvbsi modules
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:     $$Date:   $
*
******************************************************************************/


#ifndef SVMDVBSI_HEADER
#define SVMDVBSI_HEADER

STATUS ExtractComponentType(USHORT service_id, UBYTE component_tag,
                            COMPONENT_TYPE *component_type, XCONNECTION xconnection);

UBYTE ExtractPmtVersion(UBYTE *section);

BOOLEAN IsNITActualAvailable(void);

UBYTE MapStreamValueToAudioType(UBYTE stream_type);
STATUS ExtractStreamComponentInfo(USHORT service_id, XCONNECTION xconnection, UBYTE* stream_type, DESCRIPTOR_TAGS* stream_content,USHORT* es_pid);

AUDIO_SELECTED MapAudioTypeToStreamValue(AUDIO_COMPONENT_TYPE audio_type);

#endif /*SVMDVBSI_HEADER*/


