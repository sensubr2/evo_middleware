#include "vm_defs.h"
#include "mchai.h"

#include "type.h"
#include "apitype.h"
#include "com_nds.h"

#include "nat.h"
#include "jni.h"

#include "applog.h"


#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#include "gre_misc.h"
#endif


NATEXPORT jint NATCALL Java_com_nds_core_VideoOutputGroup_natGetCurrentAspectRatio(NatEnv* env, jclass thisClass)
{
	STATUS status = ERROR;
	jint jaspect_ratio =JNI_ERROR;
	TV_ASPECT_RATIOS aspectRatio;
	ULONG displayFormat;
	#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	status = APIGetPictureFormat(&aspectRatio,  &displayFormat);
	#endif
	jaspect_ratio = (jint)aspectRatio;
	return ((status == OK) ? jaspect_ratio : JNI_ERROR);
}


NATEXPORT jint NATCALL Java_com_nds_core_VideoOutputGroup_natGetCurrentDisplayFormat(NatEnv* env, jclass thisClass)
{
	STATUS status = ERROR;
	jint jdisplay_format =JNI_ERROR;
	ULONG displayFormat;
	TV_ASPECT_RATIOS aspectRatio;
	#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	status = APIGetPictureFormat(&aspectRatio,  &displayFormat);
	#endif
	jdisplay_format = (jint)displayFormat;
	return ((status == OK) ? jdisplay_format : JNI_ERROR);
}




