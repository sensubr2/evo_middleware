/*
	peer_file.cpp
	Copyright(c) 2005-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  peer_file.cpp
///
/// @brief  Implementation of file peer functions
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include <windows.h>

#include <slim/libcore.h>

#define toPlatformCharset(f) (TCHAR*)(f)

static slim_char *
alloc_file_name(slim_char *in_fname)
{
	slim_char *fname, *s;
	fname = (slim_char *)malloc(strlen((char *)in_fname) + 1);
	if (fname == slim_nil)
		return slim_nil;

	if (in_fname[0] == '/')
		in_fname++;
	for (s = fname; *in_fname ; in_fname++, s++){
		if (*in_fname == '|')
			*s = ':';
		else if (*in_fname == '/')
			*s = '\\';
		else
			*s = *in_fname;
	}
	*s = '\0';
	return fname;
}

/* win32-path to SLIM-path */
static char *
reverse_alloc_file_name(char *in_fname)
{
	char *fname, *s;
	fname = (char *)malloc(strlen(in_fname) + 5);
	if (fname == slim_nil)
		return slim_nil;

	fname[0] = '/';
	for (s = fname + 1; *in_fname ; in_fname++, s++){
		if (*in_fname == '\\')
			*s = '/';
		else
			*s = *in_fname;
	}
	*s = '\0';
	return fname;
}

extern "C"
slim_int
slimFileOpenPeer(slim_char *in_fname, slim_int in_flag)
{
	slim_char *fname;
	HANDLE hfile;
	slim_int access, create, share;

	fname = alloc_file_name(in_fname);
	if (fname == slim_nil)
		return -1;

	access = 0;
	create = 0;
	if (in_flag & SLIM_STREAM_READ)
		access |= GENERIC_READ;
	if (in_flag & SLIM_STREAM_WRITE)
		access |= GENERIC_WRITE;
	switch (in_flag & (SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE)) {
	case 0:
		create = OPEN_EXISTING;
		break;
	case SLIM_STREAM_CREATE:
		create = OPEN_ALWAYS;
		break;
	case SLIM_STREAM_TRUNCATE:
		create = TRUNCATE_EXISTING;
		break;
	case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE:
		create = CREATE_ALWAYS;
		break;
	case SLIM_STREAM_CREATE | SLIM_STREAM_EXCLUSIVE:
	case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE:
		create = CREATE_NEW;
		break;
	default:
		create = 0;
		break;
	}
	if ((access == GENERIC_READ) && (create == OPEN_EXISTING))
		share = FILE_SHARE_READ;
	else
		share = 0;

	hfile = CreateFile(toPlatformCharset(fname), access, share, NULL, create, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hfile == INVALID_HANDLE_VALUE) {
//		TRACE("slimFileOpenPeer: cannot open file: %s", fname);
		free(fname);
		return -1;
	}
	free(fname);
	return (slim_int)hfile;
}

extern "C"
void
slimFileClosePeer(slim_int in_desc)
{
	CloseHandle((HANDLE)in_desc);
}

extern "C"
slim_int
slimFileReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
	DWORD nread;

	if (!ReadFile((HANDLE)in_desc, out_buf, (DWORD)in_len, &nread, NULL))
		return -1;
	return (slim_int)nread;
}

extern "C"
slim_int
slimFileWritePeer(slim_int in_desc, void *in_buf, slim_int in_len)
{
	DWORD nwritten;

	if (!WriteFile((HANDLE)in_desc, in_buf, (DWORD)in_len, &nwritten, NULL))
		return -1;
	return (slim_int)nwritten;
}

extern "C"
slim_int
slimFileSeekPeer(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
	DWORD method, offset;

	switch (in_origin) {
	case SLIM_SEEK_END:
		method = FILE_END;
		break;
	case SLIM_SEEK_CUR:
		method = FILE_CURRENT;
		break;
	case SLIM_SEEK_SET:
	default:
		method = FILE_BEGIN;
		break;
	}

	offset = SetFilePointer((HANDLE)in_desc, (LONG)in_offset, NULL, method);
	if (offset == 0xFFFFFFFF)
		return -1;
	return (slim_int)offset;
}

extern "C"
slim_int
slimFileDeletePeer(slim_char *in_fname)
{
	slim_char *fname;

	fname = alloc_file_name(in_fname);
	if (fname == slim_nil)
		return -1;

	if (DeleteFile(toPlatformCharset(fname)) == 0) {
	  	free(fname);
		return -1;
	} else {
		free(fname);
		return SLIM_E_OK;
	}
}

#ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER

#include <direct.h>
#include <io.h>
#include <sys/types.h>
#include <sys/stat.h>

slim_int
slimFileSystemGetCWDPeer(void *out_path, slim_int in_buf_len)
{
	char *path;
	if(!_getcwd((char *)out_path, in_buf_len))
		return -1;
	path = reverse_alloc_file_name((char *)out_path);
	if(!path)
		return -1;
	strcpy((char *)out_path, path);
	free(path);
	return 0;
}

slim_int
slimFileSystemChDirPeer(slim_char *in_path)
{
	slim_char *path;
	slim_int err;
	path = alloc_file_name(in_path);
	if(!path)
		return -1;
	err = _chdir((char *)path);
	free(path);
	return err;
}

struct FindContext {
	long handle;
	struct _finddata_t info;
	bool is_first;
	slim_dirent dirent;
	char *path;
};

slim_int
slimFileSystemOpenDirPeer(slim_char *in_path)
{
	char *path, *ptr;
	DWORD attr;
	int len;

	path = (char *)alloc_file_name(in_path);
	if(!path)
		return -1;

	attr = GetFileAttributes(path);
	if(attr == 0xFFFFFFFF
	   || !(attr & FILE_ATTRIBUTE_DIRECTORY))
		goto err_exit;
	
	len = strlen((char *)path);
	ptr = (char *)realloc(path, len + 6);
	if(!ptr)
		goto err_exit;

	path = ptr;
	ptr += len;
	if(path[len -1] != '\\'){
		*ptr++ = '\\';
	}
	memcpy(ptr, "*.*", 4);
	
	struct FindContext *ctx;
	ctx = (struct FindContext *)malloc(sizeof(struct FindContext));
	if(!ctx)
		goto err_exit;
	ctx->path = path;
	ctx->handle = _findfirst(ctx->path, &ctx->info);
	if(ctx->handle == -1){
		free(ctx);
		goto err_exit;
	}
	ctx->is_first = true;
	return (slim_int)ctx;

err_exit:
	free(path);
	return -1;

}

slim_dirent *
slimFileSystemReadDirPeer(slim_int in_desc)
{
	struct FindContext *ctx = (struct FindContext *)in_desc;
	if(ctx->is_first){
		ctx->is_first = false;
	}else{
		if(_findnext(ctx->handle, &ctx->info) == -1)
			return slim_nil;
	}
	ctx->dirent.fName = (slim_char *)ctx->info.name;
	return &ctx->dirent;
}

void
slimFileSystemRewindDirPeer(slim_int in_desc)
{
	struct FindContext *ctx = (struct FindContext *)in_desc;
	_findclose(ctx->handle);
	ctx->handle = _findfirst(ctx->path, &ctx->info);
	ctx->is_first = true;
}

void
slimFileSystemCloseDirPeer(slim_int in_desc)
{
	struct FindContext *ctx = (struct FindContext *)in_desc;
	_findclose(ctx->handle);
	free(ctx->path);
	free(ctx);
}

slim_int
slimFileSystemStatPeer(slim_char *in_path, slim_stat *out_stat)
{
	int err;
	struct _stat st;
	char *path;

	path = (char *)alloc_file_name(in_path);

	err = _stat(path, &st);
	free(path);
	if(err == -1)
		return -1;
	
	out_stat->fMode = SLIM_FLAG_NONE;
	out_stat->fMode |= (st.st_mode & _S_IFDIR) ? SLIM_STAT_IFDIR : SLIM_FLAG_NONE;
	out_stat->fMode |= (st.st_mode & _S_IFREG) ? SLIM_STAT_IFREG : SLIM_FLAG_NONE;
	out_stat->fMode |= (st.st_mode & _S_IREAD) ? SLIM_STAT_IRUSR : SLIM_FLAG_NONE;
	out_stat->fMode |= (st.st_mode & _S_IWRITE) ? SLIM_STAT_IWUSR : SLIM_FLAG_NONE;
	out_stat->fMode |= (st.st_mode & _S_IEXEC) ? SLIM_STAT_IXUSR : SLIM_FLAG_NONE;

	out_stat->fSize = (slim_int)st.st_size;
	return 0;
}


slim_int
slimFileSystemMkDirPeer(slim_char *in_path)
{
	char *path;
	int err;
	path = (char *)alloc_file_name(in_path);
	err = _mkdir(path);
	free(path);
	if(err == 0)
		return 0;
	return -1;
}

slim_int
slimFileSystemRmDirPeer(slim_char *in_path)
{
	char *path;
	int err;
	path = (char *)alloc_file_name(in_path);
	err = _rmdir(path);
	free(path);
	if(err == 0)
		return 0;
	return -1;
}

#endif // SLIM_CONFIG_ENABLE_FILESYSTEM_PEER
