import os
import json
import pytest
import time
from telnet_util import telnet
import shutil
from report_util import xslt
import elk_utils

from time import sleep
from fixture_utils import cleanup_future_bookings, planner_future_bookings

# Set Globals
opts = ""

# Get current working directory
file_dir = os.path.dirname(os.path.abspath(__file__))
# ELK object
elk_endpoint = elk_utils.EndpointReport()
series_serviceId = 'dvb://ac.1.c8'

config_file = ""
ref_version = "v0.3"
num_bookings = 300
stb_commands_file = str(file_dir) + '/stb_flash_commands.txt'


def pytest_addoption(parser):
    parser.addoption("--flashimg", action="store_true",
                     default=False, help="Flash image on STB")
    parser.addoption("--ci", action="store_true",
                     default=False, help="Flash image on STB")
    parser.addoption("--elk", action="store_true",
                     default=False, help="push Data to ELK")
    parser.addoption("--cleanup", action="store_true",
                     default=False, help="cleanup future booking")


if os.name == 'posix':
    config_file = file_dir + '/config.json'
else:
    config_file = file_dir + '/config_win.json'


def validip(ip):
    return ip.count('.') == 3 and  \
        all(0 <= int(num) < 256 for num in ip.rstrip().split('.'))


def flash_stb(config):
    flashImg = config.getoption('--flashimg')
    if flashImg:
        print "Rebooting and flashing image from conftest ..."
        stbip = opts['stb']['ip']
        stblogin = 'root'
        sleep_time = 120
        # login and reboot
        tnr = telnet(stbip)
        tnr.login(stblogin, "")
        tnr.reboot()
        tnr.close()
        time.sleep(sleep_time)
        # login and flash image
        tn = telnet(stbip)
        tn.login(stblogin, "")

        ci = config.getoption('--ci')

        if ci:
            tn.send_commands(stb_commands_file, 'ci')
        else:
            tn.send_commands(stb_commands_file, 'local')

        print "STB Command flashing complete. waiting for " + \
            str(sleep_time) + " sec."
        time.sleep(sleep_time)
        tn.exit()


def pytest_configure(config):
    global opts

    opts = json.load(open(config_file))

    cfg = config.getoption('--ci')
    if cfg:
        opts['stb']['ip'] = str(os.getenv('CPE_ADDRESS'))
#         opts['mount_path'] = os.getenv('nfs_mount_path')

    if validip(opts['stb']['ip']):
        print "pytest_config: IP & Port: " + opts['stb']['ip'] + \
            " : " + opts['stb']['port']
    else:
        exit(1)

    flash_stb(config)
    
    sleep(5)
    
    ## remove left over un-necessary booking before test start
    if config.getoption('--cleanup'):
        print "Start reseting environment ..."
        cleanup_future_bookings(opts['stb']['ip'], opts['stb']['port'],\
                                planner_future_bookings(opts['stb']['ip'], opts['stb']['port'], \
                                                        'recordingState=notStarted,inProgress'))
        print "Lets start the test ..."
    sleep(5)



def pytest_unconfigure(config):
    global cfg, xmlfile, jsonfile
    xmlfile = config.getoption('--junit-xml')
    jsonfile = config.getoption('--json')


    print "DEBUG: Calling elf function from putil module to upload test report"
    print "XSLT tranformation to generate html report"

    xslttrans = xslt()
    xslttrans.transform("pytest_report.xml",
                        "pytest_template.xsl", "REF_L3_PyTest_Report.html")

#     print "ENDPOINT report:"
#     print elk_endpoint.print_report()

    if config.getoption('--elk'):
        
        elk_endpoint.process_reports_files('pytest_report.json')
    
        print "Final ELK report: "
        print elk_endpoint.print_report()

        elk_utils.elk_http_post(os.path.basename('elk_endpoint.json'))
        

@pytest.fixture(scope="function", autouse=True)
def setup(request):
    pass


@pytest.fixture(scope="function", autouse=True)
def teardown(request):
    #     time.sleep(1)
    pass


@pytest.fixture
def get_opts():
    return opts
