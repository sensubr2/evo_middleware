/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef NATHDMICEC_MOCK_HEADER
#define NATHDMICEC_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "type.h"
#include "apitype.h"
#include "nat.h"
#include "hdmicec.h"
#include "nathdmicec.h"

#ifndef JNI_TRUE
#define JNI_TRUE  (1)
#endif
#ifndef JNI_FALSE
#define JNI_FALSE (0)
#endif
#ifndef JNI_OK
#define JNI_OK    (0)
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif

#ifndef NATHDMICEC_JNICALL_TYPES_FOR_L1
#define NATHDMICEC_JNICALL_TYPES_FOR_L1
typedef long jint;
typedef unsigned char jboolean;
typedef void* jclass;
#endif

NATEXPORT jint NATCALL NATHDMICEC_nativeIsEnabled(
    _in_ NatEnv *env, jclass thisClass);
NATEXPORT jint NATCALL NATHDMICEC_nativeSetEnabled(
    _in_ NatEnv *env, jclass thisClass, _in_ jboolean enable);
NATEXPORT jint NATCALL NATHDMICEC_nativeIsOneTouchPlayEnabled(
    _in_ NatEnv *env, jclass thisClass);
NATEXPORT jint NATCALL NATHDMICEC_nativeSetOneTouchPlayEnabled(
    _in_ NatEnv *env, jclass thisClass, _in_ jboolean enable);

jint Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsEnabled(
    NatEnv *env, jclass thisClass);
jint Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetEnabled(
    NatEnv *env, jclass thisClass, jboolean enable);
jint Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsOneTouchPlayEnabled(
    NatEnv *env, jclass thisClass);
jint Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetOneTouchPlayEnabled(
    NatEnv *env, jclass thisClass, jboolean enable);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class epgEngine_nathdmicecMock : public EvoModuleMock
{
public:
    virtual ~epgEngine_nathdmicecMock() {}

    MOCK_METHOD(STATUS, ENGAPIHdmiCecIsEnabled, (_out_ BOOLEAN *cec_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecEnable, (_in_ BOOLEAN cec_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecIsOneTouchPlayEnabled,
        (_out_ BOOLEAN *one_touch_play_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecOneTouchPlayEnable,
        (_in_ BOOLEAN one_touch_play_enable), ());
};

#endif /* NATHDMICEC_MOCK_HEADER */
