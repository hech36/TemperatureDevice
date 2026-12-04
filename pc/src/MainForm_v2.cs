using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO.Ports;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

namespace TempMonitor
{
    public class MainForm : Form
    {
        // ---------- data ----------
        private readonly object _rxLock = new object();
        private readonly StringBuilder _rx = new StringBuilder();
        private readonly List<Sample> _samples = new List<Sample>();

        private SerialPort _sp;
        private bool _wantConnected;
        private DateTime _lastData = DateTime.MinValue;
        private int _frames;
        private int _drops;
        private string _deviceInfo = "—";

        private float _temp;
        private int _alm;
        private int _st;
        private bool _hasData;
        private bool _alarmEdge;

        // ---------- controls ----------
        private ComboBox _cmbPort;
        private Button _btnRefresh;
        private Button _btnConnect;
        private Label _lblConn;
        private Panel _topBar;
        private Panel _banner;
        private Label _lblBanner;
        private Panel _leftPanel;
        private Panel _bottomBar;
        private PictureBox _picChart;
        private Label _lblTemp;
        private Label _lblStatus;
        private Label _lblInfo;
        private Label _lblFrames;
        private Label _lblDrops;
        private Label _lblUpdate;
        private Label _lblSensor;

        private Timer _uiTimer;
        private Timer _reconnectTimer;

        private class Sample
        {
            public DateTime Time;
            public float Temp;
            public int Alm;
        }

        public MainForm()
        {
            AutoScaleMode = AutoScaleMode.None;
            BuildUi();
            RefreshPorts();

            _uiTimer = new Timer();
            _uiTimer.Interval = 200;
            _uiTimer.Tick += UiTimer_Tick;
            _uiTimer.Start();

            _reconnectTimer = new Timer();
            _reconnectTimer.Interval = 2000;
            _reconnectTimer.Tick += ReconnectTimer_Tick;
            _reconnectTimer.Start();
        }

        // ================================================================
        //  Layout
        // ================================================================
        private void BuildUi()
        {
            Text = "环境温度监测上位机  —  DS18B20 / USART1";
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(1000, 670);
            MinimumSize = new Size(880, 600);
            BackColor = Color.White;
            Font = new Font("Microsoft YaHei", 9F);

            // ---- top bar ----
            _topBar = new Panel();
            _topBar.BackColor = Color.FromArgb(246, 248, 251);
            Controls.Add(_topBar);

            Label lblPort = new Label();
            lblPort.Text = "串口";
            lblPort.AutoSize = true;
            lblPort.Location = new Point(14, 18);
            _topBar.Controls.Add(lblPort);

            _cmbPort = new ComboBox();
            _cmbPort.DropDownStyle = ComboBoxStyle.DropDownList;
            _cmbPort.Location = new Point(54, 14);
            _cmbPort.Width = 180;
            _topBar.Controls.Add(_cmbPort);

            _btnRefresh = new Button();
            _btnRefresh.Text = "刷新";
            _btnRefresh.Location = new Point(244, 13);
            _btnRefresh.Size = new Size(62, 28);
            _btnRefresh.Click += delegate { RefreshPorts(); };
            _topBar.Controls.Add(_btnRefresh);

            _btnConnect = new Button();
            _btnConnect.Text = "连接";
            _btnConnect.Location = new Point(314, 13);
            _btnConnect.Size = new Size(86, 28);
            _btnConnect.Click += BtnConnect_Click;
            _topBar.Controls.Add(_btnConnect);

            _lblConn = new Label();
            _lblConn.Text = "未连接";
            _lblConn.AutoSize = true;
            _lblConn.ForeColor = Color.Gray;
            _lblConn.Location = new Point(414, 19);
            _topBar.Controls.Add(_lblConn);

            Label lblTip = new Label();
            lblTip.Text = "115200  8N1";
            lblTip.AutoSize = true;
            lblTip.ForeColor = Color.Silver;
            lblTip.Location = new Point(800, 19);
            _topBar.Controls.Add(lblTip);
            _topBar.Resize += delegate { lblTip.Left = _topBar.Width - lblTip.Width - 14; };

            // ---- alarm banner ----
            _banner = new Panel();
            _banner.BackColor = Color.FromArgb(192, 0, 0);
            _banner.Visible = false;
            Controls.Add(_banner);

            _lblBanner = new Label();
            _lblBanner.Dock = DockStyle.Fill;
            _lblBanner.TextAlign = ContentAlignment.MiddleCenter;
            _lblBanner.ForeColor = Color.White;
            _lblBanner.Font = new Font("Microsoft YaHei", 11F, FontStyle.Bold);
            _banner.Controls.Add(_lblBanner);

            // ---- bottom bar ----
            _bottomBar = new Panel();
            _bottomBar.BackColor = Color.FromArgb(246, 248, 251);
            Controls.Add(_bottomBar);

            MakeStat(_bottomBar, 16, "已接收", out _lblFrames);
            MakeStat(_bottomBar, 176, "校验失败", out _lblDrops);
            MakeStat(_bottomBar, 336, "最后更新", out _lblUpdate);
            MakeStat(_bottomBar, 536, "传感器", out _lblSensor);

            // ---- left panel ----
            _leftPanel = new Panel();
            _leftPanel.BackColor = Color.White;
            Controls.Add(_leftPanel);

            Label lblCur = new Label();
            lblCur.Text = "当前温度";
            lblCur.AutoSize = true;
            lblCur.ForeColor = Color.Gray;
            lblCur.Location = new Point(20, 18);
            _leftPanel.Controls.Add(lblCur);

            _lblTemp = new Label();
            _lblTemp.Text = "";
            _lblTemp.AutoSize = false;
            _lblTemp.Font = new Font("Microsoft YaHei", 48F, FontStyle.Bold);
            _lblTemp.ForeColor = Color.FromArgb(27, 39, 51);
            _lblTemp.Location = new Point(14, 44);
            _lblTemp.Size = new Size(190, 78);
            _lblTemp.TextAlign = ContentAlignment.MiddleLeft;
            _leftPanel.Controls.Add(_lblTemp);

            Label unit = new Label();
            unit.Text = "℃";
            unit.AutoSize = true;
            unit.Font = new Font("Microsoft YaHei", 16F);
            unit.ForeColor = Color.Gray;
            unit.Location = new Point(200, 88);
            _leftPanel.Controls.Add(unit);

            _lblStatus = new Label();
            _lblStatus.Text = "● 等待连接";
            _lblStatus.AutoSize = false;
            _lblStatus.Font = new Font("Microsoft YaHei", 13F, FontStyle.Bold);
            _lblStatus.ForeColor = Color.Gray;
            _lblStatus.Location = new Point(20, 138);
            _lblStatus.Size = new Size(240, 28);
            _leftPanel.Controls.Add(_lblStatus);

            Label line = new Label();
            line.BorderStyle = BorderStyle.Fixed3D;
            line.Location = new Point(20, 178);
            line.Size = new Size(228, 2);
            _leftPanel.Controls.Add(line);

            Label th = new Label();
            th.Text = "报警阈值  40.0 ℃\r\n解除阈值  39.5 ℃\r\n确认时间  2 s";
            th.AutoSize = false;
            th.ForeColor = Color.FromArgb(90, 100, 110);
            th.Location = new Point(20, 192);
            th.Size = new Size(230, 72);
            _leftPanel.Controls.Add(th);

            _lblInfo = new Label();
            _lblInfo.AutoSize = false;
            _lblInfo.ForeColor = Color.Silver;
            _lblInfo.Location = new Point(20, 286);
            _lblInfo.Size = new Size(240, 200);
            _leftPanel.Controls.Add(_lblInfo);

            // ---- chart ----
            _picChart = new PictureBox();
            _picChart.BackColor = Color.White;
            _picChart.SizeMode = PictureBoxSizeMode.Normal;
            Controls.Add(_picChart);

            Resize += delegate { LayoutAll(); };
            LayoutAll();
        }

        private void MakeStat(Panel parent, int x, string caption, out Label value)
        {
            Label cap = new Label();
            cap.Text = caption;
            cap.AutoSize = true;
            cap.ForeColor = Color.Gray;
            cap.Location = new Point(x, 8);
            parent.Controls.Add(cap);

            value = new Label();
            value.Text = "—";
            value.AutoSize = true;
            value.Font = new Font("Microsoft YaHei", 11F, FontStyle.Bold);
            value.ForeColor = Color.FromArgb(27, 39, 51);
            value.Location = new Point(x, 26);
            parent.Controls.Add(value);
        }

        private void LayoutAll()
        {
            int w = ClientSize.Width;
            int h = ClientSize.Height;
            const int topH = 52;
            const int bottomH = 64;
            const int leftW = 280;
            int bannerH = _banner.Visible ? 42 : 0;

            _topBar.SetBounds(0, 0, w, topH);
            _banner.SetBounds(0, topH, w, bannerH);
            _bottomBar.SetBounds(0, h - bottomH, w, bottomH);
            int y = topH + bannerH;
            int bodyH = h - bottomH - y;
            _leftPanel.SetBounds(0, y, leftW, bodyH);
            _picChart.SetBounds(leftW, y, w - leftW, bodyH);
            RenderChart();
        }

        // ================================================================
        //  Serial port
        // ================================================================
        private void RefreshPorts()
        {
            string current = _cmbPort.SelectedItem == null ? "" : _cmbPort.SelectedItem.ToString();
            _cmbPort.Items.Clear();
            string[] names = SerialPort.GetPortNames();
            Array.Sort(names);
            for (int i = 0; i < names.Length; i++)
            {
                _cmbPort.Items.Add(names[i]);
            }
            if (_cmbPort.Items.Count == 0)
            {
                _lblConn.Text = "未检测到串口，请插好 USB 线";
                return;
            }
            if (current.Length > 0 && _cmbPort.Items.Contains(current))
            {
                _cmbPort.SelectedItem = current;
            }
            else
            {
                _cmbPort.SelectedIndex = 0;
            }
            _lblConn.Text = "未连接";
        }

        private void BtnConnect_Click(object sender, EventArgs e)
        {
            if (_sp != null && _sp.IsOpen)
            {
                _wantConnected = false;
                ClosePort();
                return;
            }
            if (_cmbPort.SelectedItem == null)
            {
                MessageBox.Show("没有可用串口，请插好 USB 线后点“刷新”。", "提示",
                    MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            _wantConnected = true;
            OpenPort(_cmbPort.SelectedItem.ToString());
        }

        private void OpenPort(string name)
        {
            try
            {
                ClosePort();
                _sp = new SerialPort(name, 115200, Parity.None, 8, StopBits.One);
                _sp.ReadTimeout = 500;
                _sp.WriteTimeout = 500;
                _sp.DataReceived += Sp_DataReceived;
                _sp.Open();
                _lastData = DateTime.Now;
                _btnConnect.Text = "断开";
                _lblConn.ForeColor = Color.FromArgb(46, 125, 50);
                _lblConn.Text = "已连接 " + name;
                _btnRefresh.Enabled = false;
                _cmbPort.Enabled = false;
                _frames = 0;
                _drops = 0;
                _hasData = false;
                _samples.Clear();
            }
            catch (Exception ex)
            {
                _lblConn.ForeColor = Color.FromArgb(192, 0, 0);
                _lblConn.Text = "打开失败：" + ex.Message;
                ClosePort();
            }
        }

        private void ClosePort()
        {
            try
            {
                if (_sp != null)
                {
                    _sp.DataReceived -= Sp_DataReceived;
                    if (_sp.IsOpen)
                    {
                        _sp.Close();
                    }
                    _sp.Dispose();
                }
            }
            catch
            {
            }
            _sp = null;
            if (_btnConnect != null)
            {
                _btnConnect.Text = "连接";
                _btnRefresh.Enabled = true;
                _cmbPort.Enabled = true;
            }
            if (_lblConn != null)
            {
                _lblConn.ForeColor = Color.Gray;
                _lblConn.Text = "未连接";
            }
        }

        private void Sp_DataReceived(object sender, SerialDataReceivedEventArgs e)
        {
            try
            {
                SerialPort sp = (SerialPort)sender;
                int n = sp.BytesToRead;
                if (n <= 0)
                {
                    return;
                }
                byte[] buf = new byte[n];
                int r = sp.Read(buf, 0, n);
                if (r <= 0)
                {
                    return;
                }
                string text = Encoding.ASCII.GetString(buf, 0, r);
                lock (_rxLock)
                {
                    _rx.Append(text);
                    if (_rx.Length > 8192)
                    {
                        _rx.Remove(0, _rx.Length - 4096);
                    }
                }
            }
            catch
            {
            }
        }

        // ================================================================
        //  Timers
        // ================================================================
        private void UiTimer_Tick(object sender, EventArgs e)
        {
            ConsumeLines();

            if (_sp != null && _sp.IsOpen)
            {
                TimeSpan idle = DateTime.Now - _lastData;
                if (idle.TotalSeconds > 3.0)
                {
                    _lblConn.ForeColor = Color.FromArgb(192, 0, 0);
                    _lblConn.Text = "数据中断，正在重连…";
                    ClosePort();
                }
            }
            UpdateView();
        }

        private void ReconnectTimer_Tick(object sender, EventArgs e)
        {
            if (!_wantConnected || (_sp != null && _sp.IsOpen))
            {
                return;
            }
            string name = _cmbPort.SelectedItem == null ? "" : _cmbPort.SelectedItem.ToString();
            if (name.Length == 0)
            {
                RefreshPorts();
                name = _cmbPort.SelectedItem == null ? "" : _cmbPort.SelectedItem.ToString();
            }
            if (name.Length > 0)
            {
                OpenPort(name);
            }
        }

        // ================================================================
        //  Protocol
        // ================================================================
        private void ConsumeLines()
        {
            string chunk;
            lock (_rxLock)
            {
                if (_rx.Length == 0)
                {
                    return;
                }
                chunk = _rx.ToString();
                _rx.Length = 0;
            }

            int lastNl = chunk.LastIndexOf('\n');
            if (lastNl < 0)
            {
                lock (_rxLock)
                {
                    _rx.Insert(0, chunk);
                }
                return;
            }
            string rest = chunk.Substring(lastNl + 1);
            if (rest.Length > 0)
            {
                lock (_rxLock)
                {
                    _rx.Insert(0, rest);
                }
            }
            chunk = chunk.Substring(0, lastNl + 1);

            string[] lines = chunk.Split('\n');
            for (int i = 0; i < lines.Length; i++)
            {
                string line = lines[i].TrimEnd('\r').Trim();
                if (line.Length == 0)
                {
                    continue;
                }
                if (line[0] == '#')
                {
                    if (line.StartsWith("#DS18B20,"))
                    {
                        _deviceInfo = "DS18B20 " + line.Substring(9);
                    }
                    continue;
                }
                ParseLine(line);
            }
        }

        private void ParseLine(string line)
        {
            if (line.Length < 8 || line[0] != '$')
            {
                _drops++;
                return;
            }
            int star = line.IndexOf('*');
            if (star < 0 || star + 2 >= line.Length)
            {
                _drops++;
                return;
            }

            string body = line.Substring(1, star - 1);
            byte cs = 0;
            for (int i = 0; i < body.Length; i++)
            {
                cs ^= (byte)body[i];
            }
            string hex = line.Substring(star + 1, 2);
            if (string.Compare(hex, cs.ToString("X2"), true) != 0)
            {
                _drops++;
                return;
            }

            string[] parts = body.Split(',');
            if (parts.Length != 4 || parts[0] != "T")
            {
                _drops++;
                return;
            }

            float t;
            int alm;
            int st;
            if (!float.TryParse(parts[1], NumberStyles.Float, CultureInfo.InvariantCulture, out t))
            {
                _drops++;
                return;
            }
            if (!int.TryParse(parts[2], out alm) || !int.TryParse(parts[3], out st))
            {
                _drops++;
                return;
            }

            _temp = t;
            _alm = alm;
            _st = st;
            _hasData = true;
            _frames++;
            _lastData = DateTime.Now;

            Sample s = new Sample();
            s.Time = DateTime.Now;
            s.Temp = t;
            s.Alm = alm;
            _samples.Add(s);

            DateTime limit = DateTime.Now.AddMinutes(-10);
            while (_samples.Count > 0 && _samples[0].Time < limit)
            {
                _samples.RemoveAt(0);
            }
            while (_samples.Count > 600)
            {
                _samples.RemoveAt(0);
            }

            bool hot = alm == 1;
            if (hot && !_alarmEdge)
            {
                _alarmEdge = true;
                try
                {
                    System.Media.SystemSounds.Exclamation.Play();
                }
                catch
                {
                }
            }
            if (!hot)
            {
                _alarmEdge = false;
            }
        }

        // ================================================================
        //  View
        // ================================================================
        private void UpdateView()
        {
            bool online = _sp != null && _sp.IsOpen;

            if (_hasData)
            {
                _lblTemp.Text = _temp.ToString("0.0", CultureInfo.InvariantCulture);
            }

            bool showBanner = false;
            if (!online)
            {
                _lblStatus.Text = "● 离线";
                _lblStatus.ForeColor = Color.Gray;
            }
            else if (_st == 2)
            {
                _lblStatus.Text = "● 传感器故障";
                _lblStatus.ForeColor = Color.FromArgb(198, 120, 0);
                showBanner = true;
                _banner.BackColor = Color.FromArgb(198, 120, 0);
                _lblBanner.Text = "传感器故障：请检查 DS18B20 接线";
            }
            else if (_alm == 1)
            {
                _lblStatus.Text = "● 超温";
                _lblStatus.ForeColor = Color.FromArgb(192, 0, 0);
                showBanner = true;
                _banner.BackColor = Color.FromArgb(192, 0, 0);
                _lblBanner.Text = "超温报警   " + _temp.ToString("0.0") + " ℃   （阈值 40.0 ℃）";
            }
            else if (_hasData)
            {
                _lblStatus.Text = "● 正常";
                _lblStatus.ForeColor = Color.FromArgb(46, 125, 50);
            }
            else
            {
                _lblStatus.Text = "● 等待数据";
                _lblStatus.ForeColor = Color.Gray;
            }

            if (_banner.Visible != showBanner)
            {
                _banner.Visible = showBanner;
                LayoutAll();
            }

            _lblFrames.Text = _frames.ToString() + " 帧";
            _lblDrops.Text = _drops.ToString();
            _lblUpdate.Text = _lastData == DateTime.MinValue ? "—" : _lastData.ToString("HH:mm:ss");
            _lblSensor.Text = _st == 2 ? "故障" : (_hasData ? "正常" : "—");
            _lblSensor.ForeColor = _st == 2 ? Color.FromArgb(198, 120, 0) : Color.FromArgb(27, 39, 51);

            string info = "设备：" + _deviceInfo;
            if (_samples.Count > 0)
            {
                float mn = _samples[0].Temp;
                float mx = _samples[0].Temp;
                float sum = 0;
                for (int i = 0; i < _samples.Count; i++)
                {
                    if (_samples[i].Temp < mn) mn = _samples[i].Temp;
                    if (_samples[i].Temp > mx) mx = _samples[i].Temp;
                    sum += _samples[i].Temp;
                }
                info += string.Format("\r\n\r\n窗口   {0} 点 / 10 min\r\n最小   {1:0.0} ℃\r\n最大   {2:0.0} ℃\r\n平均   {3:0.0} ℃",
                    _samples.Count, mn, mx, sum / _samples.Count);
            }
            _lblInfo.Text = info;

            RenderChart();
        }

        // ================================================================
        //  Chart rendering (own bitmap, no Paint event)
        // ================================================================
        private void RenderChart()
        {
            int w = _picChart.Width;
            int h = _picChart.Height;
            if (w < 40 || h < 40)
            {
                return;
            }

            Bitmap bmp = new Bitmap(w, h);
            using (Graphics g = Graphics.FromImage(bmp))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
                g.Clear(Color.White);
                DrawChart(g, w, h);
            }

            Image old = _picChart.Image;
            _picChart.Image = bmp;
            if (old != null)
            {
                old.Dispose();
            }
        }

        private void DrawChart(Graphics g, int w, int h)
        {
            int left = 46;
            int right = w - 14;
            int top = 34;
            int bottom = h - 28;
            if (right - left < 80 || bottom - top < 80)
            {
                return;
            }

            const float tMin = 0f;
            const float tMax = 50f;

            using (Font f = new Font("Microsoft YaHei", 8F))
            using (Font fTitle = new Font("Microsoft YaHei", 9F))
            using (Brush text = new SolidBrush(Color.FromArgb(130, 140, 150)))
            using (Pen grid = new Pen(Color.FromArgb(236, 240, 244), 1f))
            using (Pen axis = new Pen(Color.FromArgb(205, 212, 220), 1f))
            {
                g.DrawString("最近 10 分钟", fTitle, text, left, 10);

                for (int v = 0; v <= 50; v += 10)
                {
                    float y = bottom - (v - tMin) / (tMax - tMin) * (bottom - top);
                    g.DrawLine(grid, left, y, right, y);
                    string lab = v.ToString();
                    SizeF sz = g.MeasureString(lab, f);
                    g.DrawString(lab, f, text, left - sz.Width - 6, y - sz.Height / 2f);
                }

                g.DrawLine(axis, left, top, left, bottom);
                g.DrawLine(axis, left, bottom, right, bottom);

                float y40 = bottom - (40f - tMin) / (tMax - tMin) * (bottom - top);
                using (Pen th = new Pen(Color.FromArgb(192, 0, 0), 1.6f))
                {
                    th.DashStyle = DashStyle.Dash;
                    g.DrawLine(th, left, y40, right, y40);
                }
                using (Brush red = new SolidBrush(Color.FromArgb(192, 0, 0)))
                {
                    string t40 = "40.0 ℃";
                    SizeF sz = g.MeasureString(t40, f);
                    g.DrawString(t40, f, red, right - sz.Width - 4, y40 - sz.Height - 2);
                }

                string[] labs = new string[] { "-10 min", "-8", "-6", "-4", "-2", "现在" };
                for (int i = 0; i < labs.Length; i++)
                {
                    float x = left + (right - left) * i / 5f;
                    SizeF sz = g.MeasureString(labs[i], f);
                    float lx2 = x - sz.Width / 2f;
                    if (lx2 + sz.Width > right) lx2 = right - sz.Width;
                    if (lx2 < left) lx2 = left;
                    g.DrawString(labs[i], f, text, lx2, bottom + 8);
                }
            }

            if (_samples.Count < 2)
            {
                using (Font f2 = new Font("Microsoft YaHei", 11F))
                using (Brush b2 = new SolidBrush(Color.FromArgb(170, 178, 186)))
                {
                    string msg = (_sp != null && _sp.IsOpen) ? "等待温度数据…" : "请连接串口";
                    SizeF sz = g.MeasureString(msg, f2);
                    g.DrawString(msg, f2, b2, (left + right) / 2f - sz.Width / 2f,
                        (top + bottom) / 2f - sz.Height / 2f);
                }
                return;
            }

            DateTime now = DateTime.Now;
            DateTime start = now.AddMinutes(-10);
            List<PointF> pts = new List<PointF>();
            for (int i = 0; i < _samples.Count; i++)
            {
                double sec = (_samples[i].Time - start).TotalSeconds;
                if (sec < 0)
                {
                    continue;
                }
                float x = left + (float)(sec / 600.0) * (right - left);
                float y = bottom - (_samples[i].Temp - tMin) / (tMax - tMin) * (bottom - top);
                if (y < top) y = top;
                if (y > bottom) y = bottom;
                pts.Add(new PointF(x, y));
            }

            if (pts.Count >= 2)
            {
                using (Pen line = new Pen(Color.FromArgb(31, 78, 121), 2.2f))
                {
                    line.LineJoin = LineJoin.Round;
                    g.DrawLines(line, pts.ToArray());
                }
            }

            if (pts.Count > 0)
            {
                PointF last = pts[pts.Count - 1];
                using (Brush dot = new SolidBrush(Color.FromArgb(31, 78, 121)))
                {
                    g.FillEllipse(dot, last.X - 4, last.Y - 4, 8, 8);
                }
                string label = _samples[_samples.Count - 1].Temp.ToString("0.0") + " ℃";
                using (Font f3 = new Font("Microsoft YaHei", 10F, FontStyle.Bold))
                using (Brush b3 = new SolidBrush(Color.FromArgb(31, 78, 121)))
                {
                    SizeF sz = g.MeasureString(label, f3);
                    float lx = last.X + 8;
                    if (lx + sz.Width > right)
                    {
                        lx = last.X - sz.Width - 8;
                    }
                    g.DrawString(label, f3, b3, lx, last.Y - sz.Height / 2f);
                }
            }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            _wantConnected = false;
            ClosePort();
            base.OnFormClosing(e);
        }
    }

    internal static class Program
    {
        [DllImport("user32.dll")]
        private static extern bool SetProcessDPIAware();

        [STAThread]
        private static void Main()
        {
            SetProcessDPIAware();
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
