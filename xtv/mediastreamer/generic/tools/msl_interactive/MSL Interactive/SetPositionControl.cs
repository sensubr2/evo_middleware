using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Data;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class SetPositionControl : UserControl
    {
        #region Delegates
        public delegate void SetPositionDelegate(long position);
        #endregion 

        #region Data Members
        private SetPositionDelegate m_set_pos;
        #endregion

        #region Public
        #region Constrcutor
        public SetPositionControl()
        {
            InitializeComponent();
        }
        #endregion

        public void SetSetPosDelegate(SetPositionDelegate set_pos)
        {
            m_set_pos = set_pos; 
        }

        #endregion

        #region Private
        private void m_setPositionButton_Click(object sender, EventArgs e)
        {
            m_set_pos(long.Parse(m_playbackSetPositionTB.Text)); 
        }
        #endregion
    }
}
