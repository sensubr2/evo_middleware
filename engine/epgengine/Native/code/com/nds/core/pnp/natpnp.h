#ifndef _NAT_PNP_H_
#define _NAT_PNP_H_



typedef struct
{
	jint jDevType;
	jint jSubDevType;
	jint jAction;

}JNI_PNP_DEVICE_STATUS;


typedef struct
{
    jstring     jVendorName;
    jstring     jSerialNumber;
    jstring     jDeviceName;
    jint     	jVendorId;
    jint    	jProductId;
    jint	    jDeviceClass;
    jint     	jSubClass;
    jint        jProtocol;
}JNI_DEVICE_INFO;

/*
This is a JNI structure that can be later extended so that if any other device is attached other then USB
then can be taken care here itself.
*/

typedef struct
{
	jstring vendorName;
       jstring serialNumber;
       jstring deviceName;
       jint  vendorId;
       jint  productId;
       jint	deviceClass;
       jint   subClass;
       jint protocol;
	jint busType;
	jint deviceType;
	jint deviceHandle;
}JNI_PNP_DEVICE_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PNP_DEVICE_INFO * JNI_PNP_DEVICE_INFO_OBJREF;
#else
	typedef jobject JNI_PNP_DEVICE_INFO_OBJREF;
#endif


#endif
