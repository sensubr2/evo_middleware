#ifndef KEYSTORE_H
#define KEYSTORE_H

void Key_Log_AddKeyToList(ULONG keyval);
void Key_Log_FlushKeysToSock(LONG sockfd);
void Key_Log_ClearKeyList(void);
void Key_Log_PrintKeyList(void);
BOOLEAN Key_Log_MatchLastNKeys(ULONG *keyarr, USHORT len);

#endif /*KEYSTORE_H*/

