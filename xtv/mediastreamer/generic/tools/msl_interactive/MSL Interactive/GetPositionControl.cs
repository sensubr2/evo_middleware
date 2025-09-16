using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class GetPositionControl : UserControl
    {
        #region Delegates
        public delegate void GetPositionDelegate(out long position);
        #endregion

        #region Data members
        private GetPositionDelegate m_get_pos;
        private Timer m_poll_timer; 
        #endregion
        #region Public
        #region Constrcutor
        public GetPositionControl()
        {
            InitializeComponent();
            m_poll_timer = new Timer(); 
        }
        #endregion
        public void SetGetPositionHandler(GetPositionDelegate get_pos)
        {
            m_get_pos = get_pos; 
        }
        #endregion

        #region Privates
        private void m_playbackGetPositionButton_Click(object sender, EventArgs e)
        {
            UpdatePositionInView(); 
        }

        private void PollTimerTickEvent(object sender, EventArgs e)
        {
            UpdatePositionInView();
        }

        private void m_playbackStartPollPositionButton_Click(object sender, EventArgs e)
        {
            UpdatePositionInView();
            m_poll_timer.Interval = int.Parse(m_playbackPollPositionIntervalTB.Text);
            m_poll_timer.Tick += PollTimerTickEvent; 
            m_poll_timer.Start(); 
        }

        private void m_playbackStopPollPositionButton_Click(object sender, EventArgs e)
        {
            m_poll_timer.Stop(); 
        }

        private void UpdatePositionInView()
        {
            long cur_position;
            m_get_pos(out cur_position);
            m_playbackGetPositionTB.Text = cur_position.ToString(); 
        }
        #endregion
    }
}
