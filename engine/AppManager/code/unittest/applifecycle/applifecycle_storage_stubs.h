typedef struct _STORAGE_STUB_FLAGS
{
uint32_t SYSTEMSTRING_GetByteLength;
uint8_t* SYSTEMSTRING_GetBytes;
}STORAGE_STUB_FLAGS;

void updateStorageStubFlags(STORAGE_STUB_FLAGS flags);

