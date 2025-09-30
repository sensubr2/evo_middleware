/*
	slim_jil_file.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_FILE
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_FILE_METHODS 0
#define SLIM_JIL_FILE_ATTRIBUTES 0

#define SLIM_JIL_FILE_PROPERTY_PATH SLIM_T("Widget.Device.File")
#define SLIM_JIL_FILE_NAME SLIM_T("JILFile")

#define SLIM_JIL_FILE_ATTRIBUTE_CREATEDATE			SLIM_T("createDate")
#define SLIM_JIL_FILE_ATTRIBUTE_LASTMODIFYDATE		SLIM_T("lastModifyDate")
#define SLIM_JIL_FILE_ATTRIBUTE_FILENAME			SLIM_T("fileName")
#define SLIM_JIL_FILE_ATTRIBUTE_FILEPATH			SLIM_T("filePath")
#define SLIM_JIL_FILE_ATTRIBUTE_FILESIZE			SLIM_T("fileSize")
#define SLIM_JIL_FILE_ATTRIBUTE_ISDIRECTORY			SLIM_T("isDirectory")

#define SLIM_JIL_FEATURE_FILE SLIM_T("http://jil.org/jil/api/1.1.1/file")

#define SLIM_JSCUSTOM_USER_OBJECT_JIL_FILE_MEMBERS	SLIM_ARRAYSIZE(cSlimUserObjectProperty_JilFile)
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilFile[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_JIL_FILE_ATTRIBUTE_CREATEDATE, 10, SLIM_OFFSETOF(TJilFileInfo, fCreateDate), SLIM_JIL_FILEINFO_FLAG_CREATEDATE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_JIL_FILE_ATTRIBUTE_LASTMODIFYDATE, 14, SLIM_OFFSETOF(TJilFileInfo, fLastModifyDate), SLIM_JIL_FILEINFO_FLAG_LASTMODIFYDATE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_FILE_ATTRIBUTE_FILENAME, 8, SLIM_OFFSETOF(TJilFileInfo, fFileName), SLIM_JIL_FILEINFO_FLAG_FILENAME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_FILE_ATTRIBUTE_FILEPATH, 8, SLIM_OFFSETOF(TJilFileInfo, fFilePath), SLIM_JIL_FILEINFO_FLAG_FILEPATH, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_JIL_FILE_ATTRIBUTE_FILESIZE, 8, SLIM_OFFSETOF(TJilFileInfo, fFileSize), SLIM_JIL_FILEINFO_FLAG_FILESIZE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN, SLIM_JIL_FILE_ATTRIBUTE_ISDIRECTORY, 11, SLIM_OFFSETOF(TJilFileInfo, fIsDirectory), SLIM_JIL_FILEINFO_FLAG_ISDIRECTORY, slim_false}
};

void
TJilFileInfo_Initialize(TJilFileInfo *self)
{
	self->fFlag = SLIM_FLAG_NONE;
	TJSCustomString_Initialize(&self->fFileName);
	TJSCustomString_Initialize(&self->fFilePath);
}

void
TJilFileInfo_Finalize(TJilFileInfo *self)
{
	TJSCustomString_Finalize(&self->fFileName);
	TJSCustomString_Finalize(&self->fFilePath);
}

slim_int
Jil_File_JilFileInfoToJSObject(TJilFileInfo *in_fileinfo, slim_opaque in_user_data, slim_opaque in_instance_id, 
	slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, result;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_FILE_MEMBERS; i++) {
		result = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_fileinfo,
						in_user_data, in_instance_id, in_thread,
						(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilFile[i], out_js_obj);
		if (result != SLIM_E_OK) {
			return result;
		}
	}
	return SLIM_E_OK;
}

static slim_int
Jil_File_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_File_New", "InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);
	*out_object = slim_nil;
	return SLIM_E_OK;
}

static void
Jil_File_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_File_Delete", "Custom Object (%08X)", in_object);
}

slim_bool
Jil_File_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	slim_int result;

	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_FILE_NAME;
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Jil_File_New;
	object_info.fDeleteProc = Jil_File_Delete;
	object_info.fMethods = SLIM_JIL_FILE_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_FILE_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_FILE;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_FILE_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_File_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_File_Register", "Widget.Device.File is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_FILE */

