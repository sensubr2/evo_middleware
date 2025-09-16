#ifndef META_EXPORT_H_
#define META_EXPORT_H_

#include "msm_deviceman.h" /* for SYSTEMLOCATOR_Handle & MCM_MEDIACONN_HANDLE*/
#include "mfs_low.h"

#include "meta_def.h"


typedef MFS_LOW_FILE_NAME META_MFS_FILE_NAME;
typedef MFS_LOW_FILE_PATH META_MFS_FILE_PATH;

typedef struct _MDI_FILE_DETAILS
{
	META_MFS_FILE_NAME	sourceFileName;
	META_MFS_FILE_NAME	targetFileName;
	XI64				fileLength;
} MDI_FILE_DETAILS;

/*===========================================================================*/
/** @brief init the module - metadata internal function
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaExportInit (void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaExportSecondInit	(void);


/*===========================================================================*/
/** @brief prepare the export, prepare list of files for taransition to the client.
 *
 *	 
 *	 make a files list that needed for playing the requested vfile on the client. the files list includes only files that
 *	 relevant for the vfile (but not all the shrec files). in addition the MDI descriptors (that transfer to the client)
 *	 include only the relevant mblocks
 *
 *	 @param[in]		mcmMediaConnection	mcm connection handle
 *	 @param[in]		vfileLocator			vfile locator
 *	 @param[in]		pCopyBuffer			buffer that used for copy the MDI's files to sub directory
 *	 @param[in]		bufferLen				buffer length
 *	 @param[out]		dirPath				the directory that includes all the files
 *	 @param[out]		numOfFiles			num of files tpp transfer
 *	 @param[out]		paMdiFiles			Array of all MDI files
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaExport_PrepareFiles(
				    MCM_MEDIACONN_HANDLE		mcmMediaConnection,
					SYSTEMLOCATOR_Handle		vfileLocator,
					uint8_t						*pCopyBuffer,	
					uint32_t					bufferLen,
					META_MFS_FILE_PATH			dirPath,
					uint32_t					*numOfFiles,
					MDI_FILE_DETAILS			**paMdiFiles);

/*===========================================================================*/
/** @brief free the export resources
 *
 *	 
 *	 delete the temporary files and the PFR indicator
 *
 *	 @param[in]		mcmMediaConnection	mcm connection handle
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaExport_FreeFiles(MCM_MEDIACONN_HANDLE		mcmMediaConnection);

/*===========================================================================*/
/** @brief power failure recovery
 *
 *	 delete temporary files that remain after reboot during export
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaExportRebootRecovery (void);

/*===========================================================================*/
/** @brief return the files list as returned by MetaExport_PrepareFiles
 *
 *	 
 *	 test functino - should be removed after finish MSL testing
 *
 *	 @param[in]		mcmMediaConnection	mcm connection handle
 *	 @param[out]		dirPath				the directory that includes all the files
 *	 @param[out]		pnumOfFiles			num of files tpp transfer
 *	 @param[out]		paMdiFiles			Array of all MDI files
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaExport_GetFilesList(
						MCM_MEDIACONN_HANDLE		mcmMediaConnection,
						META_MFS_FILE_PATH			dirPath,
						uint32_t					*pNumOfFiles,
						MDI_FILE_DETAILS			**paMdiFiles);
#endif

