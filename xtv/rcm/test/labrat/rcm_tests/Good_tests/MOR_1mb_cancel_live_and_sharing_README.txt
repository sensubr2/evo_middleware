The scenario tested is:

time    100              105              110
		 |                |                |
Live + A |---------------------------------| 
B		 |---------------------------------| PPV
C                         |----------------| PPV

Rec A is a regular oser booking on ch.1, from time 100 to 110. Time units is in seconds.
Rec B is a PPV recording on ch.2, from time 100 to 110.
Rec C is a PPV on ch.3, from time 105 to 115.
Live is in on ch.1

The test starts at time 0, when A and B are in SGT and C is in PTT. 
Live, A and B should have tuners assigned (Live and A are sharing a tuner).
C tries to assign a tuner but fails.

Time is changed to 40 - nothing should change.

Time is changed to 46 - a 1-minute before notification is sent from the RCM to the EPG.
*** NOTE: This should work with time=45, but for some reason the XCLIENT_SendNotification mock
times out and when the code tries to notify EPG of the conflict its call to SendNotification()
returns an error which causes an assert. *** NOTE end
EPG begins a conflict session and performs TIC queries, all are verified in the test:
Affecting jobs - B, C
Dependent job - A
Initiating job - C
Monitored job - live
Sharing with live - A


Time is changed to 100 - Recordings A and B enter body and C enters SGT in a single batch update.
The test checks that the query information hasn't changed for all query types, then commits user resolution to tune away.
Emulating MOR EPGE, the test cancels A (because it is SHARING_WITH_LIVE) through the conflict mechanism, and then tries to tune to channel 3.
The tuning is successful (Assigning resources to the new live returns with E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS), and the
client of the old live is notified with an instruction to replace live. PPV2 becomes pending for that tuner.
The test releases the session and conflict handles and verifies the jobs' assignments.
Old live releases its resources and is destoryed, which triggers a retry notification for PPV2.

The test ends by setting the time to 105, and verifying status quo.

*** NOTE: As a (temporary?) simplification, the test suppresses conflict notifications sent from the RCM before creating the new live.
Suppression is lifted after conflict handle is released. *** NOTE end.
