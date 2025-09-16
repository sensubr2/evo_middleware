import sys
import logging
import unittest
import logging.config
import time
from random import randint


logging_config_dict = {
  'version' : 1,
    'formatters' : {
		'full' : {
			'format' : '%(asctime)s: %(levelname)s: %(filename)s: %(funcName)s: %(name)s: %(message)s',
			'datefmt' : '%H:%M:%S'
		}
    },
    'handlers' : {
	        'console' : {
			'class' : 'logging.StreamHandler',
			'formatter' : 'full',
			},
		"fileHandler" : {
			"class" : "logging.FileHandler",
			"formatter" : "full",
			"filename" : "./run_dunash_host_on_native.log",
			"mode" : "w"
			}
     },
    'loggers' : {
		'dunash' : {
                        'propagate' : False,
			'handlers' : ['console'],
			'level' : 'WARNING',
		}
	 },
     'root' : {
		'handlers' : ['fileHandler'],
		'level' : 'DEBUG'
	 },
}

logging.config.dictConfig(logging_config_dict)
#logging.basicConfig(filename='./run_dunash_host_on_native.log',level=logging.DEBUG)


from ms_dunash_host_actives_gen import MsTarget
from ms_dunash_constants import constants
from dunash.test_driver.handlers import PassiveHandler
from ms_test_case import MsTestCase
import test_init, test_live_to_network, test_record, test_playback_to_network, test_hub1, test_playback_open_range, test_playback_open_range_error

class const:
    pass


def main():

    targetIP = "localhost"
    port = 47668
    unittestGuiStream = sys.stderr

    if len(sys.argv) == 1:
        port = 47668
    elif len(sys.argv) == 2:
        port = int(sys.argv[1])      
    else:
        print 'Usage: media_streamer_unittest [port]'
        sys.exit(1)

    logging.debug('using IP: %s, Port: %d',targetIP, port)

    MsTestCase.ms_target = MsTarget(targetIP, port, PassiveHandler)
    
    MsTestCase.targetIP = targetIP
    MsTestCase.httpPort = randint(20001,29999)
    #MsTestCase.httpPort = 13456

    unittestGuiStream.write('\n')
    unittestGuiStream.write('*************************************\n')
    unittestGuiStream.write('* Starting Media Streamer Unit Test *\n')
    unittestGuiStream.write('*************************************\n')
	
    testSuites = [test_record,test_playback_to_network,test_playback_open_range,test_playback_open_range_error ,test_live_to_network,test_hub1]
    testSuitesNames = ['Record','Playback To Network','Playback To Network Open Range','Playback To Network Open Range Error' ,'Live To Network','Hub1']
	
    unittestGuiStream.write(' Select Suites To Run: \n')
    unittestGuiStream.write(' ********************* \n')
    testIndex = 1
    for testName in testSuitesNames:
        unittestGuiStream.write(' '+str(testIndex)+') '+testName+' \n')
        testIndex += 1
    unittestGuiStream.write(' ' + str(testIndex) + ') ALL \n')
    unittestGuiStream.write(' -----------------------\n')
    unittestGuiStream.write(' Enter Your Selection:  ')
    testSuiteNumStr = raw_input("Enter Your Selection: ")
    testSuiteNum = int(testSuiteNumStr)
    unittestGuiStream.write('\n')
	
    logging.debug('*************************************')
    logging.debug('* Starting Media Streamer Unit Test *')
    logging.debug('*************************************')

#    status = MsTestCase.ms_target.setProcessName("MW_Process")
#    status = MsTestCase.ms_target.setTime()

    MsTestCase.ms_target.HTTPSERVER_API_PBAG_SetParam_Port(0, MsTestCase.httpPort);
    loader = unittest.TestLoader()
    msTests = loader.loadTestsFromModule(test_init)
    if ((testSuiteNum > 7) or (testSuiteNum < 1)):
        unittestGuiStream.write('Error: Select Suite Between 1 - 7\n')
        exit(1)
    elif (testSuiteNum == 7):
        # Run All Suites
        unittestGuiStream.write(' Running All Test Suites...\n')
        for test in testSuites:
            msTests.addTests(loader.loadTestsFromModule(test))
    else:
        unittestGuiStream.write(' Running Selected Suite...\n')
        msTests.addTests(loader.loadTestsFromModule(testSuites[testSuiteNum-1]))
		
    #msTests.addTests(loader.loadTestsFromModule(test_record))
    #msTests.addTests(loader.loadTestsFromModule(test_playback_to_network)) 
    #msTests.addTests(loader.loadTestsFromModule(test_playback_open_range))
    #msTests.addTests(loader.loadTestsFromModule(test_playback_open_range_error))	
    #msTests.addTests(loader.loadTestsFromModule(test_hub1))	
    #msTests.addTests(loader.loadTestsFromModule(test_live_to_network))
	
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(msTests)
    if result.wasSuccessful():
		logging.debug('tests ended successfully')
    else:
		logging.debug('tests ended with failure')

    MsTestCase.ms_target.terminate()

main()

time.sleep(2)

logging.debug('Media Streamer Unit Test Done!')

