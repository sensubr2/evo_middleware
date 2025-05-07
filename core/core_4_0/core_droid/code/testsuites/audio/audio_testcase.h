/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : Audio testcases
*  File Name           : audio_testcase.h
*  Author              : Manjunath B
*  Originated          : 01/06/2011
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _AUDIO_TESTCASE_H_
#define _AUDIO_TESTCASE_H_

        /******************************************************************
        *                AUDIO input matrix related testcases
        *******************************************************************/
STATUS Test_AUDIO_SanityScenarios(USHORT index);

        /******************************************************************
        *                AUDIO override related testcases
        *******************************************************************/
STATUS Test_AUDIO_OverrideTestcases(USHORT index);

        /******************************************************************
        *  Local droid function to get the audio langs of the current service
        *******************************************************************/
STATUS Test_AUDIO_GetAudioLangs(ISO639 *desc_lang, AUDIO_COMPONENT_TYPE *desc_type);

        /******************************************************************
        *                API level testcases
        *******************************************************************/
/* Test to get the number of audio langs present in the current
   service by passing all valid params */
STATUS AUDIO_101_GetNumOfAudioLangs(void);

/* Testcase to test the number of audio langs present in the service by passing
   NULL param */
STATUS AUDIO_102_GetNumOfAudioLangsForNullParam(void);

/* Testcase to set the audio preference langages by passing all
   valid params */
STATUS AUDIO_103_SetAndEnquireAudioLang(void);

/* Testcase to set & Enquire the audio prefernce langs for
   invalid params*/
STATUS AUDIO_104_SetAndEnquireAudioLangForInvalidParam(void);

/* Testcase to enquire the current audio type by passing all
   valid params */
STATUS AUDIO_105_EnquireCurrentAudioType(void);

/* Testcase to enquire the current audio type by passing NULL parameter*/
STATUS AUDIO_106_EnquireCurrentAudioTypeNullParam(void);

/* Testacse to enquire the current audio language by passing NULL param */
STATUS AUDIO_107_EnquireCurrentAudioLangNullParam(void);

/* Testcase to set the DD status by passing valid parameter */
STATUS AUDIO_108_SetAndEnquireDolbyStatus(void);

/* Testacse to set and enquire the DD status by passing invalid parameters */
STATUS AUDIO_109_SetAndEnquireInvalidDolbyStatus(void);

/* Testcase to enquire current audio index by passing valid param */
STATUS AUDIO_110_EnquireCurrentAudioIndexForInvalidParam(void);

/* Testcase to get lang desc by passing NULL params */
STATUS AUDIO_111_AudioLangDescForNullParams(void);

/* Testcase to get lang desc by passing invalid params */
STATUS AUDIO_112_AudioLangDescForInvalidParams(void);

/* Testcase to override the language for invalid & NULL params */
STATUS AUDIO_113_OverrideLangForInvalidParams(void);

#endif /* _AUDIO_TESTCASE_H_ */
