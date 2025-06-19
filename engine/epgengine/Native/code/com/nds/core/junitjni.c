
#include "type.h"
#include "apitype.h"
#include "com_nds.h"

#include "nat.h"
#include "jni.h"

NATEXPORT jint NATCALL Java_com_nds_core_test_JunitHelper_natJUnitTriggerSelfEvent
    (NatEnv* env, jclass thisClass)
{
    return (jint)TiggerSelfEvent();
}

