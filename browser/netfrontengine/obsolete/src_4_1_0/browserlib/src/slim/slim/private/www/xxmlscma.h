/*
	xxmlscma.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_XXMLSCHEMA_H_PRIVATE
#define SLIM_XXMLSCHEMA_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* xxMLSchema */

enum {
	SLIM_xxMLSCHEMA_UNKNOWN = -1,
	SLIM_xxMLSCHEMA_HTML = 0,
	SLIM_xxMLSCHEMA_XHTML,
	SLIM_xxMLSCHEMA_TINYHTML,
	SLIM_xxMLSCHEMA_TINYXHTML,
	SLIM_xxMLSCHEMA_XML_SPECIAL_ATTRS,
	SLIM_xxMLSCHEMA_XMLNS,
	SLIM_xxMLSCHEMA_RDF,
	SLIM_xxMLSCHEMA_RSS_RDF,
	SLIM_xxMLSCHEMA_RSS_NONRDF,
	SLIM_xxMLSCHEMA_DUBLIN_CORE,
	SLIM_xxMLSCHEMA_SYNDICATION,
	SLIM_xxMLSCHEMA_CONTENT,
	SLIM_xxMLSCHEMA_ATOM,
	SLIM_xxMLSCHEMA_WML,
	SLIM_xxMLSCHEMA_WML_LOOSE,
	SLIM_xxMLSCHEMA_SMIL,
	SLIM_xxMLSCHEMA_SVG,
	SLIM_xxMLSCHEMA_VXML,
	SLIM_xxMLSCHEMA_XML_EVENTS,
	SLIM_xxMLSCHEMA_XHTML_VOICE,

	SLIM_xxMLSCHEMAs
};

#define xxMLSchema_IsAnonElement(s,li) (!(s) && (li) == SLIM_TKID_xxMLEL_ANON)
#define xxMLSchema_IsAnonAttribute(s,li) (!(s) && (li) == SLIM_TKID_xxMLAT_ANON)

#define TxxMLSchema_FindElementByX(self,s,li)	(!(self)->fFindElementByX ? (TxxMLElementInfo *)slim_nil : (*(self)->fFindElementByX)((s),(li)))
#define TxxMLSchema_FindElementBySS(self,s,len)	(!(s) ? (TxxMLElementInfo *)slim_nil : TxxMLSchema_FindElementByX((self),(s),(len)))
#define TxxMLSchema_FindElementByID(self,id)	TxxMLSchema_FindElementByX((self),slim_nil,(id))
#define TxxMLSchema_FindAttrByX(self,es,eli,as,ali)		(!(self)->fFindAttrByX ? (TxxMLAttrInfo *)slim_nil : (*(self)->fFindAttrByX)((es),(eli),(as),(ali)))
#define TxxMLSchema_FindAttrBySSSS(self,es,el,as,al)	(!(es) || !(as) ? (TxxMLAttrInfo *)slim_nil : TxxMLSchema_FindAttrByX((self),(es),(el),(as),(al)))
#define TxxMLSchema_FindAttrBySSID(self,es,el,ai)		(!(es) ? (TxxMLAttrInfo *)slim_nil : TxxMLSchema_FindAttrByX((self),(es),(el),slim_nil,(ai)))
#define TxxMLSchema_FindAttrByIDSS(self,ei,as,al)		(!(as) ? (TxxMLAttrInfo *)slim_nil : TxxMLSchema_FindAttrByX((self),slim_nil,(ei),(as),(al)))
#define TxxMLSchema_FindAttrByIDID(self,ei,ai)			TxxMLSchema_FindAttrByX((self),slim_nil,(ei),slim_nil,(ai))

#define TxxMLSchema_IsKnownNameSpace(self, s, len)	(!(self)->fIsKnownNameSpaceProc ? slim_false : (*(self)->fIsKnownNameSpaceProc)((s),(len)))
#define TxxMLSchema_IsKnownPublicID(self, s, len)	(!(self)->fIsKnownPublicIDProc ? slim_false : (*(self)->fIsKnownPublicIDProc)((s),(len)))


/* xxMLInfo */

enum {
	SLIM_xxML_UNKNOWN = -2,
	SLIM_xxML_ANON = -1,
	SLIM_xxML_HTML = 0,
	SLIM_xxML_XHTML,
	SLIM_xxML_XML_SPECIAL_ATTRS,
	SLIM_xxML_XMLNS,
	SLIM_xxML_META,
	SLIM_xxML_RDF,
	SLIM_xxML_RSS,
	SLIM_xxML_DUBLIN_CORE,
	SLIM_xxML_SYNDICATION,
	SLIM_xxML_CONTENT,
	SLIM_xxML_ATOM,
	SLIM_xxML_WML,
	SLIM_xxML_SMIL,
	SLIM_xxML_SVG,
	SLIM_xxML_VXML,
	SLIM_xxML_XML_EVENTS,
	SLIM_xxML_XHTML_VOICE,

	SLIM_xxMLs
};

#define TxxMLInfo_IsCaseSensitive(self)		(!((self)->fFlag & SLIM_xxMLINFO_FLAG_IGNORECASE))
#define TxxMLInfo_DoesUseFS(self)			((self)->fFlag & SLIM_xxMLINFO_FLAG_USE_FS)
#define TxxMLInfo_IsHTML(self)				((self)->fFlag & SLIM_xxMLINFO_FLAG_HTML)
#define TxxMLInfo_DoesUseXMLInfo(self)		((self)->fFlag & SLIM_xxMLINFO_FLAG_USE_XML_INFO)


#define SLIM_MLAT_FLAG_ID				0x00000001
#define SLIM_MLAT_FLAG_NAME				0x00000002
#define SLIM_MLAT_FLAG_CLASS			0x00000004
#define SLIM_MLAT_FLAG_STYLE			0x00000008
#define SLIM_MLAT_FLAG_LANG				0x00000010
#define SLIM_MLAT_FLAG_TITLE			0x00000020
#define SLIM_MLAT_FLAG_BASE				0x00000040
#ifdef SLIM_CONFIG_USE_HBBTV
#define SLIM_MLAT_FLAG_ACCESSKEY		0x00000080	/* FIX #0218836 */
#endif

#define SLIM_MLAT_FLAG_ALL				0x0000FFFF

#define SLIM_MLAT_FLAG_MULTICLASS		0x80000000	/* for TOutlineAttributes */


#define SLIM_MLAT_EXFLAG_DESTANCHOR		0x00000001
#define SLIM_MLAT_EXFLAG_CONTROL		0x00000002


#define SLIM_MLATVAL_FLAG_CI			0x00000001	/* this attribute has case-insensitive value */
#define SLIM_MLATVAL_FLAG_CI_DTSW		0x00000002	/* case-sensitivity of this attribute depends on DOCTYPE */

/* xxMLInfoStore */

enum {
	SLIM_xxMLSCMSTORE_FINDBY_SCHEMAID,
	SLIM_xxMLSCMSTORE_FINDBY_NAMESPACE,
	SLIM_xxMLSCMSTORE_FINDBY_PUBLICID,

	SLIM_xxMLSCM_FINDBYs
};

#define TxxMLSchemaStore_FindInfoByID(self,id) (&(self)->fInfo[(id)])
#define TxxMLSchemaStore_FindInfoBySchema(self,schema) TxxMLSchemaStore_FindInfoByID((self),(schema)->fxxMLID)

#define TxxMLSchemaStore_FindSchemaBySchemaID(self,sid) (TxxMLSchemaStore_FindSchemaByX((self),slim_nil,(sid),SLIM_xxMLSCMSTORE_FINDBY_SCHEMAID))
#define TxxMLSchemaStore_FindSchemaByNameSpace(self,uri,len) (TxxMLSchemaStore_FindSchemaByX((self),(uri),(len),SLIM_xxMLSCMSTORE_FINDBY_NAMESPACE))
#define TxxMLSchemaStore_FindSchemaByPublicID(self,pid,len) (TxxMLSchemaStore_FindSchemaByX((self),(pid),(len),SLIM_xxMLSCMSTORE_FINDBY_PUBLICID))

#define TxxMLSchemaStore_FindElementBySS(self,s,len) ((TxxMLElementInfo *)TxxMLSchemaStore_FindTokenByX((self),(s),(len),slim_true))
#define TxxMLSchemaStore_FindAttrBySS(self,s,len) ((TxxMLAttrInfo *)TxxMLSchemaStore_FindTokenByX((self),(s),(len),slim_false))

#define TAnonMLInfo_SchemaStore(self)	((TxxMLSchemaStore *)self)

SLIM_END_C_LINKAGE
#endif
