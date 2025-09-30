/*
	nfprofile.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libnf.h>



/* magic number */
#define	SLIM_PROFILE_SIZEOF_HEADER					(4)
#define	SLIM_PROFILE_MAGIC_FILEHEADER		('P')
#define	SLIM_PROFILE_MAGIC_CHECKSUMHEADER	('C')
#define	SLIM_PROFILE_MAGIC_SECTIONHEADER	('S')
#define	SLIM_PROFILE_MAGIC_KEYHEADER		('K')
#define	SLIM_PROFILE_MAGIC_INTEGERHEADER	('i')
#define	SLIM_PROFILE_MAGIC_STRINGHEADER	('s')
#define	SLIM_PROFILE_MAGIC_BINARYHEADER	('b')
#define	SLIM_PROFILE_MAGIC_MULTISTRINGHEADER	('m')
#define	PROFILE_ALIGN(x) (((x) % SLIM_PROFILE_SIZEOF_HEADER) ? ((x) + SLIM_PROFILE_SIZEOF_HEADER - (x) % SLIM_PROFILE_SIZEOF_HEADER) : (x))

/* support functions */
static void TProfile_SetDirtyFlag(TProfile *in_profile, slim_bool in_dirty);
static slim_int slim_format_hex(slim_char *out_buf, slim_int in_n, slim_int sz);

/* section/key manipulation */
static struct TProfileSection_ * ProfileSearchSection(TProfile *in_profile, slim_char *in_section, slim_int in_len);
static struct TProfileKey_ * ProfileSearchKey(struct TProfileSection_ *in_section, slim_char *in_key);
static struct TProfileSection_ * ProfileNewSectionSS(TProfile *in_profile, struct TProfileSection_ *in_parent, slim_char *in_section, slim_int in_len);
static struct TProfileSection_ * ProfileNewSectionTS(TProfile *in_profile, struct TProfileSection_ *in_parent, TString in_section);
static struct TProfileKey_ * ProfileNewKeySS(TProfile *in_profile, struct TProfileSection_ *in_section, slim_char *in_key, slim_int in_len);
static struct TProfileKey_ * ProfileNewKeyTS(TProfile *in_profile, struct TProfileSection_ *in_section, TString in_key);
static slim_int Profile_GetDataSize(struct TProfileKey_ *in_key);

/* de/serializer */
static slim_bool ProfileLoad_Integer(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, slim_int *out_value, slim_int *out_read, slim_byte *header);
static slim_bool ProfileLoad_String(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, TString *out_value, slim_int *out_read, slim_byte *header);
static slim_bool ProfileLoad_Binary(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, slim_vhandle *out_value, slim_int *out_read, slim_byte *header);
static slim_bool ProfileLoad_MultiString(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, struct TMultiString_ *out_value, slim_int *out_read, slim_byte *header);
static slim_bool ProfileSave_Integer(TProfile *in_profile, slim_opaque in_fd, slim_int in_value, unsigned long *out_cksum);
static slim_bool ProfileSave_String(TProfile *in_profile, slim_opaque in_fd, TString in_value, unsigned long *out_cksum);
static slim_bool ProfileSave_Binary(TProfile *in_profile, slim_opaque in_fd, slim_vhandle in_value, slim_int in_size, unsigned long *out_cksum);
static slim_bool ProfileSave_MultiString(TProfile *in_profile, slim_opaque in_fd, struct TMultiString_ *in_value, slim_int in_keysize, unsigned long *out_cksum);

/* checksum support */
static slim_int ProfileWriteFile(TProfile *in_profile, slim_opaque fd, slim_char *buf, slim_int sz, unsigned long *out_cksum);
static int ProfileChecksum(slim_char *in_buf, slim_int in_len, unsigned long *out_cksum);

#undef PROFILE_DEFAULT_OPENFILEPROC
#undef PROFILE_DEFAULT_CLOSEFILEPROC
#undef PROFILE_DEFAULT_WRITEFILEPROC
#undef PROFILE_DEFAULT_READFILEPROC

#define PROFILE_DEFAULT_OPENFILEPROC slimBufferFileOpen
#define PROFILE_DEFAULT_CLOSEFILEPROC slimBufferFileClose
#define PROFILE_DEFAULT_WRITEFILEPROC slimBufferFileWrite
#define PROFILE_DEFAULT_READFILEPROC slimBufferFileRead

enum {
	SLIM_NORMAL_DESCRIPTOR,
	SLIM_BUFFERING_READ_ONLY_DESCRIPTOR,
	SLIM_BUFFERING_WRITE_ONLY_DESCRIPTOR
};


#ifdef SLIM_CONFIG_BUFFER_TEST
#define TFILE_PAGE_SIZE 4
#else
#define TFILE_PAGE_SIZE 1024
#endif


typedef struct iTBufferingFile_ **TBufferingFile;
typedef struct iTFileDescriptor_ **TFileDescriptor;

typedef struct iTBufferingFile_ iTBufferingFile;

/*
 * We should separate this structure future.
 * fDirty is only used in WriteOnly
 */
struct iTBufferingFile_ {
	slim_bool fDirty;
	slim_int fCurOffset;
	slim_int fReadSize;
	slim_int fBaseDesc;
	slim_byte fBuffer[TFILE_PAGE_SIZE];
};

typedef union TConcreteDescriptor_ TConcreteDescriptor; 
union TConcreteDescriptor_ {
	slim_int fNormal;
	TBufferingFile fBuffering;
};

typedef struct iTFileDescriptor_ iTFileDescriptor;
struct iTFileDescriptor_{
	slim_int fType;
	TConcreteDescriptor uDesc;
};

#define BufferingFile_New0() ((TBufferingFile)slim_handle_alloc(sizeof(iTBufferingFile)))
#define TBufferingFile_Delete0(self) (slim_handle_free((slim_handle)self))
#define TBufferingFile_Lock(self) ((iTBufferingFile *)slim_handle_lock((slim_handle)(self))) 
#define TBufferingFile_Locate(self) ((iTBufferingFile *)slim_handle_locate((slim_handle)(self))) 
#define TBufferingFile_Unlock(self) (slim_handle_unlock((slim_handle)(self))) 
#define TBufferingFile_Unlocate(self) (slim_handle_unlocate((slim_handle)(self))) 
#define TBufferingFile_IsDirty(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBufferingFile, fDirty)))
#define TBufferingFile_CurOffset(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBufferingFile, fCurOffset)))
#define TBufferingFile_BaseDesc(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBufferingFile, fBaseDesc)))
#define TBufferingFile_Buffer(self) ((slim_byte*)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBufferingFile, fBuffer)))

#define FileDescriptor_New0() ((TFileDescriptor)slim_handle_alloc(sizeof(iTFileDescriptor)))
#define TFileDescriptor_Delete0(self) (slim_handle_free((slim_handle)self))
#define TFileDescriptor_Lock(self) ((iTFileDescriptor *)slim_handle_lock((slim_handle)(self))) 
#define TFileDescriptor_Locate(self) ((iTFileDescriptor *)slim_handle_locate((slim_handle)(self))) 
#define TFileDescriptor_Unlock(self) (slim_handle_unlock((slim_handle)(self))) 
#define TFileDescriptor_Unlocate(self) (slim_handle_unlocate((slim_handle)(self))) 
#define TFileDescriptor_Type(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTFileDescriptor, fType)))

#define TFileDescriptor_BufferingLock(self) TBufferingFile_Lock(TFileDescriptor_BufferingDesc(self))
#define TFileDescriptor_BufferingUnlock(self) TBufferingFile_Unlock(TFileDescriptor_BufferingDesc(self))
#define TFileDescriptor_BufferingLocate(self) TBufferingFile_Locate(TFileDescriptor_BufferingDesc(self))
#define TFileDescriptor_BufferingUnlocate(self) TBufferingFile_Unlocate(TFileDescriptor_BufferingDesc(self))

#define iTBufferingFile_InPage_Write(iobj, len) (((iobj)->fCurOffset >= 0) && (((iobj)->fCurOffset + len) <= TFILE_PAGE_SIZE))
#define iTBufferingFile_ReadBufReady(iobj)  (((iobj)->fCurOffset >=0) && ((iobj)->fReadSize > 0))

#define iTBufferingFile_InPage_Read(iobj, len) (iTBufferingFile_ReadBufReady(iobj) && (((iobj)->fCurOffset + len) <= iobj->fReadSize))

static void
iTBufferingFile_Init(iTBufferingFile *self, slim_int in_desc)
{
	self->fDirty = slim_false;
	self->fCurOffset = -1;
	self->fBaseDesc = in_desc;
}


static void
iTBufferingFile_TidyReadBuffer(iTBufferingFile *self)
{
	SLIM_ASSERT(!self->fDirty);
	self->fCurOffset = -1;
	self->fReadSize = -1;
}


static void
iTBufferingFile_TidyWriteBuffer(iTBufferingFile *self)
{
	self->fCurOffset = 0;
	self->fDirty = slim_false;
}

static TBufferingFile
BufferingFile_New(slim_int in_desc)
{
	TBufferingFile obj;
	iTBufferingFile *iobj;
	
	obj = BufferingFile_New0();
	if(!obj)
		return slim_nil;

	iobj = TBufferingFile_Locate(obj);
	iTBufferingFile_Init(iobj, in_desc);
	TBufferingFile_Unlocate(obj);
	return obj;
}

/* should I flush? */
static void
TBufferingFile_Delete(TBufferingFile in_bfile)
{
	TBufferingFile_Delete0(in_bfile);
}

static void
iTBufferingFile_WriteToBuffer(iTBufferingFile *self, void* in_buf, slim_int in_len)
{
	SLIM_ASSERT(iTBufferingFile_InPage_Write(self, in_len));
	slim_memcpy(self->fBuffer+self->fCurOffset, in_buf, in_len);
	self->fCurOffset += in_len;
	self->fDirty = slim_true;
}

static slim_bool
iTBufferingFile_Flush(iTBufferingFile *self)
{
	slim_int res;
	if(!self->fDirty)
		return slim_true;
	SLIM_LOG_FUNCENTER(File, Write, self->fBaseDesc, ("size=%d", self->fCurOffset));
	res = slimFileWritePeer(self->fBaseDesc, self->fBuffer, self->fCurOffset);
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	if(res != self->fCurOffset){
		SLIM_ASSERT_MSG(slim_false, "flushing fail! can't handle correctly");
		iTBufferingFile_TidyWriteBuffer(self);
		return slim_false;
	}
	iTBufferingFile_TidyWriteBuffer(self);
	return slim_true;
}

static slim_int
iTBufferingFile_Write(iTBufferingFile *self, void* in_buf, slim_int in_len)
{
	slim_int result;
	if(self->fCurOffset == -1){
		iTBufferingFile_TidyWriteBuffer(self);
	}
	if(in_len > TFILE_PAGE_SIZE){
		iTBufferingFile_Flush(self);
		SLIM_LOG_FUNCENTER(File, Write, self->fBaseDesc, ("size=%d", in_len));
		result = slimFileWritePeer(self->fBaseDesc, in_buf, in_len);
		SLIM_LOG_FUNCEXIT(("ret=%d", result));
		return result;
	}

	if(!iTBufferingFile_InPage_Write(self, in_len)){
		iTBufferingFile_Flush(self);
	}

	SLIM_ASSERT(iTBufferingFile_InPage_Write(self, in_len));
	iTBufferingFile_WriteToBuffer(self, in_buf, in_len);
	return in_len;
}

static void
iTBufferingFile_ReadFromBuffer(iTBufferingFile *self, void* out_buf, slim_int in_len)
{
	SLIM_ASSERT(iTBufferingFile_InPage_Read(self, in_len));
	slim_memcpy(out_buf, self->fBuffer + self->fCurOffset, in_len);
	self->fCurOffset += in_len;
	if(self->fCurOffset == self->fReadSize)
		iTBufferingFile_TidyReadBuffer(self);
}


static slim_int
iTBufferingFile_ReadPage(iTBufferingFile *self, slim_int in_len)
{
	SLIM_ASSERT(self->fCurOffset == -1 && in_len < TFILE_PAGE_SIZE);
	SLIM_LOG_FUNCENTER(File, Read, self->fBaseDesc, ("size=%d", TFILE_PAGE_SIZE));
	self->fReadSize = slimFileReadPeer(self->fBaseDesc, self->fBuffer, TFILE_PAGE_SIZE);
	SLIM_LOG_FUNCEXIT(("ret=%d", self->fReadSize));
	self->fCurOffset = 0;
	return self->fReadSize;
}


static slim_int
iTBufferingFile_ReadRestOfBuffer(iTBufferingFile *self, void *out_buf)
{
	slim_int rest_size;
	SLIM_ASSERT((self->fCurOffset >= 0) && (self->fReadSize - self->fCurOffset >= 0));
	rest_size = self->fReadSize - self->fCurOffset;
	if(rest_size > 0)
		slim_memcpy(out_buf, self->fBuffer + self->fCurOffset, rest_size);

	iTBufferingFile_TidyReadBuffer(self);
	return rest_size;
}

static slim_int
iTBufferingFile_Read(iTBufferingFile *self, void* out_buf, slim_int in_len)
{
	slim_int result, rest_len;
	slim_int read;
	slim_byte *dst_buf;

	if(in_len >= TFILE_PAGE_SIZE){
		if(iTBufferingFile_ReadBufReady(self)){
			result = iTBufferingFile_ReadRestOfBuffer(self, out_buf);
		}else {
			result = 0;
		}
		SLIM_ASSERT((in_len-result)>0);
		SLIM_LOG_FUNCENTER(File, Read, self->fBaseDesc, ("size=%d", in_len-result));
		read = slimFileReadPeer(self->fBaseDesc, ((slim_byte*)out_buf)+result, in_len-result);
		SLIM_LOG_FUNCEXIT(("ret=%d", read));
		return result+read;
	}

	if(iTBufferingFile_InPage_Read(self, in_len)){
		iTBufferingFile_ReadFromBuffer(self, out_buf, in_len);
		return in_len;
	}


	rest_len = in_len;
	dst_buf = out_buf;
	if(iTBufferingFile_ReadBufReady(self)){
		result = iTBufferingFile_ReadRestOfBuffer(self, dst_buf);
		rest_len -= result;
		dst_buf += result;
	}

	SLIM_ASSERT(!iTBufferingFile_ReadBufReady(self));
	result = iTBufferingFile_ReadPage(self, in_len);
	if(result != TFILE_PAGE_SIZE){
		if(result >= rest_len ){
			iTBufferingFile_ReadFromBuffer(self, dst_buf, rest_len);
			if(result == rest_len)
				iTBufferingFile_TidyReadBuffer(self);
			return in_len;
		}else if(result > 0 && result <= rest_len){
			iTBufferingFile_ReadFromBuffer(self, dst_buf, result);
			iTBufferingFile_TidyReadBuffer(self);
			rest_len -= result;
			return in_len - rest_len;
		}
		/*can't read */
		iTBufferingFile_TidyReadBuffer(self);
		return (in_len - rest_len);
	}

	SLIM_ASSERT(result == TFILE_PAGE_SIZE);

	iTBufferingFile_ReadFromBuffer(self, dst_buf, rest_len);
	return in_len;
}

static void
iTBufferingFile_CloseReadDesc(iTBufferingFile *self)
{
	SLIM_LOG_FUNCENTER(File, Close, self->fBaseDesc, (""));
	slimFileClosePeer(self->fBaseDesc);
	SLIM_LOG_FUNCEXIT((""));
}

static void
iTBufferingFile_CloseWriteDesc(iTBufferingFile *self)
{
	iTBufferingFile_Flush(self);
	SLIM_LOG_FUNCENTER(File, Close, self->fBaseDesc, (""));
	slimFileClosePeer(self->fBaseDesc);
	SLIM_LOG_FUNCEXIT((""));
}

static TFileDescriptor
FileDescriptor_New(slim_int in_desc,  slim_int in_flag)
{
	TFileDescriptor obj;
	iTFileDescriptor *iobj;
 	slim_bool err = slim_false;	

	SLIM_ENTER(FileDescriptor_New);
	
	obj = FileDescriptor_New0();
	if(!obj)
		return slim_nil;

	switch(in_flag){
		case SLIM_STREAM_READ:
			iobj = TFileDescriptor_Lock(obj);
			iobj->fType = SLIM_BUFFERING_READ_ONLY_DESCRIPTOR;
			iobj->uDesc.fBuffering =  BufferingFile_New(in_desc);
			if (iobj->uDesc.fBuffering == slim_nil)
				err = slim_true;
			TFileDescriptor_Unlock(obj);
			break;
		case SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE:
			iobj = TFileDescriptor_Lock(obj);
			iobj->fType = SLIM_BUFFERING_WRITE_ONLY_DESCRIPTOR;
			iobj->uDesc.fBuffering =  BufferingFile_New(in_desc);
			if (iobj->uDesc.fBuffering == slim_nil)
				err = slim_true;
			TFileDescriptor_Unlock(obj);
			break;
		default:
			iobj = TFileDescriptor_Lock(obj);
			iobj->fType = SLIM_NORMAL_DESCRIPTOR;
			iobj->uDesc.fNormal = in_desc;
			TFileDescriptor_Unlock(obj);
		break;
	}
	if (err) {
		TFileDescriptor_Delete0(obj);
		return slim_nil;
	}
	return obj;
}

static void
TFileDescriptor_Delete(TFileDescriptor in_desc)
{
	iTFileDescriptor *iobj;
	switch(TFileDescriptor_Type(in_desc)){
	case SLIM_NORMAL_DESCRIPTOR:
		TFileDescriptor_Delete0(in_desc);
		break;
	case SLIM_BUFFERING_READ_ONLY_DESCRIPTOR:
		iobj = TFileDescriptor_Lock(in_desc);
		TBufferingFile_Delete(iobj->uDesc.fBuffering);
		TFileDescriptor_Unlock(in_desc);
		TFileDescriptor_Delete0(in_desc);
		break;
	case SLIM_BUFFERING_WRITE_ONLY_DESCRIPTOR:
		iobj = TFileDescriptor_Lock(in_desc);
		TBufferingFile_Delete(iobj->uDesc.fBuffering);
		TFileDescriptor_Unlock(in_desc);
		TFileDescriptor_Delete0(in_desc);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TFileDescriptor_NormalDesc(TFileDescriptor self)
{
	slim_int ret;
	iTFileDescriptor *iself;
	iself = TFileDescriptor_Locate(self);
	ret = iself->uDesc.fNormal;
	TFileDescriptor_Unlocate(self);
	return ret;
}

static TBufferingFile
TFileDescriptor_BufferingDesc(TFileDescriptor self)
{
	TBufferingFile ret;
	iTFileDescriptor *iself;
	iself = TFileDescriptor_Locate(self);
	ret = iself->uDesc.fBuffering;
	TFileDescriptor_Unlocate(self);
	return ret;
}

slim_opaque
slimBufferFileOpen(slim_char *in_fname, slim_int in_flag)
{
	slim_int desc;
	TFileDescriptor obj;
	SLIM_LOG_FUNCENTER(File, Open, 0, ("%s flag=0x%08x", in_fname, in_flag));
	desc = slimFileOpenPeer(in_fname, in_flag);
	SLIM_LOG_FUNCEXIT(("ret=%d", desc));
	if(desc == -1)
		return (slim_opaque)-1;
	obj = FileDescriptor_New(desc, in_flag);
	if(!obj){
		SLIM_LOG_FUNCENTER(File, Close, desc, (""));
		slimFileClosePeer(desc);
		SLIM_LOG_FUNCEXIT((""));
		return (slim_opaque)-1;
	}
	return (slim_opaque)obj;
}

void
slimBufferFileClose(slim_opaque in_desc)
{
	TFileDescriptor obj = (TFileDescriptor)in_desc;
	iTBufferingFile *ibuf_obj;
	switch(TFileDescriptor_Type(obj)){
	case SLIM_NORMAL_DESCRIPTOR:
		SLIM_LOG_FUNCENTER(File, Close, TFileDescriptor_NormalDesc(obj), (""));
		slimFileClosePeer(TFileDescriptor_NormalDesc(obj));
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_BUFFERING_READ_ONLY_DESCRIPTOR:
		ibuf_obj = TFileDescriptor_BufferingLock(obj);
		iTBufferingFile_CloseReadDesc(ibuf_obj);
		TFileDescriptor_BufferingUnlock(obj);
		break;
	case SLIM_BUFFERING_WRITE_ONLY_DESCRIPTOR:
		ibuf_obj = TFileDescriptor_BufferingLock(obj);
		iTBufferingFile_CloseWriteDesc(ibuf_obj);
		TFileDescriptor_BufferingUnlock(obj);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TFileDescriptor_Delete(obj);
}




slim_int
slimBufferFileRead(slim_opaque in_desc, void *out_buf, slim_int in_len)
{
	TFileDescriptor obj = (TFileDescriptor)in_desc;
	slim_int res;
	iTBufferingFile *ibuf_obj;
	switch(TFileDescriptor_Type(obj)){
	case SLIM_NORMAL_DESCRIPTOR:
		SLIM_LOG_FUNCENTER(File, Read, TFileDescriptor_NormalDesc(obj), ("size=%d", in_len));
		res = slimFileReadPeer(TFileDescriptor_NormalDesc(obj), out_buf, in_len);
		SLIM_LOG_FUNCEXIT(("ret=%d", res));
		return res;
		break;
	case SLIM_BUFFERING_READ_ONLY_DESCRIPTOR:
		ibuf_obj = TFileDescriptor_BufferingLock(obj);
		res = iTBufferingFile_Read(ibuf_obj, out_buf, in_len);
		TFileDescriptor_BufferingUnlock(obj);
		return res;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return 0;
}

slim_int
slimBufferFileWrite(slim_opaque in_desc, void *in_buf, slim_int in_len)
{
	TFileDescriptor obj = (TFileDescriptor)in_desc;
	slim_int res;
	iTBufferingFile *ibuf_obj;

	switch(TFileDescriptor_Type(obj)){
	case SLIM_NORMAL_DESCRIPTOR:
		SLIM_LOG_FUNCENTER(File, Write, TFileDescriptor_NormalDesc(obj), ("size=%d", in_len));
		res = slimFileWritePeer(TFileDescriptor_NormalDesc(obj), in_buf, in_len);
		SLIM_LOG_FUNCEXIT(("ret=%d", res));
		return res;
		break;
	case SLIM_BUFFERING_WRITE_ONLY_DESCRIPTOR:
		ibuf_obj = TFileDescriptor_BufferingLock(obj);
		res = iTBufferingFile_Write(ibuf_obj, in_buf, in_len);
		TFileDescriptor_BufferingUnlock(obj);
		return res;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return 0;
}



/*
  Initialize TProfile Instance
 */
slim_bool
TProfile_Initialize(TProfile *in_profile)
{
	SLIM_ENTER(TProfile_Initialize);

	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return slim_false;

	slim_memset(in_profile, 0, sizeof(*in_profile));
	in_profile->fSectionList.fParent = slim_nil;
	in_profile->fSectionList.fChildren = slim_nil;
	in_profile->fSectionList.fNext = slim_nil;
	in_profile->fSectionList.fSize = 0;
	in_profile->fUseCheckSum = 0;
	in_profile->fDirtyFlag = slim_false;
	in_profile->fSectionRef.fCurrentSection = slim_nil;
	in_profile->fSectionRef.fProfile = slim_nil;

	in_profile->fOpenFileProc = PROFILE_DEFAULT_OPENFILEPROC;
	in_profile->fCloseFileProc = PROFILE_DEFAULT_CLOSEFILEPROC;
	in_profile->fWriteFileProc = PROFILE_DEFAULT_WRITEFILEPROC;
	in_profile->fReadFileProc = PROFILE_DEFAULT_READFILEPROC;

	return slim_true;
}

/*
  Finalize TProfile Instance
 */
slim_bool
TProfile_Finalize(TProfile *in_profile)
{
	struct TProfileSection_ *curSect, *nextSect, *parent;
	struct TProfileKey_ *curKey, *nextKey;

	SLIM_ENTER(TProfile_Finalize);
	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return slim_false;
	if (in_profile->fSectionRef.fCurrentSection) {
		/* There are few things to do for sub-section profile */
		in_profile->fSectionRef.fCurrentSection = slim_nil;
		return slim_true;
	}

	/* remove all keys */
	parent = &in_profile->fSectionList;
	curSect = in_profile->fSectionList.fChildren;
	while (curSect != slim_nil) {
		if (curSect->fChildren) {
			parent = curSect;
			curSect = curSect->fChildren;
			continue;
		}
		parent->fChildren = nextSect = curSect->fNext;
		for (curKey = curSect->fKeys.fNext; curKey != slim_nil; curKey = nextKey) {
			nextKey = curKey->fNext;

			TString_Delete(curKey->fKeyName);
			switch (curKey->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				break;
			case SLIM_PROFILE_TYPE_STRING:
				TString_Delete(curKey->fValue.fString);
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				slim_vhandle_free(curKey->fValue.fBinary);
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					int i;

					for (i = 0; i < curKey->fValue.fMultiString.fSize; i++)
						if (curKey->fValue.fMultiString.fArray[i])
							TString_Delete(curKey->fValue.fMultiString.fArray[i]);
					if (curKey->fValue.fMultiString.fArray)
						slim_memory_free(curKey->fValue.fMultiString.fArray);
				}
				break;
			}
			slim_memory_free(curKey);
		}
		TString_Delete(curSect->fSectionName);
		slim_memory_free(curSect);
		curSect = nextSect;
		if (curSect == slim_nil) {
			while (curSect == slim_nil) {
				if (parent == slim_nil)
					break;
				parent = parent->fParent;
				if (parent == slim_nil)
					break;
				curSect = parent->fChildren;
			}
			continue;
		}
	}
	in_profile->fSectionList.fChildren = slim_nil;
	in_profile->fSectionList.fSize = 0;

	return slim_true;
}

/* -function-
  Create sub-section profile.
 */
slim_bool
TProfile_SubSection(TProfile *in_profile, slim_char *in_section, TProfile *out_profile)
{
	slim_int len;
	SLIM_ENTER(TProfile_SubSection);
	SLIM_ASSERT(in_profile != slim_nil && out_profile != slim_nil && in_section != slim_nil);
	if (in_profile == slim_nil || out_profile == slim_nil || in_section == slim_nil)
		return slim_false;

	len = slim_strlen(in_section);
	out_profile->fSectionRef.fCurrentSection = ProfileSearchSection(in_profile, in_section, len);
	if (out_profile->fSectionRef.fCurrentSection == slim_nil)
		out_profile->fSectionRef.fCurrentSection = ProfileNewSectionSS(in_profile, slim_nil, in_section, len);
	out_profile->fSectionRef.fProfile = in_profile;
	return (out_profile->fSectionRef.fCurrentSection != slim_nil) ? slim_true : slim_false;
}


/* -function-
  Load TProfile data from file.
 */
slim_bool
TProfile_Load(TProfile *in_profile, slim_char *in_fname, slim_int in_fixedsize)
{
	slim_int totalLength;
	unsigned long cksum;
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;
	slim_opaque fd;

	SLIM_ENTER(TProfile_Load);
	SLIM_ASSERT(in_profile != slim_nil && in_fname != slim_nil);
	if (in_profile == slim_nil || in_fname == slim_nil)
		return slim_false;

	/* discard all keys */
	TProfile_Finalize(in_profile);
	TProfile_SetDirtyFlag(in_profile, slim_false);

	/* open file... */
	fd = (*in_profile->fOpenFileProc)(in_fname, SLIM_STREAM_READ);
	if (fd == (slim_opaque)-1)
		return slim_false;

	/* initial checksum value */
	cksum = 0;

	/* read file('P') header */
	{
		unsigned char header[4];
		slim_int length;

		if ((*in_profile->fReadFileProc)(fd, header, sizeof(header)) != sizeof(header))
			goto TProfile_LoadError;
		length = (header[1] << 16) | (header[2] << 8) | header[3];
		totalLength = length + sizeof(header);
		if (header[0] != SLIM_PROFILE_MAGIC_FILEHEADER)
			goto TProfile_LoadError;
		ProfileChecksum(header, sizeof(header), &cksum);
	}

	/* read section header */
	totalLength -= SLIM_PROFILE_SIZEOF_HEADER;
	sect = &in_profile->fSectionList;
	sect->fSizeToLoad = totalLength;
	while (sect->fSizeToLoad > 0) {
		slim_int blen;
		unsigned char header[4];

		if ((*in_profile->fReadFileProc)(fd, header, sizeof(header)) != sizeof(header))
			goto TProfile_LoadError;

		sect->fSizeToLoad -= sizeof(header);
		blen = (header[1] << 16) | (header[2] << 8) | header[3];
		switch (header[0]) {
		case SLIM_PROFILE_MAGIC_CHECKSUMHEADER:
			/* checksum section found */
			ProfileChecksum(header, sizeof(header), &cksum);

			/* calculate checksum of rest of sections */
			if (ProfileLoadChecksum(in_profile, fd, 0, sect->fSizeToLoad, &cksum) || (~cksum & 0xffff) != 0) {
				/* checksum error */
				(*in_profile->fCloseFileProc)(fd);
				return slim_false;
			}

			/* checksum is good.  not try to load again. */
			(*in_profile->fCloseFileProc)(fd);
			fd = (*in_profile->fOpenFileProc)(in_fname, SLIM_STREAM_READ);
			(*in_profile->fReadFileProc)(fd, header, sizeof(header)); /* file header */
			(*in_profile->fReadFileProc)(fd, header, sizeof(header)); /* cksum header */
			continue;

		case SLIM_PROFILE_MAGIC_SECTIONHEADER:
			{
				TString sectname;
				slim_int nread;
				if (!ProfileLoad_String(in_profile, fd, blen, &sectname, &nread, slim_nil))
					goto TProfile_LoadError;
				sect->fSizeToLoad -= blen;
				sect = ProfileNewSectionTS(in_profile, sect, sectname);
				sect->fSizeToLoad = blen - nread;
			}
			break;
		case SLIM_PROFILE_MAGIC_KEYHEADER:
			{
				TString keyname;
				slim_int nread;
				struct TProfileSection_ *s;

				if (!ProfileLoad_String(in_profile, fd, blen, &keyname, &nread, slim_nil))
					goto TProfile_LoadError;
				sect->fSizeToLoad -= nread;

				if ((*in_profile->fReadFileProc)(fd, header, sizeof(header)) != sizeof(header)) {
					TString_Delete(keyname);
					goto TProfile_LoadError;
				}
				blen = (header[1] << 16) | (header[2] << 8) | header[3];
				sect->fSizeToLoad -= sizeof(header) + blen;

				key = ProfileNewKeyTS(in_profile, sect, keyname);
				if (key == slim_nil) {
					TString_Delete(keyname);
					goto TProfile_LoadError;
				}

				switch (header[0]) {
				case SLIM_PROFILE_MAGIC_INTEGERHEADER:
					{
						slim_int value;
						if (!ProfileLoad_Integer(in_profile, fd, blen, &value, &nread, header))
							goto TProfile_LoadError;
						key->fType = SLIM_PROFILE_TYPE_INTEGER;
						key->fValue.fInteger = value;
					}
					break;
				case SLIM_PROFILE_MAGIC_STRINGHEADER:
					{
						TString value;
						if (!ProfileLoad_String(in_profile, fd, blen, &value, &nread, header))
							goto TProfile_LoadError;
						key->fType = SLIM_PROFILE_TYPE_STRING;
						key->fValue.fString = value;
					}
					break;
				case SLIM_PROFILE_MAGIC_BINARYHEADER:
					{
						slim_vhandle value;
						if (!ProfileLoad_Binary(in_profile, fd, blen, &value, &nread, header))
							goto TProfile_LoadError;
						key->fType = SLIM_PROFILE_TYPE_BINARY;
						key->fValue.fBinary = value;
					}
					break;
				case SLIM_PROFILE_MAGIC_MULTISTRINGHEADER:
					{
						struct TMultiString_ value;
						if (!ProfileLoad_MultiString(in_profile, fd, blen, &value, &nread, header))
							goto TProfile_LoadError;
						key->fType = SLIM_PROFILE_TYPE_MULTISTRING;
						key->fValue.fMultiString = value;
					}
					break;
				default:
					goto TProfile_LoadError;
				}
				key->fSize += nread;
				s = sect;
				while (s != slim_nil) {
					s->fSize += key->fSize + SLIM_PROFILE_SIZEOF_HEADER;
					s = s->fParent;
				}
			}
			break;
		default:
			/* unknown block */
			goto TProfile_LoadError;
		}
		while (sect && sect->fSizeToLoad == 0) {
			if (sect->fParent) {
				sect = sect->fParent;
			} else
				break;
		}
	}

	(*in_profile->fCloseFileProc)(fd);
	TProfile_SetDirtyFlag(in_profile, slim_false);
	return slim_true;

TProfile_LoadError:
	TProfile_Finalize(in_profile);
	TProfile_SetDirtyFlag(in_profile, slim_false);
	if (fd != (slim_opaque)-1)
		(*in_profile->fCloseFileProc)(fd);
	return slim_false;
}

/* -function-
  Check data file.
 */
slim_bool
Profile_VerifyCheckSum(slim_char *in_fname, slim_int in_fixedsize)
{
	slim_int totalLength;
	unsigned long cksum;
	struct TProfileSection_ *sect;
	TProfile prof;
	slim_opaque fd;

	SLIM_ENTER(Profile_VerifyCheckSum);
	SLIM_ASSERT(in_fname != slim_nil);
	if (in_fname == slim_nil)
		return slim_false;

	/* discard all keys */
	TProfile_Initialize(&prof);
	TProfile_SetDirtyFlag(&prof, slim_false);

	/* open file... */
	fd = (*prof.fOpenFileProc)(in_fname, SLIM_STREAM_READ);
	if (fd == (slim_opaque)-1)
		return slim_false;

	/* initial checksum value */
	cksum = 0;

	/* read file('P') header */
	{
		unsigned char header[4];
		slim_int length;

		if ((*prof.fReadFileProc)(fd, header, sizeof(header)) != sizeof(header))
			goto Profile_VerifyCheckSumError;
		length = (header[1] << 16) | (header[2] << 8) | header[3];
		totalLength = length + sizeof(header);
		if (header[0] != SLIM_PROFILE_MAGIC_FILEHEADER)
			goto Profile_VerifyCheckSumError;
		ProfileChecksum(header, sizeof(header), &cksum);
	}

	/* read section header */
	totalLength -= SLIM_PROFILE_SIZEOF_HEADER;
	sect = &prof.fSectionList;
	sect->fSizeToLoad = totalLength;
	while (sect->fSizeToLoad > 0) {
		unsigned char header[4];

		if ((*prof.fReadFileProc)(fd, header, sizeof(header)) != sizeof(header))
			goto Profile_VerifyCheckSumError;

		sect->fSizeToLoad -= sizeof(header);
		switch (header[0]) {
		case SLIM_PROFILE_MAGIC_CHECKSUMHEADER:
			/* checksum section found */
			ProfileChecksum(header, sizeof(header), &cksum);

			/* calculate checksum of rest of sections */
			if (ProfileLoadChecksum(&prof, fd, 0, sect->fSizeToLoad, &cksum) || (~cksum & 0xffff) != 0) {
				/* checksum error */
				(*prof.fCloseFileProc)(fd);
				return slim_false;
			}

			/* checksum is good.  not try to load again. */
			(*prof.fCloseFileProc)(fd);
			TProfile_Finalize(&prof);
			return slim_true;

		case SLIM_PROFILE_MAGIC_SECTIONHEADER:
		case SLIM_PROFILE_MAGIC_KEYHEADER:
		default:
			/* unexpected block */
			goto Profile_VerifyCheckSumError;
		}
	}
Profile_VerifyCheckSumError:
	TProfile_Finalize(&prof);
	if (fd != (slim_opaque)-1)
		(*prof.fCloseFileProc)(fd);
	return slim_false;
}

#if 0
/* -function-
  Load TProfile data from file.
 */
slim_bool
TProfile_LoadText(TProfile *in_profile, slim_char *in_fname)
{
	slim_int totalLength, fd, offset;
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;

	SLIM_ENTER(TProfile_LoadText);
	SLIM_ASSERT(in_profile != slim_nil && in_fname != slim_nil);
	if (in_profile == slim_nil || in_fname == slim_nil)
		return slim_false;

	/* discard all keys */
	TProfile_Finalize(in_profile);
	TProfile_SetDirtyFlag(in_profile, slim_false);

	/* open file... */
	fd = (*in_profile->fOpenFileProc)(in_fname, SLIM_STREAM_READ);
	if (fd == -1)
		return slim_false;

#if 0
	while (read_section) {
		while (read_key) {
			switch (type) {
			}
		}
	}
#endif

	if (fd != -1)
		(*in_profile->fCloseFileProc)(fd);

TProfile_LoadError:
	TProfile_Finalize(in_profile);
	TProfile_SetDirtyFlag(in_profile, slim_false);
	if (fd != -1)
		(*in_profile->fCloseFileProc)(fd);
	return slim_false;
}
#endif

/* -function-
  Save profile data
 */
slim_bool
TProfile_Save(TProfile *in_profile, slim_char *in_fname, slim_int in_fixedsize)
{
	slim_int totalLength;
	unsigned long cksum, *pcksum;
	struct TProfileSection_ *curSection;
	struct TProfileKey_ *curKey;
	unsigned char header[4];
	slim_opaque fd;

	SLIM_ENTER(TProfile_Save);
	SLIM_ASSERT(in_profile != slim_nil && in_fname != slim_nil);
	if (in_profile == slim_nil || in_fname == slim_nil)
		return slim_false;
	SLIM_ASSERT(in_profile->fSectionRef.fCurrentSection == slim_nil);
	if (in_profile->fSectionRef.fCurrentSection)
		return slim_false;

#define	FILL_HEADER(h, m, v)	h[0] = m, h[1] = (unsigned char)(((v) >> 16) & 0xff), h[2] = (unsigned char)(((v) >> 8) & 0xff), h[3] = (unsigned char)((v) & 0xff)

    /* calculate total size */
	totalLength = in_profile->fSectionList.fSize;

	/* open file... */
	fd = (*in_profile->fOpenFileProc)(in_fname, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE);
	if (fd == (slim_opaque)-1)
		return slim_false;

	pcksum = slim_nil;
	if (in_profile->fUseCheckSum) {
		/* At first,  calculate checksum.
		 * while pcksum != slim_nil,  all file write operation will be converted
		 * to cksum calculation instead of writing file.
		 */
		cksum = 0;
		pcksum = &cksum;

		totalLength += SLIM_PROFILE_SIZEOF_HEADER;
	}

again:
	/* write file header */
	FILL_HEADER(header, SLIM_PROFILE_MAGIC_FILEHEADER, totalLength);
	if (ProfileWriteFile(in_profile, fd, header, sizeof(header), pcksum) != sizeof(header))
		goto TProfile_SaveError;

	/* write cksum if need */
	if (in_profile->fUseCheckSum) {
		if (pcksum) {
			/* checksum has not been generated. */
			FILL_HEADER(header, SLIM_PROFILE_MAGIC_CHECKSUMHEADER, 0);
		} else
			FILL_HEADER(header, SLIM_PROFILE_MAGIC_CHECKSUMHEADER, cksum);
		ProfileWriteFile(in_profile, fd, header, sizeof(header), pcksum);
	}

	/* write sections */
	curSection = in_profile->fSectionList.fChildren;
	while (curSection != slim_nil) {
		/* section header */
		FILL_HEADER(header, SLIM_PROFILE_MAGIC_SECTIONHEADER, curSection->fSize);
		if (ProfileWriteFile(in_profile, fd, header, sizeof(header), pcksum) != sizeof(header))
			goto TProfile_SaveError;

		/* section name */
		if (!ProfileSave_String(in_profile, fd, curSection->fSectionName, pcksum))
			goto TProfile_SaveError;

		/* keys */
		for (curKey = curSection->fKeys.fNext; curKey != slim_nil; curKey = curKey->fNext) {
			/* key header */
			FILL_HEADER(header, SLIM_PROFILE_MAGIC_KEYHEADER, curKey->fSize);
			if (ProfileWriteFile(in_profile, fd, header, sizeof(header), pcksum) != sizeof(header))
				goto TProfile_SaveError;

			/* key name */
			if (!ProfileSave_String(in_profile, fd, curKey->fKeyName, pcksum))
				goto TProfile_SaveError;

			/* key value */
			switch (curKey->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				if (!ProfileSave_Integer(in_profile, fd, curKey->fValue.fInteger, pcksum))
					goto TProfile_SaveError;
				break;
			case SLIM_PROFILE_TYPE_STRING:
				if (!ProfileSave_String(in_profile, fd, curKey->fValue.fString, pcksum))
					goto TProfile_SaveError;
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				{
					slim_int blen;

					blen = TString_Length(curKey->fKeyName) * sizeof(slim_char) + 1;
					blen = PROFILE_ALIGN(blen);
					blen = curKey->fSize - (blen + SLIM_PROFILE_SIZEOF_HEADER + SLIM_PROFILE_SIZEOF_HEADER);
					if (!ProfileSave_Binary(in_profile, fd, curKey->fValue.fBinary, blen, pcksum))
						goto TProfile_SaveError;
				}
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					slim_int sz;

					sz = TString_Length(curKey->fKeyName) * sizeof(slim_char) + 1;
					sz = curKey->fSize - (PROFILE_ALIGN(sz) + SLIM_PROFILE_SIZEOF_HEADER);
					if (!ProfileSave_MultiString(in_profile, fd, &curKey->fValue.fMultiString, sz, pcksum))
						goto TProfile_SaveError;
				}
				break;
			}
		}

		/* if there are subsections,  write them */
		if (curSection->fChildren) {
			curSection = curSection->fChildren;
			continue;
		}

		/* all subsections are written,  go back to parent */
		for (;;) {
			if (curSection->fNext == slim_nil) {
				if (curSection->fParent)
					curSection = curSection->fParent;
				else {
					curSection = slim_nil;
					break;
				}
			} else {
				curSection = curSection->fNext;
				break;
			}
		}
	}

	/* padding if needed */
	if (in_fixedsize && in_fixedsize > totalLength + sizeof(header)) {
		slim_char dummy[64];
		slim_int rest, cur;

		slim_memset(dummy, 0, sizeof(dummy));
		rest = in_fixedsize - (totalLength + sizeof(header));
		while (rest > 0) {
			cur = rest > sizeof(dummy) ? sizeof(dummy) : rest;
			ProfileWriteFile(in_profile, fd, dummy, cur, pcksum);
			rest -= cur;
		}
	}
	if (pcksum) {
		/* cksum calculation have done. */
		pcksum = slim_nil;
		cksum = ~cksum & 0xffff;
		/* Next,  we try to write file. */
		goto again;
	}

	/* all we should do have done. */
	(*in_profile->fCloseFileProc)(fd);
	TProfile_SetDirtyFlag(in_profile, slim_false);
	return slim_true;

TProfile_SaveError:
	if (fd != (slim_opaque)-1)
		(*in_profile->fCloseFileProc)(fd);
	return slim_false;
}

/* -function-
  Save profile data as text data
 */
slim_bool
TProfile_SaveText(TProfile *in_profile, slim_char *in_fname)
{
	slim_int tmp;
	struct TProfileSection_ *curSection;
	struct TProfileKey_ *curKey;
	TString cursection_path;
	TStringFormatCookie cookie;
	slim_char buff[64];
	slim_opaque fd;
	slim_bool format_result;

	SLIM_ENTER(TProfile_Save);
	SLIM_ASSERT(in_profile != slim_nil && in_fname != slim_nil);
	if (in_profile == slim_nil || in_fname == slim_nil)
		return slim_false;
	SLIM_ASSERT(in_profile->fSectionRef.fCurrentSection == slim_nil);
	if (in_profile->fSectionRef.fCurrentSection)
		return slim_false;

	/* open file... */
	fd = (*in_profile->fOpenFileProc)(in_fname, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE);
	if (fd == (slim_opaque)-1)
		return slim_false;

	/* write sections */
	cursection_path = String_NewSS(SLIM_T("/"), 1);
	curSection = in_profile->fSectionList.fChildren;
	while (curSection != slim_nil) {
		/* section name */
		(*in_profile->fWriteFileProc)(fd, "\n[", 2);
		(*in_profile->fWriteFileProc)(fd, TString_Lock(cursection_path), TString_Length(cursection_path));
		TString_Unlock(cursection_path);
		(*in_profile->fWriteFileProc)(fd, TString_Lock(curSection->fSectionName), TString_Length(curSection->fSectionName));
		TString_Unlock(curSection->fSectionName);
		(*in_profile->fWriteFileProc)(fd, "]\n", 2);

		/* keys */
		for (curKey = curSection->fKeys.fNext; curKey != slim_nil; curKey = curKey->fNext) {
			(*in_profile->fWriteFileProc)(fd, "\"", 1);
			(*in_profile->fWriteFileProc)(fd, TString_Lock(curKey->fKeyName), TString_Length(curKey->fKeyName));
			TString_Unlock(curKey->fKeyName);
			(*in_profile->fWriteFileProc)(fd, "\"=", 2);

			/* key value */
			switch (curKey->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				(*in_profile->fWriteFileProc)(fd, SLIM_T("dword:"), 6);
				(*in_profile->fWriteFileProc)(fd, buff, slim_format_hex(buff, curKey->fValue.fInteger, 8));
				break;
			case SLIM_PROFILE_TYPE_STRING:
				tmp = TString_Length(curKey->fValue.fString);
				(*in_profile->fWriteFileProc)(fd, SLIM_T("string:"), 7);
				(*in_profile->fWriteFileProc)(fd, buff, slim_format_uint(buff, tmp));
				(*in_profile->fWriteFileProc)(fd, SLIM_T(":\""), 2);
				(*in_profile->fWriteFileProc)(fd, TString_Lock(curKey->fValue.fString), tmp);
				(*in_profile->fWriteFileProc)(fd, SLIM_T("\""), 1);
				TString_Unlock(curKey->fValue.fString);
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				{
					slim_int i;
					slim_int blen;
					slim_char *p;

					blen = TString_Length(curKey->fKeyName) * sizeof(slim_char) + 1;
					blen = PROFILE_ALIGN(blen);
					blen = curKey->fSize - (blen + SLIM_PROFILE_SIZEOF_HEADER + SLIM_PROFILE_SIZEOF_HEADER);

					tmp = curKey->fValue.fMultiString.fSize;
					(*in_profile->fWriteFileProc)(fd, SLIM_T("binary:"), 7);
					(*in_profile->fWriteFileProc)(fd, buff, slim_format_uint(buff, tmp));
					(*in_profile->fWriteFileProc)(fd, SLIM_T("\n"), 1);
					p = slim_vhandle_lock(curKey->fValue.fBinary);
					for (i = 0; i < blen; i++) {
						if ((i % 8) == 0)
							(*in_profile->fWriteFileProc)(fd, SLIM_T("\n"), 1);

						tmp = TString_Length(curKey->fValue.fMultiString.fArray[i]);
						(*in_profile->fWriteFileProc)(fd, SLIM_T(" "), 1);
						(*in_profile->fWriteFileProc)(fd, buff, slim_format_hex(buff, *p++, 2));
					}
					if ((i % 8) != 0)
						(*in_profile->fWriteFileProc)(fd, SLIM_T("\n"), 1);
					slim_vhandle_unlock(curKey->fValue.fBinary);
				}
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					slim_int i;

					tmp = curKey->fValue.fMultiString.fSize;
					(*in_profile->fWriteFileProc)(fd, SLIM_T("multi-string:"), 13);
					(*in_profile->fWriteFileProc)(fd, buff, slim_format_uint(buff, tmp));
					(*in_profile->fWriteFileProc)(fd, SLIM_T("\n"), 1);
					for (i = 0; i < curKey->fValue.fMultiString.fSize; i++) {
						tmp = TString_Length(curKey->fValue.fMultiString.fArray[i]);
						(*in_profile->fWriteFileProc)(fd, buff, slim_format_uint(buff, tmp));
						(*in_profile->fWriteFileProc)(fd, SLIM_T(":\""), 2);
						(*in_profile->fWriteFileProc)(fd, TString_Lock(curKey->fValue.fMultiString.fArray[i]), tmp);
						(*in_profile->fWriteFileProc)(fd, SLIM_T("\"\n"), 2);
						TString_Unlock(curKey->fValue.fMultiString.fArray[i]);
					}
				}
				break;
			}
			(*in_profile->fWriteFileProc)(fd, SLIM_T("\n"), 1);
		}

		/* if there are subsections,  write them */
		if (curSection->fChildren) {
			TString_ContinueFormat(cursection_path, &cookie, 1);
			format_result = TString_FormatTS(cursection_path, &cookie, curSection->fSectionName);
			format_result = format_result && TString_FormatChar(cursection_path, &cookie, SLIM_C('/'));
			TString_EndFormat(cursection_path, &cookie);
			if (!format_result) {
				goto end;
			}

			curSection = curSection->fChildren;
			continue;
		}

		/* all subsections are written,  go back to parent */
		for (;;) {
			if (curSection->fNext == slim_nil) {
				if (curSection->fParent) {
					slim_int r;
					curSection = curSection->fParent;
					if (curSection->fSectionName) {
						r = TString_Length(curSection->fSectionName) + 1;
						TString_Splice(cursection_path, TString_Length(cursection_path) - r, r);
					}
				} else {
					curSection = slim_nil;
					break;
				}
			} else {
				curSection = curSection->fNext;
				break;
			}
		}
	}

end:
	if (cursection_path)
		TString_Delete(cursection_path);

	/* all we should do have done. */
	(*in_profile->fCloseFileProc)(fd);
	return slim_true;
}

/* -function-
  calculate TProfile memory image size.
 */
slim_int
TProfile_GetSize(TProfile *in_profile)
{
	slim_int totalLength;
	struct TProfileSection_ *curSection;

	SLIM_ENTER(TProfile_GetSize);
	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return -1;
	SLIM_ASSERT(in_profile->fSectionRef.fCurrentSection == slim_nil);
	if (in_profile->fSectionRef.fCurrentSection)
		return -1;
    /* sum all top level sections */
	totalLength = 0;
	for (curSection = in_profile->fSectionList.fChildren; curSection != slim_nil; curSection = curSection->fNext) {
		totalLength += curSection->fSize + SLIM_PROFILE_SIZEOF_HEADER;

		/* Note.  all subsections size had been calculated when any changes are occured. */
	}
	totalLength += SLIM_PROFILE_SIZEOF_HEADER;
	return totalLength;
}

/*
  return TProfile dirty flag
 */
slim_bool
TProfile_IsDirty(TProfile *in_profile)
{
	SLIM_ENTER(TProfile_IsDirty);

	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return slim_false;
	return in_profile->fDirtyFlag;
}

/*
  set TProfile dirty flag
 */
static void
TProfile_SetDirtyFlag(TProfile *in_profile, slim_bool in_dirty)
{
	SLIM_ENTER(TProfile_SetDirtyFlag);

	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return;
	in_profile->fDirtyFlag = in_dirty;
	if (in_dirty) {
		while (in_profile->fSectionRef.fProfile) {
			in_profile = in_profile->fSectionRef.fProfile;
			in_profile->fDirtyFlag = in_dirty;
		}
	}
}

/* -function-
  Enable/Disable checksum
 */
void
TProfile_EnableChecksum(TProfile *in_profile, slim_bool in_enable)
{
	SLIM_ENTER(TProfile_EnableChecksum);
	SLIM_ASSERT(in_profile != slim_nil);
	if (in_profile == slim_nil)
		return;
	SLIM_ASSERT(in_profile->fSectionRef.fCurrentSection == slim_nil);
	if (in_profile->fSectionRef.fCurrentSection)
		return;
	in_profile->fUseCheckSum = in_enable;
}

/* -function-
  remove section
 */
slim_bool
TProfile_RemoveSection(TProfile *in_profile, slim_char *in_section)
{
	struct TProfileSection_ *sect, *cur;
	struct TProfileKey_ *key, *next;

	SLIM_ENTER(TProfile_RemoveSection);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	TProfile_SetDirtyFlag(in_profile, slim_true);

	/* unlink sub-sections */
	if (sect->fParent) {
		if (sect->fParent->fChildren == sect)
			sect->fParent->fChildren = sect->fNext;
		else {
			for (cur = sect->fParent->fChildren; cur != slim_nil && cur->fNext != sect; cur = cur->fNext)
				/* nop */;
			if (cur != slim_nil)
				cur->fNext = sect->fNext;
		}
		cur = sect->fParent;
		while (cur != slim_nil) {
			cur->fSize -= sect->fSize;
			cur = cur->fParent;
		}
	}

	/* delete keys and sub-sections */
	sect->fNext = slim_nil;
	while (sect != slim_nil) {
		/* remove keys */
		for (key = &sect->fKeys; key != slim_nil; key = next) {
			next = key->fNext;

			switch (key->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				break;
			case SLIM_PROFILE_TYPE_STRING:
				TString_Delete(key->fValue.fString);
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				slim_vhandle_free(key->fValue.fBinary);
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					int i;

					for (i = 0; i < key->fValue.fMultiString.fSize; i++)
						if (key->fValue.fMultiString.fArray[i])
							TString_Delete(key->fValue.fMultiString.fArray[i]);
						if (key->fValue.fMultiString.fArray)
							slim_memory_free(key->fValue.fMultiString.fArray);
				}
				break;
			}
			TString_Delete(key->fKeyName);
			slim_memory_free(key);
		}

		/* remove self */
		if (sect->fChildren) {
			/* If threre are sub-sections,  unlink them and re-link them as my siblings. */
			for (cur = sect->fChildren; cur && cur->fNext != slim_nil; cur = cur->fNext)
				/* nop */;
			cur->fNext = sect->fNext;
			sect->fNext = sect->fChildren;
		}
		cur = sect;
		sect = sect->fNext;
		slim_memory_free(cur);
	}
		
	return slim_true;
}

/* -function-
  rename section
 */
slim_bool
TProfile_RenameSection(TProfile *in_profile, slim_char *in_section, slim_char *in_newname)
{
	struct TProfileSection_ *sect, *orig_sect;
	slim_int size_old, size_new;
	TString newname;

	SLIM_ENTER(TProfile_RenameSection);
	sect = ProfileSearchSection(in_profile, in_newname, slim_strlen(in_newname));
	if (sect != slim_nil)		/* already exist */
		return slim_false;
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	newname = String_NewSS(in_newname, slim_strlen(in_newname));
	if (newname == slim_nil)
		return slim_false;

	TProfile_SetDirtyFlag(in_profile, slim_true);
	size_old = TString_Length(sect->fSectionName) * sizeof(slim_char) + 1;
	size_old = PROFILE_ALIGN(size_old);

	size_new = TString_Length(newname) * sizeof(slim_char) + 1;
	size_new = PROFILE_ALIGN(size_new);
	orig_sect = sect;
	while (sect != slim_nil) {
		sect->fSize += size_new - size_old;
		sect = sect->fParent;
	}

	TString_Delete(orig_sect->fSectionName);
	orig_sect->fSectionName = newname;

	return slim_true;
}

/* -function-
  remove key
 */
slim_bool
TProfile_RemoveKey(TProfile *in_profile, slim_char *in_section, slim_char *in_key)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key, *prev;

	SLIM_ENTER(TProfile_RemoveKey);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	/* start key remove */
	TProfile_SetDirtyFlag(in_profile, slim_true);
	for (prev = &sect->fKeys; prev != slim_nil; prev = prev->fNext) {
		if (prev->fNext == key) {
			while (sect != slim_nil) {
				sect->fSize -= key->fSize + SLIM_PROFILE_SIZEOF_HEADER;
				sect = sect->fParent;
			}
			prev->fNext = key->fNext;

			switch (key->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				break;
			case SLIM_PROFILE_TYPE_STRING:
				TString_Delete(key->fValue.fString);
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				slim_vhandle_free(key->fValue.fBinary);
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					int i;

					for (i = 0; i < key->fValue.fMultiString.fSize; i++)
						if (key->fValue.fMultiString.fArray[i])
							TString_Delete(key->fValue.fMultiString.fArray[i]);
					if (key->fValue.fMultiString.fArray)
						slim_memory_free(key->fValue.fMultiString.fArray);
				}
				break;
			}
			TString_Delete(key->fKeyName);
			slim_memory_free(key);
			return slim_true;
		}
	}
	return slim_false;
}

/* -function-
  rename key
 */
slim_bool
TProfile_RenameKey(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_char *in_newname)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;
	slim_int size_old, size_new;
	TString newname;

	SLIM_ENTER(TProfile_RenameKey);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_newname);
	if (key != slim_nil)
		return slim_false;
	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	newname = String_NewSS(in_newname, slim_strlen(in_newname));
	if (newname == slim_nil)
		return slim_false;

	TProfile_SetDirtyFlag(in_profile, slim_true);
	size_old = TString_Length(key->fKeyName) * sizeof(slim_char) + 1;
	size_old = PROFILE_ALIGN(size_old);

	size_new = TString_Length(newname) * sizeof(slim_char) + 1;
	size_new = PROFILE_ALIGN(size_new);
	key->fSize += size_new - size_old;
	while (sect != slim_nil) {
		sect->fSize += size_new - size_old;
		sect = sect->fParent;
	}

	TString_Delete(key->fKeyName);
	key->fKeyName = newname;

	return slim_true;
}

/* -function-
  Read Integer value
 */
slim_bool
TProfile_ReadInt(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int *out_value)
{
	slim_int size, type;
	slim_bool ret;

	SLIM_ENTER(TProfile_ReadInt);
	ret = TProfile_ReadAny(in_profile, in_section, in_key, (slim_opaque *)out_value, &size, &type);
	if (ret) {
		if (type != SLIM_PROFILE_TYPE_INTEGER)
			return slim_false;
	}

	return ret;
}

/* -function-
  Write Integer Value
 */
slim_bool
TProfile_WriteInt(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_value)
{
	SLIM_ENTER(TProfile_WriteInt);
	return TProfile_WriteAny(in_profile, in_section, in_key, SLIM_PROFILE_TYPE_INTEGER, (slim_opaque)in_value, sizeof(in_value));
}

/* -function-
  Read String(returns reference)
 */
slim_bool
TProfile_ReadString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString *out_value)
{
	slim_int size, type;
	slim_bool ret;

	SLIM_ENTER(TProfile_ReadString);
	ret = TProfile_ReadAny(in_profile, in_section, in_key, (slim_opaque *)out_value, &size, &type);
	if (ret) {
		if (type != SLIM_PROFILE_TYPE_STRING)
			return slim_false;
	}

	return ret;
}

/* -function-
  Write String(copy data)
 */
slim_bool
TProfile_WriteString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString in_value)
{
	SLIM_ENTER(TProfile_WriteString);
	return TProfile_WriteAny(in_profile, in_section, in_key, SLIM_PROFILE_TYPE_STRING, (slim_opaque)in_value, TString_Length(in_value));
}

/* -function-
  Write String(don't copy data)
 */
slim_bool
TProfile_WriteStringX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString in_value)
{
	TString value;
	SLIM_ENTER(TProfile_WriteStringX);
	if (in_value == slim_nil)
		value = String_NewCS(SLIM_T(""));
	else
		value = in_value;
	if (value == slim_nil)
		return slim_false;
	return TProfile_WriteAnyX(in_profile, in_section, in_key, SLIM_PROFILE_TYPE_STRING, (slim_opaque)value, TString_Length(value));
}

/* -function-
  Read binary(return reference)
 */
slim_bool
TProfile_ReadBinary(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle *out_value, slim_int *out_size)
{
	slim_int type;
	slim_bool ret;

	SLIM_ENTER(TProfile_ReadBinary);
	ret = TProfile_ReadAny(in_profile, in_section, in_key, (slim_opaque *)out_value, out_size, &type);
	if (ret) {
		if (type != SLIM_PROFILE_TYPE_BINARY)
			return slim_false;
	}

	return ret;
}

/* -function-
  wirte binary data(copy data)
 */
slim_bool
TProfile_WriteBinary(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle in_value, slim_int in_size)
{
	SLIM_ENTER(TProfile_WriteBinary);
	return TProfile_WriteAny(in_profile, in_section, in_key, SLIM_PROFILE_TYPE_BINARY, (slim_opaque)in_value, in_size);
}

/* -function-
  write binary data(don't copy data)
 */
slim_bool
TProfile_WriteBinaryX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle in_value, slim_int in_size)
{
	SLIM_ENTER(TProfile_WriteBinaryX);
	return TProfile_WriteAnyX(in_profile, in_section, in_key, SLIM_PROFILE_TYPE_BINARY, (slim_opaque)in_value, in_size);
}

/* -function-
  return MultiString size
 */
slim_bool
TProfile_GetMultiStringSize(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int *out_size)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;

	SLIM_ENTER(TProfile_GetMultiStringSize);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	if (key->fType != SLIM_PROFILE_TYPE_MULTISTRING)	/* not MultiString? */
		return slim_false;

	*out_size = key->fValue.fMultiString.fSize;
	return slim_true;
}

/* -function-
  set MultiString size
 */
slim_bool
TProfile_SetMultiStringSize(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_size)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;
	slim_int size, size_old;

	SLIM_ENTER(TProfileSetMultiStringSize);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil) {
		/* create new section if need */
		sect = ProfileNewSectionSS(in_profile, slim_nil, in_section, slim_strlen(in_section));
		if (sect == slim_nil)
			return slim_false;
	}

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil) {
		/* create new key */
		size_old = 0;
		key = ProfileNewKeySS(in_profile, sect, in_key, slim_strlen(in_key));
		if (key == slim_nil)
			return slim_false;
	} else {
		if (key->fType != SLIM_PROFILE_TYPE_MULTISTRING || key->fValue.fMultiString.fSize != in_size) {
			/* discard old value */
			size_old = key->fSize + SLIM_PROFILE_SIZEOF_HEADER;
			size = TString_Length(key->fKeyName) * sizeof(slim_char) + 1;
			size = PROFILE_ALIGN(size);
			key->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
			switch (key->fType) {
			case SLIM_PROFILE_TYPE_INTEGER:
				break;
			case SLIM_PROFILE_TYPE_STRING:
				TString_Delete(key->fValue.fString);
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				slim_vhandle_free(key->fValue.fBinary);
				break;
			case SLIM_PROFILE_TYPE_MULTISTRING:
				{
					int i;

					for (i = 0; i < key->fValue.fMultiString.fSize; i++)
						if (key->fValue.fMultiString.fArray[i])
							TString_Delete(key->fValue.fMultiString.fArray[i]);
					if (key->fValue.fMultiString.fArray)
						slim_memory_free(key->fValue.fMultiString.fArray);
				}
				break;
			}
		} else {
			/* nothing to do */
			return slim_false;
		}
	}
	TProfile_SetDirtyFlag(in_profile, slim_true);
	key->fType = SLIM_PROFILE_TYPE_MULTISTRING;
	key->fValue.fMultiString.fArray = slim_memory_alloc(sizeof(TString) * in_size);
	if (key->fValue.fMultiString.fArray != slim_nil) {
		slim_memset(key->fValue.fMultiString.fArray, 0, sizeof(TString) * in_size);
		key->fValue.fMultiString.fSize = in_size;
	} else {
		key->fValue.fMultiString.fSize = 0;
	}
	size = SLIM_PROFILE_SIZEOF_HEADER;								/* MultiStringHeader */
	size += sizeof(slim_int) + SLIM_PROFILE_SIZEOF_HEADER;		/* IntegerHeader(ArraySize) */
	size += (PROFILE_ALIGN(1) + SLIM_PROFILE_SIZEOF_HEADER) * in_size;	/* StringHeaders() */
	key->fSize += size;
	while (sect != slim_nil) {
		sect->fSize += key->fSize + SLIM_PROFILE_SIZEOF_HEADER - size_old;
		sect = sect->fParent;
	}

	if (in_size != 0 && key->fValue.fMultiString.fSize == 0)
		return slim_false;
	return slim_true;
}

/* -function-
  set String in MultiString by index(Copy value)
 */
slim_bool
TProfile_WriteMultiString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString in_value)
{
	TString value;
	SLIM_ENTER(TProfile_WriteMultiString);

	if (in_value) {
		value = String_NewTS(in_value);
		if (value == slim_nil)
			return slim_false;
	} else
		value = slim_nil;
	return TProfile_WriteMultiStringX(in_profile, in_section, in_key, in_idx, value);
}

/* -function-
  set String in MultiString by index(don't copy value)
 */
slim_bool
TProfile_WriteMultiStringX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString in_value)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;
	TString old;
	slim_int size, size_old;

	SLIM_ENTER(TProfile_WriteMultiStringX);
	if (in_value == slim_nil) {
		in_value = String_NewSS(SLIM_T(""), 0);
		if (in_value == slim_nil)
			return slim_false;
	}

	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	if (key->fType != SLIM_PROFILE_TYPE_MULTISTRING)	/* not MultiString? */
		return slim_false;

	if (in_idx < 0 || in_idx >= key->fValue.fMultiString.fSize)
		return slim_false;

	old = key->fValue.fMultiString.fArray[in_idx];
	/* check whether they are same value. */
	if (old && TString_EqualTS(old, in_value)) {
		TString_Delete(in_value);
		return slim_true;
	}
	TProfile_SetDirtyFlag(in_profile, slim_true);
	if (old == slim_nil)
		size = PROFILE_ALIGN(1) + SLIM_PROFILE_SIZEOF_HEADER;
	else {
		size = TString_Length(old) * sizeof(slim_char) + 1;
		if (1 % SLIM_PROFILE_SIZEOF_HEADER)
			size = PROFILE_ALIGN(size) + SLIM_PROFILE_SIZEOF_HEADER;
		else
			size = PROFILE_ALIGN(size) + SLIM_PROFILE_SIZEOF_HEADER;
		TString_Delete(old);
	}
	key->fSize -= size;
	size_old = size;

	key->fValue.fMultiString.fArray[in_idx] = in_value;
	size = TString_Length(in_value) * sizeof(slim_char) + 1;
	size = PROFILE_ALIGN(size) + SLIM_PROFILE_SIZEOF_HEADER;

	key->fSize += size;
	while (sect != slim_nil) {
		sect->fSize += size - size_old;
		sect = sect->fParent;
	}

	return slim_true;
}

/* -function-
  get String in MultiString by index(returns reference)
 */
slim_bool
TProfile_ReadMultiString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString *out_value)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;

	SLIM_ENTER(TProfile_ReadMultiString);
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	if (key->fType != SLIM_PROFILE_TYPE_MULTISTRING)	/* is MultiString? */
		return slim_false;

	if (in_idx < 0 || in_idx >= key->fValue.fMultiString.fSize)
		return slim_false;

	*out_value = key->fValue.fMultiString.fArray[in_idx];
	return slim_true;
}


/* -function-
  read value
 */
slim_bool
TProfile_ReadAny(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_opaque *out_value, slim_int *out_size, slim_int *out_type)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;

	SLIM_ENTER(TProfile_ReadAny);
	SLIM_ASSERT(in_profile != slim_nil && in_section != slim_nil && in_key != slim_nil && out_value != slim_nil);
	if (in_profile == slim_nil || in_section == slim_nil || in_key == slim_nil || out_value == slim_nil)
		return slim_false;
	*out_value = 0;
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil)		/* no section */
		return slim_false;

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil)		/* no key */
		return slim_false;

	/* check key type */
	if (out_type)
		*out_type = key->fType;
	switch (key->fType) {
	case SLIM_PROFILE_TYPE_INTEGER:
		*out_value = (slim_opaque)key->fValue.fInteger; 
		break;
	case SLIM_PROFILE_TYPE_STRING:
		*out_value = (slim_opaque)key->fValue.fString;
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		*out_value = (slim_opaque)key->fValue.fBinary ;
		break;
	case SLIM_PROFILE_TYPE_MULTISTRING:
		break;
	}
	if (out_size)
		*out_size = Profile_GetDataSize(key);

	return slim_true;
}

/* -function-
  write any type value(copy data)
 */
slim_bool
TProfile_WriteAny(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_type, slim_opaque in_value, slim_int in_size)
{
	slim_opaque value;

	SLIM_ENTER(TProfile_WriteAny);
	switch (in_type) {
	case SLIM_PROFILE_TYPE_INTEGER:
		value = in_value;
		break;
	case SLIM_PROFILE_TYPE_STRING:
		value = (slim_opaque)String_NewTS((TString)in_value);
		if (value == slim_nil)
			return slim_false;
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		value = (slim_opaque)slim_vhandle_alloc(in_size);
		if (value == slim_nil)
			return slim_false;
		slim_memcpy(slim_vhandle_locate((slim_vhandle)value), slim_vhandle_locate((slim_vhandle)in_value), in_size);
		slim_vhandle_unlocate((slim_vhandle)value);
		slim_vhandle_unlocate((slim_vhandle)in_value);
		break;
	default:
		return slim_false;
	}

	return TProfile_WriteAnyX(in_profile, in_section, in_key, in_type, value, in_size);
}

/* -function-
  write any type value(don't copy data)
 */
slim_bool
TProfile_WriteAnyX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_type, slim_opaque in_value, slim_int in_size)
{
	struct TProfileSection_ *sect;
	struct TProfileKey_ *key;
	slim_int size, size_old;

	size_old = 0;

	SLIM_ENTER(TProfile_WriteAnyX);
	SLIM_ASSERT(in_profile != slim_nil && in_section != slim_nil && in_key != slim_nil);
	if (in_profile == slim_nil || in_section == slim_nil || in_key == slim_nil)
		return slim_false;
	sect = ProfileSearchSection(in_profile, in_section, slim_strlen(in_section));
	if (sect == slim_nil) {		/*  no section */
		sect = ProfileNewSectionSS(in_profile, slim_nil, in_section, slim_strlen(in_section));
		if (sect == slim_nil)
			return slim_false;
	}

	key = ProfileSearchKey(sect, in_key);
	if (key == slim_nil) {
		/* create key if need */
		key = ProfileNewKeySS(in_profile, sect, in_key, slim_strlen(in_key));
		if (key == slim_nil)
			return slim_false;
		TProfile_SetDirtyFlag(in_profile, slim_true);
	} else if (key->fSize) {
		if (key->fType == in_type) {
			/* check whether they are same value. */
			switch (in_type) {
			case SLIM_PROFILE_TYPE_INTEGER:
				if (key->fValue.fInteger == (slim_int)in_value)
					return slim_true;
				break;
			case SLIM_PROFILE_TYPE_STRING:
				if (TString_EqualTS(key->fValue.fString, (TString)in_value)) {
					TString_Delete((TString)in_value);
					return slim_true;
				}
				break;
			case SLIM_PROFILE_TYPE_BINARY:
				{
					slim_byte *p, *q;

					if (in_size == Profile_GetDataSize(key)) {
						p = slim_vhandle_lock(key->fValue.fBinary);
						q = slim_vhandle_lock((slim_vhandle)in_value);
						if (!slim_memcmp(p, q, in_size)) {
							slim_vhandle_unlock(key->fValue.fBinary);
							slim_vhandle_unlock((slim_vhandle)in_value);
							slim_vhandle_free((slim_vhandle)in_value);
							return slim_true;
						}
						slim_vhandle_unlock(key->fValue.fBinary);
						slim_vhandle_unlock((slim_vhandle)in_value);
					}
				}
				break;
			}
		}
		/* discard old value */
		TProfile_SetDirtyFlag(in_profile, slim_true);
		size_old = key->fSize + SLIM_PROFILE_SIZEOF_HEADER;
		size = TString_Length(key->fKeyName) * sizeof(slim_char) + 1;
		size = PROFILE_ALIGN(size);
		key->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
		switch (key->fType) {
		case SLIM_PROFILE_TYPE_INTEGER:
			break;
		case SLIM_PROFILE_TYPE_STRING:
			TString_Delete(key->fValue.fString);
			break;
		case SLIM_PROFILE_TYPE_BINARY:
			slim_vhandle_free(key->fValue.fBinary);
			break;
		case SLIM_PROFILE_TYPE_MULTISTRING:
			{
				int i;

				for (i = 0; i < key->fValue.fMultiString.fSize; i++)
					if (key->fValue.fMultiString.fArray[i])
						TString_Delete(key->fValue.fMultiString.fArray[i]);
				if (key->fValue.fMultiString.fArray)
					slim_memory_free(key->fValue.fMultiString.fArray);
			}
			break;
		}
	}
	key->fType = in_type;
	switch (in_type) {
	case SLIM_PROFILE_TYPE_INTEGER:
		key->fValue.fInteger = (slim_int)in_value;
		key->fSize += sizeof(key->fValue.fInteger) + SLIM_PROFILE_SIZEOF_HEADER;
		break;

	case SLIM_PROFILE_TYPE_STRING:
		key->fValue.fString = (TString)in_value;
		size = TString_Length(key->fValue.fString) * sizeof(slim_char) + 1;
		size = PROFILE_ALIGN(size);
		key->fSize += size + SLIM_PROFILE_SIZEOF_HEADER;
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		key->fValue.fBinary = (slim_vhandle)in_value;
		size = PROFILE_ALIGN(in_size);
		key->fSize += size + SLIM_PROFILE_SIZEOF_HEADER;
		break;
	case SLIM_PROFILE_TYPE_MULTISTRING:
		break;
	}
	while (sect != slim_nil) {
		sect->fSize += key->fSize + SLIM_PROFILE_SIZEOF_HEADER - size_old;
		sect = sect->fParent;
	}

	return slim_true;
}

/* -function-
  search section
 */
static struct TProfileSection_ *
ProfileSearchSection(TProfile *in_profile, slim_char *in_section, slim_int in_len)
{
	struct TProfileSection_ *curSect;
	slim_char *sname;
	slim_int rest, clen;

	while (in_len > 0 && in_section[in_len - 1] == SLIM_PROFILE_PATH_SEPARATOR)
		in_len--;
	while (in_len > 0 && in_section[0] == SLIM_PROFILE_PATH_SEPARATOR) {
		in_section++;
		in_len--;
	}

	/* linear search... */
	rest = in_len;
	sname = in_section;

	if (in_profile->fSectionRef.fCurrentSection) {
		if (in_len)
			curSect = in_profile->fSectionRef.fCurrentSection->fChildren;
		else
			return in_profile->fSectionRef.fCurrentSection;
	} else {
		curSect = in_profile->fSectionList.fChildren;
	}
	while (curSect != slim_nil) {
		clen = TString_Length(curSect->fSectionName);
		if (TString_EqualSS(curSect->fSectionName, sname, clen)) {
			if (rest == clen) /* exactly match */
				return curSect;

			if (*(sname + clen) != SLIM_PROFILE_PATH_SEPARATOR) {
				curSect = curSect->fNext;
				continue;
			}
			rest -= clen + 1;
			sname += clen + 1;
			curSect = curSect->fChildren;
		} else
			curSect = curSect->fNext;
	}
	return slim_nil;
}


/* -function-
  search key
 */
static struct TProfileKey_ *
ProfileSearchKey(struct TProfileSection_ *in_section, slim_char *in_key)
{
	struct TProfileKey_ *curKey;

	/* linear search... */
	for (curKey = in_section->fKeys.fNext; curKey != slim_nil; curKey = curKey->fNext) {
		if (TString_EqualSS(curKey->fKeyName, in_key, SLIM_MAX(slim_strlen(in_key), TString_Length(curKey->fKeyName)))) {
			/* found */
			return curKey;
		}
	}
	return slim_nil;
}

/* -function-
  create new section(receive section name as substring)
 */
static struct TProfileSection_ *
ProfileNewSectionSS(TProfile *in_profile, struct TProfileSection_ *in_parent, slim_char *in_section, slim_int in_len)
{
	struct TProfileSection_ *newSect;
	slim_split_ss ss[2];
	slim_int size;

	newSect = slim_memory_alloc(sizeof(*newSect));
	if (!newSect) return slim_nil;

	TProfile_SetDirtyFlag(in_profile, slim_true);
	while (in_section[in_len - 1] == SLIM_PROFILE_PATH_SEPARATOR)
		in_len--;
	while (in_section[0] == SLIM_PROFILE_PATH_SEPARATOR) {
		in_section++;
		in_len--;
	}
	SLIM_SPLIT_SS_SET(ss[0], in_section, in_len);
	SLIM_SPLIT_SS_SET(ss[1], in_section, in_len);
	if (slim_rsplboth_char(ss, SLIM_PROFILE_PATH_SEPARATOR)) {
		in_parent = ProfileSearchSection(in_profile, ss[0].s, ss[0].len);
		if (in_parent == slim_nil)
			in_parent = ProfileNewSectionSS(in_profile, in_parent, ss[0].s, ss[0].len);
		if (in_parent == slim_nil) {
			slim_memory_free(newSect);
			return slim_nil;
		}
		in_section = ss[1].s;
		in_len = ss[1].len;
	}

	if (in_parent == slim_nil) {
		if (in_profile->fSectionRef.fCurrentSection)
			in_parent = in_profile->fSectionRef.fCurrentSection;
		else
			in_parent = &in_profile->fSectionList;
	}

	size = in_len + 1;
	size = PROFILE_ALIGN(size);
	newSect->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
	newSect->fSectionName = String_NewSS(in_section, in_len);
	newSect->fNext = in_parent->fChildren;
	in_parent->fChildren = newSect;
	newSect->fChildren = slim_nil;
	newSect->fParent = in_parent;
	newSect->fKeys.fNext = slim_nil;

	while (in_parent != slim_nil) {
		in_parent->fSize += newSect->fSize + SLIM_PROFILE_SIZEOF_HEADER;
		in_parent = in_parent->fParent;
	}
	return newSect;
}

/* -function-
  create new section(receive section name as TString(don't copy))
 */
static struct TProfileSection_ *
ProfileNewSectionTS(TProfile *in_profile, struct TProfileSection_ *in_parent, TString in_section)
{
	struct TProfileSection_ *newSect;

	TProfile_SetDirtyFlag(in_profile, slim_true);
	if (in_parent == slim_nil) {
		if (in_profile->fSectionRef.fCurrentSection)
			in_parent = in_profile->fSectionRef.fCurrentSection;
		else
			in_parent = &in_profile->fSectionList;
	}
	newSect = slim_memory_alloc(sizeof(*newSect));
	if (newSect) {
		slim_int size;

		size = TString_Length(in_section) * sizeof(slim_char) + 1;
		size = PROFILE_ALIGN(size);
		newSect->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
		newSect->fSectionName = in_section;
		newSect->fNext = in_parent->fChildren;
		in_parent->fChildren = newSect;
		newSect->fParent = in_parent;
		newSect->fChildren = slim_nil;
		newSect->fKeys.fNext = slim_nil;

		while (in_parent != slim_nil) {
			in_parent->fSize += newSect->fSize + SLIM_PROFILE_SIZEOF_HEADER;
			in_parent = in_parent->fParent;
		}
	}
	return newSect;
}

/* -function-
  create new key(receive keyname as SubString)
 */
static struct TProfileKey_ *
ProfileNewKeySS(TProfile *in_profile, struct TProfileSection_ *in_section, slim_char *in_key, slim_int in_len)
{
	struct TProfileKey_ *newKey;

	newKey = slim_memory_alloc(sizeof(*newKey));
	if (newKey) {
		slim_int size;

		size = in_len + 1;
		size = PROFILE_ALIGN(size);
		newKey->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
		newKey->fKeyName = String_NewSS(in_key, size);
		if (newKey->fKeyName != slim_nil){
			newKey->fNext = in_section->fKeys.fNext;
			in_section->fKeys.fNext = newKey;
		} else {
			slim_memory_free(newKey);
			newKey = slim_nil;
		}
	}
	if (newKey)
		TProfile_SetDirtyFlag(in_profile, slim_true);

	return newKey;
}

/* -function-
  create new key(receive string name as TString(don't copy)
 */
static struct TProfileKey_ *
ProfileNewKeyTS(TProfile *in_profile, struct TProfileSection_ *in_section, TString in_key)
{
	struct TProfileKey_ *newKey;

	TProfile_SetDirtyFlag(in_profile, slim_true);
	newKey = slim_memory_alloc(sizeof(*newKey));
	if (newKey) {
		slim_int size;

		size = TString_Length(in_key) * sizeof(slim_char) + 1;
		size = PROFILE_ALIGN(size);
		newKey->fSize = size + SLIM_PROFILE_SIZEOF_HEADER;
		newKey->fKeyName = in_key;
		newKey->fNext = in_section->fKeys.fNext;
		in_section->fKeys.fNext = newKey;
	}
	return newKey;
}

/* -function-
  get data size(excluding header size)
 */
static slim_int
Profile_GetDataSize(struct TProfileKey_ *in_key)
{
	slim_int size;

	/* name */
	size = TString_Length(in_key->fKeyName) * sizeof(slim_char) + 1;
	size = PROFILE_ALIGN(size);
	/* name header and value header */
	size += SLIM_PROFILE_SIZEOF_HEADER * 2;

	/* return total - headers */
	return in_key->fSize - size;
}

/* -function-
  Load integer
 */
static slim_bool
ProfileLoad_Integer(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, slim_int *out_value, slim_int *out_read, slim_byte *in_header)
{
	slim_int offset, length;
	unsigned char header[4];

	offset = 0;

	if (in_header == slim_nil) { /* read header */
		if ((*in_profile->fReadFileProc)(in_fd, header, sizeof(header)) != sizeof(header)) {
			/* failed */
			*out_read = offset;
			return slim_false;
		}
	} else
		slim_memcpy(header, in_header, sizeof(header));
	offset += sizeof(header);
	length = (header[1] << 16) | (header[2] << 8) | header[3];

	{ /* read value */
		unsigned char buff[4];
		if (length != sizeof(buff)) {
			*out_read = offset;
			return slim_false;
		}
		if ((*in_profile->fReadFileProc)(in_fd, buff, sizeof(buff)) != sizeof(buff)) {
			/* failed to read value */
			*out_read = offset;
			return slim_false;
		}
		offset += sizeof(buff);
		*out_value = (buff[0] << 24) | (buff[1] << 16) | (buff[2] << 8) | buff[3];
	}
	*out_read = offset;

	return slim_true;
}

/* -function-
  Load String
 */
static slim_bool
ProfileLoad_String(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, TString *out_value, slim_int *out_read, slim_byte *in_header)
{
	slim_int offset, length;
	unsigned char header[4];

	offset = 0;

	if (in_header == slim_nil) { /* read header */
		if ((*in_profile->fReadFileProc)(in_fd, header, sizeof(header)) != sizeof(header)) {
			/* failed to read header */
			*out_read = offset;
			return slim_false;
		}
	} else
		slim_memcpy(header, in_header, sizeof(header));
	offset += sizeof(header);
	length = (header[1] << 16) | (header[2] << 8) | header[3];

	{ /* load value */
		slim_char *str;

		*out_value = String_NewSS(slim_nil, length);
		if (*out_value == slim_nil) {
			*out_read = offset;
			return slim_false;
		}
		str = TString_Lock(*out_value);
		if (str == slim_nil) {
			TString_Delete(*out_value);
			*out_value = slim_nil;
			*out_read = offset;
			return slim_false;
		}
		if ((*in_profile->fReadFileProc)(in_fd, str, length) != length) {
			TString_Unlock(*out_value);
			TString_Delete(*out_value);
			*out_value = slim_nil;
			*out_read = offset + length;;
			return slim_false;
		}
		TString_Unlock(*out_value);
		offset += length;
	}
	*out_read = offset;

	return slim_true;
}

/* -function-
  load binary
 */
static slim_bool
ProfileLoad_Binary(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, slim_vhandle *out_value, slim_int *out_read, slim_byte *in_header)
{
	slim_int offset, length;
	unsigned char header[4];

	offset = 0;

	if (in_header == slim_nil) { /* read header */
		if ((*in_profile->fReadFileProc)(in_fd, header, sizeof(header)) != sizeof(header)) {
			/* failed to read header */
			*out_read = offset;
			return slim_false;
		}
	} else
		slim_memcpy(header, in_header, sizeof(header));
	offset += sizeof(header);
	length = (header[1] << 16) | (header[2] << 8) | header[3];

	{ /* load value */
		void *ptr;

		*out_value = slim_vhandle_alloc(length);
		if (*out_value == slim_nil) {
			*out_read = offset;
			return slim_false;
		}
		ptr = slim_vhandle_lock(*out_value);
		if (ptr == slim_nil) {
			slim_vhandle_free(*out_value);
			*out_value = slim_nil;
			*out_read = offset;
			return slim_false;
		}
		if ((*in_profile->fReadFileProc)(in_fd, ptr, length) != length) {
			slim_vhandle_free(*out_value);
			*out_value = slim_nil;
			*out_read = offset + length;
			return slim_false;
		}
		slim_vhandle_unlock(*out_value);
		offset += length;
	}
	*out_read = offset;

	return slim_true;
}

/* -function-
  load MultiString
 */
static slim_bool
ProfileLoad_MultiString(TProfile *in_profile, slim_opaque in_fd, slim_int in_max, struct TMultiString_ *out_value, slim_int *out_read, slim_byte *in_header)
{
	slim_int offset, i, max, nRead;
	unsigned char header[4];

	offset = 0;
	max = in_max;

	if (in_header == slim_nil) { /* read header */
		if ((*in_profile->fReadFileProc)(in_fd, header, sizeof(header)) != sizeof(header)) {
			/* failed to read header */
			*out_read = offset;
			return slim_false;
		}
	} else
		slim_memcpy(header, in_header, sizeof(header));
	offset += sizeof(header);

	/* load array size */
	if (!ProfileLoad_Integer(in_profile, in_fd, max, &out_value->fSize, &nRead, slim_nil))
		return slim_false;
	offset += nRead;
	max -= nRead;

	/* load strings */
	if (out_value->fSize) {
		out_value->fArray = slim_memory_alloc(sizeof(TString) * out_value->fSize);
		if (out_value->fArray == slim_nil)
			return slim_false;
		slim_memset(out_value->fArray, 0, sizeof(TString) * out_value->fSize);
		for (i = 0; i < out_value->fSize; i++) {
			if (!ProfileLoad_String(in_profile, in_fd, max, &out_value->fArray[i], &nRead, slim_nil))
				return slim_false;
			offset += nRead;
			max -= nRead;
		}
	} else {
		out_value->fArray = slim_nil;
	}
	*out_read = offset;

	return slim_true;
}

/* -function-
  save integer
 */
static slim_bool
ProfileSave_Integer(TProfile *in_profile, slim_opaque in_fd, slim_int in_value, unsigned long *out_cksum)
{
	unsigned char buff[4];

	FILL_HEADER(buff, SLIM_PROFILE_MAGIC_INTEGERHEADER, sizeof(slim_int));
	if (ProfileWriteFile(in_profile, in_fd, buff, sizeof(buff), out_cksum) != sizeof(buff))
		return slim_false;
	buff[0] = (unsigned char)((in_value >> 24) & 0xff);
	buff[1] = (unsigned char)((in_value >> 16) & 0xff);
	buff[2] = (unsigned char)((in_value >> 8) & 0xff);
	buff[3] = (unsigned char)(in_value & 0xff);
	if (ProfileWriteFile(in_profile, in_fd, buff, sizeof(buff), out_cksum) != sizeof(buff))
		return slim_false;
	return slim_true;
}

/* -function-
  save string
 */
static slim_bool
ProfileSave_String(TProfile *in_profile, slim_opaque in_fd, TString in_value, unsigned long *out_cksum)
{
	slim_char header[4], paddata[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	slim_char *str;
	slim_int len, padding;

	/* if in_value is nil,  use 1 + padding length string instead. */
	if (in_value == slim_nil)
		len = 1;
	else
		len = TString_Length(in_value) * sizeof(slim_char) + 1;
	padding = PROFILE_ALIGN(len) - len;
	FILL_HEADER(header, SLIM_PROFILE_MAGIC_STRINGHEADER, len + padding);
	if (ProfileWriteFile(in_profile, in_fd, header, sizeof(header), out_cksum) != sizeof(header))
		return slim_false;
	if (in_value == slim_nil) {
		SLIM_ASSERT(1 + padding == 4);
		if (ProfileWriteFile(in_profile, in_fd, SLIM_T("\0\0\0\0"), 1 + padding, out_cksum) != 1 + padding)
			return slim_false;
		return slim_true;
	}
	str = TString_Lock(in_value);
	if (str == slim_nil)
		return slim_false;
	if (ProfileWriteFile(in_profile, in_fd, str, len, out_cksum) != len) {
		TString_Unlock(in_value);
		return slim_false;
	}
	while (padding > 0) {
		slim_int c =  SLIM_MIN(padding, sizeof(paddata));
		if (ProfileWriteFile(in_profile, in_fd, paddata, c, out_cksum) != c) {
			TString_Unlock(in_value);
			return slim_false;
		}
		padding -= c;
	}

	TString_Unlock(in_value);
	return slim_true;
}

/* -function-
  Save Binary
 */
static slim_bool
ProfileSave_Binary(TProfile *in_profile, slim_opaque in_fd, slim_vhandle in_value, slim_int in_size, unsigned long *out_cksum)
{
	void *ptr;
	slim_int len;
	slim_char header[4];

	len = in_size;
	FILL_HEADER(header, SLIM_PROFILE_MAGIC_BINARYHEADER, len);
	if (ProfileWriteFile(in_profile, in_fd, header, sizeof(header), out_cksum) != sizeof(header))
		return slim_false;
	ptr = slim_vhandle_lock(in_value);
	if (ptr == slim_nil)
		return slim_false;
	if (ProfileWriteFile(in_profile, in_fd, ptr, len, out_cksum) != len) {
		slim_vhandle_unlock(in_value);
		return slim_false;
	}
	slim_vhandle_unlock(in_value);
	return slim_true;
}

/* -function-
  Save MultiString
 */
static slim_bool
ProfileSave_MultiString(TProfile *in_profile, slim_opaque in_fd, struct TMultiString_ *in_value, slim_int in_key_size, unsigned long *out_cksum)
{
	int i;
	unsigned char buff[4];

	FILL_HEADER(buff, SLIM_PROFILE_MAGIC_MULTISTRINGHEADER, in_key_size - SLIM_PROFILE_SIZEOF_HEADER);
	if (ProfileWriteFile(in_profile, in_fd, buff, sizeof(buff), out_cksum) != sizeof(buff))
		return slim_false;
	if (!ProfileSave_Integer(in_profile, in_fd, in_value->fSize, out_cksum))
		return slim_false;
	for (i = 0; i < in_value->fSize; i++) {
		if (!ProfileSave_String(in_profile, in_fd, in_value->fArray[i], out_cksum))
			return slim_false;
	}
	return slim_true;
}

/* */
static slim_int
ProfileWriteFile(TProfile *in_profile, slim_opaque in_fd, slim_char *in_buf, slim_int in_len, unsigned long *out_cksum)
{
	if (out_cksum) {
		ProfileChecksum(in_buf, in_len, out_cksum);
		return in_len;
	} else
		return (*in_profile->fWriteFileProc)(in_fd, in_buf, in_len);
}

/* -function-
  read file and calculate checksum
 */
slim_bool
ProfileLoadChecksum(TProfile *in_profile, slim_opaque in_fd, slim_int in_offset, slim_int in_total, unsigned long *out_cksum)
{
	slim_int rest, cur;
	slim_char buf[256];

	rest = in_total - in_offset;
	while (rest > 0) {
		cur = rest > sizeof(buf) ? sizeof(buf) : rest;
		if ((*in_profile->fReadFileProc)(in_fd, buf, cur) != cur)
			return slim_true;
		ProfileChecksum(buf, cur, out_cksum);
		rest -= cur;
	}
	if (*out_cksum == 0)
		*out_cksum = 0xffff;

	return slim_false;
}

/* calculate checksum */
static int
ProfileChecksum(slim_char *in_buf, slim_int in_len, unsigned long *out_cksum)
{
	unsigned char *p = (unsigned char *)in_buf;
	unsigned long cksum, i, ii;

	/* don't write file but calc cksum */
	i = ii = 0;
	cksum = *out_cksum;
	if (cksum & 0x80000000) {
		ii = 1;
		cksum &= ~0x80000000;
	}
	for (/* nop */; i < in_len; i++, ii++) {
		if (ii & 1)
			cksum += *p++;
		else
			cksum += (*p++ << 8);
	}
	while (cksum & 0xffff0000)
		cksum = (cksum & 0xffff) + ((cksum >> 16) & 0xffff);
	*out_cksum = cksum;
	if (ii & 1)
		*out_cksum |= 0x80000000;

	return 0;
}

static slim_int
slim_format_hex(slim_char *out_buf, slim_int in_n, slim_int sz)
{
	slim_char c[] = "0123456789abcedf";
	slim_char buff[8], *p;
	slim_int i, n;

	SLIM_ASSERT(sz <= sizeof(buff));
	n = in_n;
	p = &buff[sz];
	for (i = 0; i < sz; i++) {
		*--p = c[n & 0xf];
		n >>= 4;
	}
	return slim_format_ss(out_buf, buff, sz);
}

#if 0
struct TFile_ {
	slim_int fFd;
	slim_int fOffset;
	slim_int fBuffOffset;
	slim_int fBuffValid;
	slim_byte fBuff[TFILE_BUFF_SIZE];
};
static slim_bool TFile_Open(TFile *self, slim_char *in_fname, slim_int in_mode);
static slim_bool TFile_Close(TFile *self);
static slim_bool TFile_Read(TFile *self, slim_byte *out_buf, slim_int in_bufsize, slim_int *out_nread);
static slim_bool TFile_Write(TFile *self, slim_byte *out_buf, slim_int in_bufsize, slim_int *out_nread);
#endif


#ifdef SLIM_CONFIG_BUFFER_TEST

/*
Code below is just for test.
In some case, I do not close file and just return for simplicity.
*/

extern slim_opaque slimBufferFileOpen(slim_char *in_fname, slim_int in_flag);
extern void slimBufferFileClose(slim_opaque in_desc);
extern slim_int slimBufferFileRead(slim_opaque in_desc, void *out_buf, slim_int in_len);
extern slim_int slimBufferFileWrite(slim_opaque in_desc, void *in_buf, slim_int in_len);


void
ReadTest(void)
{
	slim_byte buf[1024];
	slim_int res;
	slim_opaque desc;

	desc = slimBufferFileOpen("test1.txt", SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE|SLIM_STREAM_READ);
	if(desc == -1){
		SLIM_DP(("fail open"));
		return ;
	}
	slimBufferFileWrite(desc, "abcdefghijklmnopqrstuvwxyz1234567890", slim_strlen("abcdefghijklmnopqrstuvwxyz1234567890"));
	slimBufferFileClose(desc);
	
	desc = slimBufferFileOpen("test1.txt", SLIM_STREAM_READ);

	if(desc == -1){
		SLIM_DP(("fail open"));
		return ;
	}

	res = slimBufferFileRead(desc, buf, 2); /* in page, "abcd" */
	if(0 != slim_memcmp(buf, "ab", 2)){
		SLIM_DP(("fail a"));
		return ;
	}

	res = slimBufferFileRead(desc, buf, 1); /* just read 'c' from page */
	if(0 != slim_memcmp(buf, "c", 1)){
		SLIM_DP(("fail b"));
		return ;
	}

	/* read 'd' from page and
	prepare new page that is "efgh" and read "ef" from page */
	res = slimBufferFileRead(desc, buf, 3); 
	if(0 != slim_memcmp(buf, "def", 3)){
		SLIM_DP(("fail c"));
		return ;
	}

	/* read "gh" from page and read "ijklm" from file,
	not prepare page */
	res = slimBufferFileRead(desc, buf, 7);
	if(0 != slim_memcmp(buf, "ghijklm", 7)){
		SLIM_DP(("fail d"));
		return ;
	}

	/* prepare page that containg "nopq" and read "nop" from page */
	res = slimBufferFileRead(desc, buf, 3);
	if(0 != slim_memcmp(buf, "nop", 3)){
		SLIM_DP(("fail e"));
		return ;
	}

	/* read "q" */
	res = slimBufferFileRead(desc, buf, 1);
	if(0 != slim_memcmp(buf, "q", 1)){
		SLIM_DP(("fail f"));
		return ;
	}

	/* read "rstu" */
	res = slimBufferFileRead(desc, buf, 4);
	if(0 != slim_memcmp(buf, "rstu", 4)){
		SLIM_DP(("fail g"));
		return ;
	}
	
	slimBufferFileClose(desc);

	SLIM_DP(("success"));
}


#define BEGIN_WRITE_TEST(name) \
	desc = slimBufferFileOpen((name), SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE); \
	if(desc == -1){ \
		SLIM_DP(("fail open")); \
		return ; \
	}

#define BEGIN_WRITE_RESULT_VERIFY(name) \
	SLIM_LOG_FUNCENTER(File, Open, 0, ("readopen %s", (name))); \
	result_desc = slimFileOpenPeer((name) , SLIM_STREAM_READ); \
	SLIM_LOG_FUNCEXIT(("ret=%d", result_desc)); \
	if(desc == -1){ \
		SLIM_DP(("fail open")); \
		return ; \
	}

#define VERIFY_RESULT(name, test_str) \
	BEGIN_WRITE_RESULT_VERIFY(name); \
	SLIM_LOG_FUNCENTER(File, Read, result_desc, ("size=%d", slim_strlen(test_str))); \
	slimFileReadPeer(result_desc, buf, slim_strlen(test_str)); \
	SLIM_LOG_FUNCEXIT(("ret=?")); \
	if(0 != slim_memcmp(buf, test_str, slim_strlen(test_str))){ \
		SLIM_DP(("fail %s", test_str)); \
		return ; \
	} \
	SLIM_LOG_FUNCENTER(File, Close, result_desc, ("")); \
	slimFileClosePeer(result_desc); \
	SLIM_LOG_FUNCEXIT("");


void
WriteTest(void)
{
	slim_byte buf[1024];
	slim_int desc, result_desc;


	BEGIN_WRITE_TEST("test2.txt");

	slimBufferFileWrite(desc, "abc", 3); /* in page "abc" . no written binary */
	slimBufferFileClose(desc); /* page flush */

	VERIFY_RESULT("test2.txt", "abc");

	BEGIN_WRITE_TEST("test3.txt");
	slimBufferFileWrite(desc, "abc", 3); /* in page "abc" . no written binary */
	slimBufferFileWrite(desc, "def", 3); /* flush "abc" and write buffer to "def".*/
	slimBufferFileClose(desc); /* page flush, "abcdef" is written. */


	VERIFY_RESULT("test3.txt", "abcdef");


	BEGIN_WRITE_TEST("test4.txt");
	slimBufferFileWrite(desc, "abcdefg", 7); /* just write. no buffering */
	slimBufferFileClose(desc);

	VERIFY_RESULT("test4.txt", "abcdefg");


	BEGIN_WRITE_TEST("test5.txt");
	slimBufferFileWrite(desc, "abc", 3); /* write to buffer */
	slimBufferFileWrite(desc, "defgh", 5); /* flush buffer and write to file */
	slimBufferFileWrite(desc, "ijk", 3); /* write to buffer */
	slimBufferFileClose(desc); /* flush */

	VERIFY_RESULT("test5.txt", "abcdefghijk");

	BEGIN_WRITE_TEST("test6.txt");
	slimBufferFileWrite(desc, "abc", 3); /* write to buffer */
	slimBufferFileWrite(desc, "de", 2); /* flush buffer and write to buf */
	slimBufferFileWrite(desc, "f", 1); /* write to buffer */
	slimBufferFileClose(desc); /* flush */

	VERIFY_RESULT("test6.txt", "abcdef");

	BEGIN_WRITE_TEST("test7.txt");
	slimBufferFileWrite(desc, "abcd", 4); /* write to buffer */
	slimBufferFileClose(desc); /* flush */

	VERIFY_RESULT("test7.txt", "abcd");

	BEGIN_WRITE_TEST("test8.txt");
	slimBufferFileWrite(desc, "abcd", 4); /* write to buffer */
	slimBufferFileWrite(desc, "ef", 2); /* write to buffer */
	slimBufferFileClose(desc); /* flush */

	VERIFY_RESULT("test8.txt", "abcdef");


	SLIM_DP(("success"));

}
#endif
