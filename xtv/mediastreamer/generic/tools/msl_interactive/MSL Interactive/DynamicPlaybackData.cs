using System;
using System.Collections.Generic;
using System.Text;

namespace MslInteractive
{
    public class DynamicPlaybackData
    {

        #region Delegates
        public delegate void ConnectionChangedDelegate(); 
        #endregion

        #region Data Members

        string[] m_available_files;
        string m_chosen_file;
        bool m_is_enabled; 

        string m_scenario;
        string[] m_available_scenarios;
        string m_strategy;
        string[] m_strategies;
        int m_time_before_switch;
        bool m_is_started;
        long m_test_session_id;
        MslInteractive.WebReference.msl m_msl;
        long m_last_set_speed;
        long m_last_known_position;
        ConnectionChangedDelegate m_connection_changed_delegate; 
        #endregion

        #region Properties

        public string ChosenFilename
        {
            get
            {
                return m_chosen_file; 
            }
            set
            {
                m_chosen_file = value; 
            }
        }

        public string Scenario
        {
            get
            {
                return m_scenario;
            }
            set
            {
                m_scenario = value;
            }

        }

        public string ChosenStrategy
        {
            get
            {
                return m_strategy;
            }
            set
            {
                m_strategy = value;
            }
        }

        public int TimeBeforeSwitch
        {
            get
            {
                return m_time_before_switch;
            }
            set
            {
                m_time_before_switch = value;
            }

        }

        public string[] Availablefiles
        {
            get
            {
                return m_available_files; 
            }
        }
        public string[] AvailableScenarios
        {
            get
            {
                return m_available_scenarios;
            }
        }
        public string[] AvailableStrategies
        {
            get
            {
                return m_strategies;
            }
        }
        #endregion

        #region Public Methods

        public DynamicPlaybackData(WebReference.msl msl)
        {
            m_msl = msl;
            m_last_set_speed = 1000;
            m_last_known_position = 0;
            m_is_started = false;
            m_available_files = new string[1];
            HandleGetEnries(); 
            m_scenario = "1";
            m_available_scenarios = new string[] { "1", "2", "3", "4" };
            m_strategies = new string[] { "one splice at a time", "window" }; 
            m_strategy = "window";
            m_time_before_switch = 15; 

        }

        public void SetSpeed(long speed)
        {
            m_msl.SubstPlaybackSetSpeed(m_test_session_id, speed);
            m_last_set_speed = speed;
        }

        public void GetSpeed(out long speed)
        {
            long result;
            m_msl.SubstPlaybackGetSpeed(m_test_session_id, out speed, out result);
        }

        public void GetPosition(out long position)
        {
            long result; 
            m_msl.SubstPlaybackGetPosition(m_test_session_id, out position, out result);
            m_last_known_position = position; 
        }

        public void SetPosition(long position)
        {
            m_msl.SubstPlaybackSetPosition(m_test_session_id, position, WebReference.POSITIONREF.EPOSITIONREFBEGIN);
            m_last_known_position = position;
        }

        public bool IsStarted()
        {
            return m_is_started;
        }

        public void StartSubstPlayback(string filename, string scenario, int time_before_switch, string mode)
        {
            long result;
            m_scenario = scenario;
            m_strategy = mode;
            m_time_before_switch = time_before_switch;
            m_chosen_file = filename; 
            m_msl.SubstPlaybackStart(filename, long.Parse(scenario), time_before_switch, StrategyToLong(mode), out m_test_session_id, out result);
            m_is_started = true; 
        }

        public void StopSubstPlayback()
        {
            m_msl.SubstPlaybackEnd(m_test_session_id);
            m_is_started = false;
        }

        public void ConnectionStatusChanged(object sender, bool is_connected, bool id_changed)
        {
            if (!is_connected)
            {
                m_is_enabled = false;
                m_is_started = false; 
                m_connection_changed_delegate(); 
            }
            else if (id_changed)
            {
                HandleGetEnries(); 
                if (m_connection_changed_delegate != null)
                {
                    m_connection_changed_delegate();
                }
            }
        }

        public void SetConnectionChangedHandler(ConnectionChangedDelegate d)
        {
            m_connection_changed_delegate = d; 
        }

        internal bool IsEnabled()
        {
            return m_is_enabled; 
        }

        #endregion

        #region Private methods
        private long StrategyToLong(string mode)
        {
            long result = 0;
            for (long i = 0; i < m_strategies.Length; ++i)
            {
                if (m_strategies[i].Equals(mode))
                {
                    result = i;
                }
            }
            return result;
        }

        private void HandleGetEnries()
        {
            long result;
            string filenames;
            try
            {

                m_is_enabled = true;
                m_msl.GetEntries(out filenames, out result);
                m_available_files = filenames.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);
                m_chosen_file = m_available_files[0];
            }
            catch (Exception e)
            {
                e.GetHashCode(); 
                m_is_enabled = false;
                m_available_files = new string[1];
                m_available_files[0] = "";
                m_chosen_file = ""; 
            }

        }

        #endregion

    } // end of class
} // end of namespace
