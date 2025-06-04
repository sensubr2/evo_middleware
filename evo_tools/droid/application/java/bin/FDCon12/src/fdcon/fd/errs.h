#ifndef __errs_h__
#define __errs_h__

enum fd_err {
	ERR_none = 0,
	ERR_bad_args,
	ERR_init_trees,
	ERR_zip,
	ERR_cload_fail,
	ERR_load_info_alloc,
	ERR_classes_alloc,
	ERR_order_alloc,
	ERR_open_base_fd,
	ERR_no_base_fd,
	ERR_ext_fld_alloc,
	ERR_ext_meth_alloc,
	ERR_ext_ref_not_found,
	ERR_fd_buffers_alloc,
	ERR_class_list_alloc,
	ERR_incr_names_alloc,
	ERR_prune_alloc,
	ERR_parse_inclusion,
	ERR_prune_reset_trees,
	ERR_duplicate_meth_hash,
	ERR_mismatch_class_name,
	ERR_disallow_loading,
	ERR_precon_alloc,
	ERR_ref_map_alloc,
	ERR_pkg_name_alloc,
	ERR_invalid_pkg,
	ERR_invalid_super,
	ERR_max_interfaces,
	ERR_precon_intf_alloc,
	ERR_precon_constants,
	ERR_duplicate_field_hash,
	/* The following set of errors are for axiomatic loader checks */
	ERR_load_abstract_native_code = 1000,
	ERR_load_class_flags, /* 1001 */
	ERR_load_field_flags, /* 1002 */
	ERR_load_method_flags, /* 1003 */
	ERR_load_class_name, /* 1004 */
	ERR_load_method_name, /* 1005 */
	ERR_load_field_name, /* 1006 */
	ERR_load_constant_pool_count, /* 1007 */
	ERR_load_ct_utf8, /* 1008 */
	ERR_load_super_object, /* 1009 */
	ERR_load_super_array, /* 1010 */
	ERR_load_magic, /* 1011 */
	ERR_load_major_version, /* 1012 */
	ERR_load_minor_version, /* 1013 */
	ERR_load_invalid_ct_tag, /* 1014 */
	ERR_load_extra_info, /* 1015 */
	ERR_load_interface, /* 1016 */
	ERR_load_method_desc, /* 1017 */
	ERR_load_method_duplicate, /* 1018 */
	ERR_load_field_name_duplicate, /* 1019 */
	ERR_load_method_code_length, /* 1020 */
	ERR_load_field_desc, /* 1021 */
	ERR_load_dfa_wrong_ct_tag, /* 1022 */
	ERR_load_dfa_invalid_ct_index, /* 1023 */
	ERR_load_duplicate_attribute, /* 1024 */
	ERR_load_field_constant_a, /* 1025 */
	ERR_load_method_code,/* 1026 */
	ERR_load_file_size, /* 1027 */
	ERR_link_interface, /* 1028 */
	ERR_link_abstract_method, /* 1029 */
	ERR_link_private_access, /* 1030 */
	ERR_link_protected_access, /* 1031 */
	ERR_link_package_access, /* 1032 */
	ERR_link_ref_not_static, /* 1033 */
	ERR_link_method_final /* 1034 */
};
typedef enum fd_err FDerr;

#endif
