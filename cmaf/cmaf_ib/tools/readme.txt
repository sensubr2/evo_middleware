CMAF functional test using DBUS

python ci-packageManagerService.py


build/rebuild cmaf (-n means no unit test)
 python tools/build_tests.py -n

cmaf_dev.sh: NOT Valid anymore

./cmaf_dev -platform directfbegl_vssonrdk -plugin EvDevIr &
cmaf_lauch.sh NOT valid anymore

run_test.py, not working
ls: cannot access ../uhfdk-main*.deb: No such file or directory

dbug-test.py ??
dbus-send  --type=method_call --dest='com.cisco.vss.packageManager' '/com/cisco/vss/packageManager' 'com.cisco.vss.receive' string:'service' string:'com.cisco.vss.DBustests' string:'cmd.packageManager' string:'{"what": "list", "clientContext": "com.cisco.vss.DbusTests", "params": {"packageId" :  "epgapp","packageVersion" : "1"}}'

On Ubuntu:
sometime it's very slow for cmaf to send back response.

Notes:

py.test is NOT working for this test. it's complaining about the globle vars not defined.

it's NOT possible to insert the dbus requests into Unit tests because it's ASYNC for DBUS.
Unit tests just run one by one without waiting for the return of the messages.
So all tests will be executed in another function, where dbus request will be sent out one by one.
And in the message handling function, it would wait until all response return. Meanwhile, the returned messages
will be stored in a global var.
  Once we have all requests being responded,
event loop will be stopped.

To simulate the output like qtest, a lot of print used to generate the qtest like output in stdout.
