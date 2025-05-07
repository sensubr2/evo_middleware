// stdafx.cpp : source file that includes just the standard includes
// FoxtelUnitTest.pch will be the pre-compiled header
// stdafx.obj will contain the pre-compiled type information
#include "stdafx.h"
// #if _MSC_VER != 1400
// 	#error "Unsupported Version of Complier"
// #endif
// 
// // Need to add it manually in order to allow disabling C4267 warning
// // in the Stdfx.h
// AMS_DEBUG_DEFINE_FILE_INFO("stdafx.cpp");
// AMS_DEBUG_DECLARE;
// 
// #define BOOST_AUTO_TEST_MAIN
// boost::unit_test::test_suite*
// init_unit_test_suite( int argc, char* argv[] ) {
// 	AMS_DEBUG_DEFINE_FUNC_INFO("init_unit_test_suite");
// 	AMS_DEBUG_INIT;
// 	AMS_DEBUG_TRACE(("start\n"));
// 
//     boost::unit_test::auto_unit_test_suite_t* master_test_suite = boost::unit_test::auto_unit_test_suite();
// 
//     boost::unit_test::const_string new_name = boost::unit_test::const_string( "Foxtel Unit Test" );
// 	
//     if( !new_name.is_empty() )
//         boost::unit_test::assign_op( master_test_suite->p_name.value, new_name, 0 );
// 
//     master_test_suite->argc = argc;
//     master_test_suite->argv = argv;
// 
//     return master_test_suite;
// }
// #define BOOST_LIB_NAME boost_unit_test_framework
// #include <boost/config/auto_link.hpp>
