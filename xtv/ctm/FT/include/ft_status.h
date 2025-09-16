#ifndef __FT_STATUS_H__
#define __FT_STATUS_H__

typedef enum _FT_STATUS {
	FT_OK = 0,
	FT_ERROR,
	FT_INTERNAL,
	FT_NOT_IMPLEMENTED,
	FT_HANDLE_NOT_FOUND,
	FT_OBJ_POOL_IS_FULL,
	FT_OBJ_NOT_FOUND,
	FT_OBJ_ALREADY_OPEN,
	FT_TRANSFER_ERROR,
	FT_EVENT_REG_ERROR
} FT_STATUS;

#define CHECK_FT_STATUS(st) \
    do { FT_STATUS s = st; if (FT_OK != s) return s;} while(0)


#endif
