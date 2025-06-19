/** Generated file: DO NOT MODIFY! **/


#include "mchai.h"
#include "nat.h"


static const u32 vm_natvfn_tab[] = {
	0x2b5f9d0d,	/* com/nds/core/ApplicationSigning setAppSignStatusCallBack (Ljava/lang/Object;)V*/
	0x1d8dc6b5,	/* com/nds/core/ArchiveFileInfo natGetArchiveFileMembers (II[Ljava/lang/String;)I*/
	0xc5beb93,	/* com/nds/core/ArchiveFileInfo natGetArchiveFileRoot (I)Ljava/lang/String;*/
	0x562bab23,	/* com/nds/core/ArchiveFileInfo natGetNumOfFilesInArchive (I)I*/
	0x86a617a4,	/* com/nds/core/AudioControl getAudioControlValue (I)I*/
	0x2499c6c6,	/* com/nds/core/AudioControl natGetRouting ()I*/
	0xc05b11fb,	/* com/nds/core/AudioControl natOverrideDefaultAudio (Ljava/lang/String;)I*/
	0xdd76cef1,	/* com/nds/core/AudioControl natSetAudioRouting (I)I*/
	0x27e54492,	/* com/nds/core/AudioControl setAudioControlValue (II)Z*/
	0x2a30df76,	/* com/nds/core/AudioControl setAudioControlValue (ZZ)Z*/
	0xf2420477,	/* com/nds/core/BookingReminderHelper getStringFromRef (I)Ljava/lang/String;*/
	0x95a69d67,	/* com/nds/core/BookingReminderHelper setBookingCallback (Lcom/nds/core/BookingReminderHelper$BookingReminderHandler;)V*/
	0x86542dc1,	/* com/nds/core/CoreApp natIsAppLaunchAllowed (Ljava/lang/String;I)Z*/
	0x3acfbf57,	/* com/nds/core/CoreApp natShowDocument (Ljava/lang/String;)I*/
	0xd6a56368,	/* com/nds/core/CoreApp natShowDocumentNew (Ljava/lang/String;I)I*/
	0xfb30a769,	/* com/nds/core/CoreApp natShowDocumentWithStartConfigObj (Lcom/nds/core/AppStartConfig;I)I*/
	0x46577670,	/* com/nds/core/CoreAudio natFreeHandle (I)V*/
	0x3df34517,	/* com/nds/core/CoreAudio natGetData (Lcom/nds/core/CoreFile;I)I*/
	0x62d2dbd4,	/* com/nds/core/CoreAudio natInstallAudioFileStatusListener (Lcom/nds/core/CoreAudio$acl;)V*/
	0xeb6b8a73,	/* com/nds/core/CoreAudio natPlayAudio ([BI)V*/
	0x5c899720,	/* com/nds/core/CoreAudio natPlayAudio_Ex (I)V*/
	0xdd9e4d3b,	/* com/nds/core/CoreAudio natStopAudio ()V*/
	0xcd96a7ba,	/* com/nds/core/CoreAudio natStopAudio_Ex (I)V*/
	0x2168c3fd,	/* com/nds/core/CoreAudio natUninstallAudioFileStatusListener ()V*/
	0xe60bdb5,	/* com/nds/core/CoreAudio nataudioFinalizer ()V*/
	0x594c2476,	/* com/nds/core/CoreFileInfo natgetMIMEType (I)Ljava/lang/String;*/
	0xe9672b96,	/* com/nds/core/CoreFile natAddListener (Lcom/nds/core/CoreFile$PrivateFileListener;I)V*/
	0x57644875,	/* com/nds/core/CoreFile natAvailable ()I*/
	0x1a94d85e,	/* com/nds/core/CoreFile natClearUnusedObjects (B)Z*/
	0xa6437e86,	/* com/nds/core/CoreFile natClose ()I*/
	0x5b854a44,	/* com/nds/core/CoreFile natCoreFileFinalizer (Lcom/nds/core/CoreFile;)V*/
	0xaa1c7be7,	/* com/nds/core/CoreFile natCreateObjectTag ()I*/
	0xaf30c9ae,	/* com/nds/core/CoreFile natGetErrorInfo (Lcom/nds/core/CoreFileErrorInfo;)I*/
	0x89897ce3,	/* com/nds/core/CoreFile natGetInfo (I)I*/
	0x7e1f4e96,	/* com/nds/core/CoreFile natIsArchiveFile (Lcom/nds/core/CoreFile;)I*/
	0x43578e11,	/* com/nds/core/CoreFile natLength ()J*/
	0x93a717f2,	/* com/nds/core/CoreFile natOpen (Ljava/lang/String;)I*/
	0xdc345995,	/* com/nds/core/CoreFile natOpenWithData (Ljava/lang/String;[BII)I*/
	0xaa003fc0,	/* com/nds/core/CoreFile natOpenWithData (Ljava/lang/String;[B[BII)I*/
	0xd1f46417,	/* com/nds/core/CoreFile natPreload (Ljava/lang/String;)I*/
	0x671c1ad3,	/* com/nds/core/CoreFile natRead ([BII)I*/
	0xaeab3daf,	/* com/nds/core/CoreFile natReset ()I*/
	0x2bc5faf3,	/* com/nds/core/CoreFile natSetCoreFileObject ()V*/
	0x490e6403,	/* com/nds/core/CoreFile natSetCoreFileSemaphore (I)V*/
	0x2072ccf9,	/* com/nds/core/CoreFile natSetHTTPHeaderField ([B[B)I*/
	0x8811d7e5,	/* com/nds/core/CoreFile natSetPriority (I)I*/
	0xafd20a31,	/* com/nds/core/CoreFile natSetRedirection (I)I*/
	0x460664fc,	/* com/nds/core/CoreFile natSkip (J)J*/
	0x60c22a71,	/* com/nds/core/CoreMain isDebugMode ()Z*/
	0xec79b659,	/* com/nds/core/CoreMain natIsJEPGinTransitToUnFreeze ()Z*/
	0x4edc900,	/* com/nds/core/CoreMain natSetAppicationStartListenerCallBack (Lcom/nds/core/CoreMain$AppicationStartListener;)V*/
	0xc7ba000e,	/* com/nds/core/CoreMain registerVersion (Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V*/
	0x954baeb1,	/* com/nds/core/CoreMain setLauncherFinalizerObject (Lcom/nds/core/CoreApp;Lcom/nds/core/FinalizerObject;)V*/
	0x97b912fa,	/* com/nds/core/Environment coreIdentityIntValue ()I*/
	0x3517d2f7,	/* com/nds/core/Environment getApplicationName ()Ljava/lang/String;*/
	0xe0791391,	/* com/nds/core/Environment getApplicationPath ([B)I*/
	0xeadec3d6,	/* com/nds/core/Environment getOSTimeMs ()I*/
	0x9a9c753a,	/* com/nds/core/Environment getScreenHeight ()I*/
	0x8cfaa559,	/* com/nds/core/Environment getScreenWidth ()I*/
	0x38e3cf89,	/* com/nds/core/Environment natConfigureUserAgent (Ljava/lang/String;)Z*/
	0xba04e274,	/* com/nds/core/Environment natGetCASystemId ()I*/
	0xfdabf4ac,	/* com/nds/core/Environment natGetSTBIPAddress ()[B*/
	0xcac690a7,	/* com/nds/core/Environment natGetSTBPhysicalAddress ([B)I*/
	0x6d59c0a,	/* com/nds/core/Environment natPrintObjectListInJavaHeap ()V*/
	0x5bd6f78,	/* com/nds/core/Environment natPrintObjectListInJavaHeapPrefixPerspective (Ljava/lang/String;Ljava/lang/Object;)V*/
	0x9ad0c52b,	/* com/nds/core/Environment stbIdentityIntValue (I)I*/
	0x67f5852a,	/* com/nds/core/Environment stbIdentityStringValue (I)Ljava/lang/String;*/
	0xa4e5a62f,	/* com/nds/core/FinalizerObject natIsJEPGinTransitToFreeze ()Z*/
	0xdfd5cec4,	/* com/nds/core/FontManager/FontManager gatherFontDetails (Lcom/nds/core/FontManager/FontDescriptionInternal;)V*/
	0xe58b2250,	/* com/nds/core/FontManager/FontManager nativeRegisterFont (Lcom/nds/core/CoreFile;Ljava/lang/String;II)I*/
	0x5f686dcc,	/* com/nds/core/FontManager/FontManager numberRegisteredFonts ()I*/
	0xffb642ac,	/* com/nds/core/FontManager/FontManager registerFFS (Lcom/nds/core/CoreFile;Ljava/lang/String;I)I*/
	0xeb75449c,	/* com/nds/core/FrontPanelDisplay clearDisplay ()I*/
	0x2cd4dced,	/* com/nds/core/FrontPanelDisplay setDisplayAlignment (I)I*/
	0x4e0df9b9,	/* com/nds/core/FrontPanelDisplay showString (Ljava/lang/String;)I*/
	0xd1e569a9,	/* com/nds/core/GraphicObject enableGOType (IZ)I*/
	0xe18296f2,	/* com/nds/core/GraphicObject natGraphicObjectFinalizer (Lcom/nds/core/GraphicObject$EventHandler;)V*/
	0xe863be8c,	/* com/nds/core/GraphicObject natSetSubtitleFont (Lcom/nds/core/daVinci/Font;)I*/
	0x272643c6,	/* com/nds/core/GraphicObject natgetActiveGraphicObject ()Lcom/nds/core/daVinci/Canvas;*/
	0x2122cec3,	/* com/nds/core/GraphicObject natgetFingerprintData (Ljava/lang/Object;)Z*/
	0xc9ecf2cc,	/* com/nds/core/GraphicObject releaseCurrentGO ()V*/
	0xb5bf619b,	/* com/nds/core/GraphicObject setCallback (Lcom/nds/core/GraphicObject$EventHandler;)V*/
	0x6c72e553,	/* com/nds/core/GraphicObject setGOBitmap (Lcom/nds/core/daVinci/Canvas;I)I*/
	0x542d6236,	/* com/nds/core/OSDPlane resumeOSDComposition ()Z*/
	0xf064146d,	/* com/nds/core/OSDPlane stopOSDComposition ()Z*/
	0x2c8b152f,	/* com/nds/core/ServiceEnquiry doNativeAction (I)I*/
	0x93064e2c,	/* com/nds/core/ServiceEnquiry enableBookingReminders (Z)V*/
	0xc785284d,	/* com/nds/core/ServiceEnquiry getCurrentServiceBlockStatus ()I*/
	0xa6d08077,	/* com/nds/core/ServiceEnquiry natGetEventInformation (IZLcom/nds/core/ServiceEnquiry$natServiceEvent;J)I*/
	0xbc02ad32,	/* com/nds/core/ServiceEnquiry natGetEventInformationWithID (IZLcom/nds/core/ServiceEnquiry$natServiceEvent;JLjava/lang/Integer;Ljava/lang/Long;)I*/
	0x7cee2013,	/* com/nds/core/ServiceEnquiry natGetFirstOfType (I)I*/
	0xdbda8039,	/* com/nds/core/ServiceEnquiry natGetServiceDetails (I)I*/
	0xcf98fb80,	/* com/nds/core/ServiceEnquiry setCallback (Ljava/lang/Object;)V*/
	0x461b1601,	/* com/nds/core/ServiceEvent natAcceptBookingReminder (III)Z*/
	0xbc0c4cb0,	/* com/nds/core/ServiceEvent natStartEPGBookingProcess (II)I*/
	0x9059fe8d,	/* com/nds/core/ServiceSelection getCurrentService (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)V*/
	0xab6d5627,	/* com/nds/core/ServiceSelection getStartURL ([B)I*/
	0x7f20e25b,	/* com/nds/core/ServiceSelection setCallback (Lcom/nds/core/ServiceSelection$EventHandler;)V*/
	0xbd595c22,	/* com/nds/core/ServiceSelection setEventHandlerReturn (Z)V*/
	0x99bb1f0b,	/* com/nds/core/ServiceSelection tuneToDVBURL ([BIZI)Z*/
	0x84f8296e,	/* com/nds/core/ServiceSelection tuneToService (IIIIZ)Z*/
	0x970afe9c,	/* com/nds/core/StillPlane background (I)V*/
	0x3e71962d,	/* com/nds/core/StillPlane blitNative (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)V*/
	0x440f1af8,	/* com/nds/core/StillPlane changeState (Z)V*/
	0xc28f3d1b,	/* com/nds/core/StillPlane clear (IIIII)V*/
	0xdddf3c49,	/* com/nds/core/StillPlane draw (IBIII)Z*/
	0xa2fb4b59,	/* com/nds/core/StillPlane draw (Lcom/nds/core/CoreFile;II)Z*/
	0x7a47210c,	/* com/nds/core/StillPlane draw ([BII)Z*/
	0x1573b61,	/* com/nds/core/StillPlane setCallback (Lcom/nds/core/StillPlane$stillPlaneEventHandler;)V*/
	0x82acd8cf,	/* com/nds/core/StillPlane setZOrderNative (I)V*/
	0x693d1ddb,	/* com/nds/core/SubscriptionExpirationInfo natGetLowBalanceBmailReadStatus ()Z*/
	0x13f77c92,	/* com/nds/core/SubscriptionExpirationInfo natGetSubscriptionExpirationParams (Lcom/nds/core/SubscriptionExpirationInfo;)I*/
	0xaa5fdb3b,	/* com/nds/core/SubscriptionExpirationInfo natSetLowBalanceBmailAsRead ()V*/
	0xdda233eb,	/* com/nds/core/TransientCookie getCookieFile ([B)I*/
	0x849eed61,	/* com/nds/core/TransientCookie getCookieFile_Unicode ([BZ)I*/
	0xf2e0576f,	/* com/nds/core/TransientCookie setCookie (Ljava/lang/String;)Z*/
	0xb2f14cb,	/* com/nds/core/TransientCookie setCookie_Unicode (Ljava/lang/String;Z)Z*/
	0x5b9166cf,	/* com/nds/core/TransportStreamUtil natClearDeliveryParameters ([BI)I*/
	0x9563d169,	/* com/nds/core/TransportStreamUtil natGetDescriptorInfo (II)[B*/
	0x9fa13939,	/* com/nds/core/TransportStreamUtil natSetDeliveryParameters (Lcom/nds/core/deliverydescriptor/DeliveryDescriptor;[BII)I*/
	0xc764c6b3,	/* com/nds/core/VideoPlane changeState (Z)V*/
	0x6dfb6f4,	/* com/nds/core/VideoPlane moveVideoOutputWindow (IIIII)Z*/
	0x4b28298f,	/* com/nds/core/VideoPlane natGetVideoPlaneState ()Z*/
	0xf179f7bd,	/* com/nds/core/VideoPlane setVideoInputWindow (IIII)Z*/
	0xc150d906,	/* com/nds/core/VideoPlane setVideoInputWindowFullScreen ()Z*/
	0x4473f95a,	/* com/nds/core/VideoPlane setVideoOutputWindow (IIII)Z*/
	0xf960461b,	/* com/nds/core/VideoPlane setVideoOutputWindowFullScreen ()Z*/
	0xb61f9d6a,	/* com/nds/core/adssubst/AdsSubstManagerImpl natAdsSubstGetDiagnosticsInfo (I)Ljava/lang/String;*/
	0xf1aeb31e,	/* com/nds/core/adssubst/AdsSubstManagerImpl natAdsSubstStatusCallback (Lcom/nds/core/adssubst/AdsSubstManagerImpl$AdsSubstStatusHandler;)V*/
	0x93bc67da,	/* com/nds/core/adssubst/AdsSubstManagerImpl natGetAdRunningStatus ()Z*/
	0xd05c6f6f,	/* com/nds/core/adssubst/AdsSubstManagerImpl natNotifyNonSkippableAdsPopupVisibility (Z)V*/
	0xe8e1747e,	/* com/nds/core/appmgr/ApplicationManager natFillOfflineApplicationMessages ([Lcom/nds/core/appmgr/OfflineApplicationMessage;)I*/
	0xe474d9e1,	/* com/nds/core/appmgr/ApplicationManager natGetApplicationEngineList ([Lcom/nds/core/appmgr/ApplicationEngine;)Z*/
	0x8e393f91,	/* com/nds/core/appmgr/ApplicationManager natGetApplicationEngineListSize ()I*/
	0xb90c8182,	/* com/nds/core/appmgr/ApplicationManager natIsAppLaunchAllowed (Ljava/lang/String;I)Z*/
	0xd3373438,	/* com/nds/core/appmgr/ApplicationManager natReadFilteredOfflineApplications (Lcom/nds/core/appmgr/ApplicationMessageFilter;)[I*/
	0x44416af5,	/* com/nds/core/appmgr/ApplicationManager natSendOffllineMessage (Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;[B)I*/
	0x5f7f08e0,	/* com/nds/core/appmgr/OfflineApplicationMessageHeader natFillSenderId ()V*/
	0x731e0b9a,	/* com/nds/core/appmgr/OfflineApplicationMessageHeader natReplaceheader ()V*/
	0x68670321,	/* com/nds/core/appmgr/OfflineApplicationMessage natDestroyOfflineMessage (I)Z*/
	0x82fefb95,	/* com/nds/core/appmgr/OfflineApplicationMessage natReplaceMessageContent ([B)Z*/
	0xf0bbbd49,	/* com/nds/core/awt/NDSToolkit natGetScreenSaverTimeOut ()I*/
	0x332d50dc,	/* com/nds/core/awt/NDSToolkit natGetScreenSaverType ()I*/
	0xa0e26423,	/* com/nds/core/awt/NDSToolkit natIsScreenSaverEnabled ()I*/
	0x4123d8fa,	/* com/nds/core/awt/NDSToolkit natgetImageInfo (IBILjava/lang/Object;)I*/
	0x2eda902a,	/* com/nds/core/awt/NDSToolkit natgetImageInfo (Lcom/nds/core/CoreFile;Ljava/lang/Object;)I*/
	0xcabdd21d,	/* com/nds/core/awt/NDSToolkit natgetImageInfo ([BIILjava/lang/Object;)I*/
	0x7c8f4b3f,	/* com/nds/core/awt/NDSToolkit natgetUserPrefDisplayResolution ()I*/
	0xd89dbd9c,	/* com/nds/core/awt/NDSToolkit setDisplayResolution (I)Z*/
	0x8ece10ae,	/* com/nds/core/awt/NativeFontWrapper getNativeFontWrapperFromAWTFont (Ljava/awt/Font;)Lcom/nds/core/awt/NativeFontWrapper;*/
	0xf93e1285,	/* com/nds/core/daVinci/AnimatedImageHandler nativeInstallAnimatedImageListener (Lcom/nds/core/daVinci/AnimatedImageHandler$ImageHandler;)V*/
	0xc90cb516,	/* com/nds/core/daVinci/BatchBlit natBeginBatchBlit ()V*/
	0xa3d7d5a8,	/* com/nds/core/daVinci/BatchBlit natEndBatchBlit ()V*/
	0x1e8c2a35,	/* com/nds/core/daVinci/Canvas GettheError ([B)I*/
	0xf53029f1,	/* com/nds/core/daVinci/Canvas blit (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)V*/
	0xc2d961d3,	/* com/nds/core/daVinci/Canvas chainClip (IIII)V*/
	0xb629fb5f,	/* com/nds/core/daVinci/Canvas clearClip ()V*/
	0x57494cff,	/* com/nds/core/daVinci/Canvas clearRect (IIII)V*/
	0x522465ed,	/* com/nds/core/daVinci/Canvas constructor (I)V*/
	0x3a31d7c6,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;IBI)V*/
	0x4269b0f8,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;IIII)V*/
	0xea3e4e26,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/CoreFile;)V*/
	0x8eeb1292,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/CoreFile;II)V*/
	0x601f3ac8,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/daVinci/NativeImageData;)V*/
	0xcf06d9b2,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Ljava/lang/String;II)V*/
	0x76d702d7,	/* com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;[BII)V*/
	0xe83e8ec0,	/* com/nds/core/daVinci/Canvas copyArea (IIIIII)V*/
	0x2121b5fe,	/* com/nds/core/daVinci/Canvas drawArc (IIIIII)V*/
	0x9d00e5e,	/* com/nds/core/daVinci/Canvas drawLine (IIII)V*/
	0xea94d82,	/* com/nds/core/daVinci/Canvas drawRect (IIII)V*/
	0x45d0fb03,	/* com/nds/core/daVinci/Canvas drawText (Ljava/lang/String;II)V*/
	0xf765b644,	/* com/nds/core/daVinci/Canvas drawTextTruncated (Ljava/lang/String;IIILjava/lang/String;)V*/
	0xfe3e2dc9,	/* com/nds/core/daVinci/Canvas fillArc (IIIIII)V*/
	0xf309469b,	/* com/nds/core/daVinci/Canvas fillRect (IIII)V*/
	0x5a41ab2b,	/* com/nds/core/daVinci/Canvas getAbsoluteHeight ()I*/
	0x78f222d4,	/* com/nds/core/daVinci/Canvas getAbsoluteWidth ()I*/
	0xe2cf3e48,	/* com/nds/core/daVinci/Canvas getBrushColorRGBA ()I*/
	0xd5540716,	/* com/nds/core/daVinci/Canvas getClip (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)Z*/
	0xbbdc507f,	/* com/nds/core/daVinci/Canvas getColorTestAllowance (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)V*/
	0x9cd8a53b,	/* com/nds/core/daVinci/Canvas getFontReference ()Lcom/nds/core/daVinci/Font;*/
	0x5a9db656,	/* com/nds/core/daVinci/Canvas getGraphicColorRGBA ()I*/
	0x52eebf37,	/* com/nds/core/daVinci/Canvas getImageStatus (I)I*/
	0xdba20f01,	/* com/nds/core/daVinci/Canvas getLineWidth ()I*/
	0xa8ee7e49,	/* com/nds/core/daVinci/Canvas getPixelRGBA (II)I*/
	0x405d8504,	/* com/nds/core/daVinci/Canvas getTextBackColorRGBA ()I*/
	0x8718eec1,	/* com/nds/core/daVinci/Canvas getTextColorRGBA ()I*/
	0x956e0a19,	/* com/nds/core/daVinci/Canvas getTextMode ()I*/
	0xf89fd735,	/* com/nds/core/daVinci/Canvas getTextShadowColorRGBA ()I*/
	0x2a0b7130,	/* com/nds/core/daVinci/Canvas isPixelVisible (II)Z*/
	0xf21b4dd6,	/* com/nds/core/daVinci/Canvas natBlitEx (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)I*/
	0xdbdd1e02,	/* com/nds/core/daVinci/Canvas natCanvasNativeFinalizer ()V*/
	0xa9452604,	/* com/nds/core/daVinci/Canvas natDispose ()V*/
	0x7ae7feb6,	/* com/nds/core/daVinci/Canvas natGetArea (Ljava/awt/Rectangle;)V*/
	0x4e42f752,	/* com/nds/core/daVinci/Canvas natGetCanvasName ()Ljava/lang/String;*/
	0x91155005,	/* com/nds/core/daVinci/Canvas natGetCanvasType ()Ljava/lang/String;*/
	0xe62d7056,	/* com/nds/core/daVinci/Canvas natGetStringDimension (Ljava/lang/String;Ljava/lang/Integer;Ljava/lang/Integer;)V*/
	0xe1127cbb,	/* com/nds/core/daVinci/Canvas natGetTextAttributes ([I)V*/
	0xf029a043,	/* com/nds/core/daVinci/Canvas natSetMultiFont (Lcom/nds/core/daVinci/MultiFont;)V*/
	0x4069bb1f,	/* com/nds/core/daVinci/Canvas natSetTextAttributes ([I)V*/
	0xc6893bba,	/* com/nds/core/daVinci/Canvas nativeHandleImageOperations (BI)I*/
	0x4f6c020a,	/* com/nds/core/daVinci/Canvas pixelMatchesRGBA (III)Z*/
	0xc8c22623,	/* com/nds/core/daVinci/Canvas polyLine ([I[IIZ)V*/
	0x4a9bfdd5,	/* com/nds/core/daVinci/Canvas polygon ([I[II)V*/
	0xa21b82d9,	/* com/nds/core/daVinci/Canvas remap ([I)V*/
	0xabe254f1,	/* com/nds/core/daVinci/Canvas screenFlip ()V*/
	0x918f8b8e,	/* com/nds/core/daVinci/Canvas setBrushColor (I)V*/
	0xd78bfe26,	/* com/nds/core/daVinci/Canvas setClip (IIII)V*/
	0xd1b8b053,	/* com/nds/core/daVinci/Canvas setColorTestAllowance (IIII)V*/
	0x330b9700,	/* com/nds/core/daVinci/Canvas setCustomPalette ([I)V*/
	0xf78c11c4,	/* com/nds/core/daVinci/Canvas setFont (Lcom/nds/core/daVinci/Font;)V*/
	0xb65eb7f8,	/* com/nds/core/daVinci/Canvas setGraphicColor (I)V*/
	0x7dc2e59d,	/* com/nds/core/daVinci/Canvas setLineWidth (I)V*/
	0x392ca2ba,	/* com/nds/core/daVinci/Canvas setTextBackColor (I)V*/
	0xb8376101,	/* com/nds/core/daVinci/Canvas setTextColor (I)V*/
	0x5845818d,	/* com/nds/core/daVinci/Canvas setTextMode (I)V*/
	0x80c972fd,	/* com/nds/core/daVinci/Canvas setTextShadowColor (I)V*/
	0x3fc69805,	/* com/nds/core/daVinci/Canvas setXORMode (I)V*/
	0xb6b3f610,	/* com/nds/core/daVinci/Canvas translateOrigin (II)V*/
	0x4aaedb1,	/* com/nds/core/daVinci/Canvas unsetXORMode ()V*/
	0x244ee831,	/* com/nds/core/daVinci/Font charWidth (C)I*/
	0x42fe8bc,	/* com/nds/core/daVinci/Font constructor (Ljava/lang/String;I)V*/
	0xfd1461c0,	/* com/nds/core/daVinci/Font dispose ()V*/
	0x1f2cd532,	/* com/nds/core/daVinci/Font getAscent ()I*/
	0xe6afc0e2,	/* com/nds/core/daVinci/Font getDescent ()I*/
	0xc14323fa,	/* com/nds/core/daVinci/Font getLeading ()I*/
	0xa9437f53,	/* com/nds/core/daVinci/Font getSize ()I*/
	0x5e8d6d3e,	/* com/nds/core/daVinci/Font natFontNativeFinalizer ()V*/
	0xa3cc941d,	/* com/nds/core/daVinci/Font natGetScriptID (Ljava/lang/String;)I*/
	0x3ca4fa44,	/* com/nds/core/daVinci/Font natMapScripts ([I)V*/
	0x86ae3544,	/* com/nds/core/daVinci/Font setBold ()V*/
	0x451d2f7a,	/* com/nds/core/daVinci/Font setDropShadow ()V*/
	0xc008673c,	/* com/nds/core/daVinci/Font setEdgeAlgorithm (I)V*/
	0xedb0e5a9,	/* com/nds/core/daVinci/Font setItalic ()V*/
	0x6f897c7b,	/* com/nds/core/daVinci/Font setSize (I)V*/
	0xa4a81927,	/* com/nds/core/daVinci/Font stringWidth (Ljava/lang/String;)I*/
	0x1c2848f9,	/* com/nds/core/daVinci/MathTools getApproxSQRT (I)I*/
	0x5bb35904,	/* com/nds/core/daVinci/MathTools getCosine (I)I*/
	0xf0fecffc,	/* com/nds/core/daVinci/MathTools getSine (I)I*/
	0x10154b18,	/* com/nds/core/daVinci/MathTools getTrigMathScale ()I*/
	0x5f9ef91e,	/* com/nds/core/daVinci/MultiFont natCreateMultiFont ([Lcom/nds/core/daVinci/FontCfg;I)V*/
	0x6b011734,	/* com/nds/core/daVinci/MultiFont natGetAscent ()I*/
	0xb44d87e8,	/* com/nds/core/daVinci/MultiFont natGetDescent ()I*/
	0xf36da030,	/* com/nds/core/daVinci/MultiFont natGetStringDimension (Ljava/lang/String;Ljava/lang/Integer;Ljava/lang/Integer;)V*/
	0xa166fcf4,	/* com/nds/core/daVinci/MultiFont natMultiFontNativeFinalizer ()V*/
	0x6d65f7a4,	/* com/nds/core/daVinci/NativeImageData natDispose ()V*/
	0x313ec24c,	/* com/nds/core/daVinci/TextMarquee isWordByWordRendering (Ljava/lang/String;Lcom/nds/core/daVinci/Canvas;)Z*/
	0x3a17d558,	/* com/nds/core/daVinci/XtreamPlay enableFrameTick (Z)Z*/
	0xf193b9e3,	/* com/nds/core/daVinci/XtreamPlay frameTickReceived ()I*/
	0xffa49620,	/* com/nds/core/daVinci/XtreamPlay natVideoFrameTickListener (Lcom/nds/core/daVinci/XtreamPlay$EventHandler;)V*/
	0x240f8e19,	/* com/nds/core/daVinci/XtreamPlay setCallback (Lcom/nds/core/daVinci/XtreamPlay$EventHandler;)V*/
	0xfd3b3940,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecodePriority (Lcom/nds/core/CoreFile;I)I*/
	0x282d4092,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (III)I*/
	0xa494fb75,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (Lcom/nds/core/CoreFile;)I*/
	0xcb563ec1,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (Lcom/nds/core/CoreFile;II)I*/
	0xf11f99aa,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode ([B)I*/
	0xc39dad9e,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode ([BII)I*/
	0x7488330a,	/* com/nds/core/daVinci/imagedecoder/ImageDecoder setCallback (Lcom/nds/core/daVinci/imagedecoder/ImageDecoder$imageDecoderEventHandler;)V*/
	0x5aaa6cce,	/* com/nds/core/daVinci/imagedecoder/internal/ImageDecodeRequestImpl imageDecodeRequestCancel (I)I*/
	0xa946da4f,	/* com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natCreate (Ljava/lang/String;IIIIIIIZI)I*/
	0xb613958e,	/* com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natFreeze (I)V*/
	0x266c6c35,	/* com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natMakeFreezable (IZ)V*/
	0x9d5c8367,	/* com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natSetColor (II)V*/
	0x888790cb,	/* com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natUnFreeze (I)V*/
	0xe3cd01b1,	/* com/nds/core/daVinci/planemanager/internal/GlScenePlaneImpl natCreate (Ljava/lang/String;IIIIIIZ)I*/
	0x65bfc75,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natBringToFront (I)I*/
	0x197d76d8,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natFinalize (I)V*/
	0x917562f,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natSendToBack (I)I*/
	0x8200a48c,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetGlobalAlpha (II)V*/
	0xa7a74db5,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetPosition (III)V*/
	0xf182a91a,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetVisibility (IZ)V*/
	0x46b034b3,	/* com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetZIndex (II)V*/
	0xebe50733,	/* com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natCreate (Ljava/lang/String;IIIIIIZ)I*/
	0xf4ef708,	/* com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natFreeze (I)V*/
	0xa9249bef,	/* com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natMakeFreezable (IZ)V*/
	0x3620ec15,	/* com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natUnFreeze (I)V*/
	0x3cac167d,	/* com/nds/core/deliverydescriptor/IPDeliveryDescriptor natGetIPDescriptorType (I)B*/
	0xf3565c16,	/* com/nds/core/deliverydescriptor/IPHostNameDescriptor natGetMaxHostNameSize ()I*/
	0x31effcc,	/* com/nds/core/dom/Document constructor ()S*/
	0x5aca232e,	/* com/nds/core/dom/Document dispose ()V*/
	0x7054121,	/* com/nds/core/dom/Document doFlush ()S*/
	0x849133,	/* com/nds/core/dom/Document doLoad (Ljava/lang/String;)S*/
	0xb1332fec,	/* com/nds/core/dom/Document doLock ()S*/
	0x675ba7c3,	/* com/nds/core/dom/Document doUnlock ()S*/
	0xf7754366,	/* com/nds/core/dom/Document getDocumentElement (Ljava/lang/Integer;)S*/
	0x1664dbf5,	/* com/nds/core/dom/Document getElementById (Ljava/lang/String;Ljava/lang/Integer;)S*/
	0x392396ca,	/* com/nds/core/dom/Document getElementsByTagName (Ljava/lang/String;Ljava/lang/Integer;)S*/
	0x15dc2480,	/* com/nds/core/dom/Document getInternalMemoryUsage (Ljava/lang/Integer;)S*/
	0x96d24ff9,	/* com/nds/core/dom/Document getModuleMemoryUsage (Ljava/lang/Integer;)S*/
	0x8ed78e3f,	/* com/nds/core/dom/Document isLoading (Ljava/lang/Boolean;)S*/
	0x6bef40ac,	/* com/nds/core/dom/NamedNodeMap dispose ()V*/
	0x4e11d83f,	/* com/nds/core/dom/NamedNodeMap getItem (ILjava/lang/Integer;)S*/
	0x320db581,	/* com/nds/core/dom/NamedNodeMap getLength (Ljava/lang/Integer;)S*/
	0xaa9e1fc1,	/* com/nds/core/dom/NamedNodeMap getNamedItem (Ljava/lang/String;Ljava/lang/Integer;)S*/
	0x9b610875,	/* com/nds/core/dom/NamedNodeMap setFinalizer ()V*/
	0xa5adce9f,	/* com/nds/core/dom/NodeList dispose ()V*/
	0x8f8e29e2,	/* com/nds/core/dom/NodeList getItem (ILjava/lang/Integer;)S*/
	0xb4ab7bea,	/* com/nds/core/dom/NodeList getLength (Ljava/lang/Integer;)S*/
	0xd1dcfd9e,	/* com/nds/core/dom/NodeList setFinalizer ()V*/
	0x2623d51d,	/* com/nds/core/dom/Node dispose ()V*/
	0x41e4b36c,	/* com/nds/core/dom/Node getAttributeNode (Ljava/lang/String;Ljava/lang/Integer;)S*/
	0x4bde5b65,	/* com/nds/core/dom/Node getAttributes (Ljava/lang/Integer;)S*/
	0x4fef2029,	/* com/nds/core/dom/Node getChildren (Ljava/lang/Integer;)S*/
	0xedbf74ca,	/* com/nds/core/dom/Node getFirstChild (Ljava/lang/Integer;)S*/
	0xd9e51816,	/* com/nds/core/dom/Node getLastChild (Ljava/lang/Integer;)S*/
	0xa523cd51,	/* com/nds/core/dom/Node getNext (Ljava/lang/Integer;)S*/
	0xe461ed69,	/* com/nds/core/dom/Node getNodeName ([B)S*/
	0xab48fb34,	/* com/nds/core/dom/Node getNodeNameString ()Ljava/lang/String;*/
	0xc3403875,	/* com/nds/core/dom/Node getNodeValue ([B)S*/
	0xa7335ba9,	/* com/nds/core/dom/Node getNodeValueAndLength ([BLjava/lang/Integer;)S*/
	0x4f6f2780,	/* com/nds/core/dom/Node getParent (Ljava/lang/Integer;)S*/
	0x67e68871,	/* com/nds/core/dom/Node getPrevious (Ljava/lang/Integer;)S*/
	0xf763dc69,	/* com/nds/core/dom/Node getTextLength (Ljava/lang/Integer;)S*/
	0x63f512e8,	/* com/nds/core/dom/Node getType (Ljava/lang/Integer;)S*/
	0x4da77a53,	/* com/nds/core/dom/Node hasChildren (Ljava/lang/Boolean;)S*/
	0xfdc0d238,	/* com/nds/core/dom/Node setFinalizer ()V*/
	0x1fbc061c,	/* com/nds/core/event/CoreEventManager getKeyboardLanguage (I)Ljava/lang/String;*/
	0xb2b59c31,	/* com/nds/core/event/CoreEventManager getKeyboardName (I)Ljava/lang/String;*/
	0x8adc8c13,	/* com/nds/core/event/CoreEventManager getNumKeyMappings ()I*/
	0x232d2493,	/* com/nds/core/event/CoreEventManager getNumKeyboards ()I*/
	0xdbad3512,	/* com/nds/core/event/CoreEventManager natAddGestureEventHandler (Lcom/nds/core/event/CoreEventManager$GestureEventHandler;)V*/
	0xe5f2415e,	/* com/nds/core/event/CoreEventManager natAddListener (Lcom/nds/core/event/CoreEventManager$PrivateKeyListener;[I)V*/
	0x9d40fe9b,	/* com/nds/core/event/CoreEventManager natEnableEnhancedKeyHandling (Z)I*/
	0x80598154,	/* com/nds/core/event/CoreEventManager natGetCollapsedKeyHandlingMode ()I*/
	0x44a25e7f,	/* com/nds/core/event/CoreEventManager natGetDefaultKeyConfig (Lcom/nds/core/event/KeyConfig;)I*/
	0xe6e3c252,	/* com/nds/core/event/CoreEventManager natGetEnhancedKeyConfig (Lcom/nds/core/event/EnhancedKeyConfig;)I*/
	0x4f1dfe12,	/* com/nds/core/event/CoreEventManager natReloadAllDefaultKeyConfig ()I*/
	0xc17dc223,	/* com/nds/core/event/CoreEventManager natRemoveGestureEventHandler (Lcom/nds/core/event/CoreEventManager$GestureEventHandler;)V*/
	0xed157d,	/* com/nds/core/event/CoreEventManager natRemoveListener (Lcom/nds/core/event/CoreEventManager$PrivateKeyListener;)V*/
	0x33aca3d4,	/* com/nds/core/event/CoreEventManager natResetKeyConfig ()I*/
	0xebe86e81,	/* com/nds/core/event/CoreEventManager natSelectKeyboard (Ljava/lang/String;)I*/
	0x7ca44f55,	/* com/nds/core/event/CoreEventManager natSelectKeyboardMapping (Ljava/lang/String;)I*/
	0xfe6783b1,	/* com/nds/core/event/CoreEventManager natSetCollapsedKeyHandlingMode (I)I*/
	0xf8943e9e,	/* com/nds/core/event/CoreEventManager natSetEnhancedKeyConfig (Lcom/nds/core/event/EnhancedKeyConfig;)I*/
	0xe8a3942,	/* com/nds/core/event/CoreEventManager natSetKeyConfig (Lcom/nds/core/event/KeyConfig;)I*/
	0x4bf45bf4,	/* com/nds/core/event/CoreEventManager natSetListenerReturnValue (Z)V*/
	0x6f7ef0e4,	/* com/nds/core/event/CoreEventManager translateKeyPress (I)I*/
	0x81f14f27,	/* com/nds/core/iVideoGuard/AMS doNativeAction (I[B)I*/
	0x6261e5c4,	/* com/nds/core/iVideoGuard/IVGBMail ivgbmail_delete ()I*/
	0xc0d7615f,	/* com/nds/core/iVideoGuard/IVGBMail ivgbmail_gettext (Lcom/nds/core/iVideoGuard/IVGBMail$natBMailText;II)I*/
	0x5a2d210c,	/* com/nds/core/iVideoGuard/IVGBMail ivgbmail_gettotals ()I*/
	0x29574fe,	/* com/nds/core/iVideoGuard/IVGBMail ivgbmail_markasread ()I*/
	0xabf848a2,	/* com/nds/core/iVideoGuard/IVGBMail ivgbmail_setindex (I)I*/
	0xda9b8815,	/* com/nds/core/iVideoGuard/IVGBMail natIvgBmailListenerFinalizer (Lcom/nds/core/iVideoGuard/IVGBMail$iVGBmailEventHandler;)V*/
	0xaa4a7fd0,	/* com/nds/core/iVideoGuard/IVGBMail setCallback (Lcom/nds/core/iVideoGuard/IVGBMail$iVGBmailEventHandler;)V*/
	0x1ba65634,	/* com/nds/core/iVideoGuard/IVGCaStatus getAllActiveEvents ()I*/
	0x3a1c46a0,	/* com/nds/core/iVideoGuard/IVGCaStatus getCAInfo (II)I*/
	0x4b124503,	/* com/nds/core/iVideoGuard/IVGCaStatus natIvgCaStatusListenerFinalizer (Lcom/nds/core/iVideoGuard/IVGCaStatus$EventHandler;)V*/
	0x9fa5aaad,	/* com/nds/core/iVideoGuard/IVGCaStatus overrideRestrictions (Ljava/lang/String;Z)I*/
	0x27aed7d3,	/* com/nds/core/iVideoGuard/IVGCaStatus queryCACondition (Ljava/lang/String;)I*/
	0xaa9d21b5,	/* com/nds/core/iVideoGuard/IVGCaStatus queryCAConditionWithFECM ([B)I*/
	0x222adb97,	/* com/nds/core/iVideoGuard/IVGCaStatus setCallback (Lcom/nds/core/iVideoGuard/IVGCaStatus$EventHandler;)V*/
	0xae7ae803,	/* com/nds/core/iVideoGuard/IVGCaStatus setEventHandlerReturn (Z)V*/
	0xcd5c97c8,	/* com/nds/core/iVideoGuard/IVGCaStatus uriData (Ljava/lang/String;[BI)I*/
	0xa23579b,	/* com/nds/core/iVideoGuard/IVGCaStatus uriLength (Ljava/lang/String;Ljava/lang/Integer;)I*/
	0xa00f6594,	/* com/nds/core/iVideoGuard/IVGCaStatus uriVersion (Ljava/lang/String;)I*/
	0xabc19f94,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_close (I)I*/
	0x6eaf618e,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_cut (I)I*/
	0x9041b84d,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_delete ([BI[B)I*/
	0xd3d878fd,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_flush ()I*/
	0x89834103,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_getfilesize (Ljava/lang/Integer;)I*/
	0xc373648a,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_getforwardstatus ([BI[BLjava/lang/Integer;)I*/
	0xb50b9546,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_getfreespace (Ljava/lang/Integer;)I*/
	0xad0326fa,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_natCDFinalizer ()V*/
	0x1e701acc,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_open ([BII)I*/
	0x85b1171,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_overrideforwardparams ([B)I*/
	0x59a13f2d,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_overridestoreparams ([B)I*/
	0x2a765594,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_read ([BII)I*/
	0xad544432,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_requestimmediateforward ([BI[BI)I*/
	0xe398d6f3,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_seek (II)I*/
	0xac5a4775,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_setcertificate ([B)I*/
	0x54059534,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_setencryptionkey ([B)I*/
	0x9d590c95,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_setforwardmode (II)I*/
	0xe7be6e7f,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_tell (Ljava/lang/Integer;)I*/
	0xc5cb1e51,	/* com/nds/core/iVideoGuard/IVGControlledData ssfapi_write ([BII)I*/
	0x7a423fe,	/* com/nds/core/iVideoGuard/IVGPurchaseOption doPurchase (IILjava/lang/String;)I*/
	0xf2717bda,	/* com/nds/core/iVideoGuard/IVGPurchaseOption getOptionInfo (III)I*/
	0xd28f5ec3,	/* com/nds/core/iVideoGuard/UserProfile DVBbyteArrayToString ([B)Ljava/lang/String;*/
	0x8ed9808d,	/* com/nds/core/iVideoGuard/UserProfile getAttribute (I)I*/
	0xd6432022,	/* com/nds/core/iVideoGuard/UserProfile getBouquetID ()I*/
	0xf8e9e8d9,	/* com/nds/core/iVideoGuard/UserProfile getCardId ()I*/
	0x940cc254,	/* com/nds/core/iVideoGuard/UserProfile getCardIdCheckDigit ()I*/
	0x26703ade,	/* com/nds/core/iVideoGuard/UserProfile getCardStatus ()I*/
	0xad7cc798,	/* com/nds/core/iVideoGuard/UserProfile getCasID ()I*/
	0xe8bbc231,	/* com/nds/core/iVideoGuard/UserProfile getCountryCode ()I*/
	0xd8942071,	/* com/nds/core/iVideoGuard/UserProfile getRatingLevel ()I*/
	0x52e7f466,	/* com/nds/core/iVideoGuard/UserProfile getRegionBits ()I*/
	0xe9a8944d,	/* com/nds/core/iVideoGuard/UserProfile getSubscriberId ()I*/
	0xd6c3005e,	/* com/nds/core/iVideoGuard/UserProfile getVerifierVersion ()I*/
	0x54829aca,	/* com/nds/core/iVideoGuard/UserProfile getZipCode ()I*/
	0x526ec43b,	/* com/nds/core/iVideoGuard/UserProfile isPinValid (Ljava/lang/String;)I*/
	0x9770db74,	/* com/nds/core/iVideoGuard/UserProfile natReadServiceBitmapBlock (S)[S*/
	0x1b9e25a5,	/* com/nds/core/iVideoGuard/UserProfile supported ()Z*/
	0x7d3c557a,	/* com/nds/core/ip/ErrorInfoImpl natSetDiagnosticsErrorInfo (Lcom/nds/core/ip/ErrorInfoImpl;)I*/
	0xe892195b,	/* com/nds/core/ip/ErrorInfoListImpl natCreateDiagErrorInfoListCache (I)I*/
	0x8aafc271,	/* com/nds/core/ip/ErrorInfoListImpl natDestoryDiagErrorInfoListCache (I)I*/
	0xba2e98d6,	/* com/nds/core/ip/ErrorInfoListImpl natGetDiagErrorInfoList ([Ljava/lang/Object;III)I*/
	0x398a8496,	/* com/nds/core/ip/ExtendedServerInfoListImpl natCreateExtendedServerInfoListCache (I)I*/
	0xaac1f0b8,	/* com/nds/core/ip/ExtendedServerInfoListImpl natDestoryExtendedServerInfoListCache (I)I*/
	0xb7e57eed,	/* com/nds/core/ip/ExtendedServerInfoListImpl natGetExtendedServerInfoList (I[Ljava/lang/Object;II)I*/
	0xe489652c,	/* com/nds/core/ip/IPDiagnosticsImpl natGetConfigurationFileName ([B)I*/
	0xb3c4daf0,	/* com/nds/core/ip/IPDiagnosticsImpl natGetIPAddress (ILjava/net/InetAddress;Lcom/nds/core/ip/IPDiagnostics;)I*/
	0xf759c7df,	/* com/nds/core/ip/IPDiagnosticsImpl natGetIPConnectionStatus ()I*/
	0xdb8e6fe,	/* com/nds/core/ip/IPDiagnosticsImpl natGetMulticastGroupAddress (IILcom/nds/core/ip/ExtendedServerInfoImpl;)I*/
	0x88cea307,	/* com/nds/core/ip/IPDiagnosticsImpl natGetPacketsCount (I)I*/
	0x294b9e53,	/* com/nds/core/ip/IPDiagnosticsImpl natGetPhysicalAddress (I[BLcom/nds/core/ip/IPDiagnostics;)I*/
	0xbe1945f0,	/* com/nds/core/ip/IPManagerImpl natRecoverNetwork (Lcom/nds/core/ip/IPManagerImpl$RecoverNetworkStatusHandler;)I*/
	0xd7b18755,	/* com/nds/core/ip/IPManagerImpl natSetOCTEventCallback (Lcom/nds/core/ip/IPManagerImpl$IPEventHandler;)V*/
	0xf144bc52,	/* com/nds/core/ip/IPManagerImpl natSetOIGRequestStatusEventCallback (Lcom/nds/core/ip/IPManagerImpl$OIGRequestStatusEventHandler;)V*/
	0x330a7d65,	/* com/nds/core/ip/IPProvisionInfoImpl natGetIPProvisionInfo ()I*/
	0xed5d2b7a,	/* com/nds/core/ip/IPRequestImpl natOIGCancelRequest (I)I*/
	0x27624876,	/* com/nds/core/ip/IPRequestImpl natOIGSendRequest (Lcom/nds/core/ip/IPRequest;)I*/
	0xe33c675c,	/* com/nds/core/ip/IPResponseImpl natGetOIGResponseData (Lcom/nds/core/ip/IPResponseImpl;)I*/
	0x74002a73,	/* com/nds/core/ip/InetAddressListImpl natCreateIPAddressListCache (III)I*/
	0xe14c5fba,	/* com/nds/core/ip/InetAddressListImpl natGetIPAddressList (II[Ljava/lang/Object;III)I*/
	0x384ff2e3,	/* com/nds/core/ip/NameResolutionRequestImpl natCancelNameResolutionRequest ()I*/
	0x2f35c87c,	/* com/nds/core/ip/NameResolutionRequestImpl natGetNameResolutionRequestStatus ()V*/
	0x4bb77a1d,	/* com/nds/core/ip/NameResolutionRequestImpl natSendNameResolutionRequest ()I*/
	0xd86504cf,	/* com/nds/core/ip/NetworkInterfaceInfoImpl natGetNetworkInterfaceName ()Ljava/lang/String;*/
	0x5c990d09,	/* com/nds/core/ip/PingRequestImpl natCancelPingRequest ()I*/
	0x7a9ecafb,	/* com/nds/core/ip/PingRequestImpl natSendPingRequest ()I*/
	0x41985f9c,	/* com/nds/core/ip/ServerInfoImpl natAddServerStatusListener (Lcom/nds/core/ip/ServerInfoImpl$ServerStatusHandler;)V*/
	0x61cfe3c1,	/* com/nds/core/ip/ServerInfoImpl natEnquireServerStatus ()V*/
	0x833d6f29,	/* com/nds/core/ip/ServerInfoImpl natRemoveServerStatusListener (Lcom/nds/core/ip/ServerInfoImpl$ServerStatusHandler;)V*/
	0x879b7529,	/* com/nds/core/ip/ServerInfoListImpl natCreateServerInfoListCache (Lcom/nds/core/ip/ServerInfoFilter;)I*/
	0xd4b55df9,	/* com/nds/core/ip/ServerInfoListImpl natDestoryServerInfoListCache (Lcom/nds/core/ip/ServerInfoFilter;)I*/
	0x1047e3d8,	/* com/nds/core/ip/ServerInfoListImpl natGetServerInfoList (Lcom/nds/core/ip/ServerInfoFilter;[Ljava/lang/Object;II)I*/
	0x4e98c68,	/* com/nds/core/media/Session createSession (Ljava/lang/Object;Lcom/nds/core/media/Asset;Lcom/nds/core/media/SessionParameters;I)I*/
	0x8d85fa51,	/* com/nds/core/media/Session destroySession ()I*/
	0x8728731b,	/* com/nds/core/media/Session natUpdateSessionWithAsset (Lcom/nds/core/media/Asset;)I*/
	0xe3ba2355,	/* com/nds/core/media/Session natmediaSessionFinalizer ()V*/
	0x8a912ead,	/* com/nds/core/media/Stream getStreamDuration (Lcom/nds/core/media/Session;)I*/
	0xefd66a42,	/* com/nds/core/media/Stream getStreamMode (Lcom/nds/core/media/Session;)I*/
	0xf660b6d0,	/* com/nds/core/media/Stream getStreamPosition (Lcom/nds/core/media/Session;)I*/
	0xf7f37770,	/* com/nds/core/media/Stream getStreamSpeed (Lcom/nds/core/media/Session;)I*/
	0x5e07db6c,	/* com/nds/core/media/Stream setStreamCallback (Lcom/nds/core/media/Session;Ljava/lang/Object;)I*/
	0xa853db18,	/* com/nds/core/media/Stream setStreamPosition (Lcom/nds/core/media/Session;II)I*/
	0x46761ec9,	/* com/nds/core/media/Stream setStreamSpeed (Lcom/nds/core/media/Session;III)I*/
	0xf3cbe235,	/* com/nds/core/media/Stream startPlay (Lcom/nds/core/media/Session;IIII)I*/
	0x38cac083,	/* com/nds/core/media/Stream stopPlay (Lcom/nds/core/media/Session;)I*/
	0xf1e1e2a4,	/* com/nds/core/net/ReturnPathConnection isActive ()Z*/
	0xedaee1f7,	/* com/nds/core/oig/OIGConfiguration natGetCatalogIDPosition ()I*/
	0x5fe4e144,	/* com/nds/core/oig/OIGConfiguration natGetClassificationKey ()Ljava/lang/String;*/
	0x4ca15ec3,	/* com/nds/core/oig/OIGConfiguration natGetPosterClassificationKey ()Ljava/lang/String;*/
	0x890bcb82,	/* com/nds/core/pnp/PnPDeviceListimpl natCreatePnpUsbDeviceInfoListCache ()I*/
	0xd37a6029,	/* com/nds/core/pnp/PnPDeviceListimpl natGetPnpUsbDeviceInfoList ([Ljava/lang/Object;II)I*/
	0x4eaab336,	/* com/nds/core/pnp/PnPManagerImpl natGetPnpDeviceInfo (ILcom/nds/core/pnp/PnPDevice;)I*/
	0x6bfd0648,	/* com/nds/core/pnp/PnPManagerImpl natSetPnpCallback (Lcom/nds/core/pnp/PnPManagerImpl$PnPEventHandler;)V*/
	0x6e657f0d,	/* com/nds/core/service/ProgramGroupSearch nativeMethod (I[Ljava/lang/Object;)I*/
	0xd22e1b41,	/* com/nds/core/service/ProgramGroup nativeMethod (I[Ljava/lang/Object;)I*/
	0xe2783f96,	/* com/nds/core/softwaredownload/SoftwareDownloadManager natGetSoftwareDownloadEventType ()I*/
	0x45d60c70,	/* com/nds/core/softwaredownload/SoftwareDownloadManager natInitiateSoftwareDownload (I)I*/
	0x2f8fc1fc,	/* com/nds/core/softwaredownload/SoftwareDownloadManager natIsSoftwareDownloadAvailable ()Z*/
	0xe702685a,	/* com/nds/core/softwaredownload/SoftwareDownloadManager natSetSoftwareDownloadCallback (Lcom/nds/core/softwaredownload/SoftwareDownloadManager$SoftwareDownloadHandler;)V*/
	0xcd51c479,	/* com/nds/core/text/BiDi natGetAutoReverse ()Z*/
	0x998e710b,	/* com/nds/core/text/BiDi natSetAutoReverse (Z)V*/
	0xba9cd2d8,	/* com/nds/core/text/BiDi nat_determineDVBCharacterSet (Ljava/lang/String;)I*/
	0x826d999a,	/* com/nds/core/text/BiDi nat_reverse (ILjava/lang/String;)Ljava/lang/String;*/
	0xc235be03,	/* com/nds/core/text/BiDi nat_shape (ILjava/lang/String;)Ljava/lang/String;*/
	0x178f085a,	/* com/nds/core/util/AVStream natGetLastPTSPCR (I)I*/
	0x5aa8b1fe,	/* com/nds/core/util/BitfieldDataRecord nativeGet (II)I*/
	0x44e20f01,	/* com/nds/core/util/Debug natGetEngineXDebugComponentId ()B*/
	0x895431c5,	/* com/nds/core/util/Debug natPrintLog (BBLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V*/
	0x5b0664a5,	/* com/nds/core/util/Debug natRegisterXdebugComponent (Ljava/lang/String;Z)B*/
	0xe46b1712,	/* com/nds/core/util/Locale natGetCountryName (Ljava/lang/String;)Ljava/lang/String;*/
	0x5afffdc2,	/* com/nds/core/util/UTF8String utf8ToUcs2 ([BILjava/lang/StringBuffer;Ljava/lang/Integer;)Z*/
	0x5e1f6b76,	/* com/nds/core/vod/Asset nativeMethod (I[Ljava/lang/Object;)I*/
	0x96741375,	/* com/nds/core/vod/CableSessionParam natAcquireVODGroupID (I)I*/
	0xadecfb47,	/* com/nds/core/vod/CableSessionParam natAcquireVODGroupIDInfo (I)I*/
	0x589b0821,	/* com/nds/core/vod/CableSessionParam natGetCurrentVODGroupID (ILjava/lang/Integer;)I*/
	0xb5d1f5dd,	/* com/nds/core/vod/CableSessionParam natGetCurrentVODGroupIDInfo (ILcom/nds/core/vod/GroupIDInfo;)I*/
	0xd69e5ed3,	/* com/nds/core/vod/CableSessionParam natSetGroupIDwithSNMP (J)I*/
	0xda861426,	/* com/nds/core/vod/CableSessionParam natSetVODGroupIDEventCallback (Lcom/nds/core/vod/CableSessionParam$VODGroupIDStatusEventHandler;)V*/
	0x5a97ad68,	/* com/nds/core/vod/CableSessionParam natSetVODGroupIDInfoEventCallback (Lcom/nds/core/vod/CableSessionParam$VODGroupIDInfoEventHandler;)V*/
	0x5ae97aac,	/* com/nds/core/vod/Catalogue natGetCatalogue (I)I*/
	0xea217117,	/* com/nds/core/vod/Catalogue natSetCatalogueID (I)I*/
	0x7a85425e,	/* com/nds/core/vod/SessionParameters natGetSessionParameters (II)Ljava/lang/String;*/
	0x3f781bf7,	/* com/nds/core/vod/SessionParameters natIsFeatureEnabled ()Z*/
	0x6335fbcb,	/* com/nds/core/vod/Session createSession (Ljava/lang/Object;Lcom/nds/core/vod/Asset;)I*/
	0x861d2ed1,	/* com/nds/core/vod/Session createSessionForAssetWithURL (Ljava/lang/Object;Lcom/nds/core/vod/Asset;)I*/
	0x11b6afca,	/* com/nds/core/vod/Session destroySession ()I*/
	0x4ce4cc07,	/* com/nds/core/vod/Session natGetServerPingStatus (Ljava/lang/Object;)V*/
	0xb571b705,	/* com/nds/core/vod/Session natvod2SessionFinalizer ()V*/
	0x30155c4c,	/* com/nds/core/vod/Session vod2createSession (Ljava/lang/Object;Lcom/nds/core/vod/Asset;Lcom/nds/core/vod/SessionParameters;I)I*/
	0x7d53b4ec,	/* com/nds/core/vod/Stream getStreamMode (Lcom/nds/core/vod/Session;)I*/
	0x18824c5a,	/* com/nds/core/vod/Stream getStreamPosition (Lcom/nds/core/vod/Session;)I*/
	0x3c20a15c,	/* com/nds/core/vod/Stream getStreamSpeed (Lcom/nds/core/vod/Session;)I*/
	0x5ea50c57,	/* com/nds/core/vod/Stream natGetTSTVInfo (Lcom/nds/core/vod/Session;Lcom/nds/core/vod/TSTVInfo;)I*/
	0x409d8f86,	/* com/nds/core/vod/Stream setStreamCallback (Lcom/nds/core/vod/Session;Ljava/lang/Object;)I*/
	0xd75026d2,	/* com/nds/core/vod/Stream setStreamPosition (Lcom/nds/core/vod/Session;II)I*/
	0x4e6da18d,	/* com/nds/core/vod/Stream setStreamSpeed (Lcom/nds/core/vod/Session;III)I*/
	0x2ea94897,	/* com/nds/core/vod/Stream startPlay (Lcom/nds/core/vod/Session;IIII)I*/
	0xa220ec0f,	/* com/nds/core/vod/Stream stopPlay (Lcom/nds/core/vod/Session;)I*/
	0xe6588639,	/* com/nds/lang/Debug print_int (I)V*/
	0x629330df,	/* com/nds/lang/Debug print_long (J)V*/
	0xf523b4a2,	/* com/nds/lang/Debug print_str (Ljava/lang/String;)V*/
	0xba131549,	/* com/nds/lang/Persistent clearPersistent (Ljava/lang/Object;)V*/
	0xa83bc8d0,	/* com/nds/lang/Persistent setPersistent (Ljava/lang/Object;)V*/
	0xee85d4e6,	/* com/nds/lang/Runtime clearFinalizable (Ljava/lang/Object;)V*/
	0xdfe6f83f,	/* com/nds/lang/Runtime enableProfiling (Z)V*/
	0xc2247b2c,	/* com/nds/lang/Runtime freeMemory ()I*/
	0x55174a5a,	/* com/nds/lang/Runtime getTotalCMM ()I*/
	0x9feb03e2,	/* com/nds/lang/Runtime getTotalFreeCMM ()I*/
	0x9654ed98,	/* com/nds/lang/Runtime getTotalFreeCoreHeap ()I*/
	0x50d073fb,	/* com/nds/lang/Runtime getUnfragCMM ()I*/
	0x95219bd3,	/* com/nds/lang/Runtime getUnfragCoreHeap ()I*/
	0xbba3cd38,	/* com/nds/lang/Runtime markFinalizable (Ljava/lang/Object;)V*/
	0x29d36202,	/* com/nds/lang/Runtime totalMemory ()I*/
	0x75ff8bf9,	/* com/nds/lang/Thread sleep (II)V*/
	0x7a67c1e1,	/* com/nds/lang/Thread wait (Ljava/lang/Object;II)V*/
	0x28e01f1d,	/* com/nds/lang/VM getVmVersionStr ([B)I*/
	0x3efad68e,	/* com/nds/util/Time update ()V*/
	0x55294bd2,	/* java/io/FileInputStream natGetCoreFileObject ()Lcom/nds/core/CoreFile;*/
	0xbb04ec6,	/* java/io/FileInputStream natGetCoreFileSemaphore ()I*/
	0x2aa5fdec,	/* java/io/FileInputStream natSetCoreFileSemaphore (I)V*/
	0xeda32f30,	/* java/io/File natGetCoreFileObject ()Lcom/nds/core/CoreFile;*/
	0x55d23940,	/* java/io/File natGetCoreFileSemaphore ()I*/
	0x1a00fa5a,	/* java/io/File natSetCoreFileSemaphore (I)V*/
	0x17191e80,	/* java/io/File nativeDelete (Ljava/lang/String;)I*/
	0x6cd93692,	/* java/lang/Class canAssign (II)Z*/
	0x13e196fa,	/* java/lang/Class checkInit (I)V*/
	0x32d58252,	/* java/lang/Class findClass ([B)Ljava/lang/Class;*/
	0xa32d4af9,	/* java/lang/Class getClsId (Ljava/lang/Object;)I*/
	0x70b88c73,	/* java/lang/Class getClsName (I)Ljava/lang/String;*/
	0x20a1a5b8,	/* java/lang/Class get_resource ([B)[B*/
	0x37fe0f62,	/* java/lang/Class newInstance (I[Ljava/lang/Object;)V*/
	0x113c99e1,	/* java/lang/Class probeClass (II)Z*/
	0xc77d30f4,	/* java/lang/Object <init> ()V*/
	0x10c9ade1,	/* java/lang/Object getClass ()Ljava/lang/Class;*/
	0x8e537012,	/* java/lang/Object hashCode ()I*/
	0xc796dc09,	/* java/lang/Object notify ()V*/
	0x9cb73dec,	/* java/lang/Object notifyAll ()V*/
	0xb7cc1c8d,	/* java/lang/Object wait ()V*/
	0xd7b299f,	/* java/lang/Object wait (J)V*/
	0xe60e96cc,	/* java/lang/Object wait (JI)V*/
	0x5fb236b0,	/* java/lang/Runtime exit (I)V*/
	0x98389508,	/* java/lang/Runtime freeMemory ()J*/
	0x87b72b9,	/* java/lang/Runtime gc ()V*/
	0xe160856c,	/* java/lang/Runtime getTotalCMM ()J*/
	0xbc71ca44,	/* java/lang/Runtime getTotalFreeCMM ()J*/
	0x4802762c,	/* java/lang/Runtime getTotalFreeCoreHeap ()J*/
	0x1a49adaf,	/* java/lang/Runtime getUnfragCMM ()J*/
	0xdbc9f83d,	/* java/lang/Runtime getUnfragCoreHeap ()J*/
	0xa588a3c2,	/* java/lang/Runtime natGetTotalFreeGraphicsMemory ()J*/
	0xb487414a,	/* java/lang/Runtime natGetTotalGraphicsMemory ()J*/
	0x6b935919,	/* java/lang/Runtime natGetUnfragGraphicsMemory ()J*/
	0xb61c9d14,	/* java/lang/Runtime totalMemory ()J*/
	0x34e1f0da,	/* java/lang/Runtime traceMethodCalls (Z)V*/
	0x980421eb,	/* java/lang/String compareTo (Ljava/lang/String;)I*/
	0xd720c1f2,	/* java/lang/String getBytes ()[B*/
	0x6dea1f74,	/* java/lang/String getChar (I)I*/
	0x59ed9f9b,	/* java/lang/String getCharsSafe (II[CI)V*/
	0xb0b1de19,	/* java/lang/String getString (II)Ljava/lang/String;*/
	0x63d726cc,	/* java/lang/String hashCode ()I*/
	0x8b57f0dd,	/* java/lang/String length ()I*/
	0x94922bf4,	/* java/lang/String regionMatches (ZILjava/lang/String;II)Z*/
	0x28407dde,	/* java/lang/String setBytes ([BII)V*/
	0x43fa8d22,	/* java/lang/String setBytesDVB ([BII)V*/
	0x5a0e151d,	/* java/lang/String setBytesUnicode ([BII)V*/
	0x7aa9e8c5,	/* java/lang/String setChars (Ljava/lang/Object;II)V*/
	0x4e2f0d2e,	/* java/lang/System$PDOutStream pdflush (Z)V*/
	0xd0e2679c,	/* java/lang/System$PDOutStream pdwrite (IZ)V*/
	0xa52f09aa,	/* java/lang/System$PDOutStream pdwrite ([BIIZ)V*/
	0x165371b5,	/* java/lang/System arraycopy (Ljava/lang/Object;ILjava/lang/Object;II)V*/
	0x59d8fe5c,	/* java/lang/System currentTimeMillis ()J*/
	0x89e78d5c,	/* java/lang/System identityHashCode (Ljava/lang/Object;)I*/
	0x92d4375,	/* java/lang/Thread activeCount ()I*/
	0x1257bc1f,	/* java/lang/Thread currentThread ()Ljava/lang/Thread;*/
	0x897c872f,	/* java/lang/Thread isThreadMain (Ljava/lang/Thread;)Z*/
	0xe9a160b8,	/* java/lang/Thread mainActive ()Z*/
	0xfbeff30,	/* java/lang/Thread sleep (J)V*/
	0xfe3e330e,	/* java/lang/Thread thread_set_priority (I)V*/
	0xd92147e9,	/* java/lang/Thread thread_start (I)Z*/
	0xd59a2f92,	/* java/lang/Thread yield ()V*/
	0x81b13cf7,	/* java/lang/Throwable printStackTrace ()V*/
	0x6ffc44e4,	/* java/net/InetSocketAddress natGetAddrsByName (Ljava/lang/String;Ljava/lang/Integer;)I*/
	0xc7047c81,	/* java/net/NBSocket natAddNBSocketListener (Ljava/net/NBSocket$PrivateNBSocketListener;ILjava/net/NBSocket;)V*/
	0x10224a53,	/* java/net/NBSocket natConvertNBSocketErrorCode (I)I*/
	0x1a284250,	/* java/net/NBSocket natGetNBSocketErrorCode (Ljava/net/NBSocket;)I*/
	0xd50fe9ad,	/* java/net/NBSocket natNBSocketClose (ZI)I*/
	0x749db34b,	/* java/net/NBSocket natNBSocketRelease (ILjava/net/NBSocket;)I*/
	0xaaf4d96a,	/* java/net/NBSocket natNBsocketConnect (Ljava/lang/String;ILjava/lang/Integer;Ljava/net/NBSocket;I)I*/
	0xa7374e94,	/* java/net/Socket$MyInputStream natSocketRead ([BIIILjava/lang/Object;)I*/
	0x2f3285b0,	/* java/net/Socket$MyInputStream natSocketReadAvailable (I)I*/
	0x7f1d4b90,	/* java/net/Socket$MyOutputStream natSocketflush (I)I*/
	0x42ee9a8c,	/* java/net/Socket$MyOutputStream natSocketwrite ([BIII)I*/
	0x10279e7d,	/* java/net/Socket natSocketClose (ZI)I*/
	0x889fb78d,	/* java/net/Socket natSocketGetLocalPort (I)I*/
	0x32739728,	/* java/net/Socket natSocketGetPeerPort (I)I*/
	0xe30627c7,	/* java/net/Socket natsocketConnect (Ljava/lang/String;IILjava/lang/Integer;)I*/
	0x8e396533,	/* java/net/Socket netSetSoTimeout (II)V*/
	0x1a7cee26,	/* java/util/TimeZone getDaylightN ()Z*/
	0x11453078,	/* java/util/TimeZone getTimezoneN ()I*/
	0xfac3570f,	/* java/util/Timer natAddListener (Ljava/util/Timer$TimerListener;)V*/
	0x13811071,	/* java/util/Timer natSetTimeout (I)V*/
	0
	};


#ifdef FEATURE_VM_NATIVE_PROFILING
static char *vm_natvfn_names_table[] = {
	 "com/nds/core/ApplicationSigning setAppSignStatusCallBack (Ljava/lang/Object;)V",
	 "com/nds/core/ArchiveFileInfo natGetArchiveFileMembers (II[Ljava/lang/String;)I",
	 "com/nds/core/ArchiveFileInfo natGetArchiveFileRoot (I)Ljava/lang/String;",
	 "com/nds/core/ArchiveFileInfo natGetNumOfFilesInArchive (I)I",
	 "com/nds/core/AudioControl getAudioControlValue (I)I",
	 "com/nds/core/AudioControl natGetRouting ()I",
	 "com/nds/core/AudioControl natOverrideDefaultAudio (Ljava/lang/String;)I",
	 "com/nds/core/AudioControl natSetAudioRouting (I)I",
	 "com/nds/core/AudioControl setAudioControlValue (II)Z",
	 "com/nds/core/AudioControl setAudioControlValue (ZZ)Z",
	 "com/nds/core/BookingReminderHelper getStringFromRef (I)Ljava/lang/String;",
	 "com/nds/core/BookingReminderHelper setBookingCallback (Lcom/nds/core/BookingReminderHelper$BookingReminderHandler;)V",
	 "com/nds/core/CoreApp natIsAppLaunchAllowed (Ljava/lang/String;I)Z",
	 "com/nds/core/CoreApp natShowDocument (Ljava/lang/String;)I",
	 "com/nds/core/CoreApp natShowDocumentNew (Ljava/lang/String;I)I",
	 "com/nds/core/CoreApp natShowDocumentWithStartConfigObj (Lcom/nds/core/AppStartConfig;I)I",
	 "com/nds/core/CoreAudio natFreeHandle (I)V",
	 "com/nds/core/CoreAudio natGetData (Lcom/nds/core/CoreFile;I)I",
	 "com/nds/core/CoreAudio natInstallAudioFileStatusListener (Lcom/nds/core/CoreAudio$acl;)V",
	 "com/nds/core/CoreAudio natPlayAudio ([BI)V",
	 "com/nds/core/CoreAudio natPlayAudio_Ex (I)V",
	 "com/nds/core/CoreAudio natStopAudio ()V",
	 "com/nds/core/CoreAudio natStopAudio_Ex (I)V",
	 "com/nds/core/CoreAudio natUninstallAudioFileStatusListener ()V",
	 "com/nds/core/CoreAudio nataudioFinalizer ()V",
	 "com/nds/core/CoreFileInfo natgetMIMEType (I)Ljava/lang/String;",
	 "com/nds/core/CoreFile natAddListener (Lcom/nds/core/CoreFile$PrivateFileListener;I)V",
	 "com/nds/core/CoreFile natAvailable ()I",
	 "com/nds/core/CoreFile natClearUnusedObjects (B)Z",
	 "com/nds/core/CoreFile natClose ()I",
	 "com/nds/core/CoreFile natCoreFileFinalizer (Lcom/nds/core/CoreFile;)V",
	 "com/nds/core/CoreFile natCreateObjectTag ()I",
	 "com/nds/core/CoreFile natGetErrorInfo (Lcom/nds/core/CoreFileErrorInfo;)I",
	 "com/nds/core/CoreFile natGetInfo (I)I",
	 "com/nds/core/CoreFile natIsArchiveFile (Lcom/nds/core/CoreFile;)I",
	 "com/nds/core/CoreFile natLength ()J",
	 "com/nds/core/CoreFile natOpen (Ljava/lang/String;)I",
	 "com/nds/core/CoreFile natOpenWithData (Ljava/lang/String;[BII)I",
	 "com/nds/core/CoreFile natOpenWithData (Ljava/lang/String;[B[BII)I",
	 "com/nds/core/CoreFile natPreload (Ljava/lang/String;)I",
	 "com/nds/core/CoreFile natRead ([BII)I",
	 "com/nds/core/CoreFile natReset ()I",
	 "com/nds/core/CoreFile natSetCoreFileObject ()V",
	 "com/nds/core/CoreFile natSetCoreFileSemaphore (I)V",
	 "com/nds/core/CoreFile natSetHTTPHeaderField ([B[B)I",
	 "com/nds/core/CoreFile natSetPriority (I)I",
	 "com/nds/core/CoreFile natSetRedirection (I)I",
	 "com/nds/core/CoreFile natSkip (J)J",
	 "com/nds/core/CoreMain isDebugMode ()Z",
	 "com/nds/core/CoreMain natIsJEPGinTransitToUnFreeze ()Z",
	 "com/nds/core/CoreMain natSetAppicationStartListenerCallBack (Lcom/nds/core/CoreMain$AppicationStartListener;)V",
	 "com/nds/core/CoreMain registerVersion (Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V",
	 "com/nds/core/CoreMain setLauncherFinalizerObject (Lcom/nds/core/CoreApp;Lcom/nds/core/FinalizerObject;)V",
	 "com/nds/core/Environment coreIdentityIntValue ()I",
	 "com/nds/core/Environment getApplicationName ()Ljava/lang/String;",
	 "com/nds/core/Environment getApplicationPath ([B)I",
	 "com/nds/core/Environment getOSTimeMs ()I",
	 "com/nds/core/Environment getScreenHeight ()I",
	 "com/nds/core/Environment getScreenWidth ()I",
	 "com/nds/core/Environment natConfigureUserAgent (Ljava/lang/String;)Z",
	 "com/nds/core/Environment natGetCASystemId ()I",
	 "com/nds/core/Environment natGetSTBIPAddress ()[B",
	 "com/nds/core/Environment natGetSTBPhysicalAddress ([B)I",
	 "com/nds/core/Environment natPrintObjectListInJavaHeap ()V",
	 "com/nds/core/Environment natPrintObjectListInJavaHeapPrefixPerspective (Ljava/lang/String;Ljava/lang/Object;)V",
	 "com/nds/core/Environment stbIdentityIntValue (I)I",
	 "com/nds/core/Environment stbIdentityStringValue (I)Ljava/lang/String;",
	 "com/nds/core/FinalizerObject natIsJEPGinTransitToFreeze ()Z",
	 "com/nds/core/FontManager/FontManager gatherFontDetails (Lcom/nds/core/FontManager/FontDescriptionInternal;)V",
	 "com/nds/core/FontManager/FontManager nativeRegisterFont (Lcom/nds/core/CoreFile;Ljava/lang/String;II)I",
	 "com/nds/core/FontManager/FontManager numberRegisteredFonts ()I",
	 "com/nds/core/FontManager/FontManager registerFFS (Lcom/nds/core/CoreFile;Ljava/lang/String;I)I",
	 "com/nds/core/FrontPanelDisplay clearDisplay ()I",
	 "com/nds/core/FrontPanelDisplay setDisplayAlignment (I)I",
	 "com/nds/core/FrontPanelDisplay showString (Ljava/lang/String;)I",
	 "com/nds/core/GraphicObject enableGOType (IZ)I",
	 "com/nds/core/GraphicObject natGraphicObjectFinalizer (Lcom/nds/core/GraphicObject$EventHandler;)V",
	 "com/nds/core/GraphicObject natSetSubtitleFont (Lcom/nds/core/daVinci/Font;)I",
	 "com/nds/core/GraphicObject natgetActiveGraphicObject ()Lcom/nds/core/daVinci/Canvas;",
	 "com/nds/core/GraphicObject natgetFingerprintData (Ljava/lang/Object;)Z",
	 "com/nds/core/GraphicObject releaseCurrentGO ()V",
	 "com/nds/core/GraphicObject setCallback (Lcom/nds/core/GraphicObject$EventHandler;)V",
	 "com/nds/core/GraphicObject setGOBitmap (Lcom/nds/core/daVinci/Canvas;I)I",
	 "com/nds/core/OSDPlane resumeOSDComposition ()Z",
	 "com/nds/core/OSDPlane stopOSDComposition ()Z",
	 "com/nds/core/ServiceEnquiry doNativeAction (I)I",
	 "com/nds/core/ServiceEnquiry enableBookingReminders (Z)V",
	 "com/nds/core/ServiceEnquiry getCurrentServiceBlockStatus ()I",
	 "com/nds/core/ServiceEnquiry natGetEventInformation (IZLcom/nds/core/ServiceEnquiry$natServiceEvent;J)I",
	 "com/nds/core/ServiceEnquiry natGetEventInformationWithID (IZLcom/nds/core/ServiceEnquiry$natServiceEvent;JLjava/lang/Integer;Ljava/lang/Long;)I",
	 "com/nds/core/ServiceEnquiry natGetFirstOfType (I)I",
	 "com/nds/core/ServiceEnquiry natGetServiceDetails (I)I",
	 "com/nds/core/ServiceEnquiry setCallback (Ljava/lang/Object;)V",
	 "com/nds/core/ServiceEvent natAcceptBookingReminder (III)Z",
	 "com/nds/core/ServiceEvent natStartEPGBookingProcess (II)I",
	 "com/nds/core/ServiceSelection getCurrentService (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)V",
	 "com/nds/core/ServiceSelection getStartURL ([B)I",
	 "com/nds/core/ServiceSelection setCallback (Lcom/nds/core/ServiceSelection$EventHandler;)V",
	 "com/nds/core/ServiceSelection setEventHandlerReturn (Z)V",
	 "com/nds/core/ServiceSelection tuneToDVBURL ([BIZI)Z",
	 "com/nds/core/ServiceSelection tuneToService (IIIIZ)Z",
	 "com/nds/core/StillPlane background (I)V",
	 "com/nds/core/StillPlane blitNative (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)V",
	 "com/nds/core/StillPlane changeState (Z)V",
	 "com/nds/core/StillPlane clear (IIIII)V",
	 "com/nds/core/StillPlane draw (IBIII)Z",
	 "com/nds/core/StillPlane draw (Lcom/nds/core/CoreFile;II)Z",
	 "com/nds/core/StillPlane draw ([BII)Z",
	 "com/nds/core/StillPlane setCallback (Lcom/nds/core/StillPlane$stillPlaneEventHandler;)V",
	 "com/nds/core/StillPlane setZOrderNative (I)V",
	 "com/nds/core/SubscriptionExpirationInfo natGetLowBalanceBmailReadStatus ()Z",
	 "com/nds/core/SubscriptionExpirationInfo natGetSubscriptionExpirationParams (Lcom/nds/core/SubscriptionExpirationInfo;)I",
	 "com/nds/core/SubscriptionExpirationInfo natSetLowBalanceBmailAsRead ()V",
	 "com/nds/core/TransientCookie getCookieFile ([B)I",
	 "com/nds/core/TransientCookie getCookieFile_Unicode ([BZ)I",
	 "com/nds/core/TransientCookie setCookie (Ljava/lang/String;)Z",
	 "com/nds/core/TransientCookie setCookie_Unicode (Ljava/lang/String;Z)Z",
	 "com/nds/core/TransportStreamUtil natClearDeliveryParameters ([BI)I",
	 "com/nds/core/TransportStreamUtil natGetDescriptorInfo (II)[B",
	 "com/nds/core/TransportStreamUtil natSetDeliveryParameters (Lcom/nds/core/deliverydescriptor/DeliveryDescriptor;[BII)I",
	 "com/nds/core/VideoPlane changeState (Z)V",
	 "com/nds/core/VideoPlane moveVideoOutputWindow (IIIII)Z",
	 "com/nds/core/VideoPlane natGetVideoPlaneState ()Z",
	 "com/nds/core/VideoPlane setVideoInputWindow (IIII)Z",
	 "com/nds/core/VideoPlane setVideoInputWindowFullScreen ()Z",
	 "com/nds/core/VideoPlane setVideoOutputWindow (IIII)Z",
	 "com/nds/core/VideoPlane setVideoOutputWindowFullScreen ()Z",
	 "com/nds/core/adssubst/AdsSubstManagerImpl natAdsSubstGetDiagnosticsInfo (I)Ljava/lang/String;",
	 "com/nds/core/adssubst/AdsSubstManagerImpl natAdsSubstStatusCallback (Lcom/nds/core/adssubst/AdsSubstManagerImpl$AdsSubstStatusHandler;)V",
	 "com/nds/core/adssubst/AdsSubstManagerImpl natGetAdRunningStatus ()Z",
	 "com/nds/core/adssubst/AdsSubstManagerImpl natNotifyNonSkippableAdsPopupVisibility (Z)V",
	 "com/nds/core/appmgr/ApplicationManager natFillOfflineApplicationMessages ([Lcom/nds/core/appmgr/OfflineApplicationMessage;)I",
	 "com/nds/core/appmgr/ApplicationManager natGetApplicationEngineList ([Lcom/nds/core/appmgr/ApplicationEngine;)Z",
	 "com/nds/core/appmgr/ApplicationManager natGetApplicationEngineListSize ()I",
	 "com/nds/core/appmgr/ApplicationManager natIsAppLaunchAllowed (Ljava/lang/String;I)Z",
	 "com/nds/core/appmgr/ApplicationManager natReadFilteredOfflineApplications (Lcom/nds/core/appmgr/ApplicationMessageFilter;)[I",
	 "com/nds/core/appmgr/ApplicationManager natSendOffllineMessage (Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;[B)I",
	 "com/nds/core/appmgr/OfflineApplicationMessageHeader natFillSenderId ()V",
	 "com/nds/core/appmgr/OfflineApplicationMessageHeader natReplaceheader ()V",
	 "com/nds/core/appmgr/OfflineApplicationMessage natDestroyOfflineMessage (I)Z",
	 "com/nds/core/appmgr/OfflineApplicationMessage natReplaceMessageContent ([B)Z",
	 "com/nds/core/awt/NDSToolkit natGetScreenSaverTimeOut ()I",
	 "com/nds/core/awt/NDSToolkit natGetScreenSaverType ()I",
	 "com/nds/core/awt/NDSToolkit natIsScreenSaverEnabled ()I",
	 "com/nds/core/awt/NDSToolkit natgetImageInfo (IBILjava/lang/Object;)I",
	 "com/nds/core/awt/NDSToolkit natgetImageInfo (Lcom/nds/core/CoreFile;Ljava/lang/Object;)I",
	 "com/nds/core/awt/NDSToolkit natgetImageInfo ([BIILjava/lang/Object;)I",
	 "com/nds/core/awt/NDSToolkit natgetUserPrefDisplayResolution ()I",
	 "com/nds/core/awt/NDSToolkit setDisplayResolution (I)Z",
	 "com/nds/core/awt/NativeFontWrapper getNativeFontWrapperFromAWTFont (Ljava/awt/Font;)Lcom/nds/core/awt/NativeFontWrapper;",
	 "com/nds/core/daVinci/AnimatedImageHandler nativeInstallAnimatedImageListener (Lcom/nds/core/daVinci/AnimatedImageHandler$ImageHandler;)V",
	 "com/nds/core/daVinci/BatchBlit natBeginBatchBlit ()V",
	 "com/nds/core/daVinci/BatchBlit natEndBatchBlit ()V",
	 "com/nds/core/daVinci/Canvas GettheError ([B)I",
	 "com/nds/core/daVinci/Canvas blit (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)V",
	 "com/nds/core/daVinci/Canvas chainClip (IIII)V",
	 "com/nds/core/daVinci/Canvas clearClip ()V",
	 "com/nds/core/daVinci/Canvas clearRect (IIII)V",
	 "com/nds/core/daVinci/Canvas constructor (I)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;IBI)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;IIII)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/CoreFile;)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/CoreFile;II)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Lcom/nds/core/daVinci/NativeImageData;)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;Ljava/lang/String;II)V",
	 "com/nds/core/daVinci/Canvas constructor (Ljava/lang/String;[BII)V",
	 "com/nds/core/daVinci/Canvas copyArea (IIIIII)V",
	 "com/nds/core/daVinci/Canvas drawArc (IIIIII)V",
	 "com/nds/core/daVinci/Canvas drawLine (IIII)V",
	 "com/nds/core/daVinci/Canvas drawRect (IIII)V",
	 "com/nds/core/daVinci/Canvas drawText (Ljava/lang/String;II)V",
	 "com/nds/core/daVinci/Canvas drawTextTruncated (Ljava/lang/String;IIILjava/lang/String;)V",
	 "com/nds/core/daVinci/Canvas fillArc (IIIIII)V",
	 "com/nds/core/daVinci/Canvas fillRect (IIII)V",
	 "com/nds/core/daVinci/Canvas getAbsoluteHeight ()I",
	 "com/nds/core/daVinci/Canvas getAbsoluteWidth ()I",
	 "com/nds/core/daVinci/Canvas getBrushColorRGBA ()I",
	 "com/nds/core/daVinci/Canvas getClip (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)Z",
	 "com/nds/core/daVinci/Canvas getColorTestAllowance (Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;Ljava/lang/Integer;)V",
	 "com/nds/core/daVinci/Canvas getFontReference ()Lcom/nds/core/daVinci/Font;",
	 "com/nds/core/daVinci/Canvas getGraphicColorRGBA ()I",
	 "com/nds/core/daVinci/Canvas getImageStatus (I)I",
	 "com/nds/core/daVinci/Canvas getLineWidth ()I",
	 "com/nds/core/daVinci/Canvas getPixelRGBA (II)I",
	 "com/nds/core/daVinci/Canvas getTextBackColorRGBA ()I",
	 "com/nds/core/daVinci/Canvas getTextColorRGBA ()I",
	 "com/nds/core/daVinci/Canvas getTextMode ()I",
	 "com/nds/core/daVinci/Canvas getTextShadowColorRGBA ()I",
	 "com/nds/core/daVinci/Canvas isPixelVisible (II)Z",
	 "com/nds/core/daVinci/Canvas natBlitEx (Lcom/nds/core/daVinci/Canvas;IIIIIIIIII)I",
	 "com/nds/core/daVinci/Canvas natCanvasNativeFinalizer ()V",
	 "com/nds/core/daVinci/Canvas natDispose ()V",
	 "com/nds/core/daVinci/Canvas natGetArea (Ljava/awt/Rectangle;)V",
	 "com/nds/core/daVinci/Canvas natGetCanvasName ()Ljava/lang/String;",
	 "com/nds/core/daVinci/Canvas natGetCanvasType ()Ljava/lang/String;",
	 "com/nds/core/daVinci/Canvas natGetStringDimension (Ljava/lang/String;Ljava/lang/Integer;Ljava/lang/Integer;)V",
	 "com/nds/core/daVinci/Canvas natGetTextAttributes ([I)V",
	 "com/nds/core/daVinci/Canvas natSetMultiFont (Lcom/nds/core/daVinci/MultiFont;)V",
	 "com/nds/core/daVinci/Canvas natSetTextAttributes ([I)V",
	 "com/nds/core/daVinci/Canvas nativeHandleImageOperations (BI)I",
	 "com/nds/core/daVinci/Canvas pixelMatchesRGBA (III)Z",
	 "com/nds/core/daVinci/Canvas polyLine ([I[IIZ)V",
	 "com/nds/core/daVinci/Canvas polygon ([I[II)V",
	 "com/nds/core/daVinci/Canvas remap ([I)V",
	 "com/nds/core/daVinci/Canvas screenFlip ()V",
	 "com/nds/core/daVinci/Canvas setBrushColor (I)V",
	 "com/nds/core/daVinci/Canvas setClip (IIII)V",
	 "com/nds/core/daVinci/Canvas setColorTestAllowance (IIII)V",
	 "com/nds/core/daVinci/Canvas setCustomPalette ([I)V",
	 "com/nds/core/daVinci/Canvas setFont (Lcom/nds/core/daVinci/Font;)V",
	 "com/nds/core/daVinci/Canvas setGraphicColor (I)V",
	 "com/nds/core/daVinci/Canvas setLineWidth (I)V",
	 "com/nds/core/daVinci/Canvas setTextBackColor (I)V",
	 "com/nds/core/daVinci/Canvas setTextColor (I)V",
	 "com/nds/core/daVinci/Canvas setTextMode (I)V",
	 "com/nds/core/daVinci/Canvas setTextShadowColor (I)V",
	 "com/nds/core/daVinci/Canvas setXORMode (I)V",
	 "com/nds/core/daVinci/Canvas translateOrigin (II)V",
	 "com/nds/core/daVinci/Canvas unsetXORMode ()V",
	 "com/nds/core/daVinci/Font charWidth (C)I",
	 "com/nds/core/daVinci/Font constructor (Ljava/lang/String;I)V",
	 "com/nds/core/daVinci/Font dispose ()V",
	 "com/nds/core/daVinci/Font getAscent ()I",
	 "com/nds/core/daVinci/Font getDescent ()I",
	 "com/nds/core/daVinci/Font getLeading ()I",
	 "com/nds/core/daVinci/Font getSize ()I",
	 "com/nds/core/daVinci/Font natFontNativeFinalizer ()V",
	 "com/nds/core/daVinci/Font natGetScriptID (Ljava/lang/String;)I",
	 "com/nds/core/daVinci/Font natMapScripts ([I)V",
	 "com/nds/core/daVinci/Font setBold ()V",
	 "com/nds/core/daVinci/Font setDropShadow ()V",
	 "com/nds/core/daVinci/Font setEdgeAlgorithm (I)V",
	 "com/nds/core/daVinci/Font setItalic ()V",
	 "com/nds/core/daVinci/Font setSize (I)V",
	 "com/nds/core/daVinci/Font stringWidth (Ljava/lang/String;)I",
	 "com/nds/core/daVinci/MathTools getApproxSQRT (I)I",
	 "com/nds/core/daVinci/MathTools getCosine (I)I",
	 "com/nds/core/daVinci/MathTools getSine (I)I",
	 "com/nds/core/daVinci/MathTools getTrigMathScale ()I",
	 "com/nds/core/daVinci/MultiFont natCreateMultiFont ([Lcom/nds/core/daVinci/FontCfg;I)V",
	 "com/nds/core/daVinci/MultiFont natGetAscent ()I",
	 "com/nds/core/daVinci/MultiFont natGetDescent ()I",
	 "com/nds/core/daVinci/MultiFont natGetStringDimension (Ljava/lang/String;Ljava/lang/Integer;Ljava/lang/Integer;)V",
	 "com/nds/core/daVinci/MultiFont natMultiFontNativeFinalizer ()V",
	 "com/nds/core/daVinci/NativeImageData natDispose ()V",
	 "com/nds/core/daVinci/TextMarquee isWordByWordRendering (Ljava/lang/String;Lcom/nds/core/daVinci/Canvas;)Z",
	 "com/nds/core/daVinci/XtreamPlay enableFrameTick (Z)Z",
	 "com/nds/core/daVinci/XtreamPlay frameTickReceived ()I",
	 "com/nds/core/daVinci/XtreamPlay natVideoFrameTickListener (Lcom/nds/core/daVinci/XtreamPlay$EventHandler;)V",
	 "com/nds/core/daVinci/XtreamPlay setCallback (Lcom/nds/core/daVinci/XtreamPlay$EventHandler;)V",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecodePriority (Lcom/nds/core/CoreFile;I)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (III)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (Lcom/nds/core/CoreFile;)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode (Lcom/nds/core/CoreFile;II)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode ([B)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder imageDecode ([BII)I",
	 "com/nds/core/daVinci/imagedecoder/ImageDecoder setCallback (Lcom/nds/core/daVinci/imagedecoder/ImageDecoder$imageDecoderEventHandler;)V",
	 "com/nds/core/daVinci/imagedecoder/internal/ImageDecodeRequestImpl imageDecodeRequestCancel (I)I",
	 "com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natCreate (Ljava/lang/String;IIIIIIIZI)I",
	 "com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natFreeze (I)V",
	 "com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natMakeFreezable (IZ)V",
	 "com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natSetColor (II)V",
	 "com/nds/core/daVinci/planemanager/internal/ColorPlaneImpl natUnFreeze (I)V",
	 "com/nds/core/daVinci/planemanager/internal/GlScenePlaneImpl natCreate (Ljava/lang/String;IIIIIIZ)I",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natBringToFront (I)I",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natFinalize (I)V",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natSendToBack (I)I",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetGlobalAlpha (II)V",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetPosition (III)V",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetVisibility (IZ)V",
	 "com/nds/core/daVinci/planemanager/internal/PlaneImpl natSetZIndex (II)V",
	 "com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natCreate (Ljava/lang/String;IIIIIIZ)I",
	 "com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natFreeze (I)V",
	 "com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natMakeFreezable (IZ)V",
	 "com/nds/core/daVinci/planemanager/internal/SurfacePlaneImpl natUnFreeze (I)V",
	 "com/nds/core/deliverydescriptor/IPDeliveryDescriptor natGetIPDescriptorType (I)B",
	 "com/nds/core/deliverydescriptor/IPHostNameDescriptor natGetMaxHostNameSize ()I",
	 "com/nds/core/dom/Document constructor ()S",
	 "com/nds/core/dom/Document dispose ()V",
	 "com/nds/core/dom/Document doFlush ()S",
	 "com/nds/core/dom/Document doLoad (Ljava/lang/String;)S",
	 "com/nds/core/dom/Document doLock ()S",
	 "com/nds/core/dom/Document doUnlock ()S",
	 "com/nds/core/dom/Document getDocumentElement (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Document getElementById (Ljava/lang/String;Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Document getElementsByTagName (Ljava/lang/String;Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Document getInternalMemoryUsage (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Document getModuleMemoryUsage (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Document isLoading (Ljava/lang/Boolean;)S",
	 "com/nds/core/dom/NamedNodeMap dispose ()V",
	 "com/nds/core/dom/NamedNodeMap getItem (ILjava/lang/Integer;)S",
	 "com/nds/core/dom/NamedNodeMap getLength (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/NamedNodeMap getNamedItem (Ljava/lang/String;Ljava/lang/Integer;)S",
	 "com/nds/core/dom/NamedNodeMap setFinalizer ()V",
	 "com/nds/core/dom/NodeList dispose ()V",
	 "com/nds/core/dom/NodeList getItem (ILjava/lang/Integer;)S",
	 "com/nds/core/dom/NodeList getLength (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/NodeList setFinalizer ()V",
	 "com/nds/core/dom/Node dispose ()V",
	 "com/nds/core/dom/Node getAttributeNode (Ljava/lang/String;Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getAttributes (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getChildren (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getFirstChild (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getLastChild (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getNext (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getNodeName ([B)S",
	 "com/nds/core/dom/Node getNodeNameString ()Ljava/lang/String;",
	 "com/nds/core/dom/Node getNodeValue ([B)S",
	 "com/nds/core/dom/Node getNodeValueAndLength ([BLjava/lang/Integer;)S",
	 "com/nds/core/dom/Node getParent (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getPrevious (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getTextLength (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node getType (Ljava/lang/Integer;)S",
	 "com/nds/core/dom/Node hasChildren (Ljava/lang/Boolean;)S",
	 "com/nds/core/dom/Node setFinalizer ()V",
	 "com/nds/core/event/CoreEventManager getKeyboardLanguage (I)Ljava/lang/String;",
	 "com/nds/core/event/CoreEventManager getKeyboardName (I)Ljava/lang/String;",
	 "com/nds/core/event/CoreEventManager getNumKeyMappings ()I",
	 "com/nds/core/event/CoreEventManager getNumKeyboards ()I",
	 "com/nds/core/event/CoreEventManager natAddGestureEventHandler (Lcom/nds/core/event/CoreEventManager$GestureEventHandler;)V",
	 "com/nds/core/event/CoreEventManager natAddListener (Lcom/nds/core/event/CoreEventManager$PrivateKeyListener;[I)V",
	 "com/nds/core/event/CoreEventManager natEnableEnhancedKeyHandling (Z)I",
	 "com/nds/core/event/CoreEventManager natGetCollapsedKeyHandlingMode ()I",
	 "com/nds/core/event/CoreEventManager natGetDefaultKeyConfig (Lcom/nds/core/event/KeyConfig;)I",
	 "com/nds/core/event/CoreEventManager natGetEnhancedKeyConfig (Lcom/nds/core/event/EnhancedKeyConfig;)I",
	 "com/nds/core/event/CoreEventManager natReloadAllDefaultKeyConfig ()I",
	 "com/nds/core/event/CoreEventManager natRemoveGestureEventHandler (Lcom/nds/core/event/CoreEventManager$GestureEventHandler;)V",
	 "com/nds/core/event/CoreEventManager natRemoveListener (Lcom/nds/core/event/CoreEventManager$PrivateKeyListener;)V",
	 "com/nds/core/event/CoreEventManager natResetKeyConfig ()I",
	 "com/nds/core/event/CoreEventManager natSelectKeyboard (Ljava/lang/String;)I",
	 "com/nds/core/event/CoreEventManager natSelectKeyboardMapping (Ljava/lang/String;)I",
	 "com/nds/core/event/CoreEventManager natSetCollapsedKeyHandlingMode (I)I",
	 "com/nds/core/event/CoreEventManager natSetEnhancedKeyConfig (Lcom/nds/core/event/EnhancedKeyConfig;)I",
	 "com/nds/core/event/CoreEventManager natSetKeyConfig (Lcom/nds/core/event/KeyConfig;)I",
	 "com/nds/core/event/CoreEventManager natSetListenerReturnValue (Z)V",
	 "com/nds/core/event/CoreEventManager translateKeyPress (I)I",
	 "com/nds/core/iVideoGuard/AMS doNativeAction (I[B)I",
	 "com/nds/core/iVideoGuard/IVGBMail ivgbmail_delete ()I",
	 "com/nds/core/iVideoGuard/IVGBMail ivgbmail_gettext (Lcom/nds/core/iVideoGuard/IVGBMail$natBMailText;II)I",
	 "com/nds/core/iVideoGuard/IVGBMail ivgbmail_gettotals ()I",
	 "com/nds/core/iVideoGuard/IVGBMail ivgbmail_markasread ()I",
	 "com/nds/core/iVideoGuard/IVGBMail ivgbmail_setindex (I)I",
	 "com/nds/core/iVideoGuard/IVGBMail natIvgBmailListenerFinalizer (Lcom/nds/core/iVideoGuard/IVGBMail$iVGBmailEventHandler;)V",
	 "com/nds/core/iVideoGuard/IVGBMail setCallback (Lcom/nds/core/iVideoGuard/IVGBMail$iVGBmailEventHandler;)V",
	 "com/nds/core/iVideoGuard/IVGCaStatus getAllActiveEvents ()I",
	 "com/nds/core/iVideoGuard/IVGCaStatus getCAInfo (II)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus natIvgCaStatusListenerFinalizer (Lcom/nds/core/iVideoGuard/IVGCaStatus$EventHandler;)V",
	 "com/nds/core/iVideoGuard/IVGCaStatus overrideRestrictions (Ljava/lang/String;Z)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus queryCACondition (Ljava/lang/String;)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus queryCAConditionWithFECM ([B)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus setCallback (Lcom/nds/core/iVideoGuard/IVGCaStatus$EventHandler;)V",
	 "com/nds/core/iVideoGuard/IVGCaStatus setEventHandlerReturn (Z)V",
	 "com/nds/core/iVideoGuard/IVGCaStatus uriData (Ljava/lang/String;[BI)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus uriLength (Ljava/lang/String;Ljava/lang/Integer;)I",
	 "com/nds/core/iVideoGuard/IVGCaStatus uriVersion (Ljava/lang/String;)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_close (I)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_cut (I)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_delete ([BI[B)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_flush ()I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_getfilesize (Ljava/lang/Integer;)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_getforwardstatus ([BI[BLjava/lang/Integer;)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_getfreespace (Ljava/lang/Integer;)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_natCDFinalizer ()V",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_open ([BII)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_overrideforwardparams ([B)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_overridestoreparams ([B)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_read ([BII)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_requestimmediateforward ([BI[BI)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_seek (II)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_setcertificate ([B)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_setencryptionkey ([B)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_setforwardmode (II)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_tell (Ljava/lang/Integer;)I",
	 "com/nds/core/iVideoGuard/IVGControlledData ssfapi_write ([BII)I",
	 "com/nds/core/iVideoGuard/IVGPurchaseOption doPurchase (IILjava/lang/String;)I",
	 "com/nds/core/iVideoGuard/IVGPurchaseOption getOptionInfo (III)I",
	 "com/nds/core/iVideoGuard/UserProfile DVBbyteArrayToString ([B)Ljava/lang/String;",
	 "com/nds/core/iVideoGuard/UserProfile getAttribute (I)I",
	 "com/nds/core/iVideoGuard/UserProfile getBouquetID ()I",
	 "com/nds/core/iVideoGuard/UserProfile getCardId ()I",
	 "com/nds/core/iVideoGuard/UserProfile getCardIdCheckDigit ()I",
	 "com/nds/core/iVideoGuard/UserProfile getCardStatus ()I",
	 "com/nds/core/iVideoGuard/UserProfile getCasID ()I",
	 "com/nds/core/iVideoGuard/UserProfile getCountryCode ()I",
	 "com/nds/core/iVideoGuard/UserProfile getRatingLevel ()I",
	 "com/nds/core/iVideoGuard/UserProfile getRegionBits ()I",
	 "com/nds/core/iVideoGuard/UserProfile getSubscriberId ()I",
	 "com/nds/core/iVideoGuard/UserProfile getVerifierVersion ()I",
	 "com/nds/core/iVideoGuard/UserProfile getZipCode ()I",
	 "com/nds/core/iVideoGuard/UserProfile isPinValid (Ljava/lang/String;)I",
	 "com/nds/core/iVideoGuard/UserProfile natReadServiceBitmapBlock (S)[S",
	 "com/nds/core/iVideoGuard/UserProfile supported ()Z",
	 "com/nds/core/ip/ErrorInfoImpl natSetDiagnosticsErrorInfo (Lcom/nds/core/ip/ErrorInfoImpl;)I",
	 "com/nds/core/ip/ErrorInfoListImpl natCreateDiagErrorInfoListCache (I)I",
	 "com/nds/core/ip/ErrorInfoListImpl natDestoryDiagErrorInfoListCache (I)I",
	 "com/nds/core/ip/ErrorInfoListImpl natGetDiagErrorInfoList ([Ljava/lang/Object;III)I",
	 "com/nds/core/ip/ExtendedServerInfoListImpl natCreateExtendedServerInfoListCache (I)I",
	 "com/nds/core/ip/ExtendedServerInfoListImpl natDestoryExtendedServerInfoListCache (I)I",
	 "com/nds/core/ip/ExtendedServerInfoListImpl natGetExtendedServerInfoList (I[Ljava/lang/Object;II)I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetConfigurationFileName ([B)I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetIPAddress (ILjava/net/InetAddress;Lcom/nds/core/ip/IPDiagnostics;)I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetIPConnectionStatus ()I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetMulticastGroupAddress (IILcom/nds/core/ip/ExtendedServerInfoImpl;)I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetPacketsCount (I)I",
	 "com/nds/core/ip/IPDiagnosticsImpl natGetPhysicalAddress (I[BLcom/nds/core/ip/IPDiagnostics;)I",
	 "com/nds/core/ip/IPManagerImpl natRecoverNetwork (Lcom/nds/core/ip/IPManagerImpl$RecoverNetworkStatusHandler;)I",
	 "com/nds/core/ip/IPManagerImpl natSetOCTEventCallback (Lcom/nds/core/ip/IPManagerImpl$IPEventHandler;)V",
	 "com/nds/core/ip/IPManagerImpl natSetOIGRequestStatusEventCallback (Lcom/nds/core/ip/IPManagerImpl$OIGRequestStatusEventHandler;)V",
	 "com/nds/core/ip/IPProvisionInfoImpl natGetIPProvisionInfo ()I",
	 "com/nds/core/ip/IPRequestImpl natOIGCancelRequest (I)I",
	 "com/nds/core/ip/IPRequestImpl natOIGSendRequest (Lcom/nds/core/ip/IPRequest;)I",
	 "com/nds/core/ip/IPResponseImpl natGetOIGResponseData (Lcom/nds/core/ip/IPResponseImpl;)I",
	 "com/nds/core/ip/InetAddressListImpl natCreateIPAddressListCache (III)I",
	 "com/nds/core/ip/InetAddressListImpl natGetIPAddressList (II[Ljava/lang/Object;III)I",
	 "com/nds/core/ip/NameResolutionRequestImpl natCancelNameResolutionRequest ()I",
	 "com/nds/core/ip/NameResolutionRequestImpl natGetNameResolutionRequestStatus ()V",
	 "com/nds/core/ip/NameResolutionRequestImpl natSendNameResolutionRequest ()I",
	 "com/nds/core/ip/NetworkInterfaceInfoImpl natGetNetworkInterfaceName ()Ljava/lang/String;",
	 "com/nds/core/ip/PingRequestImpl natCancelPingRequest ()I",
	 "com/nds/core/ip/PingRequestImpl natSendPingRequest ()I",
	 "com/nds/core/ip/ServerInfoImpl natAddServerStatusListener (Lcom/nds/core/ip/ServerInfoImpl$ServerStatusHandler;)V",
	 "com/nds/core/ip/ServerInfoImpl natEnquireServerStatus ()V",
	 "com/nds/core/ip/ServerInfoImpl natRemoveServerStatusListener (Lcom/nds/core/ip/ServerInfoImpl$ServerStatusHandler;)V",
	 "com/nds/core/ip/ServerInfoListImpl natCreateServerInfoListCache (Lcom/nds/core/ip/ServerInfoFilter;)I",
	 "com/nds/core/ip/ServerInfoListImpl natDestoryServerInfoListCache (Lcom/nds/core/ip/ServerInfoFilter;)I",
	 "com/nds/core/ip/ServerInfoListImpl natGetServerInfoList (Lcom/nds/core/ip/ServerInfoFilter;[Ljava/lang/Object;II)I",
	 "com/nds/core/media/Session createSession (Ljava/lang/Object;Lcom/nds/core/media/Asset;Lcom/nds/core/media/SessionParameters;I)I",
	 "com/nds/core/media/Session destroySession ()I",
	 "com/nds/core/media/Session natUpdateSessionWithAsset (Lcom/nds/core/media/Asset;)I",
	 "com/nds/core/media/Session natmediaSessionFinalizer ()V",
	 "com/nds/core/media/Stream getStreamDuration (Lcom/nds/core/media/Session;)I",
	 "com/nds/core/media/Stream getStreamMode (Lcom/nds/core/media/Session;)I",
	 "com/nds/core/media/Stream getStreamPosition (Lcom/nds/core/media/Session;)I",
	 "com/nds/core/media/Stream getStreamSpeed (Lcom/nds/core/media/Session;)I",
	 "com/nds/core/media/Stream setStreamCallback (Lcom/nds/core/media/Session;Ljava/lang/Object;)I",
	 "com/nds/core/media/Stream setStreamPosition (Lcom/nds/core/media/Session;II)I",
	 "com/nds/core/media/Stream setStreamSpeed (Lcom/nds/core/media/Session;III)I",
	 "com/nds/core/media/Stream startPlay (Lcom/nds/core/media/Session;IIII)I",
	 "com/nds/core/media/Stream stopPlay (Lcom/nds/core/media/Session;)I",
	 "com/nds/core/net/ReturnPathConnection isActive ()Z",
	 "com/nds/core/oig/OIGConfiguration natGetCatalogIDPosition ()I",
	 "com/nds/core/oig/OIGConfiguration natGetClassificationKey ()Ljava/lang/String;",
	 "com/nds/core/oig/OIGConfiguration natGetPosterClassificationKey ()Ljava/lang/String;",
	 "com/nds/core/pnp/PnPDeviceListimpl natCreatePnpUsbDeviceInfoListCache ()I",
	 "com/nds/core/pnp/PnPDeviceListimpl natGetPnpUsbDeviceInfoList ([Ljava/lang/Object;II)I",
	 "com/nds/core/pnp/PnPManagerImpl natGetPnpDeviceInfo (ILcom/nds/core/pnp/PnPDevice;)I",
	 "com/nds/core/pnp/PnPManagerImpl natSetPnpCallback (Lcom/nds/core/pnp/PnPManagerImpl$PnPEventHandler;)V",
	 "com/nds/core/service/ProgramGroupSearch nativeMethod (I[Ljava/lang/Object;)I",
	 "com/nds/core/service/ProgramGroup nativeMethod (I[Ljava/lang/Object;)I",
	 "com/nds/core/softwaredownload/SoftwareDownloadManager natGetSoftwareDownloadEventType ()I",
	 "com/nds/core/softwaredownload/SoftwareDownloadManager natInitiateSoftwareDownload (I)I",
	 "com/nds/core/softwaredownload/SoftwareDownloadManager natIsSoftwareDownloadAvailable ()Z",
	 "com/nds/core/softwaredownload/SoftwareDownloadManager natSetSoftwareDownloadCallback (Lcom/nds/core/softwaredownload/SoftwareDownloadManager$SoftwareDownloadHandler;)V",
	 "com/nds/core/text/BiDi natGetAutoReverse ()Z",
	 "com/nds/core/text/BiDi natSetAutoReverse (Z)V",
	 "com/nds/core/text/BiDi nat_determineDVBCharacterSet (Ljava/lang/String;)I",
	 "com/nds/core/text/BiDi nat_reverse (ILjava/lang/String;)Ljava/lang/String;",
	 "com/nds/core/text/BiDi nat_shape (ILjava/lang/String;)Ljava/lang/String;",
	 "com/nds/core/util/AVStream natGetLastPTSPCR (I)I",
	 "com/nds/core/util/BitfieldDataRecord nativeGet (II)I",
	 "com/nds/core/util/Debug natGetEngineXDebugComponentId ()B",
	 "com/nds/core/util/Debug natPrintLog (BBLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V",
	 "com/nds/core/util/Debug natRegisterXdebugComponent (Ljava/lang/String;Z)B",
	 "com/nds/core/util/Locale natGetCountryName (Ljava/lang/String;)Ljava/lang/String;",
	 "com/nds/core/util/UTF8String utf8ToUcs2 ([BILjava/lang/StringBuffer;Ljava/lang/Integer;)Z",
	 "com/nds/core/vod/Asset nativeMethod (I[Ljava/lang/Object;)I",
	 "com/nds/core/vod/CableSessionParam natAcquireVODGroupID (I)I",
	 "com/nds/core/vod/CableSessionParam natAcquireVODGroupIDInfo (I)I",
	 "com/nds/core/vod/CableSessionParam natGetCurrentVODGroupID (ILjava/lang/Integer;)I",
	 "com/nds/core/vod/CableSessionParam natGetCurrentVODGroupIDInfo (ILcom/nds/core/vod/GroupIDInfo;)I",
	 "com/nds/core/vod/CableSessionParam natSetGroupIDwithSNMP (J)I",
	 "com/nds/core/vod/CableSessionParam natSetVODGroupIDEventCallback (Lcom/nds/core/vod/CableSessionParam$VODGroupIDStatusEventHandler;)V",
	 "com/nds/core/vod/CableSessionParam natSetVODGroupIDInfoEventCallback (Lcom/nds/core/vod/CableSessionParam$VODGroupIDInfoEventHandler;)V",
	 "com/nds/core/vod/Catalogue natGetCatalogue (I)I",
	 "com/nds/core/vod/Catalogue natSetCatalogueID (I)I",
	 "com/nds/core/vod/SessionParameters natGetSessionParameters (II)Ljava/lang/String;",
	 "com/nds/core/vod/SessionParameters natIsFeatureEnabled ()Z",
	 "com/nds/core/vod/Session createSession (Ljava/lang/Object;Lcom/nds/core/vod/Asset;)I",
	 "com/nds/core/vod/Session createSessionForAssetWithURL (Ljava/lang/Object;Lcom/nds/core/vod/Asset;)I",
	 "com/nds/core/vod/Session destroySession ()I",
	 "com/nds/core/vod/Session natGetServerPingStatus (Ljava/lang/Object;)V",
	 "com/nds/core/vod/Session natvod2SessionFinalizer ()V",
	 "com/nds/core/vod/Session vod2createSession (Ljava/lang/Object;Lcom/nds/core/vod/Asset;Lcom/nds/core/vod/SessionParameters;I)I",
	 "com/nds/core/vod/Stream getStreamMode (Lcom/nds/core/vod/Session;)I",
	 "com/nds/core/vod/Stream getStreamPosition (Lcom/nds/core/vod/Session;)I",
	 "com/nds/core/vod/Stream getStreamSpeed (Lcom/nds/core/vod/Session;)I",
	 "com/nds/core/vod/Stream natGetTSTVInfo (Lcom/nds/core/vod/Session;Lcom/nds/core/vod/TSTVInfo;)I",
	 "com/nds/core/vod/Stream setStreamCallback (Lcom/nds/core/vod/Session;Ljava/lang/Object;)I",
	 "com/nds/core/vod/Stream setStreamPosition (Lcom/nds/core/vod/Session;II)I",
	 "com/nds/core/vod/Stream setStreamSpeed (Lcom/nds/core/vod/Session;III)I",
	 "com/nds/core/vod/Stream startPlay (Lcom/nds/core/vod/Session;IIII)I",
	 "com/nds/core/vod/Stream stopPlay (Lcom/nds/core/vod/Session;)I",
	 "com/nds/lang/Debug print_int (I)V",
	 "com/nds/lang/Debug print_long (J)V",
	 "com/nds/lang/Debug print_str (Ljava/lang/String;)V",
	 "com/nds/lang/Persistent clearPersistent (Ljava/lang/Object;)V",
	 "com/nds/lang/Persistent setPersistent (Ljava/lang/Object;)V",
	 "com/nds/lang/Runtime clearFinalizable (Ljava/lang/Object;)V",
	 "com/nds/lang/Runtime enableProfiling (Z)V",
	 "com/nds/lang/Runtime freeMemory ()I",
	 "com/nds/lang/Runtime getTotalCMM ()I",
	 "com/nds/lang/Runtime getTotalFreeCMM ()I",
	 "com/nds/lang/Runtime getTotalFreeCoreHeap ()I",
	 "com/nds/lang/Runtime getUnfragCMM ()I",
	 "com/nds/lang/Runtime getUnfragCoreHeap ()I",
	 "com/nds/lang/Runtime markFinalizable (Ljava/lang/Object;)V",
	 "com/nds/lang/Runtime totalMemory ()I",
	 "com/nds/lang/Thread sleep (II)V",
	 "com/nds/lang/Thread wait (Ljava/lang/Object;II)V",
	 "com/nds/lang/VM getVmVersionStr ([B)I",
	 "com/nds/util/Time update ()V",
	 "java/io/FileInputStream natGetCoreFileObject ()Lcom/nds/core/CoreFile;",
	 "java/io/FileInputStream natGetCoreFileSemaphore ()I",
	 "java/io/FileInputStream natSetCoreFileSemaphore (I)V",
	 "java/io/File natGetCoreFileObject ()Lcom/nds/core/CoreFile;",
	 "java/io/File natGetCoreFileSemaphore ()I",
	 "java/io/File natSetCoreFileSemaphore (I)V",
	 "java/io/File nativeDelete (Ljava/lang/String;)I",
	 "java/lang/Class canAssign (II)Z",
	 "java/lang/Class checkInit (I)V",
	 "java/lang/Class findClass ([B)Ljava/lang/Class;",
	 "java/lang/Class getClsId (Ljava/lang/Object;)I",
	 "java/lang/Class getClsName (I)Ljava/lang/String;",
	 "java/lang/Class get_resource ([B)[B",
	 "java/lang/Class newInstance (I[Ljava/lang/Object;)V",
	 "java/lang/Class probeClass (II)Z",
	 "java/lang/Object <init> ()V",
	 "java/lang/Object getClass ()Ljava/lang/Class;",
	 "java/lang/Object hashCode ()I",
	 "java/lang/Object notify ()V",
	 "java/lang/Object notifyAll ()V",
	 "java/lang/Object wait ()V",
	 "java/lang/Object wait (J)V",
	 "java/lang/Object wait (JI)V",
	 "java/lang/Runtime exit (I)V",
	 "java/lang/Runtime freeMemory ()J",
	 "java/lang/Runtime gc ()V",
	 "java/lang/Runtime getTotalCMM ()J",
	 "java/lang/Runtime getTotalFreeCMM ()J",
	 "java/lang/Runtime getTotalFreeCoreHeap ()J",
	 "java/lang/Runtime getUnfragCMM ()J",
	 "java/lang/Runtime getUnfragCoreHeap ()J",
	 "java/lang/Runtime natGetTotalFreeGraphicsMemory ()J",
	 "java/lang/Runtime natGetTotalGraphicsMemory ()J",
	 "java/lang/Runtime natGetUnfragGraphicsMemory ()J",
	 "java/lang/Runtime totalMemory ()J",
	 "java/lang/Runtime traceMethodCalls (Z)V",
	 "java/lang/String compareTo (Ljava/lang/String;)I",
	 "java/lang/String getBytes ()[B",
	 "java/lang/String getChar (I)I",
	 "java/lang/String getCharsSafe (II[CI)V",
	 "java/lang/String getString (II)Ljava/lang/String;",
	 "java/lang/String hashCode ()I",
	 "java/lang/String length ()I",
	 "java/lang/String regionMatches (ZILjava/lang/String;II)Z",
	 "java/lang/String setBytes ([BII)V",
	 "java/lang/String setBytesDVB ([BII)V",
	 "java/lang/String setBytesUnicode ([BII)V",
	 "java/lang/String setChars (Ljava/lang/Object;II)V",
	 "java/lang/System$PDOutStream pdflush (Z)V",
	 "java/lang/System$PDOutStream pdwrite (IZ)V",
	 "java/lang/System$PDOutStream pdwrite ([BIIZ)V",
	 "java/lang/System arraycopy (Ljava/lang/Object;ILjava/lang/Object;II)V",
	 "java/lang/System currentTimeMillis ()J",
	 "java/lang/System identityHashCode (Ljava/lang/Object;)I",
	 "java/lang/Thread activeCount ()I",
	 "java/lang/Thread currentThread ()Ljava/lang/Thread;",
	 "java/lang/Thread isThreadMain (Ljava/lang/Thread;)Z",
	 "java/lang/Thread mainActive ()Z",
	 "java/lang/Thread sleep (J)V",
	 "java/lang/Thread thread_set_priority (I)V",
	 "java/lang/Thread thread_start (I)Z",
	 "java/lang/Thread yield ()V",
	 "java/lang/Throwable printStackTrace ()V",
	 "java/net/InetSocketAddress natGetAddrsByName (Ljava/lang/String;Ljava/lang/Integer;)I",
	 "java/net/NBSocket natAddNBSocketListener (Ljava/net/NBSocket$PrivateNBSocketListener;ILjava/net/NBSocket;)V",
	 "java/net/NBSocket natConvertNBSocketErrorCode (I)I",
	 "java/net/NBSocket natGetNBSocketErrorCode (Ljava/net/NBSocket;)I",
	 "java/net/NBSocket natNBSocketClose (ZI)I",
	 "java/net/NBSocket natNBSocketRelease (ILjava/net/NBSocket;)I",
	 "java/net/NBSocket natNBsocketConnect (Ljava/lang/String;ILjava/lang/Integer;Ljava/net/NBSocket;I)I",
	 "java/net/Socket$MyInputStream natSocketRead ([BIIILjava/lang/Object;)I",
	 "java/net/Socket$MyInputStream natSocketReadAvailable (I)I",
	 "java/net/Socket$MyOutputStream natSocketflush (I)I",
	 "java/net/Socket$MyOutputStream natSocketwrite ([BIII)I",
	 "java/net/Socket natSocketClose (ZI)I",
	 "java/net/Socket natSocketGetLocalPort (I)I",
	 "java/net/Socket natSocketGetPeerPort (I)I",
	 "java/net/Socket natsocketConnect (Ljava/lang/String;IILjava/lang/Integer;)I",
	 "java/net/Socket netSetSoTimeout (II)V",
	 "java/util/TimeZone getDaylightN ()Z",
	 "java/util/TimeZone getTimezoneN ()I",
	 "java/util/Timer natAddListener (Ljava/util/Timer$TimerListener;)V",
	 "java/util/Timer natSetTimeout (I)V"	
	};


char *getNativeFunctionName(u16 native_index)
{
	return (vm_natvfn_names_table[native_index]);
}
#endif /* FEATURE_VM_NATIVE_PROFILING */


i32
vm_natv_idx(u32 hash) {
	int i;

	for (i=0; i<NATVFN_COUNT; i++)
		if (vm_natvfn_tab[i] == hash)
			break;

	return i;
}


static void Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack(env, cls, arg0);
}
static void Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileMembers_wrapper(Globals *env){
	jobjectArray arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg2 = (jobjectArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileMembers(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileRoot_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileRoot(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ArchiveFileInfo_natGetNumOfFilesInArchive_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ArchiveFileInfo_natGetNumOfFilesInArchive(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_getAudioControlValue_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_AudioControl_getAudioControlValue(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_natGetRouting_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_AudioControl_natGetRouting(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_natOverrideDefaultAudio_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_AudioControl_natOverrideDefaultAudio(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_natSetAudioRouting_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_AudioControl_natSetAudioRouting(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_setAudioControlValue__II_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_AudioControl_setAudioControlValue__II(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_AudioControl_setAudioControlValue__ZZ_wrapper(Globals *env){
	jboolean arg1;
	jboolean arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jboolean)*(env->Op_stack)++;

	retval = Java_com_nds_core_AudioControl_setAudioControlValue__ZZ(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_BookingReminderHelper_getStringFromRef_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_BookingReminderHelper_getStringFromRef(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_BookingReminderHelper_setBookingCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_BookingReminderHelper_setBookingCallback(env, cls, arg0);
}
static void Java_com_nds_core_CoreApp_natIsAppLaunchAllowed_wrapper(Globals *env){
	jint arg1;
	jstring arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreApp_natIsAppLaunchAllowed(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreApp_natShowDocument_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreApp_natShowDocument(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreApp_natShowDocumentNew_wrapper(Globals *env){
	jint arg1;
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreApp_natShowDocumentNew(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj_wrapper(Globals *env){
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreAudio_natFreeHandle_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_natFreeHandle(env, obj, arg0);
}
static void Java_com_nds_core_CoreAudio_natGetData_wrapper(Globals *env){
	jint arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreAudio_natGetData(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreAudio_natInstallAudioFileStatusListener_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_natInstallAudioFileStatusListener(env, cls, arg0);
}
static void Java_com_nds_core_CoreAudio_natPlayAudio_wrapper(Globals *env){
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_natPlayAudio(env, cls, arg0, arg1);
}
static void Java_com_nds_core_CoreAudio_natPlayAudio_1Ex_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_natPlayAudio_1Ex(env, obj, arg0);
}
static void Java_com_nds_core_CoreAudio_natStopAudio_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_CoreAudio_natStopAudio(env, cls);
}
static void Java_com_nds_core_CoreAudio_natStopAudio_1Ex_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_natStopAudio_1Ex(env, obj, arg0);
}
static void Java_com_nds_core_CoreAudio_natUninstallAudioFileStatusListener_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_CoreAudio_natUninstallAudioFileStatusListener(env, cls);
}
static void Java_com_nds_core_CoreAudio_nataudioFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreAudio_nataudioFinalizer(env, obj);
}
static void Java_com_nds_core_CoreFileInfo_natgetMIMEType_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFileInfo_natgetMIMEType(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natAddListener_wrapper(Globals *env){
	jint arg1;
	jobject arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreFile_natAddListener(env, obj, arg0, arg1);
}
static void Java_com_nds_core_CoreFile_natAvailable_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natAvailable(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natClearUnusedObjects_wrapper(Globals *env){
	jbyte arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jbyte)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natClearUnusedObjects(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natClose_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natClose(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natCoreFileFinalizer_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreFile_natCoreFileFinalizer(env, obj, arg0);
}
static void Java_com_nds_core_CoreFile_natCreateObjectTag_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natCreateObjectTag(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natGetErrorInfo_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natGetErrorInfo(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natGetInfo_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natGetInfo(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natIsArchiveFile_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natIsArchiveFile(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natLength_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natLength(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_com_nds_core_CoreFile_natOpen_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natOpen(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3BII_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jbyteArray arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3BII(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jbyteArray arg2;
	jbyteArray arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jbyteArray)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII(env, obj, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natPreload_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natPreload(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natRead_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natRead(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natReset_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natReset(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natSetCoreFileObject_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreFile_natSetCoreFileObject(env, obj);
}
static void Java_com_nds_core_CoreFile_natSetCoreFileSemaphore_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_core_CoreFile_natSetCoreFileSemaphore(env, cls, arg0);
}
static void Java_com_nds_core_CoreFile_natSetHTTPHeaderField_wrapper(Globals *env){
	jbyteArray arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natSetHTTPHeaderField(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natSetPriority_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natSetPriority(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natSetRedirection_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natSetRedirection(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreFile_natSkip_wrapper(Globals *env){
	jlong arg0;
	jobject obj;
	jlong retval;
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_CoreFile_natSkip(env, obj, arg0);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_com_nds_core_CoreMain_isDebugMode_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_CoreMain_isDebugMode(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreMain_natIsJEPGinTransitToUnFreeze_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_CoreMain_natIsJEPGinTransitToUnFreeze(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack(env, cls, arg0);
}
static void Java_com_nds_core_CoreMain_registerVersion_wrapper(Globals *env){
	jstring arg2;
	jstring arg1;
	jstring arg0;
	jclass cls = 0;
	
	arg2 = (jstring)*(env->Op_stack)++;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	Java_com_nds_core_CoreMain_registerVersion(env, cls, arg0, arg1, arg2);
}
static void Java_com_nds_core_CoreMain_setLauncherFinalizerObject_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_CoreMain_setLauncherFinalizerObject(env, cls, arg0, arg1);
}
static void Java_com_nds_core_Environment_coreIdentityIntValue_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_Environment_coreIdentityIntValue(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_getApplicationName_wrapper(Globals *env){
	jclass cls = 0;
	jstring retval;

	retval = Java_com_nds_core_Environment_getApplicationName(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_getApplicationPath_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_Environment_getApplicationPath(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_getOSTimeMs_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_Environment_getOSTimeMs(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_getScreenHeight_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_Environment_getScreenHeight(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_getScreenWidth_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_Environment_getScreenWidth(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_natConfigureUserAgent_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_Environment_natConfigureUserAgent(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_natGetCASystemId_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_Environment_natGetCASystemId(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_natGetSTBIPAddress_wrapper(Globals *env){
	jclass cls = 0;
	jbyteArray retval;

	retval = Java_com_nds_core_Environment_natGetSTBIPAddress(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_natGetSTBPhysicalAddress_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_Environment_natGetSTBPhysicalAddress(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_natPrintObjectListInJavaHeap_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_Environment_natPrintObjectListInJavaHeap(env, cls);
}
static void Java_com_nds_core_Environment_natPrintObjectListInJavaHeapPrefixPerspective_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jclass cls = 0;
	
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	Java_com_nds_core_Environment_natPrintObjectListInJavaHeapPrefixPerspective(env, cls, arg0, arg1);
}
static void Java_com_nds_core_Environment_stbIdentityIntValue_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_Environment_stbIdentityIntValue(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_Environment_stbIdentityStringValue_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_Environment_stbIdentityStringValue(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FinalizerObject_natIsJEPGinTransitToFreeze_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_FinalizerObject_natIsJEPGinTransitToFreeze(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FontManager_FontManager_gatherFontDetails_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_FontManager_FontManager_gatherFontDetails(env, cls, arg0);
}
static void Java_com_nds_core_FontManager_FontManager_nativeRegisterFont_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jstring arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_FontManager_FontManager_nativeRegisterFont(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FontManager_FontManager_numberRegisteredFonts_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_FontManager_FontManager_numberRegisteredFonts(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FontManager_FontManager_registerFFS_wrapper(Globals *env){
	jint arg2;
	jstring arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_FontManager_FontManager_registerFFS(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FrontPanelDisplay_clearDisplay_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_FrontPanelDisplay_clearDisplay(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FrontPanelDisplay_setDisplayAlignment_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_FrontPanelDisplay_setDisplayAlignment(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_FrontPanelDisplay_showString_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_FrontPanelDisplay_showString(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_GraphicObject_enableGOType_wrapper(Globals *env){
	jboolean arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_GraphicObject_enableGOType(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_GraphicObject_natGraphicObjectFinalizer_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_GraphicObject_natGraphicObjectFinalizer(env, cls, arg0);
}
static void Java_com_nds_core_GraphicObject_natSetSubtitleFont_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_GraphicObject_natSetSubtitleFont(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_GraphicObject_natgetActiveGraphicObject_wrapper(Globals *env){
	jclass cls = 0;
	jobject retval;

	retval = Java_com_nds_core_GraphicObject_natgetActiveGraphicObject(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_GraphicObject_natgetFingerprintData_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_GraphicObject_natgetFingerprintData(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_GraphicObject_releaseCurrentGO_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_GraphicObject_releaseCurrentGO(env, cls);
}
static void Java_com_nds_core_GraphicObject_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_GraphicObject_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_GraphicObject_setGOBitmap_wrapper(Globals *env){
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_GraphicObject_setGOBitmap(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_OSDPlane_resumeOSDComposition_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_OSDPlane_resumeOSDComposition(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_OSDPlane_stopOSDComposition_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_OSDPlane_stopOSDComposition(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_doNativeAction_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEnquiry_doNativeAction(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_enableBookingReminders_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_ServiceEnquiry_enableBookingReminders(env, cls, arg0);
}
static void Java_com_nds_core_ServiceEnquiry_getCurrentServiceBlockStatus_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_ServiceEnquiry_getCurrentServiceBlockStatus(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_natGetEventInformation_wrapper(Globals *env){
	jlong arg3;
	jobject arg2;
	jboolean arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEnquiry_natGetEventInformation(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_natGetEventInformationWithID_wrapper(Globals *env){
	jobject arg5;
	jobject arg4;
	jlong arg3;
	jobject arg2;
	jboolean arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg5 = (jobject)*(env->Op_stack)++;
	arg4 = (jobject)*(env->Op_stack)++;
	arg3 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEnquiry_natGetEventInformationWithID(env, cls, arg0, arg1, arg2, arg3, arg4, arg5);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_natGetFirstOfType_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEnquiry_natGetFirstOfType(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_natGetServiceDetails_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEnquiry_natGetServiceDetails(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEnquiry_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ServiceEnquiry_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_ServiceEvent_natAcceptBookingReminder_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	jboolean retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEvent_natAcceptBookingReminder(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceEvent_natStartEPGBookingProcess_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceEvent_natStartEPGBookingProcess(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceSelection_getCurrentService_wrapper(Globals *env){
	jobject arg2;
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ServiceSelection_getCurrentService(env, cls, arg0, arg1, arg2);
}
static void Java_com_nds_core_ServiceSelection_getStartURL_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceSelection_getStartURL(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceSelection_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ServiceSelection_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_ServiceSelection_setEventHandlerReturn_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_ServiceSelection_setEventHandlerReturn(env, cls, arg0);
}
static void Java_com_nds_core_ServiceSelection_tuneToDVBURL_wrapper(Globals *env){
	jint arg3;
	jboolean arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jboolean retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jboolean)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceSelection_tuneToDVBURL(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ServiceSelection_tuneToService_wrapper(Globals *env){
	jboolean arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg4 = (jboolean)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ServiceSelection_tuneToService(env, cls, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_StillPlane_background_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_background(env, cls, arg0);
}
static void Java_com_nds_core_StillPlane_blitNative_wrapper(Globals *env){
	jint arg10;
	jint arg9;
	jint arg8;
	jint arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg10 = (jint)*(env->Op_stack)++;
	arg9 = (jint)*(env->Op_stack)++;
	arg8 = (jint)*(env->Op_stack)++;
	arg7 = (jint)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_blitNative(env, cls, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10);
}
static void Java_com_nds_core_StillPlane_changeState_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_changeState(env, cls, arg0);
}
static void Java_com_nds_core_StillPlane_clear_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_clear(env, cls, arg0, arg1, arg2, arg3, arg4);
}
static void Java_com_nds_core_StillPlane_draw__IBIII_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jbyte arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyte)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_StillPlane_draw__IBIII(env, cls, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_StillPlane_draw__Lcom_nds_core_CoreFile_2II_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jboolean retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_StillPlane_draw__Lcom_nds_core_CoreFile_2II(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_StillPlane_draw___3BII_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jboolean retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_StillPlane_draw___3BII(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_StillPlane_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_StillPlane_setZOrderNative_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_core_StillPlane_setZOrderNative(env, cls, arg0);
}
static void Java_com_nds_core_SubscriptionExpirationInfo_natGetLowBalanceBmailReadStatus_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_SubscriptionExpirationInfo_natGetLowBalanceBmailReadStatus(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_SubscriptionExpirationInfo_natGetSubscriptionExpirationParams_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_SubscriptionExpirationInfo_natGetSubscriptionExpirationParams(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_SubscriptionExpirationInfo_natSetLowBalanceBmailAsRead_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_SubscriptionExpirationInfo_natSetLowBalanceBmailAsRead(env, cls);
}
static void Java_com_nds_core_TransientCookie_getCookieFile_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransientCookie_getCookieFile(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransientCookie_getCookieFile_1Unicode_wrapper(Globals *env){
	jboolean arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransientCookie_getCookieFile_1Unicode(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransientCookie_setCookie_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransientCookie_setCookie(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransientCookie_setCookie_1Unicode_wrapper(Globals *env){
	jboolean arg1;
	jstring arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransientCookie_setCookie_1Unicode(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransportStreamUtil_natClearDeliveryParameters_wrapper(Globals *env){
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransportStreamUtil_natClearDeliveryParameters(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransportStreamUtil_natGetDescriptorInfo_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jbyteArray retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransportStreamUtil_natGetDescriptorInfo(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_TransportStreamUtil_natSetDeliveryParameters_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jbyteArray arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_TransportStreamUtil_natSetDeliveryParameters(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_changeState_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_VideoPlane_changeState(env, cls, arg0);
}
static void Java_com_nds_core_VideoPlane_moveVideoOutputWindow_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_VideoPlane_moveVideoOutputWindow(env, cls, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_natGetVideoPlaneState_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_VideoPlane_natGetVideoPlaneState(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_setVideoInputWindow_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_VideoPlane_setVideoInputWindow(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_setVideoInputWindowFullScreen_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_VideoPlane_setVideoInputWindowFullScreen(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_setVideoOutputWindow_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_VideoPlane_setVideoOutputWindow(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_VideoPlane_setVideoOutputWindowFullScreen_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_VideoPlane_setVideoOutputWindowFullScreen(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstGetDiagnosticsInfo_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstGetDiagnosticsInfo(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstStatusCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstStatusCallback(env, cls, arg0);
}
static void Java_com_nds_core_adssubst_AdsSubstManagerImpl_natGetAdRunningStatus_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_adssubst_AdsSubstManagerImpl_natGetAdRunningStatus(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_adssubst_AdsSubstManagerImpl_natNotifyNonSkippableAdsPopupVisibility_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natNotifyNonSkippableAdsPopupVisibility(env, cls, arg0);
}
static void Java_com_nds_core_appmgr_ApplicationManager_natFillOfflineApplicationMessages_wrapper(Globals *env){
	jobjectArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobjectArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natFillOfflineApplicationMessages(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineList_wrapper(Globals *env){
	jobjectArray arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jobjectArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineList(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineListSize_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineListSize(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_ApplicationManager_natIsAppLaunchAllowed_wrapper(Globals *env){
	jint arg1;
	jstring arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natIsAppLaunchAllowed(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_ApplicationManager_natReadFilteredOfflineApplications_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jintArray retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natReadFilteredOfflineApplications(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_ApplicationManager_natSendOffllineMessage_wrapper(Globals *env){
	jbyteArray arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_ApplicationManager_natSendOffllineMessage(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natFillSenderId_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natFillSenderId(env, obj);
}
static void Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natReplaceheader_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natReplaceheader(env, obj);
}
static void Java_com_nds_core_appmgr_OfflineApplicationMessage_natDestroyOfflineMessage_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jboolean retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_OfflineApplicationMessage_natDestroyOfflineMessage(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_appmgr_OfflineApplicationMessage_natReplaceMessageContent_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jboolean retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_appmgr_OfflineApplicationMessage_natReplaceMessageContent(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverType_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverType(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__IBILjava_lang_Object_2_wrapper(Globals *env){
	jobject arg3;
	jint arg2;
	jbyte arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyte)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__IBILjava_lang_Object_2(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__Lcom_nds_core_CoreFile_2Ljava_lang_Object_2_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__Lcom_nds_core_CoreFile_2Ljava_lang_Object_2(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natgetImageInfo___3BIILjava_lang_Object_2_wrapper(Globals *env){
	jobject arg3;
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_awt_NDSToolkit_natgetImageInfo___3BIILjava_lang_Object_2(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_natgetUserPrefDisplayResolution_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_awt_NDSToolkit_natgetUserPrefDisplayResolution(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NDSToolkit_setDisplayResolution_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_awt_NDSToolkit_setDisplayResolution(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_awt_NativeFontWrapper_getNativeFontWrapperFromAWTFont_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jobject retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_awt_NativeFontWrapper_getNativeFontWrapperFromAWTFont(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener(env, cls, arg0);
}
static void Java_com_nds_core_daVinci_BatchBlit_natBeginBatchBlit_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_daVinci_BatchBlit_natBeginBatchBlit(env, cls);
}
static void Java_com_nds_core_daVinci_BatchBlit_natEndBatchBlit_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_daVinci_BatchBlit_natEndBatchBlit(env, cls);
}
static void Java_com_nds_core_daVinci_Canvas_GettheError_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_GettheError(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_blit_wrapper(Globals *env){
	jint arg10;
	jint arg9;
	jint arg8;
	jint arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jobject obj;
	
	arg10 = (jint)*(env->Op_stack)++;
	arg9 = (jint)*(env->Op_stack)++;
	arg8 = (jint)*(env->Op_stack)++;
	arg7 = (jint)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_blit(env, obj, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10);
}
static void Java_com_nds_core_daVinci_Canvas_chainClip_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_chainClip(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_clearClip_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_clearClip(env, obj);
}
static void Java_com_nds_core_daVinci_Canvas_clearRect_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_clearRect(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__I_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__I(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IBI_wrapper(Globals *env){
	jint arg3;
	jbyte arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jbyte)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IBI(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IIII_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IIII(env, obj, arg0, arg1, arg2, arg3, arg4);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jobject arg1;
	jstring arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jstring arg1;
	jstring arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2_3BII_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jbyteArray arg1;
	jstring arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2_3BII(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_copyArea_wrapper(Globals *env){
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_copyArea(env, obj, arg0, arg1, arg2, arg3, arg4, arg5);
}
static void Java_com_nds_core_daVinci_Canvas_drawArc_wrapper(Globals *env){
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_drawArc(env, obj, arg0, arg1, arg2, arg3, arg4, arg5);
}
static void Java_com_nds_core_daVinci_Canvas_drawLine_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_drawLine(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_drawRect_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_drawRect(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_drawText_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_drawText(env, obj, arg0, arg1, arg2);
}
static void Java_com_nds_core_daVinci_Canvas_drawTextTruncated_wrapper(Globals *env){
	jstring arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	
	arg4 = (jstring)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_drawTextTruncated(env, obj, arg0, arg1, arg2, arg3, arg4);
}
static void Java_com_nds_core_daVinci_Canvas_fillArc_wrapper(Globals *env){
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_fillArc(env, obj, arg0, arg1, arg2, arg3, arg4, arg5);
}
static void Java_com_nds_core_daVinci_Canvas_fillRect_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_fillRect(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_getAbsoluteHeight_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getAbsoluteHeight(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getAbsoluteWidth_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getAbsoluteWidth(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getBrushColorRGBA_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getBrushColorRGBA(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getClip_wrapper(Globals *env){
	jobject arg3;
	jobject arg2;
	jobject arg1;
	jobject arg0;
	jobject obj;
	jboolean retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getClip(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getColorTestAllowance_wrapper(Globals *env){
	jobject arg3;
	jobject arg2;
	jobject arg1;
	jobject arg0;
	jobject obj;
	
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_getColorTestAllowance(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_getFontReference_wrapper(Globals *env){
	jobject obj;
	jobject retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getFontReference(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getGraphicColorRGBA_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getGraphicColorRGBA(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getImageStatus_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getImageStatus(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getLineWidth_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getLineWidth(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getPixelRGBA_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getPixelRGBA(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getTextBackColorRGBA_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getTextBackColorRGBA(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getTextColorRGBA_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getTextColorRGBA(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getTextMode_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getTextMode(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_getTextShadowColorRGBA_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_getTextShadowColorRGBA(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_isPixelVisible_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_isPixelVisible(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_natBlitEx_wrapper(Globals *env){
	jint arg10;
	jint arg9;
	jint arg8;
	jint arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg10 = (jint)*(env->Op_stack)++;
	arg9 = (jint)*(env->Op_stack)++;
	arg8 = (jint)*(env->Op_stack)++;
	arg7 = (jint)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_natBlitEx(env, obj, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_natCanvasNativeFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natCanvasNativeFinalizer(env, obj);
}
static void Java_com_nds_core_daVinci_Canvas_natDispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natDispose(env, obj);
}
static void Java_com_nds_core_daVinci_Canvas_natGetArea_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natGetArea(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_natGetCanvasName_wrapper(Globals *env){
	jobject obj;
	jstring retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_natGetCanvasName(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_natGetCanvasType_wrapper(Globals *env){
	jobject obj;
	jstring retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_natGetCanvasType(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_natGetStringDimension_wrapper(Globals *env){
	jobject arg2;
	jobject arg1;
	jstring arg0;
	jobject obj;
	
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natGetStringDimension(env, obj, arg0, arg1, arg2);
}
static void Java_com_nds_core_daVinci_Canvas_natGetTextAttributes_wrapper(Globals *env){
	jintArray arg0;
	jobject obj;
	
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natGetTextAttributes(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_natSetMultiFont_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natSetMultiFont(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_natSetTextAttributes_wrapper(Globals *env){
	jintArray arg0;
	jobject obj;
	
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_natSetTextAttributes(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_nativeHandleImageOperations_wrapper(Globals *env){
	jint arg1;
	jbyte arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyte)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_nativeHandleImageOperations(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_pixelMatchesRGBA_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	jboolean retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Canvas_pixelMatchesRGBA(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Canvas_polyLine_wrapper(Globals *env){
	jboolean arg3;
	jint arg2;
	jintArray arg1;
	jintArray arg0;
	jobject obj;
	
	arg3 = (jboolean)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jintArray)*(env->Op_stack)++;
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_polyLine(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_polygon_wrapper(Globals *env){
	jint arg2;
	jintArray arg1;
	jintArray arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jintArray)*(env->Op_stack)++;
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_polygon(env, obj, arg0, arg1, arg2);
}
static void Java_com_nds_core_daVinci_Canvas_remap_wrapper(Globals *env){
	jintArray arg0;
	jobject obj;
	
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_remap(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_screenFlip_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_com_nds_core_daVinci_Canvas_screenFlip(env, cls);
}
static void Java_com_nds_core_daVinci_Canvas_setBrushColor_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setBrushColor(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setClip_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setClip(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_setColorTestAllowance_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setColorTestAllowance(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_com_nds_core_daVinci_Canvas_setCustomPalette_wrapper(Globals *env){
	jintArray arg0;
	jclass cls = 0;
	
	arg0 = (jintArray)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setCustomPalette(env, cls, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setFont_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setFont(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setGraphicColor_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setGraphicColor(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setLineWidth_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setLineWidth(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setTextBackColor_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setTextBackColor(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setTextColor_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setTextColor(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setTextMode_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setTextMode(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setTextShadowColor_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setTextShadowColor(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_setXORMode_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_setXORMode(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Canvas_translateOrigin_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_translateOrigin(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_Canvas_unsetXORMode_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Canvas_unsetXORMode(env, obj);
}
static void Java_com_nds_core_daVinci_Font_charWidth_wrapper(Globals *env){
	jchar arg0;
	jobject obj;
	jint retval;
	arg0 = (jchar)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_charWidth(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_constructor_wrapper(Globals *env){
	jint arg1;
	jstring arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_constructor(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_Font_dispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_dispose(env, obj);
}
static void Java_com_nds_core_daVinci_Font_getAscent_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_getAscent(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_getDescent_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_getDescent(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_getLeading_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_getLeading(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_getSize_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_getSize(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_natFontNativeFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_natFontNativeFinalizer(env, obj);
}
static void Java_com_nds_core_daVinci_Font_natGetScriptID_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_natGetScriptID(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_Font_natMapScripts_wrapper(Globals *env){
	jintArray arg0;
	jobject obj;
	
	arg0 = (jintArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_natMapScripts(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Font_setBold_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_setBold(env, obj);
}
static void Java_com_nds_core_daVinci_Font_setDropShadow_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_setDropShadow(env, obj);
}
static void Java_com_nds_core_daVinci_Font_setEdgeAlgorithm_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_setEdgeAlgorithm(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Font_setItalic_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_setItalic(env, obj);
}
static void Java_com_nds_core_daVinci_Font_setSize_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_Font_setSize(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_Font_stringWidth_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_Font_stringWidth(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MathTools_getApproxSQRT_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_MathTools_getApproxSQRT(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MathTools_getCosine_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_MathTools_getCosine(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MathTools_getSine_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_MathTools_getSine(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MathTools_getTrigMathScale_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_daVinci_MathTools_getTrigMathScale(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont_wrapper(Globals *env){
	jint arg1;
	jobjectArray arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobjectArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_MultiFont_natGetAscent_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_MultiFont_natGetAscent(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MultiFont_natGetDescent_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_MultiFont_natGetDescent(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_MultiFont_natGetStringDimension_wrapper(Globals *env){
	jobject arg2;
	jobject arg1;
	jstring arg0;
	jobject obj;
	
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_MultiFont_natGetStringDimension(env, obj, arg0, arg1, arg2);
}
static void Java_com_nds_core_daVinci_MultiFont_natMultiFontNativeFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_MultiFont_natMultiFontNativeFinalizer(env, obj);
}
static void Java_com_nds_core_daVinci_NativeImageData_natDispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_NativeImageData_natDispose(env, obj);
}
static void Java_com_nds_core_daVinci_TextMarquee_isWordByWordRendering_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jboolean retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_TextMarquee_isWordByWordRendering(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_XtreamPlay_enableFrameTick_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jboolean)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_XtreamPlay_enableFrameTick(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_XtreamPlay_frameTickReceived_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_daVinci_XtreamPlay_frameTickReceived(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_XtreamPlay_natVideoFrameTickListener_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_XtreamPlay_natVideoFrameTickListener(env, cls, arg0);
}
static void Java_com_nds_core_daVinci_XtreamPlay_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_XtreamPlay_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority_wrapper(Globals *env){
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BII_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BII(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate_wrapper(Globals *env){
	jint arg9;
	jboolean arg8;
	jint arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg9 = (jint)*(env->Op_stack)++;
	arg8 = (jboolean)*(env->Op_stack)++;
	arg7 = (jint)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate(env, obj, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable_wrapper(Globals *env){
	jboolean arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_planemanager_internal_GlScenePlaneImpl_natCreate_wrapper(Globals *env){
	jboolean arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg7 = (jboolean)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_planemanager_internal_GlScenePlaneImpl_natCreate(env, obj, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition(env, obj, arg0, arg1, arg2);
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility_wrapper(Globals *env){
	jboolean arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate_wrapper(Globals *env){
	jboolean arg7;
	jint arg6;
	jint arg5;
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg7 = (jboolean)*(env->Op_stack)++;
	arg6 = (jint)*(env->Op_stack)++;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate(env, obj, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze(env, obj, arg0);
}
static void Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable_wrapper(Globals *env){
	jboolean arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable(env, obj, arg0, arg1);
}
static void Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze(env, obj, arg0);
}
static void Java_com_nds_core_deliverydescriptor_IPDeliveryDescriptor_natGetIPDescriptorType_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jbyte retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_deliverydescriptor_IPDeliveryDescriptor_natGetIPDescriptorType(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_deliverydescriptor_IPHostNameDescriptor_natGetMaxHostNameSize_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_deliverydescriptor_IPHostNameDescriptor_natGetMaxHostNameSize(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_constructor_wrapper(Globals *env){
	jobject obj;
	jshort retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_constructor(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_dispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_Document_dispose(env, obj);
}
static void Java_com_nds_core_dom_Document_doFlush_wrapper(Globals *env){
	jobject obj;
	jshort retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_doFlush(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_doLoad_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jshort retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_doLoad(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_doLock_wrapper(Globals *env){
	jobject obj;
	jshort retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_doLock(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_doUnlock_wrapper(Globals *env){
	jobject obj;
	jshort retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_doUnlock(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_getDocumentElement_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_getDocumentElement(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_getElementById_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_getElementById(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_getElementsByTagName_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_getElementsByTagName(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_getInternalMemoryUsage_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_getInternalMemoryUsage(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_getModuleMemoryUsage_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_getModuleMemoryUsage(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Document_isLoading_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Document_isLoading(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NamedNodeMap_dispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_NamedNodeMap_dispose(env, obj);
}
static void Java_com_nds_core_dom_NamedNodeMap_getItem_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_NamedNodeMap_getItem(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NamedNodeMap_getLength_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_NamedNodeMap_getLength(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NamedNodeMap_getNamedItem_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_NamedNodeMap_getNamedItem(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NamedNodeMap_setFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_NamedNodeMap_setFinalizer(env, obj);
}
static void Java_com_nds_core_dom_NodeList_dispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_NodeList_dispose(env, obj);
}
static void Java_com_nds_core_dom_NodeList_getItem_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_NodeList_getItem(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NodeList_getLength_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_NodeList_getLength(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_NodeList_setFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_NodeList_setFinalizer(env, obj);
}
static void Java_com_nds_core_dom_Node_dispose_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_Node_dispose(env, obj);
}
static void Java_com_nds_core_dom_Node_getAttributeNode_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getAttributeNode(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getAttributes_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getAttributes(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getChildren_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getChildren(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getFirstChild_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getFirstChild(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getLastChild_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getLastChild(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getNext_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getNext(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getNodeName_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jshort retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getNodeName(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getNodeNameString_wrapper(Globals *env){
	jobject obj;
	jstring retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getNodeNameString(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getNodeValue_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jshort retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getNodeValue(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getNodeValueAndLength_wrapper(Globals *env){
	jobject arg1;
	jbyteArray arg0;
	jobject obj;
	jshort retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getNodeValueAndLength(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getParent_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getParent(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getPrevious_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getPrevious(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getTextLength_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getTextLength(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_getType_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_getType(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_hasChildren_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jshort retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_dom_Node_hasChildren(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_dom_Node_setFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_dom_Node_setFinalizer(env, obj);
}
static void Java_com_nds_core_event_CoreEventManager_getKeyboardLanguage_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_getKeyboardLanguage(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_getKeyboardName_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_getKeyboardName(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_getNumKeyMappings_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_event_CoreEventManager_getNumKeyMappings(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_getNumKeyboards_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_event_CoreEventManager_getNumKeyboards(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natAddGestureEventHandler_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_event_CoreEventManager_natAddGestureEventHandler(env, cls, arg0);
}
static void Java_com_nds_core_event_CoreEventManager_natAddListener_wrapper(Globals *env){
	jintArray arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg1 = (jintArray)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_event_CoreEventManager_natAddListener(env, cls, arg0, arg1);
}
static void Java_com_nds_core_event_CoreEventManager_natEnableEnhancedKeyHandling_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jboolean)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natEnableEnhancedKeyHandling(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natGetEnhancedKeyConfig_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natGetEnhancedKeyConfig(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natReloadAllDefaultKeyConfig_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_event_CoreEventManager_natReloadAllDefaultKeyConfig(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natRemoveGestureEventHandler_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_event_CoreEventManager_natRemoveGestureEventHandler(env, cls, arg0);
}
static void Java_com_nds_core_event_CoreEventManager_natRemoveListener_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_event_CoreEventManager_natRemoveListener(env, cls, arg0);
}
static void Java_com_nds_core_event_CoreEventManager_natResetKeyConfig_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_event_CoreEventManager_natResetKeyConfig(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSelectKeyboard_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natSelectKeyboard(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSelectKeyboardMapping_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natSelectKeyboardMapping(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSetEnhancedKeyConfig_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natSetEnhancedKeyConfig(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSetKeyConfig_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_natSetKeyConfig(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_event_CoreEventManager_natSetListenerReturnValue_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_event_CoreEventManager_natSetListenerReturnValue(env, cls, arg0);
}
static void Java_com_nds_core_event_CoreEventManager_translateKeyPress_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_event_CoreEventManager_translateKeyPress(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_AMS_doNativeAction_wrapper(Globals *env){
	jbyteArray arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_AMS_doNativeAction(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1delete_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1delete(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettext_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettext(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettotals_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettotals(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1markasread_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1markasread(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1setindex_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1setindex(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_natIvgBmailListenerFinalizer_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGBMail_natIvgBmailListenerFinalizer(env, cls, arg0);
}
static void Java_com_nds_core_iVideoGuard_IVGBMail_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGBMail_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_getAllActiveEvents_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_getAllActiveEvents(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_getCAInfo_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_getCAInfo(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_natIvgCaStatusListenerFinalizer_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGCaStatus_natIvgCaStatusListenerFinalizer(env, cls, arg0);
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_overrideRestrictions_wrapper(Globals *env){
	jboolean arg1;
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_overrideRestrictions(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCACondition_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCACondition(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCAConditionWithFECM_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCAConditionWithFECM(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_setCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGCaStatus_setCallback(env, cls, arg0);
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_setEventHandlerReturn_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGCaStatus_setEventHandlerReturn(env, cls, arg0);
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_uriData_wrapper(Globals *env){
	jint arg2;
	jbyteArray arg1;
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_uriData(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_uriLength_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_uriLength(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGCaStatus_uriVersion_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGCaStatus_uriVersion(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1close_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1close(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1cut_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1cut(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1delete_wrapper(Globals *env){
	jbyteArray arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jbyteArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1delete(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1flush_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1flush(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfilesize_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfilesize(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getforwardstatus_wrapper(Globals *env){
	jobject arg3;
	jbyteArray arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jbyteArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getforwardstatus(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfreespace_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfreespace(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1natCDFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1natCDFinalizer(env, obj);
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1open_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1open(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overrideforwardparams_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overrideforwardparams(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overridestoreparams_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overridestoreparams(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1read_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1read(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1requestimmediateforward_wrapper(Globals *env){
	jint arg3;
	jbyteArray arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jbyteArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1requestimmediateforward(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1seek_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1seek(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setcertificate_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setcertificate(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setencryptionkey_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setencryptionkey(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setforwardmode_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setforwardmode(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1tell_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1tell(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1write_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1write(env, obj, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGPurchaseOption_doPurchase_wrapper(Globals *env){
	jstring arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jstring)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGPurchaseOption_doPurchase(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_IVGPurchaseOption_getOptionInfo_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_IVGPurchaseOption_getOptionInfo(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_DVBbyteArrayToString_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_DVBbyteArrayToString(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getAttribute_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getAttribute(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getBouquetID_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getBouquetID(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getCardId_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getCardId(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getCardIdCheckDigit_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getCardIdCheckDigit(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getCardStatus_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getCardStatus(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getCasID_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getCasID(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getCountryCode_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getCountryCode(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getRatingLevel_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getRatingLevel(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getRegionBits_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getRegionBits(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getSubscriberId_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getSubscriberId(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getVerifierVersion_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getVerifierVersion(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_getZipCode_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_getZipCode(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_isPinValid_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_isPinValid(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_natReadServiceBitmapBlock_wrapper(Globals *env){
	jshort arg0;
	jclass cls = 0;
	jshortArray retval;
	arg0 = (jshort)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_natReadServiceBitmapBlock(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_iVideoGuard_UserProfile_supported_wrapper(Globals *env){
	jobject obj;
	jboolean retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_iVideoGuard_UserProfile_supported(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ErrorInfoImpl_natSetDiagnosticsErrorInfo_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ErrorInfoImpl_natSetDiagnosticsErrorInfo(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ErrorInfoListImpl_natCreateDiagErrorInfoListCache_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ErrorInfoListImpl_natCreateDiagErrorInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ErrorInfoListImpl_natDestoryDiagErrorInfoListCache_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ErrorInfoListImpl_natDestoryDiagErrorInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ErrorInfoListImpl_natGetDiagErrorInfoList_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jobjectArray arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobjectArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ErrorInfoListImpl_natGetDiagErrorInfoList(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ExtendedServerInfoListImpl_natCreateExtendedServerInfoListCache_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ExtendedServerInfoListImpl_natCreateExtendedServerInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ExtendedServerInfoListImpl_natDestoryExtendedServerInfoListCache_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ExtendedServerInfoListImpl_natDestoryExtendedServerInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ExtendedServerInfoListImpl_natGetExtendedServerInfoList_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jobjectArray arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ExtendedServerInfoListImpl_natGetExtendedServerInfoList(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetConfigurationFileName_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetConfigurationFileName(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPAddress_wrapper(Globals *env){
	jobject arg2;
	jobject arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPAddress(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPConnectionStatus_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPConnectionStatus(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetMulticastGroupAddress_wrapper(Globals *env){
	jobject arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetMulticastGroupAddress(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPacketsCount_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPacketsCount(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPhysicalAddress_wrapper(Globals *env){
	jobject arg2;
	jbyteArray arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jbyteArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPhysicalAddress(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPManagerImpl_natRecoverNetwork_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPManagerImpl_natRecoverNetwork(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPManagerImpl_natSetOCTEventCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_IPManagerImpl_natSetOCTEventCallback(env, cls, arg0);
}
static void Java_com_nds_core_ip_IPManagerImpl_natSetOIGRequestStatusEventCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_IPManagerImpl_natSetOIGRequestStatusEventCallback(env, cls, arg0);
}
static void Java_com_nds_core_ip_IPProvisionInfoImpl_natGetIPProvisionInfo_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPProvisionInfoImpl_natGetIPProvisionInfo(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPRequestImpl_natOIGCancelRequest_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPRequestImpl_natOIGCancelRequest(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPRequestImpl_natOIGSendRequest_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPRequestImpl_natOIGSendRequest(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_IPResponseImpl_natGetOIGResponseData_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_IPResponseImpl_natGetOIGResponseData(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_InetAddressListImpl_natCreateIPAddressListCache_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_InetAddressListImpl_natCreateIPAddressListCache(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_InetAddressListImpl_natGetIPAddressList_wrapper(Globals *env){
	jint arg5;
	jint arg4;
	jint arg3;
	jobjectArray arg2;
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg5 = (jint)*(env->Op_stack)++;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jobjectArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_InetAddressListImpl_natGetIPAddressList(env, cls, arg0, arg1, arg2, arg3, arg4, arg5);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_NameResolutionRequestImpl_natCancelNameResolutionRequest_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_NameResolutionRequestImpl_natCancelNameResolutionRequest(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_NameResolutionRequestImpl_natGetNameResolutionRequestStatus_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_NameResolutionRequestImpl_natGetNameResolutionRequestStatus(env, obj);
}
static void Java_com_nds_core_ip_NameResolutionRequestImpl_natSendNameResolutionRequest_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_NameResolutionRequestImpl_natSendNameResolutionRequest(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_NetworkInterfaceInfoImpl_natGetNetworkInterfaceName_wrapper(Globals *env){
	jclass cls = 0;
	jstring retval;

	retval = Java_com_nds_core_ip_NetworkInterfaceInfoImpl_natGetNetworkInterfaceName(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_PingRequestImpl_natCancelPingRequest_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_PingRequestImpl_natCancelPingRequest(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_PingRequestImpl_natSendPingRequest_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_PingRequestImpl_natSendPingRequest(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ServerInfoImpl_natAddServerStatusListener_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_ServerInfoImpl_natAddServerStatusListener(env, obj, arg0);
}
static void Java_com_nds_core_ip_ServerInfoImpl_natEnquireServerStatus_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_ServerInfoImpl_natEnquireServerStatus(env, obj);
}
static void Java_com_nds_core_ip_ServerInfoImpl_natRemoveServerStatusListener_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_ip_ServerInfoImpl_natRemoveServerStatusListener(env, obj, arg0);
}
static void Java_com_nds_core_ip_ServerInfoListImpl_natCreateServerInfoListCache_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ServerInfoListImpl_natCreateServerInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ServerInfoListImpl_natDestoryServerInfoListCache_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ServerInfoListImpl_natDestoryServerInfoListCache(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_ip_ServerInfoListImpl_natGetServerInfoList_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jobjectArray arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_ip_ServerInfoListImpl_natGetServerInfoList(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Session_createSession_wrapper(Globals *env){
	jint arg3;
	jobject arg2;
	jobject arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Session_createSession(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Session_destroySession_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Session_destroySession(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Session_natUpdateSessionWithAsset_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Session_natUpdateSessionWithAsset(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Session_natmediaSessionFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_media_Session_natmediaSessionFinalizer(env, obj);
}
static void Java_com_nds_core_media_Stream_getStreamDuration_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_getStreamDuration(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_getStreamMode_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_getStreamMode(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_getStreamPosition_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_getStreamPosition(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_getStreamSpeed_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_getStreamSpeed(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_setStreamCallback_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_setStreamCallback(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_setStreamPosition_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_setStreamPosition(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_setStreamSpeed_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_setStreamSpeed(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_startPlay_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_startPlay(env, cls, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_media_Stream_stopPlay_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_media_Stream_stopPlay(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_net_ReturnPathConnection_isActive_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_net_ReturnPathConnection_isActive(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_oig_OIGConfiguration_natGetCatalogIDPosition_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_oig_OIGConfiguration_natGetCatalogIDPosition(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_oig_OIGConfiguration_natGetClassificationKey_wrapper(Globals *env){
	jclass cls = 0;
	jstring retval;

	retval = Java_com_nds_core_oig_OIGConfiguration_natGetClassificationKey(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_oig_OIGConfiguration_natGetPosterClassificationKey_wrapper(Globals *env){
	jclass cls = 0;
	jstring retval;

	retval = Java_com_nds_core_oig_OIGConfiguration_natGetPosterClassificationKey(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_pnp_PnPDeviceListimpl_natCreatePnpUsbDeviceInfoListCache_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_pnp_PnPDeviceListimpl_natCreatePnpUsbDeviceInfoListCache(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_pnp_PnPDeviceListimpl_natGetPnpUsbDeviceInfoList_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobjectArray arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobjectArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_pnp_PnPDeviceListimpl_natGetPnpUsbDeviceInfoList(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_pnp_PnPManagerImpl_natGetPnpDeviceInfo_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_pnp_PnPManagerImpl_natGetPnpDeviceInfo(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_pnp_PnPManagerImpl_natSetPnpCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_pnp_PnPManagerImpl_natSetPnpCallback(env, cls, arg0);
}
static void Java_com_nds_core_service_ProgramGroupSearch_nativeMethod_wrapper(Globals *env){
	jobjectArray arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_service_ProgramGroupSearch_nativeMethod(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_service_ProgramGroup_nativeMethod_wrapper(Globals *env){
	jobjectArray arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_service_ProgramGroup_nativeMethod(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natGetSoftwareDownloadEventType_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natGetSoftwareDownloadEventType(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natInitiateSoftwareDownload_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natInitiateSoftwareDownload(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natIsSoftwareDownloadAvailable_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natIsSoftwareDownloadAvailable(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natSetSoftwareDownloadCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natSetSoftwareDownloadCallback(env, cls, arg0);
}
static void Java_com_nds_core_text_BiDi_natGetAutoReverse_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_text_BiDi_natGetAutoReverse(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_text_BiDi_natSetAutoReverse_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_core_text_BiDi_natSetAutoReverse(env, cls, arg0);
}
static void Java_com_nds_core_text_BiDi_nat_1determineDVBCharacterSet_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_text_BiDi_nat_1determineDVBCharacterSet(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_text_BiDi_nat_1reverse_wrapper(Globals *env){
	jstring arg1;
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_text_BiDi_nat_1reverse(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_text_BiDi_nat_1shape_wrapper(Globals *env){
	jstring arg1;
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg1 = (jstring)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_text_BiDi_nat_1shape(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_AVStream_natGetLastPTSPCR_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_util_AVStream_natGetLastPTSPCR(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_BitfieldDataRecord_nativeGet_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_util_BitfieldDataRecord_nativeGet(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_Debug_natGetEngineXDebugComponentId_wrapper(Globals *env){
	jclass cls = 0;
	jbyte retval;

	retval = Java_com_nds_core_util_Debug_natGetEngineXDebugComponentId(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_Debug_natPrintLog_wrapper(Globals *env){
	jstring arg4;
	jstring arg3;
	jstring arg2;
	jbyte arg1;
	jbyte arg0;
	jclass cls = 0;
	
	arg4 = (jstring)*(env->Op_stack)++;
	arg3 = (jstring)*(env->Op_stack)++;
	arg2 = (jstring)*(env->Op_stack)++;
	arg1 = (jbyte)*(env->Op_stack)++;
	arg0 = (jbyte)*(env->Op_stack)++;

	Java_com_nds_core_util_Debug_natPrintLog(env, cls, arg0, arg1, arg2, arg3, arg4);
}
static void Java_com_nds_core_util_Debug_natRegisterXdebugComponent_wrapper(Globals *env){
	jboolean arg1;
	jstring arg0;
	jclass cls = 0;
	jbyte retval;
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_util_Debug_natRegisterXdebugComponent(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_Locale_natGetCountryName_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_com_nds_core_util_Locale_natGetCountryName(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_util_UTF8String_utf8ToUcs2_wrapper(Globals *env){
	jobject arg3;
	jobject arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	jboolean retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_core_util_UTF8String_utf8ToUcs2(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Asset_nativeMethod_wrapper(Globals *env){
	jobjectArray arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Asset_nativeMethod(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupID_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupID(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupIDInfo_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupIDInfo(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupID_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupID(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupIDInfo_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupIDInfo(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natSetGroupIDwithSNMP_wrapper(Globals *env){
	jlong arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));

	retval = Java_com_nds_core_vod_CableSessionParam_natSetGroupIDwithSNMP(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDEventCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDEventCallback(env, cls, arg0);
}
static void Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDInfoEventCallback_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDInfoEventCallback(env, cls, arg0);
}
static void Java_com_nds_core_vod_Catalogue_natGetCatalogue_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Catalogue_natGetCatalogue(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Catalogue_natSetCatalogueID_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Catalogue_natSetCatalogueID(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_SessionParameters_natGetSessionParameters_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jstring retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_SessionParameters_natGetSessionParameters(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_SessionParameters_natIsFeatureEnabled_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_com_nds_core_vod_SessionParameters_natIsFeatureEnabled(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Session_createSession_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Session_createSession(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Session_createSessionForAssetWithURL_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Session_createSessionForAssetWithURL(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Session_destroySession_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Session_destroySession(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Session_natGetServerPingStatus_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_vod_Session_natGetServerPingStatus(env, obj, arg0);
}
static void Java_com_nds_core_vod_Session_natvod2SessionFinalizer_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_core_vod_Session_natvod2SessionFinalizer(env, obj);
}
static void Java_com_nds_core_vod_Session_vod2createSession_wrapper(Globals *env){
	jint arg3;
	jobject arg2;
	jobject arg1;
	jobject arg0;
	jobject obj;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Session_vod2createSession(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_getStreamMode_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_getStreamMode(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_getStreamPosition_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_getStreamPosition(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_getStreamSpeed_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_getStreamSpeed(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_natGetTSTVInfo_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_natGetTSTVInfo(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_setStreamCallback_wrapper(Globals *env){
	jobject arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_setStreamCallback(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_setStreamPosition_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_setStreamPosition(env, cls, arg0, arg1, arg2);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_setStreamSpeed_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_setStreamSpeed(env, cls, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_startPlay_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_startPlay(env, cls, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_core_vod_Stream_stopPlay_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_com_nds_core_vod_Stream_stopPlay(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Debug_print_1int_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_lang_Debug_print_1int(env, cls, arg0);
}
static void Java_com_nds_lang_Debug_print_1long_wrapper(Globals *env){
	jlong arg0;
	jclass cls = 0;
	
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));

	Java_com_nds_lang_Debug_print_1long(env, cls, arg0);
}
static void Java_com_nds_lang_Debug_print_1str_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	
	arg0 = (jstring)*(env->Op_stack)++;

	Java_com_nds_lang_Debug_print_1str(env, cls, arg0);
}
static void Java_com_nds_lang_Persistent_clearPersistent_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_lang_Persistent_clearPersistent(env, cls, arg0);
}
static void Java_com_nds_lang_Persistent_setPersistent_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_lang_Persistent_setPersistent(env, cls, arg0);
}
static void Java_com_nds_lang_Runtime_clearFinalizable_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_lang_Runtime_clearFinalizable(env, cls, arg0);
}
static void Java_com_nds_lang_Runtime_enableProfiling_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_com_nds_lang_Runtime_enableProfiling(env, cls, arg0);
}
static void Java_com_nds_lang_Runtime_freeMemory_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_freeMemory(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_getTotalCMM_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_getTotalCMM(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_getTotalFreeCMM_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_getTotalFreeCMM(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_getTotalFreeCoreHeap_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_getTotalFreeCoreHeap(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_getUnfragCMM_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_getUnfragCMM(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_getUnfragCoreHeap_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_getUnfragCoreHeap(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Runtime_markFinalizable_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_lang_Runtime_markFinalizable(env, cls, arg0);
}
static void Java_com_nds_lang_Runtime_totalMemory_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_com_nds_lang_Runtime_totalMemory(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_lang_Thread_sleep_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	Java_com_nds_lang_Thread_sleep(env, cls, arg0, arg1);
}
static void Java_com_nds_lang_Thread_wait_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_com_nds_lang_Thread_wait(env, cls, arg0, arg1, arg2);
}
static void Java_com_nds_lang_VM_getVmVersionStr_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_com_nds_lang_VM_getVmVersionStr(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_com_nds_util_Time_update_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_com_nds_util_Time_update(env, obj);
}
static void Java_java_io_FileInputStream_natGetCoreFileObject_wrapper(Globals *env){
	jclass cls = 0;
	jobject retval;

	retval = Java_java_io_FileInputStream_natGetCoreFileObject(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_io_FileInputStream_natGetCoreFileSemaphore_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_java_io_FileInputStream_natGetCoreFileSemaphore(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_io_FileInputStream_natSetCoreFileSemaphore_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_io_FileInputStream_natSetCoreFileSemaphore(env, cls, arg0);
}
static void Java_java_io_File_natGetCoreFileObject_wrapper(Globals *env){
	jclass cls = 0;
	jobject retval;

	retval = Java_java_io_File_natGetCoreFileObject(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_io_File_natGetCoreFileSemaphore_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_java_io_File_natGetCoreFileSemaphore(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_io_File_natSetCoreFileSemaphore_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_io_File_natSetCoreFileSemaphore(env, cls, arg0);
}
static void Java_java_io_File_nativeDelete_wrapper(Globals *env){
	jstring arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;

	retval = Java_java_io_File_nativeDelete(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_canAssign_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_java_lang_Class_canAssign(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_checkInit_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_lang_Class_checkInit(env, cls, arg0);
}
static void Java_java_lang_Class_findClass_wrapper(Globals *env){
	jbyteArray arg0;
	jclass cls = 0;
	jclass retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	retval = Java_java_lang_Class_findClass(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_getClsId_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Class_getClsId(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_getClsName_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	jstring retval;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_java_lang_Class_getClsName(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_get_1resource_wrapper(Globals *env){
	jbyteArray arg0;
	jobject obj;
	jbyteArray retval;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Class_get_1resource(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Class_newInstance_wrapper(Globals *env){
	jobjectArray arg1;
	jint arg0;
	jclass cls = 0;
	
	arg1 = (jobjectArray)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_lang_Class_newInstance(env, cls, arg0, arg1);
}
static void Java_java_lang_Class_probeClass_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jclass cls = 0;
	jboolean retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	retval = Java_java_lang_Class_probeClass(env, cls, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Object__0003cinit_0003e_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object__0003cinit_0003e(env, obj);
}
static void Java_java_lang_Object_getClass_wrapper(Globals *env){
	jobject obj;
	jclass retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Object_getClass(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Object_hashCode_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Object_hashCode(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Object_notify_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object_notify(env, obj);
}
static void Java_java_lang_Object_notifyAll_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object_notifyAll(env, obj);
}
static void Java_java_lang_Object_wait___wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object_wait__(env, obj);
}
static void Java_java_lang_Object_wait__J_wrapper(Globals *env){
	jlong arg0;
	jobject obj;
	
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object_wait__J(env, obj, arg0);
}
static void Java_java_lang_Object_wait__JI_wrapper(Globals *env){
	jint arg1;
	jlong arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Object_wait__JI(env, obj, arg0, arg1);
}
static void Java_java_lang_Runtime_exit_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Runtime_exit(env, obj, arg0);
}
static void Java_java_lang_Runtime_freeMemory_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_freeMemory(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_gc_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Runtime_gc(env, obj);
}
static void Java_java_lang_Runtime_getTotalCMM_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_getTotalCMM(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_getTotalFreeCMM_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_getTotalFreeCMM(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_getTotalFreeCoreHeap_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_getTotalFreeCoreHeap(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_getUnfragCMM_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_getUnfragCMM(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_getUnfragCoreHeap_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_getUnfragCoreHeap(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_natGetTotalFreeGraphicsMemory_wrapper(Globals *env){
	jclass cls = 0;
	jlong retval;

	retval = Java_java_lang_Runtime_natGetTotalFreeGraphicsMemory(env, cls);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_natGetTotalGraphicsMemory_wrapper(Globals *env){
	jclass cls = 0;
	jlong retval;

	retval = Java_java_lang_Runtime_natGetTotalGraphicsMemory(env, cls);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_natGetUnfragGraphicsMemory_wrapper(Globals *env){
	jclass cls = 0;
	jlong retval;

	retval = Java_java_lang_Runtime_natGetUnfragGraphicsMemory(env, cls);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_totalMemory_wrapper(Globals *env){
	jobject obj;
	jlong retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Runtime_totalMemory(env, obj);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_Runtime_traceMethodCalls_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_java_lang_Runtime_traceMethodCalls(env, cls, arg0);
}
static void Java_java_lang_String_compareTo_wrapper(Globals *env){
	jstring arg0;
	jobject obj;
	jint retval;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_compareTo(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_getBytes_wrapper(Globals *env){
	jobject obj;
	jbyteArray retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_getBytes(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_getChar_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_getChar(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_getCharsSafe_wrapper(Globals *env){
	jint arg3;
	jcharArray arg2;
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jcharArray)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_String_getCharsSafe(env, obj, arg0, arg1, arg2, arg3);
}
static void Java_java_lang_String_getString_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	jstring retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_getString(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_hashCode_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_hashCode(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_length_wrapper(Globals *env){
	jobject obj;
	jint retval;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_length(env, obj);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_regionMatches_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jstring arg2;
	jint arg1;
	jboolean arg0;
	jobject obj;
	jboolean retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jstring)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jboolean)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_String_regionMatches(env, obj, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_String_setBytes_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_String_setBytes(env, obj, arg0, arg1, arg2);
}
static void Java_java_lang_String_setBytesDVB_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_String_setBytesDVB(env, obj, arg0, arg1, arg2);
}
static void Java_java_lang_String_setBytesUnicode_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_String_setBytesUnicode(env, obj, arg0, arg1, arg2);
}
static void Java_java_lang_String_setChars_wrapper(Globals *env){
	jint arg2;
	jint arg1;
	jobject arg0;
	jobject obj;
	
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_String_setChars(env, obj, arg0, arg1, arg2);
}
static void Java_java_lang_System_00024PDOutStream_pdflush_wrapper(Globals *env){
	jboolean arg0;
	jclass cls = 0;
	
	arg0 = (jboolean)*(env->Op_stack)++;

	Java_java_lang_System_00024PDOutStream_pdflush(env, cls, arg0);
}
static void Java_java_lang_System_00024PDOutStream_pdwrite__IZ_wrapper(Globals *env){
	jboolean arg1;
	jint arg0;
	jclass cls = 0;
	
	arg1 = (jboolean)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_lang_System_00024PDOutStream_pdwrite__IZ(env, cls, arg0, arg1);
}
static void Java_java_lang_System_00024PDOutStream_pdwrite___3BIIZ_wrapper(Globals *env){
	jboolean arg3;
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jclass cls = 0;
	
	arg3 = (jboolean)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;

	Java_java_lang_System_00024PDOutStream_pdwrite___3BIIZ(env, cls, arg0, arg1, arg2, arg3);
}
static void Java_java_lang_System_arraycopy_wrapper(Globals *env){
	jint arg4;
	jint arg3;
	jobject arg2;
	jint arg1;
	jobject arg0;
	jclass cls = 0;
	
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;

	Java_java_lang_System_arraycopy(env, cls, arg0, arg1, arg2, arg3, arg4);
}
static void Java_java_lang_System_currentTimeMillis_wrapper(Globals *env){
	jclass cls = 0;
	jlong retval;

	retval = Java_java_lang_System_currentTimeMillis(env, cls);
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
}
static void Java_java_lang_System_identityHashCode_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_System_identityHashCode(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_activeCount_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_java_lang_Thread_activeCount(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_currentThread_wrapper(Globals *env){
	jclass cls = 0;
	jobject retval;

	retval = Java_java_lang_Thread_currentThread(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_isThreadMain_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	jboolean retval;
	arg0 = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Thread_isThreadMain(env, cls, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_mainActive_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_java_lang_Thread_mainActive(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_sleep_wrapper(Globals *env){
	jlong arg0;
	jclass cls = 0;
	
	arg0 = (env->Op_stack += 2, I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));

	Java_java_lang_Thread_sleep(env, cls, arg0);
}
static void Java_java_lang_Thread_thread_1set_1priority_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Thread_thread_1set_1priority(env, obj, arg0);
}
static void Java_java_lang_Thread_thread_1start_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jboolean retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_lang_Thread_thread_1start(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_lang_Thread_yield_wrapper(Globals *env){
	jclass cls = 0;
	

	Java_java_lang_Thread_yield(env, cls);
}
static void Java_java_lang_Throwable_printStackTrace_wrapper(Globals *env){
	jobject obj;
	
	obj = (jobject)*(env->Op_stack)++;

	Java_java_lang_Throwable_printStackTrace(env, obj);
}
static void Java_java_net_InetSocketAddress_natGetAddrsByName_wrapper(Globals *env){
	jobject arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_InetSocketAddress_natGetAddrsByName(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_NBSocket_natAddNBSocketListener_wrapper(Globals *env){
	jobject arg2;
	jint arg1;
	jobject arg0;
	jobject obj;
	
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_net_NBSocket_natAddNBSocketListener(env, obj, arg0, arg1, arg2);
}
static void Java_java_net_NBSocket_natConvertNBSocketErrorCode_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_NBSocket_natConvertNBSocketErrorCode(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_NBSocket_natGetNBSocketErrorCode_wrapper(Globals *env){
	jobject arg0;
	jobject obj;
	jint retval;
	arg0 = (jobject)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_NBSocket_natGetNBSocketErrorCode(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_NBSocket_natNBSocketClose_wrapper(Globals *env){
	jint arg1;
	jboolean arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jboolean)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_NBSocket_natNBSocketClose(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_NBSocket_natNBSocketRelease_wrapper(Globals *env){
	jobject arg1;
	jint arg0;
	jobject obj;
	jint retval;
	arg1 = (jobject)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_NBSocket_natNBSocketRelease(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_NBSocket_natNBsocketConnect_wrapper(Globals *env){
	jint arg4;
	jobject arg3;
	jobject arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg4 = (jint)*(env->Op_stack)++;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jobject)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_NBSocket_natNBsocketConnect(env, obj, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_00024MyInputStream_natSocketRead_wrapper(Globals *env){
	jobject arg4;
	jint arg3;
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg4 = (jobject)*(env->Op_stack)++;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_00024MyInputStream_natSocketRead(env, obj, arg0, arg1, arg2, arg3, arg4);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_00024MyOutputStream_natSocketflush_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_00024MyOutputStream_natSocketflush(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_00024MyOutputStream_natSocketwrite_wrapper(Globals *env){
	jint arg3;
	jint arg2;
	jint arg1;
	jbyteArray arg0;
	jobject obj;
	jint retval;
	arg3 = (jint)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jbyteArray)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_00024MyOutputStream_natSocketwrite(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_natSocketClose_wrapper(Globals *env){
	jint arg1;
	jboolean arg0;
	jobject obj;
	jint retval;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jboolean)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_natSocketClose(env, obj, arg0, arg1);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_natSocketGetLocalPort_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_natSocketGetLocalPort(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_natSocketGetPeerPort_wrapper(Globals *env){
	jint arg0;
	jobject obj;
	jint retval;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_natSocketGetPeerPort(env, obj, arg0);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_natsocketConnect_wrapper(Globals *env){
	jobject arg3;
	jint arg2;
	jint arg1;
	jstring arg0;
	jobject obj;
	jint retval;
	arg3 = (jobject)*(env->Op_stack)++;
	arg2 = (jint)*(env->Op_stack)++;
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jstring)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	retval = Java_java_net_Socket_natsocketConnect(env, obj, arg0, arg1, arg2, arg3);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_net_Socket_netSetSoTimeout_wrapper(Globals *env){
	jint arg1;
	jint arg0;
	jobject obj;
	
	arg1 = (jint)*(env->Op_stack)++;
	arg0 = (jint)*(env->Op_stack)++;
	obj = (jobject)*(env->Op_stack)++;

	Java_java_net_Socket_netSetSoTimeout(env, obj, arg0, arg1);
}
static void Java_java_util_TimeZone_getDaylightN_wrapper(Globals *env){
	jclass cls = 0;
	jboolean retval;

	retval = Java_java_util_TimeZone_getDaylightN(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_util_TimeZone_getTimezoneN_wrapper(Globals *env){
	jclass cls = 0;
	jint retval;

	retval = Java_java_util_TimeZone_getTimezoneN(env, cls);
	*--(env->Op_stack) = (i32)retval;
}
static void Java_java_util_Timer_natAddListener_wrapper(Globals *env){
	jobject arg0;
	jclass cls = 0;
	
	arg0 = (jobject)*(env->Op_stack)++;

	Java_java_util_Timer_natAddListener(env, cls, arg0);
}
static void Java_java_util_Timer_natSetTimeout_wrapper(Globals *env){
	jint arg0;
	jclass cls = 0;
	
	arg0 = (jint)*(env->Op_stack)++;

	Java_java_util_Timer_natSetTimeout(env, cls, arg0);
}


typedef void (*NATIVE_FUNCTION)(Globals *env);

static const NATIVE_FUNCTION vm_native_functions[] = {
		/*0*/	Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack_wrapper,	
		/*1*/	Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileMembers_wrapper,	
		/*2*/	Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileRoot_wrapper,	
		/*3*/	Java_com_nds_core_ArchiveFileInfo_natGetNumOfFilesInArchive_wrapper,	
		/*4*/	Java_com_nds_core_AudioControl_getAudioControlValue_wrapper,	
		/*5*/	Java_com_nds_core_AudioControl_natGetRouting_wrapper,	
		/*6*/	Java_com_nds_core_AudioControl_natOverrideDefaultAudio_wrapper,	
		/*7*/	Java_com_nds_core_AudioControl_natSetAudioRouting_wrapper,	
		/*8*/	Java_com_nds_core_AudioControl_setAudioControlValue__II_wrapper,	
		/*9*/	Java_com_nds_core_AudioControl_setAudioControlValue__ZZ_wrapper,	
		/*10*/	Java_com_nds_core_BookingReminderHelper_getStringFromRef_wrapper,	
		/*11*/	Java_com_nds_core_BookingReminderHelper_setBookingCallback_wrapper,	
		/*12*/	Java_com_nds_core_CoreApp_natIsAppLaunchAllowed_wrapper,	
		/*13*/	Java_com_nds_core_CoreApp_natShowDocument_wrapper,	
		/*14*/	Java_com_nds_core_CoreApp_natShowDocumentNew_wrapper,	
		/*15*/	Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj_wrapper,	
		/*16*/	Java_com_nds_core_CoreAudio_natFreeHandle_wrapper,	
		/*17*/	Java_com_nds_core_CoreAudio_natGetData_wrapper,	
		/*18*/	Java_com_nds_core_CoreAudio_natInstallAudioFileStatusListener_wrapper,	
		/*19*/	Java_com_nds_core_CoreAudio_natPlayAudio_wrapper,	
		/*20*/	Java_com_nds_core_CoreAudio_natPlayAudio_1Ex_wrapper,	
		/*21*/	Java_com_nds_core_CoreAudio_natStopAudio_wrapper,	
		/*22*/	Java_com_nds_core_CoreAudio_natStopAudio_1Ex_wrapper,	
		/*23*/	Java_com_nds_core_CoreAudio_natUninstallAudioFileStatusListener_wrapper,	
		/*24*/	Java_com_nds_core_CoreAudio_nataudioFinalizer_wrapper,	
		/*25*/	Java_com_nds_core_CoreFileInfo_natgetMIMEType_wrapper,	
		/*26*/	Java_com_nds_core_CoreFile_natAddListener_wrapper,	
		/*27*/	Java_com_nds_core_CoreFile_natAvailable_wrapper,	
		/*28*/	Java_com_nds_core_CoreFile_natClearUnusedObjects_wrapper,	
		/*29*/	Java_com_nds_core_CoreFile_natClose_wrapper,	
		/*30*/	Java_com_nds_core_CoreFile_natCoreFileFinalizer_wrapper,	
		/*31*/	Java_com_nds_core_CoreFile_natCreateObjectTag_wrapper,	
		/*32*/	Java_com_nds_core_CoreFile_natGetErrorInfo_wrapper,	
		/*33*/	Java_com_nds_core_CoreFile_natGetInfo_wrapper,	
		/*34*/	Java_com_nds_core_CoreFile_natIsArchiveFile_wrapper,	
		/*35*/	Java_com_nds_core_CoreFile_natLength_wrapper,	
		/*36*/	Java_com_nds_core_CoreFile_natOpen_wrapper,	
		/*37*/	Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3BII_wrapper,	
		/*38*/	Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII_wrapper,	
		/*39*/	Java_com_nds_core_CoreFile_natPreload_wrapper,	
		/*40*/	Java_com_nds_core_CoreFile_natRead_wrapper,	
		/*41*/	Java_com_nds_core_CoreFile_natReset_wrapper,	
		/*42*/	Java_com_nds_core_CoreFile_natSetCoreFileObject_wrapper,	
		/*43*/	Java_com_nds_core_CoreFile_natSetCoreFileSemaphore_wrapper,	
		/*44*/	Java_com_nds_core_CoreFile_natSetHTTPHeaderField_wrapper,	
		/*45*/	Java_com_nds_core_CoreFile_natSetPriority_wrapper,	
		/*46*/	Java_com_nds_core_CoreFile_natSetRedirection_wrapper,	
		/*47*/	Java_com_nds_core_CoreFile_natSkip_wrapper,	
		/*48*/	Java_com_nds_core_CoreMain_isDebugMode_wrapper,	
		/*49*/	Java_com_nds_core_CoreMain_natIsJEPGinTransitToUnFreeze_wrapper,	
		/*50*/	Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack_wrapper,	
		/*51*/	Java_com_nds_core_CoreMain_registerVersion_wrapper,	
		/*52*/	Java_com_nds_core_CoreMain_setLauncherFinalizerObject_wrapper,	
		/*53*/	Java_com_nds_core_Environment_coreIdentityIntValue_wrapper,	
		/*54*/	Java_com_nds_core_Environment_getApplicationName_wrapper,	
		/*55*/	Java_com_nds_core_Environment_getApplicationPath_wrapper,	
		/*56*/	Java_com_nds_core_Environment_getOSTimeMs_wrapper,	
		/*57*/	Java_com_nds_core_Environment_getScreenHeight_wrapper,	
		/*58*/	Java_com_nds_core_Environment_getScreenWidth_wrapper,	
		/*59*/	Java_com_nds_core_Environment_natConfigureUserAgent_wrapper,	
		/*60*/	Java_com_nds_core_Environment_natGetCASystemId_wrapper,	
		/*61*/	Java_com_nds_core_Environment_natGetSTBIPAddress_wrapper,	
		/*62*/	Java_com_nds_core_Environment_natGetSTBPhysicalAddress_wrapper,	
		/*63*/	Java_com_nds_core_Environment_natPrintObjectListInJavaHeap_wrapper,	
		/*64*/	Java_com_nds_core_Environment_natPrintObjectListInJavaHeapPrefixPerspective_wrapper,	
		/*65*/	Java_com_nds_core_Environment_stbIdentityIntValue_wrapper,	
		/*66*/	Java_com_nds_core_Environment_stbIdentityStringValue_wrapper,	
		/*67*/	Java_com_nds_core_FinalizerObject_natIsJEPGinTransitToFreeze_wrapper,	
		/*68*/	Java_com_nds_core_FontManager_FontManager_gatherFontDetails_wrapper,	
		/*69*/	Java_com_nds_core_FontManager_FontManager_nativeRegisterFont_wrapper,	
		/*70*/	Java_com_nds_core_FontManager_FontManager_numberRegisteredFonts_wrapper,	
		/*71*/	Java_com_nds_core_FontManager_FontManager_registerFFS_wrapper,	
		/*72*/	Java_com_nds_core_FrontPanelDisplay_clearDisplay_wrapper,	
		/*73*/	Java_com_nds_core_FrontPanelDisplay_setDisplayAlignment_wrapper,	
		/*74*/	Java_com_nds_core_FrontPanelDisplay_showString_wrapper,	
		/*75*/	Java_com_nds_core_GraphicObject_enableGOType_wrapper,	
		/*76*/	Java_com_nds_core_GraphicObject_natGraphicObjectFinalizer_wrapper,	
		/*77*/	Java_com_nds_core_GraphicObject_natSetSubtitleFont_wrapper,	
		/*78*/	Java_com_nds_core_GraphicObject_natgetActiveGraphicObject_wrapper,	
		/*79*/	Java_com_nds_core_GraphicObject_natgetFingerprintData_wrapper,	
		/*80*/	Java_com_nds_core_GraphicObject_releaseCurrentGO_wrapper,	
		/*81*/	Java_com_nds_core_GraphicObject_setCallback_wrapper,	
		/*82*/	Java_com_nds_core_GraphicObject_setGOBitmap_wrapper,	
		/*83*/	Java_com_nds_core_OSDPlane_resumeOSDComposition_wrapper,	
		/*84*/	Java_com_nds_core_OSDPlane_stopOSDComposition_wrapper,	
		/*85*/	Java_com_nds_core_ServiceEnquiry_doNativeAction_wrapper,	
		/*86*/	Java_com_nds_core_ServiceEnquiry_enableBookingReminders_wrapper,	
		/*87*/	Java_com_nds_core_ServiceEnquiry_getCurrentServiceBlockStatus_wrapper,	
		/*88*/	Java_com_nds_core_ServiceEnquiry_natGetEventInformation_wrapper,	
		/*89*/	Java_com_nds_core_ServiceEnquiry_natGetEventInformationWithID_wrapper,	
		/*90*/	Java_com_nds_core_ServiceEnquiry_natGetFirstOfType_wrapper,	
		/*91*/	Java_com_nds_core_ServiceEnquiry_natGetServiceDetails_wrapper,	
		/*92*/	Java_com_nds_core_ServiceEnquiry_setCallback_wrapper,	
		/*93*/	Java_com_nds_core_ServiceEvent_natAcceptBookingReminder_wrapper,	
		/*94*/	Java_com_nds_core_ServiceEvent_natStartEPGBookingProcess_wrapper,	
		/*95*/	Java_com_nds_core_ServiceSelection_getCurrentService_wrapper,	
		/*96*/	Java_com_nds_core_ServiceSelection_getStartURL_wrapper,	
		/*97*/	Java_com_nds_core_ServiceSelection_setCallback_wrapper,	
		/*98*/	Java_com_nds_core_ServiceSelection_setEventHandlerReturn_wrapper,	
		/*99*/	Java_com_nds_core_ServiceSelection_tuneToDVBURL_wrapper,	
		/*100*/	Java_com_nds_core_ServiceSelection_tuneToService_wrapper,	
		/*101*/	Java_com_nds_core_StillPlane_background_wrapper,	
		/*102*/	Java_com_nds_core_StillPlane_blitNative_wrapper,	
		/*103*/	Java_com_nds_core_StillPlane_changeState_wrapper,	
		/*104*/	Java_com_nds_core_StillPlane_clear_wrapper,	
		/*105*/	Java_com_nds_core_StillPlane_draw__IBIII_wrapper,	
		/*106*/	Java_com_nds_core_StillPlane_draw__Lcom_nds_core_CoreFile_2II_wrapper,	
		/*107*/	Java_com_nds_core_StillPlane_draw___3BII_wrapper,	
		/*108*/	Java_com_nds_core_StillPlane_setCallback_wrapper,	
		/*109*/	Java_com_nds_core_StillPlane_setZOrderNative_wrapper,	
		/*110*/	Java_com_nds_core_SubscriptionExpirationInfo_natGetLowBalanceBmailReadStatus_wrapper,	
		/*111*/	Java_com_nds_core_SubscriptionExpirationInfo_natGetSubscriptionExpirationParams_wrapper,	
		/*112*/	Java_com_nds_core_SubscriptionExpirationInfo_natSetLowBalanceBmailAsRead_wrapper,	
		/*113*/	Java_com_nds_core_TransientCookie_getCookieFile_wrapper,	
		/*114*/	Java_com_nds_core_TransientCookie_getCookieFile_1Unicode_wrapper,	
		/*115*/	Java_com_nds_core_TransientCookie_setCookie_wrapper,	
		/*116*/	Java_com_nds_core_TransientCookie_setCookie_1Unicode_wrapper,	
		/*117*/	Java_com_nds_core_TransportStreamUtil_natClearDeliveryParameters_wrapper,	
		/*118*/	Java_com_nds_core_TransportStreamUtil_natGetDescriptorInfo_wrapper,	
		/*119*/	Java_com_nds_core_TransportStreamUtil_natSetDeliveryParameters_wrapper,	
		/*120*/	Java_com_nds_core_VideoPlane_changeState_wrapper,	
		/*121*/	Java_com_nds_core_VideoPlane_moveVideoOutputWindow_wrapper,	
		/*122*/	Java_com_nds_core_VideoPlane_natGetVideoPlaneState_wrapper,	
		/*123*/	Java_com_nds_core_VideoPlane_setVideoInputWindow_wrapper,	
		/*124*/	Java_com_nds_core_VideoPlane_setVideoInputWindowFullScreen_wrapper,	
		/*125*/	Java_com_nds_core_VideoPlane_setVideoOutputWindow_wrapper,	
		/*126*/	Java_com_nds_core_VideoPlane_setVideoOutputWindowFullScreen_wrapper,	
		/*127*/	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstGetDiagnosticsInfo_wrapper,	
		/*128*/	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstStatusCallback_wrapper,	
		/*129*/	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natGetAdRunningStatus_wrapper,	
		/*130*/	Java_com_nds_core_adssubst_AdsSubstManagerImpl_natNotifyNonSkippableAdsPopupVisibility_wrapper,	
		/*131*/	Java_com_nds_core_appmgr_ApplicationManager_natFillOfflineApplicationMessages_wrapper,	
		/*132*/	Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineList_wrapper,	
		/*133*/	Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineListSize_wrapper,	
		/*134*/	Java_com_nds_core_appmgr_ApplicationManager_natIsAppLaunchAllowed_wrapper,	
		/*135*/	Java_com_nds_core_appmgr_ApplicationManager_natReadFilteredOfflineApplications_wrapper,	
		/*136*/	Java_com_nds_core_appmgr_ApplicationManager_natSendOffllineMessage_wrapper,	
		/*137*/	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natFillSenderId_wrapper,	
		/*138*/	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natReplaceheader_wrapper,	
		/*139*/	Java_com_nds_core_appmgr_OfflineApplicationMessage_natDestroyOfflineMessage_wrapper,	
		/*140*/	Java_com_nds_core_appmgr_OfflineApplicationMessage_natReplaceMessageContent_wrapper,	
		/*141*/	Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut_wrapper,	
		/*142*/	Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverType_wrapper,	
		/*143*/	Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled_wrapper,	
		/*144*/	Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__IBILjava_lang_Object_2_wrapper,	
		/*145*/	Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__Lcom_nds_core_CoreFile_2Ljava_lang_Object_2_wrapper,	
		/*146*/	Java_com_nds_core_awt_NDSToolkit_natgetImageInfo___3BIILjava_lang_Object_2_wrapper,	
		/*147*/	Java_com_nds_core_awt_NDSToolkit_natgetUserPrefDisplayResolution_wrapper,	
		/*148*/	Java_com_nds_core_awt_NDSToolkit_setDisplayResolution_wrapper,	
		/*149*/	Java_com_nds_core_awt_NativeFontWrapper_getNativeFontWrapperFromAWTFont_wrapper,	
		/*150*/	Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener_wrapper,	
		/*151*/	Java_com_nds_core_daVinci_BatchBlit_natBeginBatchBlit_wrapper,	
		/*152*/	Java_com_nds_core_daVinci_BatchBlit_natEndBatchBlit_wrapper,	
		/*153*/	Java_com_nds_core_daVinci_Canvas_GettheError_wrapper,	
		/*154*/	Java_com_nds_core_daVinci_Canvas_blit_wrapper,	
		/*155*/	Java_com_nds_core_daVinci_Canvas_chainClip_wrapper,	
		/*156*/	Java_com_nds_core_daVinci_Canvas_clearClip_wrapper,	
		/*157*/	Java_com_nds_core_daVinci_Canvas_clearRect_wrapper,	
		/*158*/	Java_com_nds_core_daVinci_Canvas_constructor__I_wrapper,	
		/*159*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IBI_wrapper,	
		/*160*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2IIII_wrapper,	
		/*161*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2_wrapper,	
		/*162*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_CoreFile_2II_wrapper,	
		/*163*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Lcom_nds_core_daVinci_NativeImageData_2_wrapper,	
		/*164*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2Ljava_lang_String_2II_wrapper,	
		/*165*/	Java_com_nds_core_daVinci_Canvas_constructor__Ljava_lang_String_2_3BII_wrapper,	
		/*166*/	Java_com_nds_core_daVinci_Canvas_copyArea_wrapper,	
		/*167*/	Java_com_nds_core_daVinci_Canvas_drawArc_wrapper,	
		/*168*/	Java_com_nds_core_daVinci_Canvas_drawLine_wrapper,	
		/*169*/	Java_com_nds_core_daVinci_Canvas_drawRect_wrapper,	
		/*170*/	Java_com_nds_core_daVinci_Canvas_drawText_wrapper,	
		/*171*/	Java_com_nds_core_daVinci_Canvas_drawTextTruncated_wrapper,	
		/*172*/	Java_com_nds_core_daVinci_Canvas_fillArc_wrapper,	
		/*173*/	Java_com_nds_core_daVinci_Canvas_fillRect_wrapper,	
		/*174*/	Java_com_nds_core_daVinci_Canvas_getAbsoluteHeight_wrapper,	
		/*175*/	Java_com_nds_core_daVinci_Canvas_getAbsoluteWidth_wrapper,	
		/*176*/	Java_com_nds_core_daVinci_Canvas_getBrushColorRGBA_wrapper,	
		/*177*/	Java_com_nds_core_daVinci_Canvas_getClip_wrapper,	
		/*178*/	Java_com_nds_core_daVinci_Canvas_getColorTestAllowance_wrapper,	
		/*179*/	Java_com_nds_core_daVinci_Canvas_getFontReference_wrapper,	
		/*180*/	Java_com_nds_core_daVinci_Canvas_getGraphicColorRGBA_wrapper,	
		/*181*/	Java_com_nds_core_daVinci_Canvas_getImageStatus_wrapper,	
		/*182*/	Java_com_nds_core_daVinci_Canvas_getLineWidth_wrapper,	
		/*183*/	Java_com_nds_core_daVinci_Canvas_getPixelRGBA_wrapper,	
		/*184*/	Java_com_nds_core_daVinci_Canvas_getTextBackColorRGBA_wrapper,	
		/*185*/	Java_com_nds_core_daVinci_Canvas_getTextColorRGBA_wrapper,	
		/*186*/	Java_com_nds_core_daVinci_Canvas_getTextMode_wrapper,	
		/*187*/	Java_com_nds_core_daVinci_Canvas_getTextShadowColorRGBA_wrapper,	
		/*188*/	Java_com_nds_core_daVinci_Canvas_isPixelVisible_wrapper,	
		/*189*/	Java_com_nds_core_daVinci_Canvas_natBlitEx_wrapper,	
		/*190*/	Java_com_nds_core_daVinci_Canvas_natCanvasNativeFinalizer_wrapper,	
		/*191*/	Java_com_nds_core_daVinci_Canvas_natDispose_wrapper,	
		/*192*/	Java_com_nds_core_daVinci_Canvas_natGetArea_wrapper,	
		/*193*/	Java_com_nds_core_daVinci_Canvas_natGetCanvasName_wrapper,	
		/*194*/	Java_com_nds_core_daVinci_Canvas_natGetCanvasType_wrapper,	
		/*195*/	Java_com_nds_core_daVinci_Canvas_natGetStringDimension_wrapper,	
		/*196*/	Java_com_nds_core_daVinci_Canvas_natGetTextAttributes_wrapper,	
		/*197*/	Java_com_nds_core_daVinci_Canvas_natSetMultiFont_wrapper,	
		/*198*/	Java_com_nds_core_daVinci_Canvas_natSetTextAttributes_wrapper,	
		/*199*/	Java_com_nds_core_daVinci_Canvas_nativeHandleImageOperations_wrapper,	
		/*200*/	Java_com_nds_core_daVinci_Canvas_pixelMatchesRGBA_wrapper,	
		/*201*/	Java_com_nds_core_daVinci_Canvas_polyLine_wrapper,	
		/*202*/	Java_com_nds_core_daVinci_Canvas_polygon_wrapper,	
		/*203*/	Java_com_nds_core_daVinci_Canvas_remap_wrapper,	
		/*204*/	Java_com_nds_core_daVinci_Canvas_screenFlip_wrapper,	
		/*205*/	Java_com_nds_core_daVinci_Canvas_setBrushColor_wrapper,	
		/*206*/	Java_com_nds_core_daVinci_Canvas_setClip_wrapper,	
		/*207*/	Java_com_nds_core_daVinci_Canvas_setColorTestAllowance_wrapper,	
		/*208*/	Java_com_nds_core_daVinci_Canvas_setCustomPalette_wrapper,	
		/*209*/	Java_com_nds_core_daVinci_Canvas_setFont_wrapper,	
		/*210*/	Java_com_nds_core_daVinci_Canvas_setGraphicColor_wrapper,	
		/*211*/	Java_com_nds_core_daVinci_Canvas_setLineWidth_wrapper,	
		/*212*/	Java_com_nds_core_daVinci_Canvas_setTextBackColor_wrapper,	
		/*213*/	Java_com_nds_core_daVinci_Canvas_setTextColor_wrapper,	
		/*214*/	Java_com_nds_core_daVinci_Canvas_setTextMode_wrapper,	
		/*215*/	Java_com_nds_core_daVinci_Canvas_setTextShadowColor_wrapper,	
		/*216*/	Java_com_nds_core_daVinci_Canvas_setXORMode_wrapper,	
		/*217*/	Java_com_nds_core_daVinci_Canvas_translateOrigin_wrapper,	
		/*218*/	Java_com_nds_core_daVinci_Canvas_unsetXORMode_wrapper,	
		/*219*/	Java_com_nds_core_daVinci_Font_charWidth_wrapper,	
		/*220*/	Java_com_nds_core_daVinci_Font_constructor_wrapper,	
		/*221*/	Java_com_nds_core_daVinci_Font_dispose_wrapper,	
		/*222*/	Java_com_nds_core_daVinci_Font_getAscent_wrapper,	
		/*223*/	Java_com_nds_core_daVinci_Font_getDescent_wrapper,	
		/*224*/	Java_com_nds_core_daVinci_Font_getLeading_wrapper,	
		/*225*/	Java_com_nds_core_daVinci_Font_getSize_wrapper,	
		/*226*/	Java_com_nds_core_daVinci_Font_natFontNativeFinalizer_wrapper,	
		/*227*/	Java_com_nds_core_daVinci_Font_natGetScriptID_wrapper,	
		/*228*/	Java_com_nds_core_daVinci_Font_natMapScripts_wrapper,	
		/*229*/	Java_com_nds_core_daVinci_Font_setBold_wrapper,	
		/*230*/	Java_com_nds_core_daVinci_Font_setDropShadow_wrapper,	
		/*231*/	Java_com_nds_core_daVinci_Font_setEdgeAlgorithm_wrapper,	
		/*232*/	Java_com_nds_core_daVinci_Font_setItalic_wrapper,	
		/*233*/	Java_com_nds_core_daVinci_Font_setSize_wrapper,	
		/*234*/	Java_com_nds_core_daVinci_Font_stringWidth_wrapper,	
		/*235*/	Java_com_nds_core_daVinci_MathTools_getApproxSQRT_wrapper,	
		/*236*/	Java_com_nds_core_daVinci_MathTools_getCosine_wrapper,	
		/*237*/	Java_com_nds_core_daVinci_MathTools_getSine_wrapper,	
		/*238*/	Java_com_nds_core_daVinci_MathTools_getTrigMathScale_wrapper,	
		/*239*/	Java_com_nds_core_daVinci_MultiFont_natCreateMultiFont_wrapper,	
		/*240*/	Java_com_nds_core_daVinci_MultiFont_natGetAscent_wrapper,	
		/*241*/	Java_com_nds_core_daVinci_MultiFont_natGetDescent_wrapper,	
		/*242*/	Java_com_nds_core_daVinci_MultiFont_natGetStringDimension_wrapper,	
		/*243*/	Java_com_nds_core_daVinci_MultiFont_natMultiFontNativeFinalizer_wrapper,	
		/*244*/	Java_com_nds_core_daVinci_NativeImageData_natDispose_wrapper,	
		/*245*/	Java_com_nds_core_daVinci_TextMarquee_isWordByWordRendering_wrapper,	
		/*246*/	Java_com_nds_core_daVinci_XtreamPlay_enableFrameTick_wrapper,	
		/*247*/	Java_com_nds_core_daVinci_XtreamPlay_frameTickReceived_wrapper,	
		/*248*/	Java_com_nds_core_daVinci_XtreamPlay_natVideoFrameTickListener_wrapper,	
		/*249*/	Java_com_nds_core_daVinci_XtreamPlay_setCallback_wrapper,	
		/*250*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecodePriority_wrapper,	
		/*251*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__III_wrapper,	
		/*252*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2_wrapper,	
		/*253*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode__Lcom_nds_core_CoreFile_2II_wrapper,	
		/*254*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3B_wrapper,	
		/*255*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_imageDecode___3BII_wrapper,	
		/*256*/	Java_com_nds_core_daVinci_imagedecoder_ImageDecoder_setCallback_wrapper,	
		/*257*/	Java_com_nds_core_daVinci_imagedecoder_internal_ImageDecodeRequestImpl_imageDecodeRequestCancel_wrapper,	
		/*258*/	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate_wrapper,	
		/*259*/	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze_wrapper,	
		/*260*/	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable_wrapper,	
		/*261*/	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor_wrapper,	
		/*262*/	Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze_wrapper,	
		/*263*/	Java_com_nds_core_daVinci_planemanager_internal_GlScenePlaneImpl_natCreate_wrapper,	
		/*264*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront_wrapper,	
		/*265*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize_wrapper,	
		/*266*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack_wrapper,	
		/*267*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha_wrapper,	
		/*268*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition_wrapper,	
		/*269*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility_wrapper,	
		/*270*/	Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex_wrapper,	
		/*271*/	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate_wrapper,	
		/*272*/	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze_wrapper,	
		/*273*/	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable_wrapper,	
		/*274*/	Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze_wrapper,	
		/*275*/	Java_com_nds_core_deliverydescriptor_IPDeliveryDescriptor_natGetIPDescriptorType_wrapper,	
		/*276*/	Java_com_nds_core_deliverydescriptor_IPHostNameDescriptor_natGetMaxHostNameSize_wrapper,	
		/*277*/	Java_com_nds_core_dom_Document_constructor_wrapper,	
		/*278*/	Java_com_nds_core_dom_Document_dispose_wrapper,	
		/*279*/	Java_com_nds_core_dom_Document_doFlush_wrapper,	
		/*280*/	Java_com_nds_core_dom_Document_doLoad_wrapper,	
		/*281*/	Java_com_nds_core_dom_Document_doLock_wrapper,	
		/*282*/	Java_com_nds_core_dom_Document_doUnlock_wrapper,	
		/*283*/	Java_com_nds_core_dom_Document_getDocumentElement_wrapper,	
		/*284*/	Java_com_nds_core_dom_Document_getElementById_wrapper,	
		/*285*/	Java_com_nds_core_dom_Document_getElementsByTagName_wrapper,	
		/*286*/	Java_com_nds_core_dom_Document_getInternalMemoryUsage_wrapper,	
		/*287*/	Java_com_nds_core_dom_Document_getModuleMemoryUsage_wrapper,	
		/*288*/	Java_com_nds_core_dom_Document_isLoading_wrapper,	
		/*289*/	Java_com_nds_core_dom_NamedNodeMap_dispose_wrapper,	
		/*290*/	Java_com_nds_core_dom_NamedNodeMap_getItem_wrapper,	
		/*291*/	Java_com_nds_core_dom_NamedNodeMap_getLength_wrapper,	
		/*292*/	Java_com_nds_core_dom_NamedNodeMap_getNamedItem_wrapper,	
		/*293*/	Java_com_nds_core_dom_NamedNodeMap_setFinalizer_wrapper,	
		/*294*/	Java_com_nds_core_dom_NodeList_dispose_wrapper,	
		/*295*/	Java_com_nds_core_dom_NodeList_getItem_wrapper,	
		/*296*/	Java_com_nds_core_dom_NodeList_getLength_wrapper,	
		/*297*/	Java_com_nds_core_dom_NodeList_setFinalizer_wrapper,	
		/*298*/	Java_com_nds_core_dom_Node_dispose_wrapper,	
		/*299*/	Java_com_nds_core_dom_Node_getAttributeNode_wrapper,	
		/*300*/	Java_com_nds_core_dom_Node_getAttributes_wrapper,	
		/*301*/	Java_com_nds_core_dom_Node_getChildren_wrapper,	
		/*302*/	Java_com_nds_core_dom_Node_getFirstChild_wrapper,	
		/*303*/	Java_com_nds_core_dom_Node_getLastChild_wrapper,	
		/*304*/	Java_com_nds_core_dom_Node_getNext_wrapper,	
		/*305*/	Java_com_nds_core_dom_Node_getNodeName_wrapper,	
		/*306*/	Java_com_nds_core_dom_Node_getNodeNameString_wrapper,	
		/*307*/	Java_com_nds_core_dom_Node_getNodeValue_wrapper,	
		/*308*/	Java_com_nds_core_dom_Node_getNodeValueAndLength_wrapper,	
		/*309*/	Java_com_nds_core_dom_Node_getParent_wrapper,	
		/*310*/	Java_com_nds_core_dom_Node_getPrevious_wrapper,	
		/*311*/	Java_com_nds_core_dom_Node_getTextLength_wrapper,	
		/*312*/	Java_com_nds_core_dom_Node_getType_wrapper,	
		/*313*/	Java_com_nds_core_dom_Node_hasChildren_wrapper,	
		/*314*/	Java_com_nds_core_dom_Node_setFinalizer_wrapper,	
		/*315*/	Java_com_nds_core_event_CoreEventManager_getKeyboardLanguage_wrapper,	
		/*316*/	Java_com_nds_core_event_CoreEventManager_getKeyboardName_wrapper,	
		/*317*/	Java_com_nds_core_event_CoreEventManager_getNumKeyMappings_wrapper,	
		/*318*/	Java_com_nds_core_event_CoreEventManager_getNumKeyboards_wrapper,	
		/*319*/	Java_com_nds_core_event_CoreEventManager_natAddGestureEventHandler_wrapper,	
		/*320*/	Java_com_nds_core_event_CoreEventManager_natAddListener_wrapper,	
		/*321*/	Java_com_nds_core_event_CoreEventManager_natEnableEnhancedKeyHandling_wrapper,	
		/*322*/	Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode_wrapper,	
		/*323*/	Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig_wrapper,	
		/*324*/	Java_com_nds_core_event_CoreEventManager_natGetEnhancedKeyConfig_wrapper,	
		/*325*/	Java_com_nds_core_event_CoreEventManager_natReloadAllDefaultKeyConfig_wrapper,	
		/*326*/	Java_com_nds_core_event_CoreEventManager_natRemoveGestureEventHandler_wrapper,	
		/*327*/	Java_com_nds_core_event_CoreEventManager_natRemoveListener_wrapper,	
		/*328*/	Java_com_nds_core_event_CoreEventManager_natResetKeyConfig_wrapper,	
		/*329*/	Java_com_nds_core_event_CoreEventManager_natSelectKeyboard_wrapper,	
		/*330*/	Java_com_nds_core_event_CoreEventManager_natSelectKeyboardMapping_wrapper,	
		/*331*/	Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode_wrapper,	
		/*332*/	Java_com_nds_core_event_CoreEventManager_natSetEnhancedKeyConfig_wrapper,	
		/*333*/	Java_com_nds_core_event_CoreEventManager_natSetKeyConfig_wrapper,	
		/*334*/	Java_com_nds_core_event_CoreEventManager_natSetListenerReturnValue_wrapper,	
		/*335*/	Java_com_nds_core_event_CoreEventManager_translateKeyPress_wrapper,	
		/*336*/	Java_com_nds_core_iVideoGuard_AMS_doNativeAction_wrapper,	
		/*337*/	Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1delete_wrapper,	
		/*338*/	Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettext_wrapper,	
		/*339*/	Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1gettotals_wrapper,	
		/*340*/	Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1markasread_wrapper,	
		/*341*/	Java_com_nds_core_iVideoGuard_IVGBMail_ivgbmail_1setindex_wrapper,	
		/*342*/	Java_com_nds_core_iVideoGuard_IVGBMail_natIvgBmailListenerFinalizer_wrapper,	
		/*343*/	Java_com_nds_core_iVideoGuard_IVGBMail_setCallback_wrapper,	
		/*344*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_getAllActiveEvents_wrapper,	
		/*345*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_getCAInfo_wrapper,	
		/*346*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_natIvgCaStatusListenerFinalizer_wrapper,	
		/*347*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_overrideRestrictions_wrapper,	
		/*348*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCACondition_wrapper,	
		/*349*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_queryCAConditionWithFECM_wrapper,	
		/*350*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_setCallback_wrapper,	
		/*351*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_setEventHandlerReturn_wrapper,	
		/*352*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_uriData_wrapper,	
		/*353*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_uriLength_wrapper,	
		/*354*/	Java_com_nds_core_iVideoGuard_IVGCaStatus_uriVersion_wrapper,	
		/*355*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1close_wrapper,	
		/*356*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1cut_wrapper,	
		/*357*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1delete_wrapper,	
		/*358*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1flush_wrapper,	
		/*359*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfilesize_wrapper,	
		/*360*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getforwardstatus_wrapper,	
		/*361*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1getfreespace_wrapper,	
		/*362*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1natCDFinalizer_wrapper,	
		/*363*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1open_wrapper,	
		/*364*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overrideforwardparams_wrapper,	
		/*365*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1overridestoreparams_wrapper,	
		/*366*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1read_wrapper,	
		/*367*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1requestimmediateforward_wrapper,	
		/*368*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1seek_wrapper,	
		/*369*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setcertificate_wrapper,	
		/*370*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setencryptionkey_wrapper,	
		/*371*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1setforwardmode_wrapper,	
		/*372*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1tell_wrapper,	
		/*373*/	Java_com_nds_core_iVideoGuard_IVGControlledData_ssfapi_1write_wrapper,	
		/*374*/	Java_com_nds_core_iVideoGuard_IVGPurchaseOption_doPurchase_wrapper,	
		/*375*/	Java_com_nds_core_iVideoGuard_IVGPurchaseOption_getOptionInfo_wrapper,	
		/*376*/	Java_com_nds_core_iVideoGuard_UserProfile_DVBbyteArrayToString_wrapper,	
		/*377*/	Java_com_nds_core_iVideoGuard_UserProfile_getAttribute_wrapper,	
		/*378*/	Java_com_nds_core_iVideoGuard_UserProfile_getBouquetID_wrapper,	
		/*379*/	Java_com_nds_core_iVideoGuard_UserProfile_getCardId_wrapper,	
		/*380*/	Java_com_nds_core_iVideoGuard_UserProfile_getCardIdCheckDigit_wrapper,	
		/*381*/	Java_com_nds_core_iVideoGuard_UserProfile_getCardStatus_wrapper,	
		/*382*/	Java_com_nds_core_iVideoGuard_UserProfile_getCasID_wrapper,	
		/*383*/	Java_com_nds_core_iVideoGuard_UserProfile_getCountryCode_wrapper,	
		/*384*/	Java_com_nds_core_iVideoGuard_UserProfile_getRatingLevel_wrapper,	
		/*385*/	Java_com_nds_core_iVideoGuard_UserProfile_getRegionBits_wrapper,	
		/*386*/	Java_com_nds_core_iVideoGuard_UserProfile_getSubscriberId_wrapper,	
		/*387*/	Java_com_nds_core_iVideoGuard_UserProfile_getVerifierVersion_wrapper,	
		/*388*/	Java_com_nds_core_iVideoGuard_UserProfile_getZipCode_wrapper,	
		/*389*/	Java_com_nds_core_iVideoGuard_UserProfile_isPinValid_wrapper,	
		/*390*/	Java_com_nds_core_iVideoGuard_UserProfile_natReadServiceBitmapBlock_wrapper,	
		/*391*/	Java_com_nds_core_iVideoGuard_UserProfile_supported_wrapper,	
		/*392*/	Java_com_nds_core_ip_ErrorInfoImpl_natSetDiagnosticsErrorInfo_wrapper,	
		/*393*/	Java_com_nds_core_ip_ErrorInfoListImpl_natCreateDiagErrorInfoListCache_wrapper,	
		/*394*/	Java_com_nds_core_ip_ErrorInfoListImpl_natDestoryDiagErrorInfoListCache_wrapper,	
		/*395*/	Java_com_nds_core_ip_ErrorInfoListImpl_natGetDiagErrorInfoList_wrapper,	
		/*396*/	Java_com_nds_core_ip_ExtendedServerInfoListImpl_natCreateExtendedServerInfoListCache_wrapper,	
		/*397*/	Java_com_nds_core_ip_ExtendedServerInfoListImpl_natDestoryExtendedServerInfoListCache_wrapper,	
		/*398*/	Java_com_nds_core_ip_ExtendedServerInfoListImpl_natGetExtendedServerInfoList_wrapper,	
		/*399*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetConfigurationFileName_wrapper,	
		/*400*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPAddress_wrapper,	
		/*401*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPConnectionStatus_wrapper,	
		/*402*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetMulticastGroupAddress_wrapper,	
		/*403*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPacketsCount_wrapper,	
		/*404*/	Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPhysicalAddress_wrapper,	
		/*405*/	Java_com_nds_core_ip_IPManagerImpl_natRecoverNetwork_wrapper,	
		/*406*/	Java_com_nds_core_ip_IPManagerImpl_natSetOCTEventCallback_wrapper,	
		/*407*/	Java_com_nds_core_ip_IPManagerImpl_natSetOIGRequestStatusEventCallback_wrapper,	
		/*408*/	Java_com_nds_core_ip_IPProvisionInfoImpl_natGetIPProvisionInfo_wrapper,	
		/*409*/	Java_com_nds_core_ip_IPRequestImpl_natOIGCancelRequest_wrapper,	
		/*410*/	Java_com_nds_core_ip_IPRequestImpl_natOIGSendRequest_wrapper,	
		/*411*/	Java_com_nds_core_ip_IPResponseImpl_natGetOIGResponseData_wrapper,	
		/*412*/	Java_com_nds_core_ip_InetAddressListImpl_natCreateIPAddressListCache_wrapper,	
		/*413*/	Java_com_nds_core_ip_InetAddressListImpl_natGetIPAddressList_wrapper,	
		/*414*/	Java_com_nds_core_ip_NameResolutionRequestImpl_natCancelNameResolutionRequest_wrapper,	
		/*415*/	Java_com_nds_core_ip_NameResolutionRequestImpl_natGetNameResolutionRequestStatus_wrapper,	
		/*416*/	Java_com_nds_core_ip_NameResolutionRequestImpl_natSendNameResolutionRequest_wrapper,	
		/*417*/	Java_com_nds_core_ip_NetworkInterfaceInfoImpl_natGetNetworkInterfaceName_wrapper,	
		/*418*/	Java_com_nds_core_ip_PingRequestImpl_natCancelPingRequest_wrapper,	
		/*419*/	Java_com_nds_core_ip_PingRequestImpl_natSendPingRequest_wrapper,	
		/*420*/	Java_com_nds_core_ip_ServerInfoImpl_natAddServerStatusListener_wrapper,	
		/*421*/	Java_com_nds_core_ip_ServerInfoImpl_natEnquireServerStatus_wrapper,	
		/*422*/	Java_com_nds_core_ip_ServerInfoImpl_natRemoveServerStatusListener_wrapper,	
		/*423*/	Java_com_nds_core_ip_ServerInfoListImpl_natCreateServerInfoListCache_wrapper,	
		/*424*/	Java_com_nds_core_ip_ServerInfoListImpl_natDestoryServerInfoListCache_wrapper,	
		/*425*/	Java_com_nds_core_ip_ServerInfoListImpl_natGetServerInfoList_wrapper,	
		/*426*/	Java_com_nds_core_media_Session_createSession_wrapper,	
		/*427*/	Java_com_nds_core_media_Session_destroySession_wrapper,	
		/*428*/	Java_com_nds_core_media_Session_natUpdateSessionWithAsset_wrapper,	
		/*429*/	Java_com_nds_core_media_Session_natmediaSessionFinalizer_wrapper,	
		/*430*/	Java_com_nds_core_media_Stream_getStreamDuration_wrapper,	
		/*431*/	Java_com_nds_core_media_Stream_getStreamMode_wrapper,	
		/*432*/	Java_com_nds_core_media_Stream_getStreamPosition_wrapper,	
		/*433*/	Java_com_nds_core_media_Stream_getStreamSpeed_wrapper,	
		/*434*/	Java_com_nds_core_media_Stream_setStreamCallback_wrapper,	
		/*435*/	Java_com_nds_core_media_Stream_setStreamPosition_wrapper,	
		/*436*/	Java_com_nds_core_media_Stream_setStreamSpeed_wrapper,	
		/*437*/	Java_com_nds_core_media_Stream_startPlay_wrapper,	
		/*438*/	Java_com_nds_core_media_Stream_stopPlay_wrapper,	
		/*439*/	Java_com_nds_core_net_ReturnPathConnection_isActive_wrapper,	
		/*440*/	Java_com_nds_core_oig_OIGConfiguration_natGetCatalogIDPosition_wrapper,	
		/*441*/	Java_com_nds_core_oig_OIGConfiguration_natGetClassificationKey_wrapper,	
		/*442*/	Java_com_nds_core_oig_OIGConfiguration_natGetPosterClassificationKey_wrapper,	
		/*443*/	Java_com_nds_core_pnp_PnPDeviceListimpl_natCreatePnpUsbDeviceInfoListCache_wrapper,	
		/*444*/	Java_com_nds_core_pnp_PnPDeviceListimpl_natGetPnpUsbDeviceInfoList_wrapper,	
		/*445*/	Java_com_nds_core_pnp_PnPManagerImpl_natGetPnpDeviceInfo_wrapper,	
		/*446*/	Java_com_nds_core_pnp_PnPManagerImpl_natSetPnpCallback_wrapper,	
		/*447*/	Java_com_nds_core_service_ProgramGroupSearch_nativeMethod_wrapper,	
		/*448*/	Java_com_nds_core_service_ProgramGroup_nativeMethod_wrapper,	
		/*449*/	Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natGetSoftwareDownloadEventType_wrapper,	
		/*450*/	Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natInitiateSoftwareDownload_wrapper,	
		/*451*/	Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natIsSoftwareDownloadAvailable_wrapper,	
		/*452*/	Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natSetSoftwareDownloadCallback_wrapper,	
		/*453*/	Java_com_nds_core_text_BiDi_natGetAutoReverse_wrapper,	
		/*454*/	Java_com_nds_core_text_BiDi_natSetAutoReverse_wrapper,	
		/*455*/	Java_com_nds_core_text_BiDi_nat_1determineDVBCharacterSet_wrapper,	
		/*456*/	Java_com_nds_core_text_BiDi_nat_1reverse_wrapper,	
		/*457*/	Java_com_nds_core_text_BiDi_nat_1shape_wrapper,	
		/*458*/	Java_com_nds_core_util_AVStream_natGetLastPTSPCR_wrapper,	
		/*459*/	Java_com_nds_core_util_BitfieldDataRecord_nativeGet_wrapper,	
		/*460*/	Java_com_nds_core_util_Debug_natGetEngineXDebugComponentId_wrapper,	
		/*461*/	Java_com_nds_core_util_Debug_natPrintLog_wrapper,	
		/*462*/	Java_com_nds_core_util_Debug_natRegisterXdebugComponent_wrapper,	
		/*463*/	Java_com_nds_core_util_Locale_natGetCountryName_wrapper,	
		/*464*/	Java_com_nds_core_util_UTF8String_utf8ToUcs2_wrapper,	
		/*465*/	Java_com_nds_core_vod_Asset_nativeMethod_wrapper,	
		/*466*/	Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupID_wrapper,	
		/*467*/	Java_com_nds_core_vod_CableSessionParam_natAcquireVODGroupIDInfo_wrapper,	
		/*468*/	Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupID_wrapper,	
		/*469*/	Java_com_nds_core_vod_CableSessionParam_natGetCurrentVODGroupIDInfo_wrapper,	
		/*470*/	Java_com_nds_core_vod_CableSessionParam_natSetGroupIDwithSNMP_wrapper,	
		/*471*/	Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDEventCallback_wrapper,	
		/*472*/	Java_com_nds_core_vod_CableSessionParam_natSetVODGroupIDInfoEventCallback_wrapper,	
		/*473*/	Java_com_nds_core_vod_Catalogue_natGetCatalogue_wrapper,	
		/*474*/	Java_com_nds_core_vod_Catalogue_natSetCatalogueID_wrapper,	
		/*475*/	Java_com_nds_core_vod_SessionParameters_natGetSessionParameters_wrapper,	
		/*476*/	Java_com_nds_core_vod_SessionParameters_natIsFeatureEnabled_wrapper,	
		/*477*/	Java_com_nds_core_vod_Session_createSession_wrapper,	
		/*478*/	Java_com_nds_core_vod_Session_createSessionForAssetWithURL_wrapper,	
		/*479*/	Java_com_nds_core_vod_Session_destroySession_wrapper,	
		/*480*/	Java_com_nds_core_vod_Session_natGetServerPingStatus_wrapper,	
		/*481*/	Java_com_nds_core_vod_Session_natvod2SessionFinalizer_wrapper,	
		/*482*/	Java_com_nds_core_vod_Session_vod2createSession_wrapper,	
		/*483*/	Java_com_nds_core_vod_Stream_getStreamMode_wrapper,	
		/*484*/	Java_com_nds_core_vod_Stream_getStreamPosition_wrapper,	
		/*485*/	Java_com_nds_core_vod_Stream_getStreamSpeed_wrapper,	
		/*486*/	Java_com_nds_core_vod_Stream_natGetTSTVInfo_wrapper,	
		/*487*/	Java_com_nds_core_vod_Stream_setStreamCallback_wrapper,	
		/*488*/	Java_com_nds_core_vod_Stream_setStreamPosition_wrapper,	
		/*489*/	Java_com_nds_core_vod_Stream_setStreamSpeed_wrapper,	
		/*490*/	Java_com_nds_core_vod_Stream_startPlay_wrapper,	
		/*491*/	Java_com_nds_core_vod_Stream_stopPlay_wrapper,	
		/*492*/	Java_com_nds_lang_Debug_print_1int_wrapper,	
		/*493*/	Java_com_nds_lang_Debug_print_1long_wrapper,	
		/*494*/	Java_com_nds_lang_Debug_print_1str_wrapper,	
		/*495*/	Java_com_nds_lang_Persistent_clearPersistent_wrapper,	
		/*496*/	Java_com_nds_lang_Persistent_setPersistent_wrapper,	
		/*497*/	Java_com_nds_lang_Runtime_clearFinalizable_wrapper,	
		/*498*/	Java_com_nds_lang_Runtime_enableProfiling_wrapper,	
		/*499*/	Java_com_nds_lang_Runtime_freeMemory_wrapper,	
		/*500*/	Java_com_nds_lang_Runtime_getTotalCMM_wrapper,	
		/*501*/	Java_com_nds_lang_Runtime_getTotalFreeCMM_wrapper,	
		/*502*/	Java_com_nds_lang_Runtime_getTotalFreeCoreHeap_wrapper,	
		/*503*/	Java_com_nds_lang_Runtime_getUnfragCMM_wrapper,	
		/*504*/	Java_com_nds_lang_Runtime_getUnfragCoreHeap_wrapper,	
		/*505*/	Java_com_nds_lang_Runtime_markFinalizable_wrapper,	
		/*506*/	Java_com_nds_lang_Runtime_totalMemory_wrapper,	
		/*507*/	Java_com_nds_lang_Thread_sleep_wrapper,	
		/*508*/	Java_com_nds_lang_Thread_wait_wrapper,	
		/*509*/	Java_com_nds_lang_VM_getVmVersionStr_wrapper,	
		/*510*/	Java_com_nds_util_Time_update_wrapper,	
		/*511*/	Java_java_io_FileInputStream_natGetCoreFileObject_wrapper,	
		/*512*/	Java_java_io_FileInputStream_natGetCoreFileSemaphore_wrapper,	
		/*513*/	Java_java_io_FileInputStream_natSetCoreFileSemaphore_wrapper,	
		/*514*/	Java_java_io_File_natGetCoreFileObject_wrapper,	
		/*515*/	Java_java_io_File_natGetCoreFileSemaphore_wrapper,	
		/*516*/	Java_java_io_File_natSetCoreFileSemaphore_wrapper,	
		/*517*/	Java_java_io_File_nativeDelete_wrapper,	
		/*518*/	Java_java_lang_Class_canAssign_wrapper,	
		/*519*/	Java_java_lang_Class_checkInit_wrapper,	
		/*520*/	Java_java_lang_Class_findClass_wrapper,	
		/*521*/	Java_java_lang_Class_getClsId_wrapper,	
		/*522*/	Java_java_lang_Class_getClsName_wrapper,	
		/*523*/	Java_java_lang_Class_get_1resource_wrapper,	
		/*524*/	Java_java_lang_Class_newInstance_wrapper,	
		/*525*/	Java_java_lang_Class_probeClass_wrapper,	
		/*526*/	Java_java_lang_Object__0003cinit_0003e_wrapper,	
		/*527*/	Java_java_lang_Object_getClass_wrapper,	
		/*528*/	Java_java_lang_Object_hashCode_wrapper,	
		/*529*/	Java_java_lang_Object_notify_wrapper,	
		/*530*/	Java_java_lang_Object_notifyAll_wrapper,	
		/*531*/	Java_java_lang_Object_wait___wrapper,	
		/*532*/	Java_java_lang_Object_wait__J_wrapper,	
		/*533*/	Java_java_lang_Object_wait__JI_wrapper,	
		/*534*/	Java_java_lang_Runtime_exit_wrapper,	
		/*535*/	Java_java_lang_Runtime_freeMemory_wrapper,	
		/*536*/	Java_java_lang_Runtime_gc_wrapper,	
		/*537*/	Java_java_lang_Runtime_getTotalCMM_wrapper,	
		/*538*/	Java_java_lang_Runtime_getTotalFreeCMM_wrapper,	
		/*539*/	Java_java_lang_Runtime_getTotalFreeCoreHeap_wrapper,	
		/*540*/	Java_java_lang_Runtime_getUnfragCMM_wrapper,	
		/*541*/	Java_java_lang_Runtime_getUnfragCoreHeap_wrapper,	
		/*542*/	Java_java_lang_Runtime_natGetTotalFreeGraphicsMemory_wrapper,	
		/*543*/	Java_java_lang_Runtime_natGetTotalGraphicsMemory_wrapper,	
		/*544*/	Java_java_lang_Runtime_natGetUnfragGraphicsMemory_wrapper,	
		/*545*/	Java_java_lang_Runtime_totalMemory_wrapper,	
		/*546*/	Java_java_lang_Runtime_traceMethodCalls_wrapper,	
		/*547*/	Java_java_lang_String_compareTo_wrapper,	
		/*548*/	Java_java_lang_String_getBytes_wrapper,	
		/*549*/	Java_java_lang_String_getChar_wrapper,	
		/*550*/	Java_java_lang_String_getCharsSafe_wrapper,	
		/*551*/	Java_java_lang_String_getString_wrapper,	
		/*552*/	Java_java_lang_String_hashCode_wrapper,	
		/*553*/	Java_java_lang_String_length_wrapper,	
		/*554*/	Java_java_lang_String_regionMatches_wrapper,	
		/*555*/	Java_java_lang_String_setBytes_wrapper,	
		/*556*/	Java_java_lang_String_setBytesDVB_wrapper,	
		/*557*/	Java_java_lang_String_setBytesUnicode_wrapper,	
		/*558*/	Java_java_lang_String_setChars_wrapper,	
		/*559*/	Java_java_lang_System_00024PDOutStream_pdflush_wrapper,	
		/*560*/	Java_java_lang_System_00024PDOutStream_pdwrite__IZ_wrapper,	
		/*561*/	Java_java_lang_System_00024PDOutStream_pdwrite___3BIIZ_wrapper,	
		/*562*/	Java_java_lang_System_arraycopy_wrapper,	
		/*563*/	Java_java_lang_System_currentTimeMillis_wrapper,	
		/*564*/	Java_java_lang_System_identityHashCode_wrapper,	
		/*565*/	Java_java_lang_Thread_activeCount_wrapper,	
		/*566*/	Java_java_lang_Thread_currentThread_wrapper,	
		/*567*/	Java_java_lang_Thread_isThreadMain_wrapper,	
		/*568*/	Java_java_lang_Thread_mainActive_wrapper,	
		/*569*/	Java_java_lang_Thread_sleep_wrapper,	
		/*570*/	Java_java_lang_Thread_thread_1set_1priority_wrapper,	
		/*571*/	Java_java_lang_Thread_thread_1start_wrapper,	
		/*572*/	Java_java_lang_Thread_yield_wrapper,	
		/*573*/	Java_java_lang_Throwable_printStackTrace_wrapper,	
		/*574*/	Java_java_net_InetSocketAddress_natGetAddrsByName_wrapper,	
		/*575*/	Java_java_net_NBSocket_natAddNBSocketListener_wrapper,	
		/*576*/	Java_java_net_NBSocket_natConvertNBSocketErrorCode_wrapper,	
		/*577*/	Java_java_net_NBSocket_natGetNBSocketErrorCode_wrapper,	
		/*578*/	Java_java_net_NBSocket_natNBSocketClose_wrapper,	
		/*579*/	Java_java_net_NBSocket_natNBSocketRelease_wrapper,	
		/*580*/	Java_java_net_NBSocket_natNBsocketConnect_wrapper,	
		/*581*/	Java_java_net_Socket_00024MyInputStream_natSocketRead_wrapper,	
		/*582*/	Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable_wrapper,	
		/*583*/	Java_java_net_Socket_00024MyOutputStream_natSocketflush_wrapper,	
		/*584*/	Java_java_net_Socket_00024MyOutputStream_natSocketwrite_wrapper,	
		/*585*/	Java_java_net_Socket_natSocketClose_wrapper,	
		/*586*/	Java_java_net_Socket_natSocketGetLocalPort_wrapper,	
		/*587*/	Java_java_net_Socket_natSocketGetPeerPort_wrapper,	
		/*588*/	Java_java_net_Socket_natsocketConnect_wrapper,	
		/*589*/	Java_java_net_Socket_netSetSoTimeout_wrapper,	
		/*590*/	Java_java_util_TimeZone_getDaylightN_wrapper,	
		/*591*/	Java_java_util_TimeZone_getTimezoneN_wrapper,	
		/*592*/	Java_java_util_Timer_natAddListener_wrapper,	
		/*593*/	Java_java_util_Timer_natSetTimeout_wrapper
};

void execute_native(Globals *env, u16 idx)
{
	if(env->natv_idx_map[idx] >= NATVFN_COUNT)
	{
		PDdbg_msg("Could not resolve native method  %d\n", idx);
	} else {
		vm_native_functions[env->natv_idx_map[idx]](env);
	}
}
