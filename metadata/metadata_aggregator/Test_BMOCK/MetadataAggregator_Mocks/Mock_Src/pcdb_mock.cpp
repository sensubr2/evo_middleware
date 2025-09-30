
#include "stdafx.h"

#include "pcdbif.h"

XSTATUS PCDB_Init ( void )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_Term ( void )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_Run ( void )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_RegisterClient(PCDB_CLIENT *pClient,PCDB_CLIENT_HANDLE *pClient_handle )
{
	//MOCK(2,(IN_PTR(pClient),IN_PTR(pClient_handle)));
	MOCK(2,(IGN(pClient), IGN(pClient_handle)));
	*pClient_handle = 50;
	return XSTATUS_OK;
}

XSTATUS PCDB_UnRegisterClient (const PCDB_CLIENT_HANDLE client_handle )
{
	MOCK(1,(IN(client_handle)));
	return XSTATUS_OK;
}
XSTATUS PCDB_EnterMode( XSYSTEM_MODE_BITMASK       mode,
                        XSYSTEM_MODE_ACTION        action,
                        XINIT_CHANGE_MODE_CALLBACK cb,
                        XULONG                     tag)
{
	//MOCK(4,(IN(mode),IN(action),IN(cb),IN(tag)));

	return XSTATUS_OK;
}

XSTATUS PCDB_IsDBReady (XBOOL *pIs_db_ready)
{
	MOCK(1,(OUT(pIs_db_ready)));
	*pIs_db_ready = XTRUE;
	return XSTATUS_OK;
}




XSTATUS PCDB_ReleaseSession (PCDB_SESSION_HANDLE session_handle)
{
	MOCK(1,(IN(session_handle)));

	return XSTATUS_OK;
}



XSTATUS PCDB_StartSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_SEARCH_PARAM* pSearch_param,
                                _in_ PCDB_CLIENT_USER_DATA user_data )
{
	MOCK(3,(IN(session_handle),IGN(pSearch_param),IGN(user_data)));

	return XSTATUS_OK;
}

XSTATUS PCDB_ValidateParam(PCDB_SEARCH_PARAM*  p_searchParam)
{
	MOCK(1,(IN_PTR(p_searchParam)));
	return XSTATUS_OK;
}

XSTATUS PCDB_CloseSearch (const PCDB_SESSION_HANDLE session_handle )
{
	//MOCK(1,(IN(session_handle)));
	return XSTATUS_OK;
}

XSTATUS PCDB_CreateSession (const PCDB_CLIENT_HANDLE client_handle,
							PCDB_SESSION_HANDLE *pSession_handle )
{
	MOCK(2,(IN(client_handle),OUT(pSession_handle)));
	return XSTATUS_OK;
}

XSTATUS PCDB_StopSearch (const PCDB_SESSION_HANDLE session_handle,
                               PCDB_CLIENT_USER_DATA user_data )
{
	MOCK(2,(IN(session_handle),IN(user_data)));

	return XSTATUS_OK;
}

XSTATUS PCDB_GetResultProgramIds ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ XULONG             retrivel_index,
                                   _in_out_ XULONG*        pNum_elems,
                                   _in_out_ XPROGRAM_ID*   pProgram_ids,
                                   _in_ PCDB_CALLBACK_TYPE eCallBk_type)
{
	MOCK(5,(IN(session_handle),IN(retrivel_index),IGN(pNum_elems),OUT(pProgram_ids),IN(eCallBk_type)));
	return XSTATUS_OK;
}

XSTATUS PCDB_StopRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
	MOCK(3,(IN(session_handle),IN(program_id),IN(eCallBk_type)));
	return XSTATUS_OK;
}


XSTATUS PCDB_GetPropData (   const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XDATA *pData)
{
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),IN_PTR(pData)));
	return XSTATUS_OK;
}

XSTATUS PCDB_GetPropString (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             PCDB_STRING_DATA *pStr)
{
	//MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),IN_PTR(pStr)));
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),IGN(pStr)));
	return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_GetPropLong (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XULONG *pVal )
{
	//MOCK(4,(IN(session_handle)),(IN(program_id)),(IN(prop_num)),(OUT(pVal)));
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),OUT(pVal)));
	return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_GetPropShort (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XUSHORT *pVal )
{
	//MOCK(4,(IN(session_handle)),(IN(program_id)),(IN(prop_num)),(OUT(pVal)));
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),OUT(pVal)));
	return XSTATUS_OK;
}

XSTATUS PCDB_GetPropChar (const PCDB_SESSION_HANDLE session_handle,
                            XPROGRAM_ID program_id,
                            PCDB_PROP prop_num,
                            XUCHAR *pVal )
{
	//MOCK(4,(IN(session_handle)),(IN(program_id)),(IN(prop_num)),(OUT(pVal)));
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),OUT(pVal)));
	return XSTATUS_OK;
}


XSTATUS PCDB_GetPropBool ( const PCDB_SESSION_HANDLE session_handle,
                           XPROGRAM_ID program_id,
                           PCDB_PROP prop_num,
                           XBOOL *pVal )
{
//	MOCK(4,(IN(session_handle)),(IN(program_id)),(IN(prop_num)),(OUT(pVal)));
	MOCK(4,(IN(session_handle),IN(program_id),IN(prop_num),OUT(pVal)));

	return XSTATUS_OK;
}

XSTATUS PCDB_StartRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
	MOCK(3,(IN(session_handle),IN(program_id),IN(eCallBk_type)));

	return XSTATUS_OK;
}