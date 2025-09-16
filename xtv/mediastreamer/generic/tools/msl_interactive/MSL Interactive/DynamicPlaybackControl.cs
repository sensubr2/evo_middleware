using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class DynamicPlaybackControl : UserControl
    {
        #region Data Members
        DynamicPlaybackData m_model; 
        #endregion

        #region Public Methods
        public DynamicPlaybackControl()
        {
            InitializeComponent();
        }

        public void AttachModel(DynamicPlaybackData dynamicPlaybackData)
        {
            m_model = dynamicPlaybackData;
            m_playbackFileNameDD.Items.Clear(); 
            m_playbackFileNameDD.Items.AddRange(dynamicPlaybackData.Availablefiles);
            m_playbackFileNameDD.SelectedItem = dynamicPlaybackData.ChosenFilename; 
            setPositionControlS.SetSetPosDelegate(dynamicPlaybackData.SetPosition);
            getPositionControl1.SetGetPositionHandler(dynamicPlaybackData.GetPosition); 
            speedHandlingControl1.SetGetSpeedDelegate(dynamicPlaybackData.GetSpeed);
            speedHandlingControl1.SetSetSpeedDelegate(dynamicPlaybackData.SetSpeed);
            dynamicPropertiesControl1.SetScenarios(dynamicPlaybackData.AvailableScenarios);
            dynamicPropertiesControl1.SetChosenScenario(dynamicPlaybackData.Scenario); 
            dynamicPropertiesControl1.SetStrategies(dynamicPlaybackData.AvailableStrategies);
            dynamicPropertiesControl1.SetChosenStrategy(dynamicPlaybackData.ChosenStrategy); 
            dynamicPropertiesControl1.SetTimeBeforeSwitchDef(dynamicPlaybackData.TimeBeforeSwitch);
            dynamicPlaybackData.SetConnectionChangedHandler(ConnectioChangetHandler);
            EnableByModel(); 
        }

        void ConnectioChangetHandler()
        {
            m_playbackFileNameDD.Items.Clear(); 
            m_playbackFileNameDD.Items.AddRange(m_model.Availablefiles);
            m_playbackFileNameDD.SelectedItem = m_model.ChosenFilename; 
            EnableByModel(); 
        }

        #endregion

        #region Private Methods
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
                m_playbackFileNameDD.Enabled = !is_started;
                dynamicPropertiesControl1.Enabled = !is_started;
                m_StartButton.Enabled = !is_started;
                m_StopButton.Enabled = is_started;
            }

        }

        private void m_StartButton_Click(object sender, EventArgs e)
        {
            m_model.StartSubstPlayback(
                m_playbackFileNameDD.Text, 
                dynamicPropertiesControl1.GetScenario(),
                int.Parse(dynamicPropertiesControl1.GetTimeBeforeSetSwitchDef()),
                dynamicPropertiesControl1.GetStrategy());
            EnableByModel(); 
        }

        private void m_StopButton_Click(object sender, EventArgs e)
        {
            m_model.StopSubstPlayback();
            EnableByModel(); 
        }

        private void dynamicPropertiesControl1_Load(object sender, EventArgs e)
        {

        }
        #endregion

        private void setPositionControlS_Load(object sender, EventArgs e)
        {

        }


    } // end of class
} // end of namespace
