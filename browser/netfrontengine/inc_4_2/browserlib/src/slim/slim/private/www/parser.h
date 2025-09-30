/*
	parser.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PARSER_H_PRIVATE
#define SLIM_WWW_PARSER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*                */
/* content parser */
/*                */

/* content parser converts content to document object */

#define SLIM_CONTENTPARSER_MAX_STAY_TIME 100

#define SLIM_CONTENTPARSERCLASS_FLAG_STRICTREFERENCE 0x00000001


#define TContentParser_Initialize(self) ((self)->fClass = slim_nil)
#define TContentParser_Finalize(self) ((self)->fClass = slim_nil)
#define TContentParser_IsStarted(self) ((self)->fFlag & SLIM_CONTPARSER_STARTED)
#define TContentParser_BrowserPane(self)	((self)->fNetDoc->fNetDocChain->fPane)
#define TContentParser_BrowserWindow(self)	((self)->fNetDoc->fNetDocChain->fPane->fBrowserWindow)
#define TContentParser_Browser(self)	((self)->fNetDoc->fClass->fBrowser)

#define TContentParser_FindSchemaBySchemaID(self,sid) TxxMLSchemaStore_FindSchemaBySchemaID((self)->fClass->fSchemaStore,(sid))
#define TContentParser_FindSchemaByNameSpace(self,uri,len) TxxMLSchemaStore_FindSchemaByNameSpace((self)->fClass->fSchemaStore,(uri),(len))
#define TContentParser_FindSchemaByPublicID(self,pid,len) TxxMLSchemaStore_FindSchemaByPublicID((self)->fClass->fSchemaStore,(pid),(len))

#define TContentParser_FindInfoBySchema(self,schema) TContentParser_FindInfoByID((self),(schema)->fxxMLID)
#define TContentParser_FindInfoByNameSpace(self,uri,len,out) TContentParser_FindInfoByX((self),(uri),(len),slim_true,(out))
#define TContentParser_FindInfoByPublicID(self,pid,len,out) TContentParser_FindInfoByX((self),(uri),(len),slim_false,(out))

#define TContentParser_FindElementInfoBySS(self,info,s,len) (!(s) ? (TxxMLElementInfo *)slim_nil : TContentParser_FindElementInfoByX((self),(info),(s),(len)))
#define TContentParser_FindElementInfoByID(self,info,id) TContentParser_FindElementInfoByX((self),(info),slim_nil,(id))
#define TContentParser_FindAttrInfoBySSSS(self,info,es,el,as,al) (!(as) || !(es) ? (TxxMLAttrInfo *)slim_nil : TContentParser_FindAttrInfoByX((self),(info),(es),(el),(as),(al)))
#define TContentParser_FindAttrInfoByIDSS(self,info,ei,as,al) (!(as) ? (TxxMLAttrInfo *)slim_nil : TContentParser_FindAttrInfoByX((self),(info),slim_nil,(ei),(as),(al)))
#define TContentParser_FindAttrInfoBySSID(self,info,es,el,ai) (!(es) ? (TxxMLAttrInfo *)slim_nil : TContentParser_FindAttrInfoByX((self),(info),(es),(el),slim_nil,(ai)))
#define TContentParser_FindAttrInfoByIDID(self,info,ei,ai) (TContentParser_FindAttrInfoByX((self),(info),slim_nil,(ei),slim_nil,(ai)))



/*
 * AnonymousParser
 */

#define TAnonymousParser_SetUserData(self, data) ((self)->fUserData = (data))
#define TAnonymousParser_GetUserData(self) ((self)->fUserData)

SLIM_END_C_LINKAGE

#endif
