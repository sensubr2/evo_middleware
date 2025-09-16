#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE
#define _CRT_SECURE_NO_DEPRECATE

#include <string.h>
#include "ImpExpAdapter.hpp"
#include "FixedSizeAllocator.hpp"
#include "FixedSizeAllocator.cpp"
#include "BitMap.cpp"
#include "config.h"

using namespace NDS_NS;

#ifndef _MSC_VER
#pragma instantiate PropertyBag<IMPEXP_HANDLE, ImpExpSession*, IMPEXP_SESSION_TABLE_SIZE>
#endif


ImpExp* ImpExp::getInstance()
{
	static ImpExp ie;
	return &ie;
}


#ifndef PDL_ITERATION2
/* Dummy callback that does nothing. Empty implementation because
ImpExp will crash on a NULL callback.

This API is used only by PDLSM, and is about to be removed.
This temporary patch is for I3. */
#ifndef PDL_ITERATION2
void ImpExpSessionCallback(IMPEXP_HANDLE handle,
						   IMPEXP_SESSION_CALLBACK_EVENT event,
						   XSTATUS stat,
						   void* tag)
{ }
#endif /* not PDL_ITERATION2 */

#endif

bool ImpExp::createSession(XPROGRAM_ID progID,
							CTM_SESSION_HANDLE ctmSessionHandle,
						   ImpExpListener* listener,
						   ImpExpSession** session)
{
	//call IMPEXP interface to start session, and get a handle.
	IMPEXP_HANDLE handle;
#ifdef PDL_ITERATION2
	/* Retain calls to I2 ImpExp API for MOR. */
	CHECK_XSTATUS_AND_RETURN(!IMPEXP_SessionStart(progID, &handle), false);
#else
	/* ImpExp API has changed for I3 */
	CHECK_XSTATUS_AND_RETURN(!IMPEXP_SessionStart(progID, ImpExpSessionCallback, XNULL, &handle), false);
#endif /* PDL_ITERATION2 */
	return createSessionObject(handle, progID, ctmSessionHandle, listener, session);
}

bool ImpExp::getSession(IMPEXP_HANDLE handle,
						ImpExpSession** session,
						CTM_SESSION_HANDLE ctmSessionHandle)
{
	//look for the session in the pool	
	ImpExpSession* s;
    if (sessions.getProperty(handle, s)) {
        *session = s;
        return true;
    } else {
        return createSessionObject(handle, 0, ctmSessionHandle, (NDS_NS::ImpExpListener *)NULL, session);
    }
}

bool ImpExp::createSessionObject(IMPEXP_HANDLE handle, 
                                 XPROGRAM_ID progID,
								 CTM_SESSION_HANDLE ctmSessionHandle,
                                 ImpExpListener* listener,
                                 ImpExpSession** session) {

     ImpExpSession* s = new ImpExpSession(handle, progID, ctmSessionHandle, listener);
     CHECK_STATUS_AND_RETURN(!s,false);
     sessions.setProperty(handle, s);
     *session = s;
     return true;
}


bool ImpExp::releaseSession(ImpExpSession* session) 
{	
	IMPEXP_HANDLE handle = 0;
	CHECK_STATUS_AND_RETURN(!session->getSessionHandle(&handle), false);

	sessions.clear(handle);

	delete session;

	return true;
}

