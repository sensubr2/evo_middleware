//
//  CanaryStatisticsProvider.h
//  iPad
//
//  Created by NDS-Atlanta-Mac-Mini-03 on 10/26/11.
//  Copyright 2011 __MyCompanyName__. All rights reserved.
//

#import <Foundation/Foundation.h>

/* These are the keys for the statisics dictionary. They will allow you to pull out the NSDictionary objects from 
 * the dictionary that is passed back by the 'getAllStatitiscs' method. All dictionaries represent emperical data for the
 * last 24 hours. 
  
 * Value Types in each dictionary:
 * #### APP_CRASHES ####
 * This dictionary containes the number of app crash occurences that occured during
 * the last 24 hours. Key types are NSDates and the value type returned is unsigned int
 * which will always be a value of '1'.
  
 * #### CATALOG_RETRIVAL_DURATION ####
 * This dictionary containes values which represent the amount of time it takes for the
 * epg data to be retrieved from the application server. Key types are NSDates and returned values is an unsigned int.
  
 * #### CDN_ERRORS ####
 * This dictionary containes the number of cdn error occurences that occured during
 * the last 24 hours. Key types are NSDates and the value type returned is an unsigned int
 * which will always be a value of '1'.

 * #### CHANNEL_CHANGE_DURATION ####
 * This dictionary containes values which represent the amount of time it takes for the
 * a channel to tune and begin playing video. Key types are NSDates and returned values is an unsigned int.
 
 * #### CONCURRENCY_ERRORS ####
 * This dictionary containes the number of concurrency error occurences that occured during
 * the last 24 hours. Key types are NSDates and the value type returned is an unsigned int
 * which will always be a value of '1'.

 * #### D3MODEM_CHECK_ERRORS ####
 * This dictionary containes the number of D3Modem check error occurences that occured during
 * the last 24 hours. Key types are NSDates and the value type returned is an unsigned int
 * which will always be a value of '1'.
 
 * #### IN_HOME_ERRORS ####
 * This dictionary containes the number of in home error occurences that occured during
 * the last 24 hours. Key types are NSDates and the value type returned is an unsigned int
 * which will always be a value of '1'.
 
 * #### LAUNCH_DURATION ####
 * This dictionary containes values which represent the amount of time it takes for the
 * application to start. Key types are NSDates and returned value is an unsigned int.
 
 * #### LOGIN_DURATION ####
 * This dictionary containes values which represent the amount of time it takes for the
 * a user authenticated/authorized. Key types are NSDates and returned value is an unsigned int.
 
 * #### BIT_RATE #### 
 * This dictionary containes values which represent the observed bit rate of the MPMoviePlayerController 
 * for a given moment in time.
 * Key types are NSDates and returned value is an unsigned int.
 
 * #### SEGEMENTS_DOWNLOADED ####
 * This dictionary represents the number of dropped frames. Each value in the dictionary is the total
 * number of segements downloaded in 1 mintue time span. 
 * Key types are NSDates and returned value is an unsigned int.
 
 * #### DROPPED_FRAMES ####
 * This dictionary represents the number of dropped frames. Each value in the dictionary is the total
 * number dropped frames that occured in 1 mintue time span. 
 * Key types are NSDates and returned values is unsigned int.
 
 * #### STALLS ####
 * This dictionary represents the number of dropped frames. Each value in the dictionary is the total
 * number stalls that occured in 1 mintue time span. 
 * Key types are NSDates and returned value is an unsigned int.
 
 * #### ERROR_STATS #####
 * This dictionary holds the error codes that have occured over the past 24 hours.
 * Key types are NSDates and returned value is an NSString.

 */ 


static NSString * const APP_CRASHES = @"appCrashes";
static NSString * const CATALOG_RETRIEVAL_DURAITON = @"catalogRetreivaldDuration";
static NSString * const CDN_ERRORS = @"cdnerrors";
static NSString * const CHANNEL_CHANGE_DURATION = @"channelChangeDuraton";
static NSString * const CONCURRENCY_ERRORS = @"concurrencyErrors";
static NSString * const D3MODEM_CHECK_ERRORS = @"d3modemCheckErrors";
static NSString * const IN_HOME_ERRORS = @"inhomeErrors";
static NSString * const LAUNCH_DURATION = @"launchDuration";
static NSString * const LOGIN_DURATION = @"loginDuration";
static NSString * const BIT_RATE = @"bitRate";
static NSString * const MB_TRANSFERED = @"mbTransfered";
static NSString * const SEGMENTS_DOWNLOADED = @"segudidmentsDownloaded";
static NSString * const DROPPED_FRAMES = @"droppedFrames";
static NSString * const STALLS = @"stalls";
static NSString * const ERROR_STATS = @"errorStats";


/* To access the method 'getAllStatistics' there is an object in the application delegate
 * 'canaryEngine' in which you can use to call the method.
 * ex. [appDelegate.canaryEngine getAllStatistics]
 *
 *
 * The dictionaries for each statistic have an NSDate as it's keys. The values
 * for each date are stored as NSNumbers which should then be cast to a unsign int.
 * The value for errors just contain the usnigned int '1'. Error stats is a little
 * different in that the values in those dictionaries are NSStrings which represent the error
 * code number that the client displays to the user. 
 */


@protocol CanaryStatisticsProvider <NSObject>

-(NSDictionary*)getAllStatistics;
-(void)lock;
-(void)unlock;
//Returns a pointer to the CanaryEnginge object held by the App Delegate
extern id getCanaryEngine();

@end
