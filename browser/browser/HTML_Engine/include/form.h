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
*  Task/Module Name    :  Form handler header file
*  File Name           :  form.h
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.31  $$Author:   gibsonw  $$Date:   Oct 05 2004 13:07:20  $
*
******************************************************************************/

#ifndef _FORM_H
#define _FORM_H

#ifdef FORMS_INCLUDED

/* Form field flags */
#define FF_FLAG_DISABLED        (0x01)
#define FF_FLAG_READONLY        (0x02)
#define FF_FLAG_CHECKED         (0x04)

#define FF_FLAG_SET(flags, mask) (((flags) & (mask)) ? TRUE : FALSE)


/* Abrieviations used in table   */
/*    PP - Pointer to Pointer    */
/*    NU - Not Used              */

typedef enum _form_message {  /* msg_qualifier                          msg_data                         */

   FM_ACTION,                 /* NU                                     PP to action                     */
   FM_CHECK,                  /* BOOLEAN TRUE to Set Else Get           Pointer to boolean check state   */
   FM_DEFAULT,                /* NU                                     PP to default value              */
   FM_ENTRY_GET,              /* Entry Number                           PP to value                      */
   FM_ENTRY_SET,              /* Entry Number                           Pointer to new value             */
   FM_FRAME,                  /* NU                                     PP to frame data                 */
   FM_LENGTH,                 /* NU                                     Pointer to USHORT to store list length  */
   FM_NAME,                   /* NU                                     PP to name                       */
   FM_DIR,                    /* NU                                     PP to DIR string                 */
   FM_MINVALUE,               /* BOOLEAN TRUE to Set Else Get           Pointer to ushort value          */
   FM_MAXVALUE,               /* BOOLEAN TRUE to Set Else Get           Pointer to ushort value          */
   FM_RADIO_CHECKED,          /* NU                                     NU                               */
   FM_RESET,                  /* NU                                     NU                               */
   FM_SELECTEDINDEX,          /* BOOLEAN TRUE to Set Else Get           Pointer to USHORT index          */
   FM_SELECTED,               /* Entry Number                           Pointer to boolean selected state*/
   FM_SELECT,                 /* Entry Number                           Boolean selected state           */
   FM_SUBMIT,                 /* NU                                     PP to url                        */
   FM_TEXT_GET,               /* Entry Number                           PP to text                       */
   FM_TEXT_SET,               /* Entry Number                           Pointer to new text              */
   FM_TYPE,                   /* NU                                     Pointer to place to store type   */
   FM_VALUE,                  /* BOOLEAN TRUE to Set Else Get           PP to value                      */
   FM_FOCUS,                  /* NU                                     NU                               */
   FM_BLUR,                   /* NU                                     NU                               */
   FM_CLICK,                  /* NU                                     NU                               */
   FM_TARGET,                 /* NU                                     NU                               */
   FM_QUERY_SUBMIT_LENGTH,    /* NU                                     Pointer to url lrngth            */
   FM_DISPLAY_INITIAL_VALUE   /* NU                                     (optional) OSD tag to display    */
} FORM_MESSAGE;

typedef enum _form_type {
   FT_FORM,
   FT_TEXT,
   FT_PASSWORD,
   FT_TEXTAREA,
   FT_HIDDEN,
   FT_BUTTON,
   FT_SUBMIT,
   FT_RESET,
   FT_IMAGE,
   FT_CHECKBOX,
   FT_RADIO,
   FT_SELECT,
   FT_SCALE 
} FORM_TYPE;

/* Stores form data that will be posted */
typedef struct _form_post_data {
    UBYTE *data;
    UBYTE *dataPtr;
} FORM_POST_DATA;


typedef TAG FORM_TAG;
typedef TAG CONTROL_TAG;

/* functions in FORM.C */
extern STATUS CreateForm(FRAME *frame, UBYTE *form_action, UBYTE *form_name, UBYTE *form_target, BOOLEAN bUseGetMethod, struct javascript_captured_events_t *javascriptCapturedEvents);

extern STATUS EndForm(void);
extern FORM_TAG GetCurrentForm(void);
extern STATUS FormRegisterControl( CONTROL_TAG control_data, 
                                   STATUS (*handler)( CONTROL_TAG, FORM_MESSAGE, USHORT, void *),
                                   ACTOBJ *control_act_obj,
                                   struct javascript_captured_events_t *js_events);
extern UBYTE *StringToDynamicMemory( const UBYTE *string );
extern STATUS MessageToForm( FORM_TAG form_data, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data );
extern STATUS MessageToControl( FORM_TAG form_data, USHORT cix, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data );
extern STATUS FormEvent(ULONG event, ULONG eventMask, void *payload);
extern void SetActiveForm( FORM_TAG form );
extern JSObject *GetActiveFormJSObject( void );
extern FRAME *GetActiveFormFrame( void );

extern STATUS CreateList(UBYTE *sel_name, USHORT sel_size, struct javascript_captured_events_t *js_events);
extern STATUS EndList(void);
extern STATUS AddOption( UBYTE *option_value, BOOLEAN sel_selected );
extern STATUS EndOption(void);
extern void CleanUpLists(void);

extern STATUS CreateTextArea(UBYTE *ta_name, USHORT ta_rows, USHORT ta_columns, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS EndTextArea(void);

extern STATUS CreateTextField(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, USHORT ip_max_len, USHORT pixelWidth, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateButton(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateCheckbox(UBYTE *ip_name, UBYTE *ip_value, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateHiddenField(UBYTE *ip_name, UBYTE *ip_value );
extern STATUS CreateImageButton(FRAME *frame, UBYTE *ip_name, UBYTE *ip_src, IMAGE_ALIGN ip_align, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern void FinishImageButton(TAG tag);
extern STATUS CreatePasswordField(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, USHORT ip_max_len, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateRadioButton(UBYTE *ip_name, UBYTE *ip_value, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateResetButton(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);
extern STATUS CreateSubmitButton(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, UBYTE fieldFlags, struct javascript_captured_events_t *js_events);

#ifdef SCALE_FORM_ELEMENTS_SUPPORTED
extern STATUS CreateScale(UBYTE *name, USHORT size, USHORT value, USHORT min, USHORT max, BOOLEAN horizontal, BOOLEAN scroll, 
						  BOOLEAN disabled, struct javascript_captured_events_t *js_events );
#endif /* SCALE_FORM_ELEMENTS_SUPPORTED */

extern STATUS TextArea_CurrentSetText(UBYTE *szText);

#define FORM_BASE_ERROR 0x0100

/* st240401 - cq2068 */
#define FE_NOT_IN_FORM              (FORM_BASE_ERROR+0)
#define FE_UNKNOWN_CONTROL          (FORM_BASE_ERROR+1)
#define FE_MESSAGE_NOT_HANDLED      (FORM_BASE_ERROR+2)

#endif /* FORMS_INCLUDED */

#endif /* _FORM_H */

