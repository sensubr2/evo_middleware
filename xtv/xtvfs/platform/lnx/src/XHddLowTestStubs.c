
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "SMARTSupport.h"

XTVFSSTATUS  XHddLowTestExecuteOnDiskPassThrough (
		int				ppartno,
		int					test,
		void				*inParams,
		void				*outParams,
		XHddLowTestCallback	callback
		)
{
	return X_ERROR;
}

XTVFSSTATUS  XHddLowTestAbortPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						*result		/* out, result code, XHddTest_AbortResult */
		)
{
	return X_ERROR;
}

XTVFSSTATUS XHddLowTestAbortAsynchPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						test_id,	/* in, test ID, XHddTest_TestType */
		int						*abortResult,/* in, pointer received from XTVFS_TestAbortAsynch, filled with the abort result 
								                 (i.e. one of the values of XHddTest_AbortResult) */
		XHddLowTestAbortCallback callback    /* function to be called on abort end */
		)
{
	return X_ERROR;
}


