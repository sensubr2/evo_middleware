import pytest
import requests
import json
import os
from utils import *
from conftest import elk_endpoint, opts
from pprint import pprint
from telnet_util import telnet

__author__ = 'odin'

"""
    1.Test to validate schema of Get applications list
    2.Test to validate install of an application and validate the response schema
    3.Test to validate the start of the installed application
    4.Test to validate the stop of the started application
    5.Test to validate uninstall of an application and validate the response schema
"""

def setup_module(module):
    global applications_url, testApplicationsId, testApplicationsUri

    print "\n< Applications Schema > setup_module "

    applications_url = make_base_url() + "/agg/library/applications"

    # app lists
    testApplicationsId_stb    = "testPackage"
    testApplicationsUri_stb   = "/NDS/testPackage.zip"
    #
    testApplicationsUri_www   =  "http://10.197.35.239/webscape/IB/ref_api/testPackage.zip"
    testApplicationsId_www    = "testPackage"

    testApplicationsUri_www1 = "http://10.60.61.246/ref_api/testPackage.zip"
    testApplicationsId_www1 = "testPackage"
    #
    testApplicationsUri_qml = "http://10.197.35.239/webscape/IB/ref_api//QSampleApp1p0.zip"
    testApplicationsId_qml  = "QSampleApp1p0"

    testApplicationsUri_qml1 = "http://10.60.61.246/ref_api/QSampleApp3p0.zip"
    testApplicationsId_qml1 = "QSampleApp3p0"

    #select app to test
    testApplicationsUri = testApplicationsUri_www
    testApplicationsId  = testApplicationsId_www

    if ( testApplicationsUri == testApplicationsUri_stb):

        # we create a testPackage.zip file directly on the STB (require to have /bin/zip available on the STB)
        cmd_line_stb = ( "/bin/printf '%s' "
                         " '{' "
                         " ' \"package-id\": \"testPackage\", ' "
                         " ' \"package-version\": \"0.1\", ' "
                         " ' \"package-name\": \"Test Package\", ' "
                         " ' \"version\": \"0\", ' "
                         " ' \"description\": \"Basic test Package for REF API\", ' "
                         " ' \"manifest-version\": \"2.0\", ' "
                         " ' \"monitor\": \"true\", ' "
                         " ' \"user-interfaces\": [ ' "
                         " '  { ' "
                         " '  \"id\": \"testPackage\", ' "
                         " '  \"mime-type\": \"application/vss-webapp\", ' "
                         " '  \"launch-uri\": \"http://www.google.com\" ' "
                         " '  }' "
                         " '  ]' "
                         " '  }' "
                         ">/NDS/manifest.json" )



        cmd_line_stb1 = "cd /NDS ; /NDS/bin/zip  testPackage.zip manifest.json ; /bin/sync"

        stbip = opts['stb']['ip']
        stblogin = 'root'

        tn = telnet(stbip)
        tn.login(stblogin, "")
        tn.send_command(cmd_line_stb)
        tn.send_command(cmd_line_stb1)


    time.sleep(2)

  # ELK endpoint data push
  #  epstruct = {}
  #  epstruct['endpoint'] = 'applications'
  #  epstruct['method'] = ['get']
  #  elk_endpoint.update_report(os.path.basename(__file__), epstruct)


# Teardown function module level
def teardown_module(module):
    print "\n< Applications Schema > module level TEARDOWN ..."

def test_applications_list_schema():
    """
        Test to validate applicationsList schema
    """

    response = call_ref_url("get", applications_url)
    assert response.status_code == 200
    print "\nResponse to applications list : \n", response.json()
    assert validate_json_draft4(
        get_schema_path('applications.json'), response.json())

def test_applications_install():
    """
        Test to validate applications installation
    """

    # global testApplicationsId, testApplicationsUri

    time.sleep(2)
    print ("\nSending POST {} for appId: {} at: {} ".format(applications_url,testApplicationsId,testApplicationsUri ))
    response = call_ref_url_without_json_dump("post", applications_url, payload=json.dumps({'appId': testApplicationsId, 'packageURL': testApplicationsUri,"action": "install"}) )

    # Install the  application
    if ( response.status_code == 201 ):
        assert validate_json_draft4( get_schema_path('applicationPost.json'), response.json())

        # "required" : ["appId","packageURL","action"]
        print "Application installed response :"
        print "    appId : ", response.json()['appId']
        print "    packageURL : ", response.json()['packageURL']
        print "    action : ", response.json()['action']

        assert (testApplicationsId == response.json()['appId']) , "appId not matching"

    # other error code
    assert  (response.status_code == 201 ), "Failed to install the applications  "

    time.sleep(2)
    #
    # Get the applications list that should contains testApplicationsId
    #
    response = call_ref_url("get", applications_url)
    assert response.status_code == 200
    # at least one applications
    assert response.json()['count'] != 0, "No applications found "
    # check for testApplicationsId in the list
    app_found = False
    print "Applications List : \n "
    for obj in response.json()['applications']:
        print "   ... ",obj['appId']
        if obj['appId'] == testApplicationsId:
            app_found = True

    assert app_found,  "appId Not found "

def internal_get_firstui_of_package():
    """
        Internal function, getting packageInfos, userInterfacesList and then returning the first Ui of this list
    """
    # global testApplicationsId, testUserInterfaceId
    response = call_ref_url("get", applications_url + '/' + testApplicationsId)
    print ("\nSending GET {} for appId: {} ".format(applications_url, testApplicationsId))
    assert response.status_code == 200
    print "response:", response.json()

    if ( response.status_code == 200 ):
        assert validate_json_draft4(get_schema_path('application.json'), response.json())

        href_packageinfo = response.json()['_links'].get("package").get("href")
        request_packageinfo = make_base_url() + href_packageinfo

        response2 = call_ref_url("get", request_packageinfo)
        print ("\nSending GET {} ".format(request_packageinfo))
        assert response2.status_code == 200
        print "response:", response2.json()

        if ( response2.status_code == 200 ):
            assert validate_json_draft4(get_schema_path('package.json'), response2.json())

            href_uilist = response2.json()['_links'].get("userInterfaces").get("href")
            request_uilist = make_base_url() + href_uilist

            response3 = call_ref_url("get", request_uilist)
            print ("\nSending GET {} ".format(request_uilist))
            assert response3.status_code == 200
            print "response:", response3.json()

            if ( response3.status_code == 200 ):
                assert validate_json_draft4(get_schema_path('userInterfaces.json'), response3.json())

                href_firstui = response3.json()['userInterfaces'][0].get("_links").get("self").get("href")
                request_firstui = make_base_url() + href_firstui

                response4 = call_ref_url("get", request_firstui)
                print ("\nSending GET {} ".format(request_firstui))
                assert response4.status_code == 200
                print "response:", response4.json()
                return href_firstui;


def test_applications_info():
    """
        Test to get packages Info
    """
    internal_get_firstui_of_package()

def test_start_user_interface():
    """
        Test to start testUserInterfaceId
    """
    time.sleep(4)

    href_firstui = internal_get_firstui_of_package()
    request_put = applications_url + '/' + testApplicationsId
    request_put_payload = json.dumps({"action":"LAUNCH","userInterface":href_firstui})

    # Start the application
    print ("\nSending PUT {} with payload: {}".format(request_put, request_put_payload))
    response = call_ref_url_without_json_dump("put", request_put, request_put_payload)

    assert response.status_code == 200, "Failed to start the application  "

def test_stop_user_interface():
    """
        Test to stop testUserInterfaceId
    """
    time.sleep(4)

    href_firstui = internal_get_firstui_of_package()
    request_put = applications_url + '/' + testApplicationsId
    request_put_payload = json.dumps({"action":"DESTROY","userInterface":href_firstui})

    # Stop the application
    print ("\nSending PUT {} with payload: {}".format(request_put, request_put_payload))
    response = call_ref_url_without_json_dump("put", request_put, request_put_payload)

    assert response.status_code == 200, "Failed to stop the application  "

def test_applications_uninstall():
    """
        Test to validate applications uninstallation
    """
    # global testApplicationsId

    time.sleep(2)
    print ("\nSending DELETE {} for appId: {} ".format(applications_url, testApplicationsId))
    response = call_ref_url("delete", applications_url + '/' + testApplicationsId)

    assert response.status_code == 200 , "Failed to uninstall the application  "


