/*
	slim_dom_downloadcollection.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_util.h"

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool
OIPFDownloadCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_DownloadCollection, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_DOWNLOADCOLLECTION);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFDownloadCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle	hndl = slim_nil;
	TDownloadCollectionObjectValue	*pData = slim_nil;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		slim_int	i = 0;
		TOIPFDownloadID	*pdownloads = slim_nil;
		TOIPFDownloadID	*pdownload = slim_nil;
		pData = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);
		if (pData->fList.fCount)
		{
			pdownloads = slim_handle_lock(pData->fList.fDownloads);
			for(i = 0; i < pData->fList.fCount; i++)
			{
				pdownload = &pdownloads[i];
				/*pdownloads could be 0 */
				if (pdownloads && pdownload->fId)
				{
					TString_Delete(pdownload->fId);
					pdownload->fId = slim_nil;
				}
			}
			slim_handle_unlock(pData->fList.fDownloads);
			slim_handle_free(pData->fList.fDownloads);
			pData->fList.fDownloads = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFDownloadCollection_NewDownloadInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TDownloadCollectionObjectValue *pData = slim_nil;
	slim_handle	hndl = slim_nil;
	slim_handle collection = slim_nil;
	slim_int count;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);

	count = pData->fList.fCount;
	collection = (slim_handle)pData->fList.fDownloads;
	slim_handle_unlock(hndl);

	if (collection &&
		in_index >= 0 &&
		in_index < count)
	{
		TOIPFDownloadID *pobjects = slim_nil;
		TOIPFDownloadID *pobject = slim_nil;
		TString objId = slim_nil;
		pobjects = (TOIPFDownloadID*)slim_handle_lock(collection);
		pobject = &pobjects[in_index];
		objId = pobject->fId;
		slim_handle_unlock(collection);
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Download, slim_nil, in_obj, (TString)objId, SLIM_DOMEXT_CREATIONREASON_INDEXED_DOWNLOADCOLLECTION_DOWNLOAD);
		return slim_true;
	}

	return slim_false;
}

slim_bool
OIPFDownloadCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{
		case SLIM_TKID_DOM822A_length:
			{
				slim_handle hndl = slim_nil;
				TDownloadCollectionObjectValue *pData = slim_nil;
				slim_int count = 0;

				hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
				if (!hndl) {
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}

				pData = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);
				count = pData->fList.fCount;
				slim_handle_unlock(hndl);
				TDOMValue_SetInt(self, out_v, count);
			}
			break;
		default:
			break;
	}
	return slim_true;
}

static slim_bool
OIPFDownloadCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDownloadCollectionClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFDownloadCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_handle	hndl = slim_nil;
	slim_handle	phndl = slim_nil;
	TDownloadCollectionObjectValue * pData = slim_nil;
	slim_int	peerChannelCount = 0;
	slim_int	index = 0;
	TDOMObj	pparent = slim_nil;
	TDownloadManagerObjectValue * parentData = slim_nil;
	TOIPFDownloadID	*pdownloads = slim_nil;
	TOIPFDownloadID	*pdownload = slim_nil;
	slim_int	i = 0;
	slim_bool   bExcept = slim_false;
	int	j = 0;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass	*engine_class = TScriptEngine_Class(self);

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	parentData = (TDownloadManagerObjectValue*)slim_handle_lock(phndl);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		slim_handle_unlock(phndl);
		return;
	} else if (SLIM_DOMEXT_CREATIONREASON_EVENT_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE == in_reason) {
		slim_memcpy(&instanceId, in_ctor_param, sizeof(TOIPFInstanceID));
	} else {
#ifdef STB_PATCHES_218
		instanceId = &parentData->fOipfInstanceID;
#else
		instanceId = parentData->fOipfInstanceID;
#endif
	}

	hndl = slim_handle_zeroalloc(sizeof(TDownloadCollectionObjectValue));
	if (!hndl)
	{
		slim_handle_unlock(phndl);
		TScriptEngine_SetMemoryError(self);
		return;
	}

	switch(in_reason)
	{
	case SLIM_DOMEXT_CREATIONREASON_EVENT_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE:
	case SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_GETDOWNLOADS:
		{
			slim_char* in_id;

			if (in_reason == SLIM_DOMEXT_CREATIONREASON_EVENT_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE) {
				in_id = SLIM_T("");
			} else {
				in_id = (slim_char*)in_ctor_param;
			}
			pData = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
#ifdef STB_PATCHES_218
			pData->fList.fCount = OIPFDownloadCollection_GetNumDownloadsForQueryIDPeerWrapper(slim_nil, instanceId, in_id);
#else
			pData->fList.fCount = OIPFDownloadCollection_GetNumDownloadsForQueryIDPeerWrapper(slim_nil, &instanceId, in_id);
#endif
			if (pData->fList.fCount > 0)
			{
				pData->fList.fDownloads = slim_handle_zeroalloc((sizeof(TOIPFDownloadID)*pData->fList.fCount));
				if (!pData->fList.fDownloads)
				{
					slim_handle_free(hndl);
					slim_handle_unlock(phndl);
					hndl = slim_nil;
					TScriptEngine_SetMemoryError(self);
					return;
				}
				pdownloads = (TOIPFDownloadID*)slim_handle_lock(pData->fList.fDownloads);
				for(i = 0; i < pData->fList.fCount; i++)
				{
					pdownload = &pdownloads[i];
#ifdef STB_PATCHES_218
					if(SLIM_E_GENERIC == OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeerWrapper(slim_nil, instanceId, in_id, i, (OIPFString *) &(pdownload->fId)))
#else
					if(SLIM_E_GENERIC == OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeerWrapper(slim_nil, &instanceId, in_id, i, (OIPFString *) &(pdownload->fId)))
#endif
					{
						bExcept = slim_true;
						break;
					}
				}
				slim_handle_unlock(pData->fList.fDownloads);
				if (bExcept)
				{
					for (j = 0; j < i; j++)
					{
						pdownload = &pdownloads[j];
						TString_Delete(pdownload->fId);
						pdownload->fId = slim_nil;
					}
					slim_handle_free(pData->fList.fDownloads);
					pData->fList.fDownloads = slim_nil;
					slim_handle_free(hndl);
					hndl = slim_nil;
					slim_handle_unlock(phndl);
					return;
				}
			}
			else
			{
				pData->fList.fDownloads = slim_nil;
			}
			slim_handle_unlock(hndl);
		}
		break;
	case SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_CREATEFILTEREDLIST:
		{
			TDOMExtValuePassFilteredList* in_valuepass = (TDOMExtValuePassFilteredList*)in_ctor_param;
			pData = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
#ifdef STB_PATCHES_218
			pData->fList.fCount = OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer(slim_nil, instanceId,
#else
				pData->fList.fCount = OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer(slim_nil, &instanceId,
#endif
				in_valuepass->fCurrentDomain, in_valuepass->fStates);
			if (pData->fList.fCount > 0)
			{
				pData->fList.fDownloads = slim_handle_zeroalloc((sizeof(TOIPFDownloadID)*pData->fList.fCount));
				if (!pData->fList.fDownloads)
				{
					slim_handle_unlock(phndl);
					slim_handle_free(hndl);
					hndl = slim_nil;
					TScriptEngine_SetMemoryError(self);
					return;
				}
				pdownloads = (TOIPFDownloadID*)slim_handle_lock(pData->fList.fDownloads);
				for(i = 0; i < pData->fList.fCount; i++)
				{
					pdownload = &pdownloads[i];
#ifdef STB_PATCHES_218
					if (SLIM_E_GENERIC == OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer(slim_nil, instanceId,
#else
						if (SLIM_E_GENERIC == OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer(slim_nil, &instanceId,
#endif
						i, in_valuepass->fCurrentDomain, in_valuepass->fStates, (OIPFString*)&(pdownload->fId)))
					{
						bExcept = slim_true;
						break;
					}
				}
				slim_handle_unlock(pData->fList.fDownloads);
				if (bExcept)
				{
					for (j = 0; j < i; j++)
					{
						pdownload = &pdownloads[j];
						TString_Delete(pdownload->fId);
						pdownload->fId = slim_nil;
					}
					slim_handle_free(pData->fList.fDownloads);
					pData->fList.fDownloads = slim_nil;
					slim_handle_free(hndl);
					hndl = slim_nil;
					slim_handle_unlock(phndl);
					return;
				}
			}
			else
			{
				pData->fList.fDownloads = slim_nil;
			}
			slim_handle_unlock(hndl);
		}
		break;
	default:
		/* ignore all other cases */
		break;
	}

	slim_handle_unlock(phndl);
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);

	return;

}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadCollectionClass =
{
	SLIM_DOM822_IF_DownloadCollection,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADCOLLECTION, /* fClassID */
	SLIM_T("DownloadCollection"), /* fClassName */
	18, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDownloadCollectionClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFDownloadCollectionPrototype_Get, /* fAttributeGetter */
	OIPFDownloadCollectionPrototype_Set, /* fAttributeSetter */
	OIPFDownloadCollection_New, /* fConstructor */
	OIPFDownloadCollectionObj_Finalize, /* fDestructor */
	OIPFDownloadCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFDownloadCollection_NewDownloadInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
