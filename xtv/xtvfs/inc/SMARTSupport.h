/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  \*****************************************************************************/


#ifndef _SMART_SUPPORT_H_
#define _SMART_SUPPORT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS  XHddLowTestExecuteOnDiskPassThrough (
		int				ppartno,
		int					test,
		void				*inParams,
		void				*outParams,
		XHddLowTestCallback	callback
		);
		
XTVFSSTATUS  XHddLowTestAbortPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						*result		/* out, result code, XHddTest_AbortResult */
		);

XTVFSSTATUS XHddLowTestAbortAsynchPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						test_id,	/* in, test ID, XHddTest_TestType */
		int						*abortResult,/* in, pointer received from XTVFS_TestAbortAsynch, filled with the abort result 
								                 (i.e. one of the values of XHddTest_AbortResult) */
		XHddLowTestAbortCallback callback    /* function to be called on abort end */
		);

XSTATUS  GetSMARTAttributes(
    char *pBuf /* out, Buffer containing smart attributes */
    );

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
void test_time_out(int short_timeout);
#endif

#endif /* _SMART_SUPPORT_H_ */
