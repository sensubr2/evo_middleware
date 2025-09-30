## Steps to setup pytest virtual environment
--------------------------------------------
	# Linux:
	run the following command
	LINUX_PROMPT> source setenv.sh
	
	# Windows:
	run the bellow commands in sequential order:
	WIN_PROMPT> virtualenv ref_env
	WIN_PROMPT> cd ref_env/Scripts/
	WIN_PROMPT> activate
	WIN_PROMPT> cd ../..
	WIN_PROMPT> pip install -r requirements.txt
	
	NOTE: as a pre-requsite, pip should be installed in system. Also pip should be a accessable in system path
	
	For more information regarding windows virtual environment setup, reffer the link:
	https://wiki.cisco.com/display/SPVSSPE/Aggregation+Server+Component+Tests

## How to run test ?
--------------------
	# run the following command [without image flashing]:	
		$> cd tests
		$> py.test test_<test name>
	
	# run test with report
		$> py.test --html=<report_file_name>.html test_<test name>

	## run test with displaying your custom print message
		$> py.test -sv test_<test name>
	
		OR
		create a pytest.ini file and enter the following. By default the framework contain pytest.ini	
			[pytest]
			addopts = --html=test_report.html --junit-xml=test_report.xml

# How to run test with flash image ?
------------------------------------
	# run the following command:
		$> py.test --flashimg -sv <test_case_name> 

# How to run marking base test cases ?
--------------------------------------
	# Run pytest with following arguments:
		$> py.test -sv -m "<your mark string>" <test files>
		e.g.
		$> py.test -sv -m "sanity" test_*

# How to push data to ELK?
--------------------------
	# ELK listen in 2 ports:
		Kibana @ 5601 [GET]
		elasticsearch @ 9200 [POST]

	# To post the data use the url:
		http://<elk server ip>:9200/<index_name>/<type of data>
	
	# To view Kibana use the following url:
		http://<elk server ip>:5601

	# more detail search google.com :)
 