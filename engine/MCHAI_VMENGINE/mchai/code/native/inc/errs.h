#ifndef __errs_h__
#define __errs_h__

enum fd_err {
	ERR_none = 0,
	ERR_classes_alloc,
	ERR_no_base_fd,
	ERR_fd_buffers_alloc,
    ERR_class_list_alloc,
    ERR_class_lookup_alloc,
    ERR_missing_class,
	ERR_missing_native_method,
	ERR_missing_external_method,
	/* The following set of errors are for axiomatic loader checks */
    ERR_link_private_access = 1000, /* 1000 */
    ERR_link_protected_access, /* 1001 */
    ERR_link_package_access, /* 1002 */
    ERR_link_ref_not_static /* 1003 */
};
typedef enum fd_err FDerr;

#endif
