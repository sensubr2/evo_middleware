import requests
import ast
import logging
import signal

from utils import *
from conftest import opts as config
from sleekxmpp import ClientXMPP
from sleekxmpp.xmlstream.handler import Callback
from sleekxmpp.xmlstream.matcher.stanzapath import StanzaPath
from sleekxmpp.xmlstream import register_stanza_plugin
from xml.sax.saxutils import escape, unescape
from device_utils import get_STB_deviceId

"""
XMPP Utils, All XMPP related utils functions should go here
"""

def get_pubsub_id():
    """
    argument: none
    return: <pubsub ID>
    """
    pubsub_id = 'pubsub.' + config['stb']['ip']
    return pubsub_id

def get_xmpp_pubsub_node_name(eventtype):
    """
    argument: eventtype - playout, channel, planner, devicesetting, household
    return: <node name>
    """
    if eventtype == "playout":
        return "playout-events"
    if eventtype == "channel":
        return "channel-events"
    if eventtype == "planner":
        return "planner-events"
    if eventtype == "devicesetting":
        return "device-settings-events"
    if eventtype == "household":
        return "household-events"

def get_xmpp_user_credentials():
    """
    argument: none
    return: Tuple containing Username and Password
    """
    Usercredentials = ('Invalid','Invalid')
    Credentialsresp = requests.get(get_notification_credentials_url())
    assert Credentialsresp.status_code == 200, "Error Getting Credentials from XMPP server"
    Jsoncredentials = Credentialsresp.json()
    Usercredentials = (Jsoncredentials['jid'], Jsoncredentials['password'])
    return Usercredentials

def initiate_xmpp_login(jid, password, post_start_callback, pubsub_msg_received_callback):
    """
    argument: JID, Password, Session start Callback & Pubsub message callback
    return:
    """
    global xmpp, start_callback
    start_callback = post_start_callback
    xmpp = ClientXMPP(jid, password)
    xmpp.register_plugin('xep_0060') # PubSub

    xmpp.add_event_handler('session_start', xmpp_start)
    xmpp.register_handler(Callback('Custom headline iq', StanzaPath('message@type=headline'), pubsub_msg_received_callback))
    xmpp.connect()
    xmpp.process(block=False)
    signal.alarm(10)

def xmpp_start(self):
    """
    This is a callback function, don't call directly
    argument: self,
    return: Nothing
    """
    print "\n XMPP Login successfully"
    signal.alarm(0)
    try:
        xmpp.get_roster()
        xmpp.send_presence()
        start_callback()
        print "Get the roster and Send presence"
    except:
        print "Unable to book the event"
        xmpp.disconnect() # Got Error Exit

def xmpp_stop(pubsub_server, node):
    """
    This will tear down the nodes as well as disconnect
    argument: pubsub_server, node
    return: Nothing
    """
    xmpp_unsubscribe(pubsub_server, node)
    xmpp.disconnect()


def xmpp_subscribe(pubsub_server, node):
    """
    Subscribe the node
    argument: pubsub_server, node,
    return:
    """
    try:
        result = xmpp['xep_0060'].subscribe(pubsub_server, node)
        print('Subscribed %s to node %s' % (xmpp.boundjid.bare, node))
    except:
        print('Could not subscribe %s to node %s' %(xmpp.boundjid.bare, node))
        xmpp.disconnect()

def xmpp_unsubscribe(pubsub_server, node):
    """
    Unsubscribe the registered Node
    argument: pubsub_server, node,
    return:
    """
    try:
        result = xmpp['xep_0060'].unsubscribe(pubsub_server, node)
        print('Unsubscribed %s from node %s' %(xmpp.boundjid.bare, node))
    except:
        logging.error('Could not unsubscribe %s from node %s' %(xmpp.boundjid.bare, node))

def get_notification_credentials_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/households/<device_id>/notifications/credentials
    """
    device_Id = get_STB_deviceId()
    return make_base_url() + str("/household/") + \
        device_Id + str("/notifications/credentials")        

def parsingXML_toJson(msg):
    """
    It takes a XML response, Extracts the Json body, and formats it and return valid Json response
    argument: Notification message
    return: Formatted Json body
    """
    test = str(msg['pubsub_event']['items']['item'])
    offset= test.find("{")
    offsetend= test.find("</")
    a=test[offset:offsetend]
    html_escape_table = {
    "'": "&quot;",
    "'true'": "true",
    "'false'": "false"
    }
    html_unescape_table = {v:k for k, v in html_escape_table.items()}
    extractedJsonresp= ast.literal_eval(unescape(a, html_unescape_table))
    return extractedJsonresp

def parsingXML_toJson_withBoolProp(msg):
    """
    It takes a XML response, Extracts the Json body, and formats it and return valid Json response
    argument: Notification message
    return: Formatted Json body
    """
    test = str(msg['pubsub_event']['items']['item'])
    offset= test.find("{")
    offsetend= test.find("</")
    a=test[offset:offsetend]
    html_escape_table = {
    "'": "&quot;",
    "True": "true",
    "False": "false"
    }
    html_unescape_table = {v:k for k, v in html_escape_table.items()}
    extractedJsonresp= ast.literal_eval(unescape(a, html_unescape_table))
    return extractedJsonresp
def assert_schema_planner_notification(jsonresponse):
    """
    It takes Json response and validates schema
    argument: Notification Json
    return: None
    """
    assert validate_json_draft4(get_schema_path("notification.json"), jsonresponse)

def assert_schema_playout_notification(jsonresponse):
    """
    It takes Json response and validates schema
    argument: Notification Json
    return: None
    """
    assert validate_json_draft4(get_schema_path("playoutNotification.json"), jsonresponse)
