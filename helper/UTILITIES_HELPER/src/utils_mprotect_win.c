#include <sys/types.h>

/**
* 	@brief This function sets the memory protection permissions. For STBS/Windows environment, this function is a stubbed function 
* 	@param[in] addr - memory address to be protected
*	@param[in] len - length of the memory address
*	@param[in] prot - protection flags. See sys/mman.h
*	@return - returns 0 on success, -1 on failure with errno set to appropriate value
*/
int xmprotect(void * addr, size_t len, int prot)
{
    return -1;
}
