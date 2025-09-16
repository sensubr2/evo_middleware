using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class DynamicPropertiesControl : UserControl
    {
        #region Public
        #region constrcutor
        public DynamicPropertiesControl()
        {
            InitializeComponent();
        }
        #endregion
        
        public string GetTimeBeforeSetSwitchDef()
        {
            return textBoxTimeBeforeSwitch.Text; 
        }

        public string GetStrategy()
        {
            return (string) comboBoxStrategy.SelectedItem; 
        }

        public string GetScenario()
        {
            return (string) comboBoxScenario.SelectedItem; 
        }

        public void SetScenarios(string[] scenarios)
        {
            comboBoxScenario.Items.Clear(); 
            comboBoxScenario.Items.AddRange(scenarios); 
        }

        public void SetChosenScenario(string scenario)
        {
            comboBoxScenario.SelectedItem = scenario; 
        }

        public void SetChosenStrategy(string strategy)
        {
            comboBoxStrategy.SelectedItem = strategy;
        }
        public void SetStrategies(string[] strategies)
        {
            comboBoxStrategy.Items.Clear(); 
            comboBoxStrategy.Items.AddRange(strategies); 
        }

        public void SetTimeBeforeSwitchDef(int time)
        {
            textBoxTimeBeforeSwitch.Text = time.ToString(); 
        }
        #endregion
    } /*end of class */
} /* end of namespace*/ 
