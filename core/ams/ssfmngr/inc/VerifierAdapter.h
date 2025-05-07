#ifndef SSF_VERIFIER_H
#define SSF_VERIFIER_H

/************************************************************************/
/* This class was separated from ssfadapter, in order                   */
/* to support n3t009 calls in different projects                        */
/************************************************************************/

class VerifierAdapter{
public:
	static VerifierAdapter*  GetInstance();
	long GetCardId();
	//This func should be called only on TDMB project
	void SetCardId(long id) {_UniqueId = id;}

private:
	VerifierAdapter(){}
	long _UniqueId;
};


#endif

