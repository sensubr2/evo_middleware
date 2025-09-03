/*****************************************************************************
 *  Copyright (c)   : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	:  MOR
 *  Task/Module Name    :  CDI to HDI key Conversion Layer
 *  File Name           		:  shim_extkey.h
 *  Author               		:
 *  Originated          		:  
 *
 *  Description         		:  Header file to handle the user keys
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Ayyappan R                        $$Date:  04Apr2014       $

 *******************************************************************************/
 
 /*
CQ(s):
------------
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479, Removed warnings CI_479
CQ=>ULive02210192 - Genie Tool Support: For HDMI CI_481
CQ=>ULive02230421  - Genie Tool Support: For USB Device CI_499
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
*/

#ifndef SHIM_GENIE_H
#define SHIM_GENIE_H

#include "type.h"
#include "stdint.h"

/*********************** defines ***********************/

/* UserInput CDI Key definitions. */
#define USER_INPUT_KEY_STANDBY               (0xE000U)
#define USER_INPUT_KEY_SELECT                (0xE001U)
#define USER_INPUT_KEY_BACK                  (0xE002U)
#define USER_INPUT_KEY_VOLUME_UP             (0xE003U)
#define USER_INPUT_KEY_VOLUME_DOWN           (0xE004U)
#define USER_INPUT_KEY_MUTE                  (0xE005U)
#define USER_INPUT_KEY_CHANNEL_UP            (0xE006U)
#define USER_INPUT_KEY_CHANNEL_DOWN          (0xE007U)
#define USER_INPUT_KEY_INTERACTIVE           (0xE008U)
#define USER_INPUT_KEY_HELP                  (0xE009U)
#define USER_INPUT_KEY_SERVICES              (0xE00AU)
#define USER_INPUT_KEY_GUIDE                 (0xE00BU)
#define USER_INPUT_KEY_MOSAIC                (0xE00CU)
#define USER_INPUT_KEY_CANCEL                (0xE00DU)
#define USER_INPUT_KEY_INFO                  (0xE00EU)
#define USER_INPUT_KEY_TEXT                  (0xE00FU)
#define USER_INPUT_KEY_TV                    (0xE010U)
#define USER_INPUT_KEY_RCH_UNPROGRAMMED      (0xE011U)
#define USER_INPUT_KEY_REMOTE_BATTERY_LOW    (0xE012U)
#define USER_INPUT_KEY_POWER_OFF             (0xE013U)
#define USER_INPUT_KEY_POWER_ON              (0xE014U)
#define USER_INPUT_KEY_HOME                  (0xE015U)
#define USER_INPUT_KEY_UP                    (0xE100U)
#define USER_INPUT_KEY_DOWN                  (0xE101U)
#define USER_INPUT_KEY_LEFT                  (0xE102U)
#define USER_INPUT_KEY_RIGHT                 (0xE103U)
#define USER_INPUT_KEY_RED                   (0xE200U)
#define USER_INPUT_KEY_GREEN                 (0xE201U)
#define USER_INPUT_KEY_YELLOW                (0xE202U)
#define USER_INPUT_KEY_BLUE                  (0xE203U)
#define USER_INPUT_KEY_PURPLE                (0xE204U)
#define USER_INPUT_KEY_NUMERIC_ZERO          (0xE300U)
#define USER_INPUT_KEY_NUMERIC_ONE           (0xE301U)
#define USER_INPUT_KEY_NUMERIC_TWO           (0xE302U)
#define USER_INPUT_KEY_NUMERIC_THREE         (0xE303U)
#define USER_INPUT_KEY_NUMERIC_FOUR          (0xE304U)
#define USER_INPUT_KEY_NUMERIC_FIVE          (0xE305U)
#define USER_INPUT_KEY_NUMERIC_SIX           (0xE306U)
#define USER_INPUT_KEY_NUMERIC_SEVEN         (0xE307U)
#define USER_INPUT_KEY_NUMERIC_EIGHT         (0xE308U)
#define USER_INPUT_KEY_NUMERIC_NINE          (0xE309U)
#define USER_INPUT_KEY_PLAY                  (0xE400U)
#define USER_INPUT_KEY_PAUSE                 (0xE401U)
#define USER_INPUT_KEY_STOP                  (0xE402U)
#define USER_INPUT_KEY_RECORD                (0xE403U)
#define USER_INPUT_KEY_FORWARD               (0xE404U)
#define USER_INPUT_KEY_FAST_FORWARD          (0xE405U)
#define USER_INPUT_KEY_REVERSE               (0xE406U)
#define USER_INPUT_KEY_FAST_REVERSE          (0xE407U)
#define USER_INPUT_KEY_STEP_FORWARD          (0xE408U)
#define USER_INPUT_KEY_STEP_BACKWARD         (0xE409U)
#define USER_INPUT_KEY_PLAY_PAUSE            (0xE40AU)
#define USER_INPUT_KEY_PRIVATE_000           (0xEF00U)
#define USER_INPUT_KEY_PRIVATE_001           (0xEF01U)
#define USER_INPUT_KEY_PRIVATE_002           (0xEF02U)
#define USER_INPUT_KEY_PRIVATE_003           (0xEF03U)
#define USER_INPUT_KEY_PRIVATE_004           (0xEF04U)
#define USER_INPUT_KEY_PRIVATE_005           (0xEF05U)
#define USER_INPUT_KEY_PRIVATE_006           (0xEF06U)
#define USER_INPUT_KEY_PRIVATE_007           (0xEF07U)
#define USER_INPUT_KEY_PRIVATE_008           (0xEF08U)
#define USER_INPUT_KEY_PRIVATE_009           (0xEF09U)
#define USER_INPUT_KEY_PRIVATE_010           (0xEF0AU)
#define USER_INPUT_KEY_PRIVATE_011           (0xEF0BU)
#define USER_INPUT_KEY_PRIVATE_012           (0xEF0CU)
#define USER_INPUT_KEY_PRIVATE_013           (0xEF0DU)
#define USER_INPUT_KEY_PRIVATE_014           (0xEF0EU)
#define USER_INPUT_KEY_PRIVATE_015           (0xEF0FU)
#define USER_INPUT_KEY_PRIVATE_016           (0xEF10U)
#define USER_INPUT_KEY_PRIVATE_017           (0xEF11U)
#define USER_INPUT_KEY_PRIVATE_018           (0xEF12U)
#define USER_INPUT_KEY_PRIVATE_019           (0xEF13U)
#define USER_INPUT_KEY_PRIVATE_020           (0xEF14U)
#define USER_INPUT_KEY_PRIVATE_021           (0xEF15U)
#define USER_INPUT_KEY_PRIVATE_022           (0xEF16U)
#define USER_INPUT_KEY_PRIVATE_023           (0xEF17U)
#define USER_INPUT_KEY_PRIVATE_024           (0xEF18U)
#define USER_INPUT_KEY_PRIVATE_025           (0xEF19U)
#define USER_INPUT_KEY_PRIVATE_026           (0xEF1AU)
#define USER_INPUT_KEY_PRIVATE_027           (0xEF1BU)
#define USER_INPUT_KEY_PRIVATE_028           (0xEF1CU)
#define USER_INPUT_KEY_PRIVATE_029           (0xEF1DU)
#define USER_INPUT_KEY_PRIVATE_030           (0xEF1EU)
#define USER_INPUT_KEY_PRIVATE_031           (0xEF1FU)
#define USER_INPUT_KEY_PRIVATE_032           (0xEF20U)
#define USER_INPUT_KEY_PRIVATE_033           (0xEF21U)
#define USER_INPUT_KEY_PRIVATE_034           (0xEF22U)
#define USER_INPUT_KEY_PRIVATE_035           (0xEF23U)
#define USER_INPUT_KEY_PRIVATE_036           (0xEF24U)
#define USER_INPUT_KEY_PRIVATE_037           (0xEF25U)
#define USER_INPUT_KEY_PRIVATE_038           (0xEF26U)
#define USER_INPUT_KEY_PRIVATE_039           (0xEF27U)
#define USER_INPUT_KEY_PRIVATE_040           (0xEF28U)
#define USER_INPUT_KEY_PRIVATE_041           (0xEF29U)
#define USER_INPUT_KEY_PRIVATE_042           (0xEF2AU)
#define USER_INPUT_KEY_PRIVATE_043           (0xEF2BU)
#define USER_INPUT_KEY_PRIVATE_044           (0xEF2CU)
#define USER_INPUT_KEY_PRIVATE_045           (0xEF2DU)
#define USER_INPUT_KEY_PRIVATE_046           (0xEF2EU)
#define USER_INPUT_KEY_PRIVATE_047           (0xEF2FU)
#define USER_INPUT_KEY_PRIVATE_048           (0xEF30U)
#define USER_INPUT_KEY_PRIVATE_049           (0xEF31U)
#define USER_INPUT_KEY_PRIVATE_050           (0xEF32U)
#define USER_INPUT_KEY_PRIVATE_051           (0xEF33U)
#define USER_INPUT_KEY_PRIVATE_052           (0xEF34U)
#define USER_INPUT_KEY_PRIVATE_053           (0xEF35U)
#define USER_INPUT_KEY_PRIVATE_054           (0xEF36U)
#define USER_INPUT_KEY_PRIVATE_055           (0xEF37U)
#define USER_INPUT_KEY_PRIVATE_056           (0xEF38U)
#define USER_INPUT_KEY_PRIVATE_057           (0xEF39U)
#define USER_INPUT_KEY_PRIVATE_058           (0xEF3AU)
#define USER_INPUT_KEY_PRIVATE_059           (0xEF3BU)
#define USER_INPUT_KEY_PRIVATE_060           (0xEF3CU)
#define USER_INPUT_KEY_PRIVATE_061           (0xEF3DU)
#define USER_INPUT_KEY_PRIVATE_062           (0xEF3EU)
#define USER_INPUT_KEY_PRIVATE_063           (0xEF3FU)
#define USER_INPUT_KEY_PRIVATE_064           (0xEF40U)
#define USER_INPUT_KEY_PRIVATE_065           (0xEF41U)
#define USER_INPUT_KEY_PRIVATE_066           (0xEF42U)
#define USER_INPUT_KEY_PRIVATE_067           (0xEF43U)
#define USER_INPUT_KEY_PRIVATE_068           (0xEF44U)
#define USER_INPUT_KEY_PRIVATE_069           (0xEF45U)
#define USER_INPUT_KEY_PRIVATE_070           (0xEF46U)
#define USER_INPUT_KEY_PRIVATE_071           (0xEF47U)
#define USER_INPUT_KEY_PRIVATE_072           (0xEF48U)
#define USER_INPUT_KEY_PRIVATE_073           (0xEF49U)
#define USER_INPUT_KEY_PRIVATE_074           (0xEF4AU)
#define USER_INPUT_KEY_PRIVATE_075           (0xEF4BU)
#define USER_INPUT_KEY_PRIVATE_076           (0xEF4CU)
#define USER_INPUT_KEY_PRIVATE_077           (0xEF4DU)
#define USER_INPUT_KEY_PRIVATE_078           (0xEF4EU)
#define USER_INPUT_KEY_PRIVATE_079           (0xEF4FU)
#define USER_INPUT_KEY_PRIVATE_080           (0xEF50U)
#define USER_INPUT_KEY_PRIVATE_081           (0xEF51U)
#define USER_INPUT_KEY_PRIVATE_082           (0xEF52U)
#define USER_INPUT_KEY_PRIVATE_083           (0xEF53U)
#define USER_INPUT_KEY_PRIVATE_084           (0xEF54U)
#define USER_INPUT_KEY_PRIVATE_085           (0xEF55U)
#define USER_INPUT_KEY_PRIVATE_086           (0xEF56U)
#define USER_INPUT_KEY_PRIVATE_087           (0xEF57U)
#define USER_INPUT_KEY_PRIVATE_088           (0xEF58U)
#define USER_INPUT_KEY_PRIVATE_089           (0xEF59U)
#define USER_INPUT_KEY_PRIVATE_090           (0xEF5AU)
#define USER_INPUT_KEY_PRIVATE_091           (0xEF5BU)
#define USER_INPUT_KEY_PRIVATE_092           (0xEF5CU)
#define USER_INPUT_KEY_PRIVATE_093           (0xEF5DU)
#define USER_INPUT_KEY_PRIVATE_094           (0xEF5EU)
#define USER_INPUT_KEY_PRIVATE_095           (0xEF5FU)
#define USER_INPUT_KEY_PRIVATE_096           (0xEF60U)
#define USER_INPUT_KEY_PRIVATE_097           (0xEF61U)
#define USER_INPUT_KEY_PRIVATE_098           (0xEF62U)
#define USER_INPUT_KEY_PRIVATE_099           (0xEF63U)
#define USER_INPUT_KEY_PRIVATE_100           (0xEF64U)
#define USER_INPUT_KEY_PRIVATE_101           (0xEF65U)
#define USER_INPUT_KEY_PRIVATE_102           (0xEF66U)
#define USER_INPUT_KEY_PRIVATE_103           (0xEF67U)
#define USER_INPUT_KEY_PRIVATE_104           (0xEF68U)
#define USER_INPUT_KEY_PRIVATE_105           (0xEF69U)
#define USER_INPUT_KEY_PRIVATE_106           (0xEF6AU)
#define USER_INPUT_KEY_PRIVATE_107           (0xEF6BU)
#define USER_INPUT_KEY_PRIVATE_108           (0xEF6CU)
#define USER_INPUT_KEY_PRIVATE_109           (0xEF6DU)
#define USER_INPUT_KEY_PRIVATE_110           (0xEF6EU)
#define USER_INPUT_KEY_PRIVATE_111           (0xEF6FU)
#define USER_INPUT_KEY_PRIVATE_112           (0xEF70U)
#define USER_INPUT_KEY_PRIVATE_113           (0xEF71U)
#define USER_INPUT_KEY_PRIVATE_114           (0xEF72U)
#define USER_INPUT_KEY_PRIVATE_115           (0xEF73U)
#define USER_INPUT_KEY_PRIVATE_116           (0xEF74U)
#define USER_INPUT_KEY_PRIVATE_117           (0xEF75U)
#define USER_INPUT_KEY_PRIVATE_118           (0xEF76U)
#define USER_INPUT_KEY_PRIVATE_119           (0xEF77U)
#define USER_INPUT_KEY_PRIVATE_120           (0xEF78U)
#define USER_INPUT_KEY_PRIVATE_121           (0xEF79U)
#define USER_INPUT_KEY_PRIVATE_122           (0xEF7AU)
#define USER_INPUT_KEY_PRIVATE_123           (0xEF7BU)
#define USER_INPUT_KEY_PRIVATE_124           (0xEF7CU)
#define USER_INPUT_KEY_PRIVATE_125           (0xEF7DU)
#define USER_INPUT_KEY_PRIVATE_126           (0xEF7EU)
#define USER_INPUT_KEY_PRIVATE_127           (0xEF7FU)
#define USER_INPUT_KEY_PRIVATE_128           (0xEF80U)
#define USER_INPUT_KEY_PRIVATE_129           (0xEF81U)
#define USER_INPUT_KEY_PRIVATE_130           (0xEF82U)
#define USER_INPUT_KEY_PRIVATE_131           (0xEF83U)
#define USER_INPUT_KEY_PRIVATE_132           (0xEF84U)
#define USER_INPUT_KEY_PRIVATE_133           (0xEF85U)
#define USER_INPUT_KEY_PRIVATE_134           (0xEF86U)
#define USER_INPUT_KEY_PRIVATE_135           (0xEF87U)
#define USER_INPUT_KEY_PRIVATE_136           (0xEF88U)
#define USER_INPUT_KEY_PRIVATE_137           (0xEF89U)
#define USER_INPUT_KEY_PRIVATE_138           (0xEF8AU)
#define USER_INPUT_KEY_PRIVATE_139           (0xEF8BU)
#define USER_INPUT_KEY_PRIVATE_140           (0xEF8CU)
#define USER_INPUT_KEY_PRIVATE_141           (0xEF8DU)
#define USER_INPUT_KEY_PRIVATE_142           (0xEF8EU)
#define USER_INPUT_KEY_PRIVATE_143           (0xEF8FU)
#define USER_INPUT_KEY_PRIVATE_144           (0xEF90U)
#define USER_INPUT_KEY_PRIVATE_145           (0xEF91U)
#define USER_INPUT_KEY_PRIVATE_146           (0xEF92U)
#define USER_INPUT_KEY_PRIVATE_147           (0xEF93U)
#define USER_INPUT_KEY_PRIVATE_148           (0xEF94U)
#define USER_INPUT_KEY_PRIVATE_149           (0xEF95U)
#define USER_INPUT_KEY_PRIVATE_150           (0xEF96U)
#define USER_INPUT_KEY_PRIVATE_151           (0xEF97U)
#define USER_INPUT_KEY_PRIVATE_152           (0xEF98U)
#define USER_INPUT_KEY_PRIVATE_153           (0xEF99U)
#define USER_INPUT_KEY_PRIVATE_154           (0xEF9AU)
#define USER_INPUT_KEY_PRIVATE_155           (0xEF9BU)
#define USER_INPUT_KEY_PRIVATE_156           (0xEF9CU)
#define USER_INPUT_KEY_PRIVATE_157           (0xEF9DU)
#define USER_INPUT_KEY_PRIVATE_158           (0xEF9EU)
#define USER_INPUT_KEY_PRIVATE_159           (0xEF9FU)
#define USER_INPUT_KEY_PRIVATE_160           (0xEFA0U)
#define USER_INPUT_KEY_PRIVATE_161           (0xEFA1U)
#define USER_INPUT_KEY_PRIVATE_162           (0xEFA2U)
#define USER_INPUT_KEY_PRIVATE_163           (0xEFA3U)
#define USER_INPUT_KEY_PRIVATE_164           (0xEFA4U)
#define USER_INPUT_KEY_PRIVATE_165           (0xEFA5U)
#define USER_INPUT_KEY_PRIVATE_166           (0xEFA6U)
#define USER_INPUT_KEY_PRIVATE_167           (0xEFA7U)
#define USER_INPUT_KEY_PRIVATE_168           (0xEFA8U)
#define USER_INPUT_KEY_PRIVATE_169           (0xEFA9U)
#define USER_INPUT_KEY_PRIVATE_170           (0xEFAAU)
#define USER_INPUT_KEY_PRIVATE_171           (0xEFABU)
#define USER_INPUT_KEY_PRIVATE_172           (0xEFACU)
#define USER_INPUT_KEY_PRIVATE_173           (0xEFADU)
#define USER_INPUT_KEY_PRIVATE_174           (0xEFAEU)
#define USER_INPUT_KEY_PRIVATE_175           (0xEFAFU)
#define USER_INPUT_KEY_PRIVATE_176           (0xEFB0U)
#define USER_INPUT_KEY_PRIVATE_177           (0xEFB1U)
#define USER_INPUT_KEY_PRIVATE_178           (0xEFB2U)
#define USER_INPUT_KEY_PRIVATE_179           (0xEFB3U)
#define USER_INPUT_KEY_PRIVATE_180           (0xEFB4U)
#define USER_INPUT_KEY_PRIVATE_181           (0xEFB5U)
#define USER_INPUT_KEY_PRIVATE_182           (0xEFB6U)
#define USER_INPUT_KEY_PRIVATE_183           (0xEFB7U)
#define USER_INPUT_KEY_PRIVATE_184           (0xEFB8U)
#define USER_INPUT_KEY_PRIVATE_185           (0xEFB9U)
#define USER_INPUT_KEY_PRIVATE_186           (0xEFBAU)
#define USER_INPUT_KEY_PRIVATE_187           (0xEFBBU)
#define USER_INPUT_KEY_PRIVATE_188           (0xEFBCU)
#define USER_INPUT_KEY_PRIVATE_189           (0xEFBDU)
#define USER_INPUT_KEY_PRIVATE_190           (0xEFBEU)
#define USER_INPUT_KEY_PRIVATE_191           (0xEFBFU)
#define USER_INPUT_KEY_PRIVATE_192           (0xEFC0U)
#define USER_INPUT_KEY_PRIVATE_193           (0xEFC1U)
#define USER_INPUT_KEY_PRIVATE_194           (0xEFC2U)
#define USER_INPUT_KEY_PRIVATE_195           (0xEFC3U)
#define USER_INPUT_KEY_PRIVATE_196           (0xEFC4U)
#define USER_INPUT_KEY_PRIVATE_197           (0xEFC5U)
#define USER_INPUT_KEY_PRIVATE_198           (0xEFC6U)
#define USER_INPUT_KEY_PRIVATE_199           (0xEFC7U)
#define USER_INPUT_KEY_PRIVATE_200           (0xEFC8U)
#define USER_INPUT_KEY_PRIVATE_201           (0xEFC9U)
#define USER_INPUT_KEY_PRIVATE_202           (0xEFCAU)
#define USER_INPUT_KEY_PRIVATE_203           (0xEFCBU)
#define USER_INPUT_KEY_PRIVATE_204           (0xEFCCU)
#define USER_INPUT_KEY_PRIVATE_205           (0xEFCDU)
#define USER_INPUT_KEY_PRIVATE_206           (0xEFCEU)
#define USER_INPUT_KEY_PRIVATE_207           (0xEFCFU)
#define USER_INPUT_KEY_PRIVATE_208           (0xEFD0U)
#define USER_INPUT_KEY_PRIVATE_209           (0xEFD1U)
#define USER_INPUT_KEY_PRIVATE_210           (0xEFD2U)
#define USER_INPUT_KEY_PRIVATE_211           (0xEFD3U)
#define USER_INPUT_KEY_PRIVATE_212           (0xEFD4U)
#define USER_INPUT_KEY_PRIVATE_213           (0xEFD5U)
#define USER_INPUT_KEY_PRIVATE_214           (0xEFD6U)
#define USER_INPUT_KEY_PRIVATE_215           (0xEFD7U)
#define USER_INPUT_KEY_PRIVATE_216           (0xEFD8U)
#define USER_INPUT_KEY_PRIVATE_217           (0xEFD9U)
#define USER_INPUT_KEY_PRIVATE_218           (0xEFDAU)
#define USER_INPUT_KEY_PRIVATE_219           (0xEFDBU)
#define USER_INPUT_KEY_PRIVATE_220           (0xEFDCU)
#define USER_INPUT_KEY_PRIVATE_221           (0xEFDDU)
#define USER_INPUT_KEY_PRIVATE_222           (0xEFDEU)
#define USER_INPUT_KEY_PRIVATE_223           (0xEFDFU)
#define USER_INPUT_KEY_PRIVATE_224           (0xEFE0U)
#define USER_INPUT_KEY_PRIVATE_225           (0xEFE1U)
#define USER_INPUT_KEY_PRIVATE_226           (0xEFE2U)
#define USER_INPUT_KEY_PRIVATE_227           (0xEFE3U)
#define USER_INPUT_KEY_PRIVATE_228           (0xEFE4U)
#define USER_INPUT_KEY_PRIVATE_229           (0xEFE5U)
#define USER_INPUT_KEY_PRIVATE_230           (0xEFE6U)
#define USER_INPUT_KEY_PRIVATE_231           (0xEFE7U)
#define USER_INPUT_KEY_PRIVATE_232           (0xEFE8U)
#define USER_INPUT_KEY_PRIVATE_233           (0xEFE9U)
#define USER_INPUT_KEY_PRIVATE_234           (0xEFEAU)
#define USER_INPUT_KEY_PRIVATE_235           (0xEFEBU)
#define USER_INPUT_KEY_PRIVATE_236           (0xEFECU)
#define USER_INPUT_KEY_PRIVATE_237           (0xEFEDU)
#define USER_INPUT_KEY_PRIVATE_238           (0xEFEEU)
#define USER_INPUT_KEY_PRIVATE_239           (0xEFEFU)
#define USER_INPUT_KEY_PRIVATE_240           (0xEFF0U)
#define USER_INPUT_KEY_PRIVATE_241           (0xEFF1U)
#define USER_INPUT_KEY_PRIVATE_242           (0xEFF2U)
#define USER_INPUT_KEY_PRIVATE_243           (0xEFF3U)
#define USER_INPUT_KEY_PRIVATE_244           (0xEFF4U)
#define USER_INPUT_KEY_PRIVATE_245           (0xEFF5U)
#define USER_INPUT_KEY_PRIVATE_246           (0xEFF6U)
#define USER_INPUT_KEY_PRIVATE_247           (0xEFF7U)
#define USER_INPUT_KEY_PRIVATE_248           (0xEFF8U)
#define USER_INPUT_KEY_PRIVATE_249           (0xEFF9U)
#define USER_INPUT_KEY_PRIVATE_250           (0xEFFAU)
#define USER_INPUT_KEY_PRIVATE_251           (0xEFFBU)
#define USER_INPUT_KEY_PRIVATE_252           (0xEFFCU)
#define USER_INPUT_KEY_PRIVATE_253           (0xEFFDU)
#define USER_INPUT_KEY_PRIVATE_254           (0xEFFEU)
#define USER_INPUT_KEY_PRIVATE_255           (0xEFFFU)


#define SHIM_HDMI_MAX_DEVICES 1

#define SHIM_HDMI_DEVICE_0  0

#define MAX_HDCP_AUTH_FAILURE_RETRIES  4

/* The delay introduced between a HOTPLUG event and its propagation to CORE */
#define SHIM_HDMI_SETTLING_TIME        10

/*********************** ENUMS AND STRUCTURES ***********************/

/*------------------ Remote --------------- */
typedef enum 
{
    IR_KEY,
    FP_KEY
}SHIM_KEY_TYPE;

typedef struct UserInput
{
	uint32_t  			KeyValue;	/*32-bit raw CDI Key */
	SHIM_KEY_TYPE 	KeyType;		/* Either IR (or) FP */
}SHIM_USERIO_KEY;
/*-----------------------------------------*/


/*------------------ RF ------------------- */
typedef enum 
{
    FRONT_END_UNLOCKED,
    FRONT_END_LOCKED,
    FRONT_END_NOT_CONNECTED,
    FRONT_END_CONNECTED
}SHIM_TUNER_EVENTS;

typedef struct FrontEnd
{
	DEVICE_NO				Device_no;		/* Tuner Device index */
	uint32_t					Mode;				/* Tuner Mode (DVBS/DVBS2/DVBT) */
	SHIM_TUNER_EVENTS 	Event;			/* Tuner events */
	void 		   				*payload;		/* Payload data pass to core */
	USHORT 					payload_size; 	/* size of the payload */
}SHIM_RF_FRONT_END;

/*-----------------------------------------*/


/*------------------ HDMI -----------------*/

typedef enum
{
	HDMI_HOTUNPLUGGED,
	HDMI_HOTPLUGGED
}SHIM_HDMI_DEV_EVENTS;


typedef struct DevHdmi
{
	SHIM_HDMI_DEV_EVENTS Event;		/* HDMI events */

}SHIM_HDMI_DEV_OUTPUT;

/*-----------------------------------------*/

/*-------------- USB/SATA/RGMII-----------*/

typedef enum
{
	PNP_DEV_HOTPLUGGED,
	PNP_DEV_HOTUNPLUGGED
}SHIM_PNP_DEV_EVENT;

typedef struct PNPDev
{
	UBYTE DeviceNo;
	SHIM_PNP_DEV_EVENT Event;		/* PNP Device events */
}SHIM_PNP_DEVICE;

/*-----------------------------------------*/

/*------------------DeviceInfo-------------*/
typedef enum
{
	USER_INPUT_DEVICE,	/* IR/FP*/	
	RF_FRONT_END,			/* Tuner */
	HDMI_DEV_OUTPUT,		/* HDMI */
	PNP_DEVICE					/*USB/SATA/RGMII*/
}SHIM_DEVICE_TYPE;

typedef struct DeviceInfo
{
	SHIM_DEVICE_TYPE 			DevType;		
	union
	{
		SHIM_USERIO_KEY  			UserIOKey;
		SHIM_RF_FRONT_END		FrontEnd;
		SHIM_HDMI_DEV_OUTPUT 	DevHdmi;
		SHIM_PNP_DEVICE			PNPDevice;
	} u;
}SHIM_DEVICE_INFO;


/*********************** FUNCTION PROTOTYPES ***********************/

/* This API only used to simulate and reset the device events */
int SHIM_GenerateDeviceEvent(SHIM_DEVICE_INFO *pDevInfo);
int SHIM_StopDeviceEvent(SHIM_DEVICE_INFO *pDevInfo);

/* This API only used to stop the Externel (IR/FP) key events */
int SHIM_StopExternalKeys(BOOLEAN bstatus ); /*1=>STOP*/

/*******************************************************************/
#endif /*SHIM_GENIE_H*/

