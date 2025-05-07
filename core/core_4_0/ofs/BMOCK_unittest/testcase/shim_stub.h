
#ifndef __SHIM_STUB_H__
#define __SHIM_STUB_H__


HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id);

 HDI_STATUS HDISHIM_FlashFileWrite( const ULONG file_id, 
                                    const ULONG offset,
                                    const UBYTE *data,
                                    const ULONG length,
                                    int         whence);

 HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id, 
                                 const ULONG offset,
                                 UBYTE       *data,
                                 ULONG       *length,
                                 int         whence);

 STATUS HDISHIM_FlashFileOpen(  const UBYTE     *filename,
                                    int             open_mode, 
                                    const BOOLEAN   create,
                                    ULONG           *file_id, 
                                    const ULONG     perm);

HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id);

 HDI_STATUS HDISHIM_FlashFileWrite( const ULONG file_id, 
                                    const ULONG offset,
                                    const UBYTE *data,
                                    const ULONG length,
                                    int         whence);

 HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id, 
                                 const ULONG offset,
                                 UBYTE       *data,
                                 ULONG       *length,
                                 int         whence);

HDI_STATUS HDISHIM_FlashFileDelete(const UBYTE *filename);

HDI_STATUS HDISHIM_FlashFileGetSize(const ULONG file_id, ULONG *file_size);

HDI_STATUS HDISHIM_FlashCreateDirectory(char* pathname, int perm);

HDI_STATUS HDISHIM_FlashDeleteDirectory(char* pathname)  ;


ULONG OSTimeGet(void);

#endif /*__SHIM_STUB_H__*/
