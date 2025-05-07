/* *****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Task/Module Name    :  Graphics
*  File Name           :  cdi_imagedecodertask.h
*  Description         :  cdi_imagedecodertask header containing public 
*                         	    interfaces for image  decoding using threads.
*  Author              :  
*  Originated          :  
*
********************************************************************************
*
*  Last Modification
*-------------------------------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
*******************************************************************************/
#ifndef CDI_IMAGEDECODERTASK_H_INCLUDED
#define CDI_IMAGEDECODERTASK_H_INCLUDED

BOOLEAN isImagedecoderReentrant(AsyncImageRequestData* imageRequestData);
int32_t platform_queueImageDecoderTask(AsyncImageRequestData* imageRequestData,uint32_t *requestID);

#endif /* CDI_IMAGEDECODERTASK_H_INCLUDED */

