#include <sys/mman.h>
#include <errno.h>
/* private include */
#include <utils_priv_int.h>
#include <nds/xmprotect.h>
/**
* 	@brief This function sets the memory protection permissions. It uses mprotect 
* 	@param[in] addr - memory address to be protected
*	@param[in] len - length of the memory address
*	@param[in] prot - protection flags. See sys/mman.h
*	@return - returns 0 on success, -1 on failure with errno set to appropriate value
*/
int xmprotect(void * addr, size_t len, int prot)
{
    int retval;
    
    OSI_UTILITIES_ENTER();
    retval = mprotect(addr,len,prot);
    
    OSI_UTILITIES_INFO(("mprotect returned [%d] : errno = [%d]",retval,errno));
    /* TODO - Need to check the errno and return EFAULT if mprotect fails for the memory which allocated other than mmap. */
    /* for now, return the retval of mprotect */
    return retval;
}

