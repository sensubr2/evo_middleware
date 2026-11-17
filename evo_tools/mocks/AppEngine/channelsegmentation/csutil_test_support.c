/* Isolate the real utility implementation from the CSUTIL mocks used by other suites. */
#define CSUTIL_GetFileData CSUTIL_Test_GetFileData
#define CSUTIL_ReadFileHeader CSUTIL_Test_ReadFileHeader
#define CSUTIL_GetCampaignFileHeader CSUTIL_Test_GetCampaignFileHeader
#define CSUTIL_CreateFileStoragePath CSUTIL_Test_CreateFileStoragePath
#define APPBASE_OFSOpen CSUTIL_Test_OFSOpen
#define APPBASE_OFSRead CSUTIL_Test_OFSRead
#define APPBASE_OFSClose CSUTIL_Test_OFSClose
#define APPBASE_Malloc CSUTIL_Test_Malloc
#define APPBASE_Free CSUTIL_Test_Free

#include "../../../../engine/AppEngine/code/channelsegmentation/code/csutil.c"
