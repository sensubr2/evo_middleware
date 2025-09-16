The scenario tested is:

time     90 100       105         110            115             135      140          150        160         180    190
		  |  |         |           |              |               |        |            |          |           |      | 

Live + A  |  |---------------------|              |               |        |            |          |           |      | 

B		  |  |---------------------|              |               |        |            |          |           |      | 

C         |  |         |---------- PPV -----------|               |        |            |          |           |      | 

D	      |  |         |                          |---------------|        |            |          |           |      | 

E	  	  |  |         |                          |               |        |----KEEP----|          |           |      | 

F		  |  |         |                          |               |        |-----------------------|           |      | 

G		  |  |-------------------------------------------------------------------------------------|           |      | 

H		     |--------------------------------------------------------------------------------------------------------|

Rec A is a reminder for a PPV on ch.1, for an event from time 100 to 110.  Time units is in seconds.
Rec B is a reminder on ch.2, for an event from time 100 to 110
Rec C is a reminder for a PPV on ch.13, for an event from time 105 to 115
Rec D is a reminder on ch.4, for an event from time 115 to 135
Rec E is a reminder on ch.5, for an event from time 140 to 150, marked as KEEP
Rec F is a reminder on ch.6, for an event from time 140 to 160
Rec G is a reminder on ch.7, for an event from time 100 to 160
Rec H is the booked reminder, on ch.9, for an event from time 100 to 190
Live is in on ch.1

The test starts at time 0, when A, B and H are in SGT and C is in PTT. 
All other reminders are in an undefined record state.
Live should have a tuner assigned to it.

The test checks for disk booking conflict and verifies that it does not exist.
Then it checks for a reminder booking conflict, performs all possible queries and cancels the jobs in the query for all conflicting reminders,
verifying that canceling those jobs actually resolves the conflict.

Conflicting reminders are only those with the same start time as H. This test expects the conflicting jobs to be A, B, G.

