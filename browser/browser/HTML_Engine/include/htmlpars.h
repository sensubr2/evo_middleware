/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  HTML parser header file
*  File Name           :  htmlpars.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   gibsonw  $$Date:   Nov 12 2003 17:22:40  $
*
******************************************************************************/

#ifndef _HTMLPARS_H
#define _HTMLPARS_H

extern STATUS SetupHtmlParser(void);
extern STATUS TriggerHTML(struct frame_t *frame);
extern BOOLEAN GetAttribute(struct frame_t *frame, UBYTE *attrib_name, UBYTE *attrib_value);
extern void EatToTag(struct frame_t *frame, UBYTE *tag);
extern void EatComment(FRAME *frame);
extern STATUS ProcessHTMLString(UBYTE *string);
extern void SetHtmlDecodePauseStatus(BOOLEAN bPause);

#endif /* _HTMLPARS_H */

