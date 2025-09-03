/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the rf4ce hid input device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CEHID_H__
#define __NDS_CDI_RF4CEHID_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <rf4cecommon.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define RF4CE_HID_INPUT_CAP_V0    (0x00000001U)

/* Report Event Version definitions. */
#define RF4CE_HID_INPUT_REPORT_EVENT_V0    (0x00000001U)

/* Event Definitions definitions. */
#define RF4CE_HID_INPUT_EVENT_RESPONSE_RECEIVED    (0x00000001U)

/* Attribute Request Type definitions. */
#define RF4CE_HID_INPUT_ATTR_GET_SUPP_REPORT_IDS    (0x00000001U)
#define RF4CE_HID_INPUT_ATTR_GET_IDLE_RATES         (0x00000002U)
#define RF4CE_HID_INPUT_ATTR_GET_TOUCH_SENSOR       (0x00000003U)
#define RF4CE_HID_INPUT_ATTR_SET_IDLE_RATES         (0x00000004U)
#define RF4CE_HID_INPUT_ATTR_GET_KEYBOARD           (0x00000005U)
#define RF4CE_HID_INPUT_ATTR_GET_MOUSE              (0x00000006U)

/* Attribute Status definitions. */
#define RF4CE_HID_INPUT_STATUS_ATTR_SUCCESS              (0x00000001U)
#define RF4CE_HID_INPUT_STATUS_ATTR_INVALID_REPORT_ID    (0x00000002U)
#define RF4CE_HID_INPUT_STATUS_ATTR_UNSUPPORTED_REQ      (0x00000003U)
#define RF4CE_HID_INPUT_STATUS_ATTR_INVALID_PARAM        (0x00000004U)
#define RF4CE_HID_INPUT_STATUS_ATTR_TIMEOUT              (0x00000005U)

/* RF4CEHIDInputAttributes structure */
typedef struct RF4CEHIDInputAttributes_cdi
{
    uint32_t  aplResponseWaitDurationMax;
} RF4CEHIDInputAttributes;

/* Report Identifier definitions. */
#define RF4CE_HID_INPUT_REPORT_ID_MOUSE           (0x01U)
#define RF4CE_HID_INPUT_REPORT_ID_KEYBOARD        (0x02U)
#define RF4CE_HID_INPUT_REPORT_ID_CONTACT_DATA    (0x03U)
#define RF4CE_HID_INPUT_REPORT_ID_TAP             (0x04U)
#define RF4CE_HID_INPUT_REPORT_ID_SCROLL          (0x05U)
#define RF4CE_HID_INPUT_REPORT_ID_PINCH           (0x06U)
#define RF4CE_HID_INPUT_REPORT_ID_ROTATE          (0x07U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_000     (0x80U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_001     (0x81U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_002     (0x82U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_003     (0x83U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_004     (0x84U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_005     (0x85U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_006     (0x86U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_007     (0x87U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_008     (0x88U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_009     (0x89U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_010     (0x8AU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_011     (0x8BU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_012     (0x8CU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_013     (0x8DU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_014     (0x8EU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_015     (0x8FU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_016     (0x90U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_017     (0x91U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_018     (0x92U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_019     (0x93U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_020     (0x94U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_021     (0x95U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_022     (0x96U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_023     (0x97U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_024     (0x98U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_025     (0x99U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_026     (0x9AU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_027     (0x9BU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_028     (0x9CU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_029     (0x9DU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_030     (0x9EU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_031     (0x9FU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_032     (0xA0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_033     (0xA1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_034     (0xA2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_035     (0xA3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_036     (0xA4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_037     (0xA5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_038     (0xA6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_039     (0xA7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_040     (0xA8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_041     (0xA9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_042     (0xAAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_043     (0xABU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_044     (0xACU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_045     (0xADU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_046     (0xAEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_047     (0xAFU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_048     (0xB0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_049     (0xB1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_050     (0xB2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_051     (0xB3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_052     (0xB4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_053     (0xB5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_054     (0xB6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_055     (0xB7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_056     (0xB8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_057     (0xB9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_058     (0xBAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_059     (0xBBU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_060     (0xBCU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_061     (0xBDU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_062     (0xBEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_063     (0xBFU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_064     (0xC0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_065     (0xC1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_066     (0xC2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_067     (0xC3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_068     (0xC4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_069     (0xC5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_070     (0xC6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_071     (0xC7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_072     (0xC8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_073     (0xC9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_074     (0xCAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_075     (0xCBU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_076     (0xCCU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_077     (0xCDU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_078     (0xCEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_079     (0xCFU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_080     (0xD0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_081     (0xD1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_082     (0xD2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_083     (0xD3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_084     (0xD4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_085     (0xD5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_086     (0xD6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_087     (0xD7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_088     (0xD8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_089     (0xD9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_090     (0xDAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_091     (0xDBU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_092     (0xDCU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_093     (0xDDU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_094     (0xDEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_095     (0xDFU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_096     (0xE0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_097     (0xE1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_098     (0xE2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_099     (0xE3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_100     (0xE4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_101     (0xE5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_102     (0xE6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_103     (0xE7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_104     (0xE8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_105     (0xE9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_106     (0xEAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_107     (0xEBU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_108     (0xECU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_109     (0xEDU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_110     (0xEEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_111     (0xEFU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_112     (0xF0U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_113     (0xF1U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_114     (0xF2U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_115     (0xF3U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_116     (0xF4U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_117     (0xF5U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_118     (0xF6U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_119     (0xF7U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_120     (0xF8U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_121     (0xF9U)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_122     (0xFAU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_123     (0xFBU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_124     (0xFCU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_125     (0xFDU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_126     (0xFEU)
#define RF4CE_HID_INPUT_REPORT_ID_PRIVATE_127     (0xFFU)

/* Tap Gesture Type definitions. */
#define RF4CE_HID_INPUT_TAP_TYPE_SINGLE          (0x01U)
#define RF4CE_HID_INPUT_TAP_TYPE_TAP_AND_HALF    (0x02U)
#define RF4CE_HID_INPUT_TAP_TYPE_DOUBLE          (0x04U)
#define RF4CE_HID_INPUT_TAP_TYPE_LONG            (0x08U)

/* Touch Sensor Origin definitions. */
#define RF4CE_HID_INPUT_TOUCH_SENSOR_ORIGIN_LOWER_LEFT     (0x00U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_ORIGIN_UPPER_LEFT     (0x01U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_ORIGIN_UPPER_RIGHT    (0x02U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_ORIGIN_LOWER_RIGHT    (0x03U)

/* Touch Sensor Shape definitions. */
#define RF4CE_HID_INPUT_TOUCH_SENSOR_SHAPE_RECTILINEAR    (0x00U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_SHAPE_CIRCLE         (0x01U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_SHAPE_TRAPEZOID      (0x02U)
#define RF4CE_HID_INPUT_TOUCH_SENSOR_SHAPE_IRREGULAR      (0x07U)

/* RF4CEHIDInputIdleRate structure */
typedef struct RF4CEHIDInputIdleRate_cdi
{
    uint8_t  reportID;
    uint8_t  idleRate;
} RF4CEHIDInputIdleRate;

/* HID Keyboard Modifiers definitions. */
#define RF4CE_HID_INPUT_KB_MODIFIER_LEFT_CTRL      (0x01U)
#define RF4CE_HID_INPUT_KB_MODIFIER_LEFT_SHIFT     (0x02U)
#define RF4CE_HID_INPUT_KB_MODIFIER_LEFT_ALT       (0x04U)
#define RF4CE_HID_INPUT_KB_MODIFIER_LEFT_GUI       (0x08U)
#define RF4CE_HID_INPUT_KB_MODIFIER_RIGHT_CTRL     (0x10U)
#define RF4CE_HID_INPUT_KB_MODIFIER_RIGHT_SHIFT    (0x20U)
#define RF4CE_HID_INPUT_KB_MODIFIER_RIGHT_ALT      (0x40U)
#define RF4CE_HID_INPUT_KB_MODIFIER_RIGHT_GUI      (0x80U)

/* HID Keyboard Indicators definitions. */
#define RF4CE_HID_INPUT_KB_INDICATORS_NUM_LOCK       (0x01U)
#define RF4CE_HID_INPUT_KB_INDICATORS_CAPS_LOCK      (0x02U)
#define RF4CE_HID_INPUT_KB_INDICATORS_SCROLL_LOCK    (0x04U)
#define RF4CE_HID_INPUT_KB_INDICATORS_COMPOSE        (0x08U)
#define RF4CE_HID_INPUT_KB_INDICATORS_KANA           (0x10U)

/* Max number of key codes definitions. */
#define RF4CE_HID_INPUT_MAX_KEYCODES    (10U)

/* RF4CEHIDInputKeyboardReport structure */
typedef struct RF4CEHIDInputKeyboardReport_cdi
{
    uint8_t  modifierKeys;
    uint8_t  keyCodes[RF4CE_HID_INPUT_MAX_KEYCODES];
} RF4CEHIDInputKeyboardReport;

/* Max number of buttons definitions. */
#define RF4CE_HID_INPUT_MAX_MOUSE_BUTTONS    (6U)

/* RF4CEHIDInputMouseReport structure */
typedef struct RF4CEHIDInputMouseReport_cdi
{
    int8_t   coordinateX;
    int8_t   coordinateY;
    uint8_t  buttonStatus[RF4CE_HID_INPUT_MAX_MOUSE_BUTTONS];
} RF4CEHIDInputMouseReport;

/* Contact State definitions. */
#define RF4CE_HID_INPUT_CONTACT_STATE_NO_CONTACT    (0x00U)
#define RF4CE_HID_INPUT_CONTACT_STATE_ARRIVING      (0x01U)
#define RF4CE_HID_INPUT_CONTACT_STATE_ACCURATE      (0x02U)
#define RF4CE_HID_INPUT_CONTACT_STATE_INACCURATE    (0x03U)

/* Contact Type definitions. */
#define RF4CE_HID_INPUT_CONTACT_TYPE_FINGER    (0x00U)
#define RF4CE_HID_INPUT_CONTACT_TYPE_PEN       (0x01U)

/* RF4CEHIDInputContactReport structure */
typedef struct RF4CEHIDInputContactReport_cdi
{
    uint8_t   contactState;
    uint8_t   contactIndex;
    uint8_t   contactType;
    uint16_t  locationX;
    uint16_t  locationY;
    int8_t    majorAxisOrientation;
    uint16_t  majorAxisLength;
    uint16_t  minorAxisLength;
    uint8_t   pressure;
} RF4CEHIDInputContactReport;

/* RF4CEHIDInputTapReport structure */
typedef struct RF4CEHIDInputTapReport_cdi
{
    uint8_t   tapType;
    uint8_t   contactCount;
    uint16_t  locationX;
    uint16_t  locationY;
} RF4CEHIDInputTapReport;

/* Scroll Type definitions. */
#define RF4CE_HID_INPUT_SCROLL_TYPE_FLICK              (0x00U)
#define RF4CE_HID_INPUT_SCROLL_TYPE_LINEAR_SCROLL      (0x01U)
#define RF4CE_HID_INPUT_SCROLL_TYPE_CIRCULAR_SCROLL    (0x02U)

/* Direction definitions. */
#define RF4CE_HID_INPUT_DIRECTION_NORTH        (0x00U)
#define RF4CE_HID_INPUT_DIRECTION_NORTHEAST    (0x01U)
#define RF4CE_HID_INPUT_DIRECTION_EAST         (0x02U)
#define RF4CE_HID_INPUT_DIRECTION_SOUTHEAST    (0x03U)
#define RF4CE_HID_INPUT_DIRECTION_SOUTH        (0x04U)
#define RF4CE_HID_INPUT_DIRECTION_SOUTHWEST    (0x05U)
#define RF4CE_HID_INPUT_DIRECTION_WEST         (0x06U)
#define RF4CE_HID_INPUT_DIRECTION_NORTHWEST    (0x07U)

/* Circular Direction definitions. */
#define RF4CE_HID_INPUT_CIRCULAR_DIRECTION_CLOCKWISE        (0x00U)
#define RF4CE_HID_INPUT_CIRCULAR_DIRECTION_ANTICLOCKWISE    (0x01U)

/* RF4CEHIDInputScrollReport structure */
typedef struct RF4CEHIDInputScrollReport_cdi
{
    uint8_t   scrollType;
    uint8_t   contactCount;
    uint8_t   direction;
    uint16_t  distance;
} RF4CEHIDInputScrollReport;

/* Pinch Direction definitions. */
#define RF4CE_HID_INPUT_PINCH_DIRECTION_CLOSER    (0x00U)
#define RF4CE_HID_INPUT_PINCH_DIRECTION_APART     (0x01U)

/* RF4CEHIDInputPinchReport structure */
typedef struct RF4CEHIDInputPinchReport_cdi
{
    uint8_t   contactPresent;
    uint8_t   direction;
    uint16_t  distance;
    uint16_t  centreX;
    uint16_t  centreY;
} RF4CEHIDInputPinchReport;

/* RF4CEHIDInputRotationReport structure */
typedef struct RF4CEHIDInputRotationReport_cdi
{
    uint8_t  contactPresent;
    uint8_t  direction;
    uint8_t  magnitude;
} RF4CEHIDInputRotationReport;

/* RF4CEHIDInputPrivateReport structure */
typedef struct RF4CEHIDInputPrivateReport_cdi
{
    uint8_t  report[64];
} RF4CEHIDInputPrivateReport;

/* RF4CEHIDInputReportEventV0 structure */
typedef struct RF4CEHIDInputReportEventV0_cdi
{
    RF4CEIEEEAddress  address;
    uint8_t           reportID;
    union
    {
        RF4CEHIDInputContactReport   contactReport;
        RF4CEHIDInputTapReport       tapReport;
        RF4CEHIDInputScrollReport    scrollReport;
        RF4CEHIDInputPinchReport     pinchReport;
        RF4CEHIDInputRotationReport  rotationReport;
        RF4CEHIDInputPrivateReport   privateReport;
        RF4CEHIDInputKeyboardReport  keyboardReport;
        RF4CEHIDInputMouseReport     mouseReport;
    } u;
} RF4CEHIDInputReportEventV0;

/* RF4CEHIDInputCapsEx structure */
typedef struct RF4CEHIDInputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} RF4CEHIDInputCapsEx;

/* RF4CEHIDInputCapsV0 structure */
typedef struct RF4CEHIDInputCapsV0_cdi
{
    uint32_t  features;
    uint16_t  profileId;
    uint8_t   reportEventVersion;
} RF4CEHIDInputCapsV0;

/* RF4CEHIDInputGetRemoteAttribute structure */
typedef struct RF4CEHIDInputGetRemoteAttribute_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          attributeType;
} RF4CEHIDInputGetRemoteAttribute;

/* RF4CEHIDInputAttrSetRemoteIdleRates structure */
typedef struct RF4CEHIDInputAttrSetRemoteIdleRates_cdi
{
    uint8_t                numIdleRates;
    RF4CEHIDInputIdleRate  *idleRates;
} RF4CEHIDInputAttrSetRemoteIdleRates;

/* RF4CEHIDInputSetRemoteAttribute structure */
typedef struct RF4CEHIDInputSetRemoteAttribute_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          attributeType;
    union
    {
        RF4CEHIDInputAttrSetRemoteIdleRates  idleRates;
        uint8_t                              reserved[64];
    } u;
} RF4CEHIDInputSetRemoteAttribute;

/* Maximum Reports definitions. */
#define RF4CE_HID_INPUT_MAX_REPORTS_IN_LIST    (10U)

/* RF4CEHIDInputAttrGetSuppReportIDs structure */
typedef struct RF4CEHIDInputAttrGetSuppReportIDs_cdi
{
    uint8_t  numSupportedReports;
    uint8_t  supportedReportIDs[RF4CE_HID_INPUT_MAX_REPORTS_IN_LIST];
    uint8_t  isEndOfList;
} RF4CEHIDInputAttrGetSuppReportIDs;

/* RF4CEHIDInputAttrGetIdleRates structure */
typedef struct RF4CEHIDInputAttrGetIdleRates_cdi
{
    uint8_t                numIdleRates;
    RF4CEHIDInputIdleRate  idleRates[RF4CE_HID_INPUT_MAX_REPORTS_IN_LIST];
    uint8_t                isEndOfList;
} RF4CEHIDInputAttrGetIdleRates;

/* RF4CEHIDInputAttrGetTouchSensor structure */
typedef struct RF4CEHIDInputAttrGetTouchSensor_cdi
{
    uint8_t   origin;
    uint8_t   isGestureSupported;
    uint8_t   numContactFields;
    uint8_t   reliableContactIndex;
    uint8_t   resolutionX;
    uint8_t   resolutionY;
    uint16_t  coordinateXMax;
    uint16_t  coordinateYMax;
    uint8_t   shape;
} RF4CEHIDInputAttrGetTouchSensor;

/* RF4CEHIDInputAttrGetKeyboard structure */
typedef struct RF4CEHIDInputAttrGetKeyboard_cdi
{
    uint8_t  supportedModifiers;
    uint8_t  numKeys;
    uint8_t  numSimultaneousKeyPressMax;
    uint8_t  supportedIndicators;
} RF4CEHIDInputAttrGetKeyboard;

/* RF4CEHIDInputAttrGetMouse structure */
typedef struct RF4CEHIDInputAttrGetMouse_cdi
{
    uint32_t  numMouseButtons;
    int8_t    coordinateMax;
    int8_t    coordinateMin;
    uint32_t  resolution;
} RF4CEHIDInputAttrGetMouse;

/* RF4CEHIDInputResponseData structure */
typedef struct RF4CEHIDInputResponseData_cdi
{
    uint32_t  requestType;
    uint32_t  status;
    union
    {
        RF4CEHIDInputAttrGetSuppReportIDs  supportedIDs;
        RF4CEHIDInputAttrGetIdleRates      idleRates;
        RF4CEHIDInputAttrGetTouchSensor    touchSensor;
        RF4CEHIDInputAttrGetKeyboard       keyboard;
        RF4CEHIDInputAttrGetMouse          mouse;
        uint8_t                            reserved[64];
    } u;
} RF4CEHIDInputResponseData;

/* RF4CEHIDInputGetNextEvent structure */
typedef struct RF4CEHIDInputGetNextEvent_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          eventMask;
    union
    {
        RF4CEHIDInputResponseData  response;
        uint8_t                    reserved[64];
    } u;
} RF4CEHIDInputGetNextEvent;

/* Report Type definitions. */
#define RF4CE_HID_INPUT_REPORT_TYPE_KB_INDICATOR    (0x00000001U)

/* RF4CEHIDInputSendReportData structure */
typedef struct RF4CEHIDInputSendReportData_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          reportType;
    union
    {
        uint8_t  indicators;
        uint8_t  reserved[64];
    } u;
} RF4CEHIDInputSendReportData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define RF4CE_HID_INPUT_SUBSCRIBE_EVENTS              (int)CDI_IOW_I(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+0U))

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define RF4CE_HID_INPUT_GET_CAPS_EX_VERSIONS          (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_GET_CAPS_EX,
             RF4CEHIDInputCapsEx *arg);
*/
#define RF4CE_HID_INPUT_GET_CAPS_EX                   (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+2U), RF4CEHIDInputCapsEx)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_SET_ATTRIBUTES,
             RF4CEHIDInputAttributes *attributes);
*/
#define RF4CE_HID_INPUT_SET_ATTRIBUTES                (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+3U), RF4CEHIDInputAttributes)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_GET_ATTRIBUTES,
             RF4CEHIDInputAttributes *attributes);
*/
#define RF4CE_HID_INPUT_GET_ATTRIBUTES                (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+4U), RF4CEHIDInputAttributes)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_GET_REMOTE_ATTRIBUTES,
             RF4CEHIDInputGetRemoteAttribute *remoteRequest);
*/
#define RF4CE_HID_INPUT_GET_REMOTE_ATTRIBUTES         (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+5U), RF4CEHIDInputGetRemoteAttribute)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_SET_REMOTE_ATTRIBUTES,
             RF4CEHIDInputSetRemoteAttribute *attribute);
*/
#define RF4CE_HID_INPUT_SET_REMOTE_ATTRIBUTES         (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+6U), RF4CEHIDInputSetRemoteAttribute)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_GET_NEXT_EVENT,
             RF4CEHIDInputGetNextEvent *event);
*/
#define RF4CE_HID_INPUT_GET_NEXT_EVENT                (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+7U), RF4CEHIDInputGetNextEvent)

/* int ioctl(int fd,
             int request == RF4CE_HID_INPUT_SEND_REPORT,
             RF4CEHIDInputSendReportData *report);
*/
#define RF4CE_HID_INPUT_SEND_REPORT                   (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_HID_INPUT_BASE+8U), RF4CEHIDInputSendReportData)

#endif
/* End of File. */
