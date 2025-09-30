#ifndef __CASM_OTT_H__
#define __CASM_OTT_H__



#define MAX_CA_SESSIONS (10)
#define CASM_INVALID_SESSION_HANDLE (0xFFFF)
#define MAX_SIZE_OF_ECM_DATA_ADDITIONAL_DESC (40)

typedef struct _ca_session_
{
    TAG  connection;
    ULONG SessionHandle;
}CA_SESSION;

void InitializeCASessions(void);
void ActionCreateCASession(void *payload);
CA_SESSION* AllocNewCASession(TAG connection);
void ActionCloseCASession(void* payload);
void ActionProcessECMData(void* payload);
void CloseCASession (TAG  connection);
void CreateCASession (TAG  connection, TAG  shared_xconnection, UBYTE session_type);

#endif /*__CASM_OTT_H__*/

