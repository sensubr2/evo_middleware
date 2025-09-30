import socket

from stubs.default_values import *
from status import *

STUBS = [
{
  "NAME":"FOO_Init",
  "SIGNATURE": {"IN":"(void)", "OUT":"SYSTEM_STATUS"},
  "RETURN":{"TYPE":"SYSTEM_STATUS", "VALUES":[{"VAL":FOO_API_STATUS_OK, "PRIORITY":1},{"VAL":FOO_API_STATUS_FAILURE, "PRIORITY":2}]}
},
{
  "NAME":"FOO_Term",
  "SIGNATURE": {"IN":"(void)", "OUT":"SYSTEM_STATUS"},
  "RETURN":{"TYPE":"SYSTEM_STATUS", "VALUES":[{"VAL":FOO_API_STATUS_OK, "PRIORITY":1},{"VAL":FOO_API_STATUS_FAILURE, "PRIORITY":2}]}
},
{
  "NAME":"FOO_GetInt", 
  "SIGNATURE": {"IN":"(int *bar)", "OUT":"SYSTEM_STATUS"},
  "OUT" : [{"NAME":"bar", "TYPE":"int", "VALUES":[{"VAL":[2], "PRIORITY":1},{"VAL":[5], "PRIORITY":2}], "SIZE":1}],
  "RETURN":{"TYPE":"SYSTEM_STATUS", "VALUES":[{"VAL":FOO_API_STATUS_OK, "PRIORITY":1},{"VAL":FOO_API_STATUS_FAILURE, "PRIORITY":2}]}
},

]

