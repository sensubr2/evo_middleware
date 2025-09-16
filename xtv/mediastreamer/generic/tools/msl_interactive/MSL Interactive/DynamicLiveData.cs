using System;
using System.Collections.Generic;
using System.Text;

namespace MslInteractive
{
    public class DynamicLiveData
    {

        #region Delegates
        public delegate void ConnectionChangedDelegate();
        #endregion

        #region Data Members
        string m_chosen_channel;
        string[] m_available_channels; 
        string m_scenario;
        string[] m_available_scenarios;
        string m_strategy;
        string[] m_strategies; 
        int m_time_before_switch;
        bool m_is_started;
        long m_test_session_id;
        bool m_is_enabled; 
        MslInteractive.WebReference.msl m_msl;
        ConnectionChangedDelegate m_connection_changed_delegate; 
        #endregion

        #region Properties
   
        public string ChosenChannel
        {
            get
            {
                return m_chosen_channel; 
            }
            set
            {
                m_chosen_channel = value; 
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

        public string[] AvailableChannels
        {
            get
            {
                return m_available_channels;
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

        #region public
        #region constructor
        public DynamicLiveData(MslInteractive.WebReference.msl msl)
        {
            m_msl = msl;
            m_scenario = "0";
            HandleGetChannels();
            m_available_scenarios = new string[] {"0","1","2","3","4"};
            m_strategies = new string[] { "one splice at a time" };
            m_strategy = "one splice at a time"; 
            m_time_before_switch = 15;
        }
        #endregion

        public void LiveStart(string channel, string scenario, string strategy, string time_before_switch_def)
        {
            long result ;
            long l_time_before_switch_def = long.Parse(time_before_switch_def);
            long l_scenario = long.Parse(scenario); 
            m_msl.SubstLiveStart(channel,l_scenario, l_time_before_switch_def, out m_test_session_id, out result);
            m_is_started = true; 

        }


        public bool IsStarted()
        {
            return m_is_started;
        }

        public bool IsEnabled()
        {
            return m_is_enabled; 
        }

        public void LiveStop()
        {
            m_is_started = false; 
            m_msl.SubstLiveEnd(m_test_session_id); 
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
                HandleGetChannels();

                m_connection_changed_delegate();
            }
        }


        public void SetConnectionChangedHandler(ConnectionChangedDelegate d)
        {
            m_connection_changed_delegate = d;
        }
        #endregion

        #region Private Methods
        private void HandleGetChannels()
        {
            try
            {
                long result;
                string channelsList;
                m_is_enabled = true; 
                List<string> dynamic_channel_list = new List<string>();
                long res = m_msl.GetServices(out channelsList, out result);
                m_available_channels = channelsList.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);
                for (int i = 0; i < m_available_channels.Length; ++i)
                {
                    if (m_available_channels[i].Contains("subst"))
                    {
                        dynamic_channel_list.Add(m_available_channels[i]);
                    }
                }
                m_available_channels = dynamic_channel_list.ToArray();
                m_chosen_channel = m_available_channels[0];
            }
            catch (Exception e)
            {
                e.GetHashCode(); 
                m_is_enabled = false; 
                m_available_channels = new string[1];
                m_available_channels[0] = "";
                m_chosen_channel = m_available_channels[0]; 
            }
        }
        #endregion

    } // end of class
} // end of namespace
