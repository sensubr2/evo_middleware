#include <errno.h>
#include <unistd.h>
/* private include */
#include <utils_priv_int.h>
#include <nds/xchroot.h>
/**
* 	@brief This function specifies the new root directory for the process to restrict its view of the file system. It uses chroot 
* 	@param[in] path - Null terminated string identifying the path to the directory which is to be the new root directory of the process.
*	@return - returns 0 on success, -1 on failure with errno set to appropriate value
*/
int xchroot(const char *path)
{
    int retval;
    
    OSI_UTILITIES_ENTER();
    retval = chroot(path);
    
    OSI_UTILITIES_INFO(("chroot returned [%d] : errno = [%d]",retval,errno));

    return retval;
}

