#include <SsfMngr/VerifierAdapter.h>

/************************************************************************/
/* Only for TDMB projects                                               */
/* The card ID is set when AMS is initializing,                         */
/* and not dynamically asking verifier.                                 */
/************************************************************************/


/************************************************************************/
/* Get Instance                                                         */
/************************************************************************/
VerifierAdapter* VerifierAdapter::GetInstance()
{
	static VerifierAdapter VerAdapter;
	return &VerAdapter;
}

/************************************************************************/
/* Get Card ID                                                          */
/************************************************************************/
long VerifierAdapter::GetCardId()
{
	return _UniqueId;
}







