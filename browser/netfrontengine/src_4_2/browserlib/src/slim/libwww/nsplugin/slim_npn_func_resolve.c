/*
	slim_npn_func_resolve.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>

SLIM_PRIVATE SLIM_ROM TNSPluginNF3Funcs cSlim_NPNF3Funcs =
{
	sizeof(TNSPluginNF3Funcs), /* fSize */
	APA_Version,	/* fVersion */
	APA_MakePaneURL,	/* fMakePaneURLProc */
	APA_MakeBaseURL,	/* fMakeBaseURLProc */
	APA_MakeProxyHost,	/* fMakeProxyHostProc */
	APA_MakeNoProxyHosts,	/* fMakeNoProxyHostsProc */
	APA_GetUseProxy,	/* fGetUseProxyProc */
	APA_GetProxyHTTPPort,	/* fGetProxyHTTPPortProc */
	APA_GetProxyHTTPSPort,	/* fGetProxyHTTPSPortProc */
	APA_GetUseHTTP11OverProxy,	/* fGetUseHTTP11OverProxyProc */
	(void*(*)(NPP))NPN_AWSEmbedInterface,	/* fGetAWSEmbedInterfaceProc */
	NPN_LockStream,	/* fLockStreamProc */
	NPN_UnlockStream,	/* fUnlockStreamProc */
	NPN_SetTimer,	/* fSetTimerProc */
	NPN_KillTimer,	/* fKillTimerProc */
	NPN_GetClassUserData,	/* fGetClassUserData */
	APA_FindFont,	/* fFindFontProc */
#ifdef SLIM_CONFIG_USE_MEDIA
	APA_FillRect,	/* fFillRectProc */
#endif /* SLIM_CONFIG_USE_MEDIA */
};

/* plug-in API */

SLIM_PRIVATE SLIM_ROM NPNetscapeFuncs cSlim_NPNFuncs = {
	sizeof(NPNetscapeFuncs),
	(0 << 8) | 9,	/* Ugh!: version */
	NPN_GetURL,
	NPN_PostURL,
	NPN_RequestRead,
	NPN_NewStream,
    NPN_Write,
    NPN_DestroyStream,
    NPN_Status,
    NPN_UserAgent,
    NPN_MemAlloc,
    NPN_MemFree,
    NPN_MemFlush,
    NPN_ReloadPlugins,
    NPN_GetJavaEnv,
    NPN_GetJavaPeer,
    NPN_GetURLNotify,
    NPN_PostURLNotify,
    NPN_GetValue,
    NPN_SetValue,
    NPN_InvalidateRect,
    NPN_InvalidateRegion,
    NPN_ForceRedraw,
};

void
NSPlugin_SetFuncTables(TNSPlugin *self)
{
	self->fNPNFuncTable = (slim_opaque)&cSlim_NPNFuncs;
	self->fNPNF3FuncTable = (slim_opaque)&cSlim_NPNF3Funcs;
}
