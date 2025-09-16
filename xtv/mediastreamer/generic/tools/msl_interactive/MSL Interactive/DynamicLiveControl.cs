using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class DynamicLiveControl : UserControl
    {
        #region Data Members
        DynamicLiveData m_model; 
        #endregion

        #region Public methods
        public DynamicLiveControl()
        {
            InitializeComponent();
        }

        public void AttachModel(DynamicLiveData dynamicLiveData)
        {
            m_model = dynamicLiveData;
            EnableByModel();             
            comboBoxChannels.Items.Clear();
            comboBoxChannels.Items.AddRange(dynamicLiveData.AvailableChannels);
            dynamicPropertiesControlLive.SetScenarios(dynamicLiveData.AvailableScenarios);
            dynamicPropertiesControlLive.SetStrategies(dynamicLiveData.AvailableStrategies);
            comboBoxChannels.SelectedItem = dynamicLiveData.ChosenChannel;
            dynamicPropertiesControlLive.SetChosenScenario(dynamicLiveData.Scenario);
            dynamicPropertiesControlLive.SetChosenStrategy(dynamicLiveData.ChosenStrategy);
            dynamicPropertiesControlLive.SetTimeBeforeSwitchDef(dynamicLiveData.TimeBeforeSwitch);
            dynamicLiveData.SetConnectionChangedHandler(ConnectioChangetHandler); 

        }

        void ConnectioChangetHandler()
        {
            comboBoxChannels.Items.Clear();
            comboBoxChannels.Items.AddRange(m_model.AvailableChannels);
            comboBoxChannels.SelectedItem = m_model.ChosenChannel;
            EnableByModel();
        }

        #endregion

        #region Private Methods
        private void m_liveStartButton_Click(object sender, EventArgs e)
        {
            m_model.LiveStart(comboBoxChannels.SelectedItem.ToString(), dynamicPropertiesControlLive.GetScenario().ToString(), dynamicPropertiesControlLive.GetStrategy(), dynamicPropertiesControlLive.GetTimeBeforeSetSwitchDef());
            EnableByModel();             
        }

        private void EnableByModel()
        {
            bool is_enabled = m_model.IsEnabled();
            if (!is_enabled)
            {
                Enabled = false;
            }
            else
            {
                Enabled = true; 
                bool is_started = m_model.IsStarted();
                comboBoxChannels.Enabled = !is_started;
                dynamicPropertiesControlLive.Enabled = !is_started;
                m_liveStartButton.Enabled = !is_started;
                m_liveStopButton.Enabled = is_started;
            }
        }

        private void m_liveStopButton_Click(object sender, EventArgs e)
        {
            m_model.LiveStop();
            EnableByModel();
        }

        #endregion
    } /* end of class */
} /* end of namespace */
