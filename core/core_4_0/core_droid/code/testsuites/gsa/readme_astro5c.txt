Featue:
	Astro 5c

Testcase design clearcase path:
	MHC_CORE_4_0\Documents\MW Test Team\DROID\Test Design\NDS_MW_CORE_DROID_ASTRO5C_Testcase_Design_And_Traceability.xlsx

Headend configurations:
1. Wishlist – Expired assets cofigured - CI_DROID_EXPIRED1, CI_DROID_EXPIRED2
			Purchased assets configured - CI_DROID_PURCHASED1, CI_DROID_PURCHASED2
2. My Entitlement - HEP server configuration is required (Which is still pending)

Testcase Categorized:
	Test cases 24601 to 24604 - MyWishlist related
	Test cases 24605 to 24608 - LogicalOr related
	Test cases 24609 to 24612 - MySubscription related
	Test cases 24613 to 24614 - Sequential Sorting related
	Test cases 24615 to 24618 - MyEntitlement related
	Test cases 24619 to 24622 - Incremental Suggestion related

CMDC server versions required:
	TWV-2.29.0-27 TWC – 2.29.0-25 and above

Tested On:
	Target: DBS enpab2
	Stream: Evolution simulscript HE

CI status:
	Running on DBS enpab2 target as L2 test cases

To run these test cases:
	Baseline required: 
	MOR_BuildTree_BLD_CI_20.13.48_Evolution_MW_CI_Int@\MHC_BUILD_N_RELEASE_PROJECTS and Above

To enable or disable test cases:
	Modify below file
	/components/droid/application/java/bin/asset/config/L2/gsa_L2.xml 
	Note: Currently My Entitlement related test cases are disabled as HEP server configuration is required.

	Add DroidRunTimeConfig.ini file in bin folder with below content:
		CONFIG_PATH=config/L2/gsalink.xml
		STREAM_TYPE=file

