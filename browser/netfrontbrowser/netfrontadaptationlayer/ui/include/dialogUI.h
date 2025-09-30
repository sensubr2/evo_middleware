

#ifndef DIALOGUI_H_
#define DIALOGUI_H_
/*dialog box*/
#define ALERT_SYMBOL_SIZE                           (11972)
#define DIALOG_BOX_CANCEL_BUTTON_HIGHLIGHT_SIZE     (1638)
#define DIALOG_BOX_CANCEL_BUTTON_NONHGHILIGHT_SIZE  (1415)
#define DIALOG_BOX_OK_BUTTON_HIGHLIGHT_SIZE         (1497)
#define DIALOG_BOX_OK_BUTTON_NONHIGHLIGHT_SIZE      (1271)
#define CONFIRM_BOX_SYMBOL_SIZE                     (13100)

#define DIALOG_BOX_TEXT_AREA_SIZE              (2589)
#define DIALOG_BOX_FOOTER_SIZE                 (1325)
#define DIALOG_BOX_HEADER_SIZE                 (756)
#define DIALOG_BOX_INPUT_HIGHLIGHT_SIZE        (2563)
#define DIALOG_BOX_INPUT_NONHIGHLIGHT_SIZE     (1583)



/*keyboard*/
#define KEYBOARD_CANCEL_BUTTON_HIGHLIGHT_SIZE       (1613)
#define KEYBOARD_CAPS_ON_BUTTON_HIGHLIGHT_SIZE      (1635)
#define KEYBOARD_ENTER_BUTTON_HIGHLIGHT_SIZE        (1581)


#define KEYBOARD_CANCEL_BUTTON_NONHIGHLIGHT_SIZE    (1382)
#define KEYBOARD_ENTER_BUTTON_NONHIGHLIGHT_SIZE     (1351)
#define KEYBOARD_CAPS_ON_BUTTON_NONHIGHLIGHT_SIZE   (1392)
#define KEYBOARD_TEXT_BUTTON_HIGHLIGHT_SIZE         (1036)
#define KEYBOARD_SIZE                               (19366)

#define ZOOM_IN_IMAGE_SIZE                      (15116)
#define ZOOM_OUT_IMAGE_SIZE                      (15145)

#define CHINESE_BUTTON_NONHIGHLIGHT_CANCEL_SIZE (808)
#define CHINESE_BUTTON_NONHIGHLIGHT_CAPON_SIZE  (763)
#define CHINESE_BUTTON_NONHIGHLIGHT_ENTER_SIZE  (811)
#define CHINESE_BUTTON_HIGHLIGHT_CANCEL_SIZE    (835)
#define CHINESE_BUTTON_HIGHLIGHT_CAPON_SIZE     (820)
#define CHINESE_BUTTON_HIGHLIGHT_ENTER_SIZE     (857)

/*zoom related*/
UBYTE* NetfrontGetZoomInImage(void);
UBYTE* NetfrontGetZoomOutImage(void);

/*keyboard*/
extern UBYTE * NetfrontGetKeyboard(void);
extern UBYTE * NetfrontGetKeyboardTextHighlight(void);
extern UBYTE * NetfrontGetKeyboardCapsOnButtonNonHighlight(void);
extern UBYTE * NetfrontGetKeyboardEnterButtonNonHighlight(void);
extern UBYTE * NetfrontGetKeyboardCancelButtonNonHighlight(void);
extern UBYTE * NetfrontGetKeyboardEnterButtonHighlight(void);
extern UBYTE * NetfrontGetKeyboardCapsOnButtonHighlight(void);
extern UBYTE * NetfrontGetKeyboardCancelButtonHighlight(void);

/*dialog*/
extern UBYTE * NetfrontGetDialogBoxInputNonHighlight(void);
extern UBYTE * NetfrontGetDialogBoxInputHighlight(void);
extern UBYTE * NetfrontGetDialogFooter(void);
extern UBYTE * NetfrontGetDialogBoxTextArea(void);
extern UBYTE * NetfrontGetConfirmBoxSymbol(void);
extern UBYTE * NetfrontGetDialogBoxOkButtonNonHighlight(void);
extern UBYTE * NetfrontGetDialogBoxCancelButtonNonHighlight(void);
extern UBYTE * NetfrontGetDialogBoxOkButtonHighlight(void);
extern UBYTE * NetfrontGetDialogBoxCancelButtonHighlight(void);
extern UBYTE * NetfrontGetAlertBoxSymbol(void);
extern UBYTE * NetfrontGetDialogHeader(void);
#endif /*DIALOGUI_H*/
