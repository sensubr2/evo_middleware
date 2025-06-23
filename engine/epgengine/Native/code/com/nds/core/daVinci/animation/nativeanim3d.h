// 

typedef struct _JNI_3D_ANIMATION_SRC{
    jstring animationName;
    jint 		    texID;
} JNI_3D_ANIMATION_SRC;

typedef struct _JNI_3D_ANIMATION_CONFIGURATION
{
    jint configType;

    jobjectArray j3DAnimSrcList;
    jobject sceneHdl;
    jint startMarker;
    jint endMarker;
    jint loopPlayMode;
    jint loopCount;
}JNI_3D_ANIMATION_CONFIGURATION;


typedef struct _JNI_SCENE
{
	jint   jScnHandle;
	jint   jScnMgrHandle;
} JNI_SCENE;

