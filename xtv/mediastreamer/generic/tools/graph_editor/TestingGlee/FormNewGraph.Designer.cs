namespace TestingGlee
{
    partial class FormNewGraph
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormNewGraph));
            this.textBoxGraphName = new System.Windows.Forms.TextBox();
            this.buttonAcceptGraphName = new System.Windows.Forms.Button();
            this.buttonCancelNewGraph = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // textBoxGraphName
            // 
            this.textBoxGraphName.Location = new System.Drawing.Point(12, 61);
            this.textBoxGraphName.Name = "textBoxGraphName";
            this.textBoxGraphName.Size = new System.Drawing.Size(268, 20);
            this.textBoxGraphName.TabIndex = 0;
            // 
            // buttonAcceptGraphName
            // 
            this.buttonAcceptGraphName.Location = new System.Drawing.Point(33, 145);
            this.buttonAcceptGraphName.Name = "buttonAcceptGraphName";
            this.buttonAcceptGraphName.Size = new System.Drawing.Size(75, 23);
            this.buttonAcceptGraphName.TabIndex = 1;
            this.buttonAcceptGraphName.Text = "Accept";
            this.buttonAcceptGraphName.UseVisualStyleBackColor = true;
            this.buttonAcceptGraphName.Click += new System.EventHandler(this.button1_Click);
            // 
            // buttonCancelNewGraph
            // 
            this.buttonCancelNewGraph.Location = new System.Drawing.Point(176, 145);
            this.buttonCancelNewGraph.Name = "buttonCancelNewGraph";
            this.buttonCancelNewGraph.Size = new System.Drawing.Size(75, 23);
            this.buttonCancelNewGraph.TabIndex = 2;
            this.buttonCancelNewGraph.Text = "Cancel";
            this.buttonCancelNewGraph.UseVisualStyleBackColor = true;
            this.buttonCancelNewGraph.Click += new System.EventHandler(this.buttonCancelNewGraph_Click);
            // 
            // FormNewGraph
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(292, 266);
            this.Controls.Add(this.buttonCancelNewGraph);
            this.Controls.Add(this.buttonAcceptGraphName);
            this.Controls.Add(this.textBoxGraphName);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "FormNewGraph";
            this.Text = "Create New Graph";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.TextBox textBoxGraphName;
        private System.Windows.Forms.Button buttonAcceptGraphName;
        private System.Windows.Forms.Button buttonCancelNewGraph;
    }
}