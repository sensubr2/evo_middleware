#ifndef _ARA_TEST_FILE_DB_H_
#define _ARA_TEST_FILE_DB_H_

PUBFUNC void ARATest_FileDbInit(void);
PUBFUNC void ARATest_FcbHandleInit(void);
PUBFUNC void ARATest_AddFcbToList(void);
PUBFUNC void ARATest_FdCheck(void);
PUBFUNC void ARATest_RemoveFcbFromList(void);
PUBFUNC void ARATest_ReleaseFCBHandle(void);
PUBFUNC void ARATest_GetFreeDescriptor(void);
PUBFUNC void ARATest_SetDescriptorFree(void);
#endif