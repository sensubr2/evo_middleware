package com.nds.core.si.event;


/**
*<p>
*<code>IDVBGenre</code> defines the Content Types (Genre) as defined by DVB
*</p>
*
* The broadcaster can change these values in which case the application is
* responsibile to map the category as per the broadcasters specification.
 **/

public interface IDVBGenre
{
	// This list must be kept in sync with the one in APP Engine.

		/**
		 * Sub Category - All, applicable for all of main genres. This can be used by those client who don't
		 * want to consider '0' as sub genre ALL.
		 */
		public static final int SUB_CATEGORY_ALL = 0x00000100;

		/**
		 * Represents Main Category as MOVIE
		 */
		public static final int CATEGORY_MOVIE_DRAM = 0x00000001;

		/**
		 * Sub Category - General
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Detective Thriller
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_DETECTIVE_THRILLER = 0x00000001;

		/**
		 * Sub Category - Adventure Western War
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_ADVENTURE_WESTERN_WAR = 0x00000002;

		/**
		 * Sub Category - Fantasy Horror
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_SCIENCE_FANTASY_HORROR = 0x00000003;

		/**
		 * Sub Category - Comedy
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_COMEDY = 0x00000004;

		/**
		 * Sub Category - MeloDrama
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_SOAP_MELODRAMA_FOLKLORIC = 0x00000005;

		/**
		 * Sub Category - Romance
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_ROMANCE = 0x00000006;

		/**
		 * Sub Category - Relogious classical hostorical
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_SERIOUS_CLASSICAL_RELIGIOUSHISTORICAL = 0x00000007;

		/**
		 * Sub Category - Adult
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_ADULT = 0x00000008;

		/**
		 * Sub Category - User Defined
		 */
		public static final int MOVIE_DRAMA_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - News
		 */
		public static final int CATEGORY_NEWS_AFFAIRS = 0x00000002;

		/**
		 * Sub Category - General
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Weather Report
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_NEWS_WEATHER_REPORT = 0x00000001;

		/**
		 * Sub Category - News Magazine
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_NEWS_MAGAZINE = 0x00000002;

		/**
		 * Sub Category - Documentary
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_DOCUMENTARY = 0x00000003;

		/**
		 * Sub Category - Interview debate
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_DISCUSSION_INTERVIEW_DEBATE = 0x00000004;

		/**
		 * Sub Category - User defined
		 */
		public static final int NEWS_AFFAIRS_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - Games
		 */
		public static final int CATEGORY_SHOW_GAME = 0x00000003;

		/**
		 * Sub Category - General
		 */
		public static final int SHOW_GAME_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Game Quiz
		 */
		public static final int SHOW_GAME_SUB_CATEGORY_SHOW_GAME_QUIZ = 0x00000001;

		/**
		 * Sub Category - Variety show
		 */
		public static final int SHOW_GAME_SUB_CATEGORY_VARIETY_SHOW = 0x00000002;

		/**
		 * Sub Category - Talk Show
		 */
		public static final int SHOW_GAME_SUB_CATEGORY_TALK_SHOW = 0x00000003;

		/**
		 * Sub Category - User Defined
		 */
		public static final int SHOW_GAME_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - Sports
		 */
		public static final int CATEGORY_SPORTS = 0x00000004;

		/**
		 * Sub Category - General
		 */
		public static final int SPORTS_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Events
		 */
		public static final int SPORTS_SUB_CATEGORY_SPECIAL_EVENTS = 0x00000001;

		/**
		 * Sub Category - Magazine
		 */
		public static final int SPORTS_SUB_CATEGORY_MAGAZINE = 0x00000002;

		/**
		 * Sub Category - FootBall soccer
		 */
		public static final int SPORTS_SUB_CATEGORY_FOOTBAL_SOCCER = 0x00000003;

		/**
		 * Sub Category - Tennis Squash
		 */
		public static final int SPORTS_SUB_CATEGORY_TENNIS_SQUASH = 0x00000004;

		/**
		 * Sub Category - Team Sports
		 */
		public static final int SPORTS_SUB_CATEGORY_TEAM_SPORTS = 0x00000005;

		/**
		 * Sub Category - Athletics
		 */
		public static final int SPORTS_SUB_CATEGORY_ATHLETICS = 0x00000006;

		/**
		 * Sub Category - Motor sport
		 */
		public static final int SPORTS_SUB_CATEGORY_MOTOR_SPORT = 0x00000007;

		/**
		 * Sub Category - Water sport
		 */
		public static final int SPORTS_SUB_CATEGORY_WATER_SPORT = 0x00000008;

		/**
		 * Sub Category - winter sport
		 */
		public static final int SPORTS_SUB_CATEGORY_WINTER_SPORT = 0x00000009;

		/**
		 * Sub Category - Equestrian
		 */
		public static final int SPORTS_SUB_CATEGORY_EQUESTRIAN = 0x0000000A;

		/**
		 * Sub Category - Martial sport
		 */
		public static final int SPORTS_SUB_CATEGORY_MARTIAL_SPORT = 0x0000000B;

		/**
		 * Sub Category - user defined
		 */
		public static final int SPORTS_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - Children and youth
		 */
		public static final int CATEGORY_CHILDREN_YOUTH_PROGRAMS = 0x00000005;

		/**
		 * Sub Category - General
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Pre school
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_PRE_SCHOOL_CHILDREN_PROGRAMMES = 0x00000001;

		/**
		 * Sub Category - entertainment 6 to 14
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_ENTERTAINMENT_PROGRAMMES_FOR_6_14 = 0x00000002;

		/**
		 * Sub Category - entertainment 10 to 16
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_ENTERTAINMENT_PROGRAMMES_FOR_10_16 = 0x00000003;

		/**
		 * Sub Category - informational educational school programs
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_INFORMATIONAL_EDUCATIONAL_SCHOOL_PROGRAMS = 0x00000004;

		/**
		 * Sub Category - cartoon puppets
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_CARTOONS_PUPPETS = 0x00000005;

		/**
		 * Sub Category - user defined
		 */
		public static final int CHILDREN_YOUTH_PROGRAMS_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - Music Ballet Dance
		 */
		public static final int CATEGORY_MUSIC_BALLET_DANACE = 0x00000006;

		/**
		 * Sub Category - General
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Rock Pop
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_ROCK_POP = 0x00000001;

		/**
		 * Sub Category - Classical
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_SERIOUS_CLASSICAL_MUSIC = 0x00000002;

		/**
		 * Sub Category - Traditional
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_FOLK_TRADITIONAL_MUSIC = 0x00000003;

		/**
		 * Sub Category - Jazz
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_JAZZ = 0x00000004;

		/**
		 * Sub Category - Opera
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_MUSICAL_OPERA = 0x00000005;

		/**
		 * Sub Category - Ballet
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_BALLET = 0x00000006;

		/**
		 * Sub Category - User defined
		 */
		public static final int MUSIC_BALLET_DANCE_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - arts and culture
		 */
		public static final int CATEGORY_ARTS_CULTURE = 0x00000007;

		/**
		 * Sub Category - General
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_WITHOUT_MUSIC_GENERAL = 0x00000000;

		/**
		 * Sub Category - Performing Arts
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_PERFORMING_ARTS = 0x00000001;

		/**
		 * Sub Category - Fine Arts
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_FINE_ARTS = 0x00000002;

		/**
		 * Sub Category - Religion
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_RELIGION = 0x00000003;

		/**
		 * Sub Category - Traditioanl Arts
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_POPULAR_CULTURE_TRADITIONAL_ARTS = 0x00000004;

		/**
		 * Sub Category - Literature
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_LITERATURE = 0x00000005;

		/**
		 * Sub Category - Film Cinema
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_FILM_CINEMA = 0x00000006;

		/**
		 * Sub Category - Film Video
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_EXPERIMENTAL_FILM_VIDEO = 0x00000007;

		/**
		 * Sub Category - Broadcasting press
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_BRAODCASTING_PRESS = 0x00000008;

		/**
		 * Sub Category - new media
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_NEW_MEDIA = 0x00000009;

		/**
		 * Sub Category - culture magazine
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_ARTS_CULTURE_MAGAZINES = 0x0000000A;

		/**
		 * Sub Category - fashion
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_FASHION = 0x0000000B;

		/**
		 * Sub Category - user defined
		 */
		public static final int ARTS_CULTURE_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category - social, political and economics
		 */
		public static final int CATEGORY_SOCIAL_POLITICAL_ECONOMICS = 0x00000008;

		/**
		 * Sub Category - General
		 */
		public static final int SOCIAL_POLITICAL_ECONOMICS_SUB_CATEGORY_GENERAL = 0x00000000;

		/**
		 * Sub Category - Reports documentary
		 */
		public static final int SOCIAL_POLITICAL_ECONOMICS_SUB_CATEGORY_MAGAZINES_REPORTS_DOCUMENTARY = 0x00000001;

		/**
		 * Sub Category - social advisory
		 */
		public static final int SOCIAL_POLITICAL_ECONOMICS_SUB_CATEGORY_ECONOMICS_SOCIAL_ADVISORY = 0x00000002;

		/**
		 * Sub Category - people
		 */
		public static final int SOCIAL_POLITICAL_ECONOMICS_SUB_CATEGORY_REMARKABLE_PEOPLE = 0x00000003;

		/**
		 * Sub Category - user defined
		 */
		public static final int SOCIAL_POLITICAL_ECONOMICS_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category of education, science and
		 * factual(CATEGORY_EDUCATION_SCIENCE_FACTUAL)and subcategory is starts from
		 * EDUCATION_SCIENCE_FACTUAL_.
		 */
		public static final int CATEGORY_EDUCATION_SCIENCE_FACTUAL = 0x00000009;

		/**
		 * Sub Category - General
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_TOPICS_GENERAL = 0x00000000;

		/**
		 * Sub Category - Environment
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_NATURE_ANIMALS_ENVIRONMENT = 0x00000001;

		/**
		 * Sub Category - Natural sciences
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_TECHNOLOGY_NATURAL_SCIENCES = 0x00000002;

		/**
		 * Sub Category - Psychological
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_MEDICINE_PHYSIOLOGY_PSYCHOLOGY = 0x00000003;

		/**
		 * Sub Category - expeditions
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_FOREIGN_COUNTRIES_EXPEDITIONS = 0x00000004;

		/**
		 * Sub Category - spiritual sciences
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_SOCIAL_SPIRITUAL_SCIENCES = 0x00000005;

		/**
		 * Sub Category - education
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_FURTHER_EDUCATION = 0x00000006;

		/**
		 * Sub Category - languages
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_LANGUAGES = 0x00000007;

		/**
		 * Sub Category - user defined
		 */
		public static final int EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category of leisure(CATEGORY_LEISURE)and subcategory is starts from
		 * LEISURE_.
		 */
		public static final int CATEGORY_LEISURE = 0x0000000A;

		/**
		 * Sub Category - General
		 */
		public static final int LEISURE_SUB_CATEGORY_HOBBIES_GENERAL = 0x00000000;

		/**
		 * Sub Category - Travel
		 */
		public static final int LEISURE_SUB_CATEGORY_SUB_CATEGORY_TOURISM_TRAVEL = 0x00000001;

		/**
		 * Sub Category - Handicraft
		 */
		public static final int LEISURE_SUB_CATEGORY_HANDICRAFT = 0x00000002;

		/**
		 * Sub Category - Motoring
		 */
		public static final int LEISURE_SUB_CATEGORY_MOTORING = 0x00000003;

		/**
		 * Sub Category - Health
		 */
		public static final int LEISURE_SUB_CATEGORY_FITNESS_HEALTH = 0x00000004;

		/**
		 * Sub Category - cooking
		 */
		public static final int LEISURE_SUB_CATEGORY_COOKING = 0x00000005;

		/**
		 * Sub Category - shopping
		 */
		public static final int LEISURE_SUB_CATEGORY_ADVERTISEMENT_SHOPPING = 0x00000006;

		/**
		 * Sub Category - gardening
		 */
		public static final int LEISURE_SUB_CATEGORY_GARDENING = 0x00000007;

		/**
		 * Sub Category - user defined
		 */
		public static final int LEISURE_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category of others(CATEGORY_OTHERS)and subcategory is starts from
		 * OTHERS_.
		 */
		public static final int CATEGORY_OTHERS = 0x0000000B;

		/**
		 * Sub Category -Language
		 */
		public static final int OTHERS_SUB_CATEGORY_ORIGINAL_LANGUAGE = 0x00000000;

		/**
		 * Sub Category - black and white
		 */
		public static final int OTHERS_SUB_CATEGORY_BLACK_WHITE = 0x00000001;

		/**
		 * Sub Category - unpublished
		 */
		public static final int OTHERS_SUB_CATEGORY_UNPUBLISHED = 0x00000002;

		/**
		 * Sub Category - broadcast
		 */
		public static final int OTHERS_SUB_CATEGORY_LIVE_BROADCAST = 0x00000003;

		/**
		 * Sub Category - 3D Video. 
		 * Application should use this constant to check whether the xpush event is 3D or not.
		 */
		public static final int OTHERS_SUB_CATEGORY_3D_BROADCAST = 0x00000004;

		/**
		 * Sub Category - user defined
		 */
		public static final int OTHERS_SUB_CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Main category of user defined(CATEGORY_USER_DEFINED)and subcategory is
		 * starts from USER_DEFINED_.
		 */
		public static final int CATEGORY_USER_DEFINED = 0x0000000F;

		/**
		 * Sub Category - user defined
		 */
	public static final int USER_DEFINED_SUB_CATEGORY_USER_DEFINED = 0x0000000F;
}
