using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class SpeedHandlingControl : UserControl
    {

        #region Delegates
        public delegate void SetSpeedDelegate(long speed);
        public delegate void GetSpeedDelegate(out long speed);
        #endregion
        #region Data Members
        SetSpeedDelegate m_set_speed;
        GetSpeedDelegate m_get_speed;
        #endregion
        #region public

        #region constrcutor
        public SpeedHandlingControl()
        {
            InitializeComponent();
        }
        #endregion

        public void SetSetSpeedDelegate(SetSpeedDelegate set_speed)
        {
            m_set_speed = set_speed;
        }

        public void SetGetSpeedDelegate(GetSpeedDelegate get_speed)
        {
            m_get_speed = get_speed;
        }

        #endregion

        #region Private
        private void m_setSpeedButton_Click(object sender, EventArgs e)
        {
            m_set_speed(long.Parse(m_playbackSetSpeedTB.Text)); 
        }

        private void m_playbackGetSpeedButton_Click(object sender, EventArgs e)
        {
            long speed;
            m_get_speed(out speed);
            m_playbackGetSpeedTB.Text = speed.ToString(); 
        }

        #endregion


    }
}
