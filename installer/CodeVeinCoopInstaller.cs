using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32;

[assembly: AssemblyTitle("Code Vein Seamless Co-op 3P Installer")]
[assembly: AssemblyDescription("Installer and Auto-Updater for Code Vein 3-Player Seamless Co-op Mod")]
[assembly: AssemblyCompany("CodeVein Seamless Co-op Community")]
[assembly: AssemblyProduct("Code Vein Seamless Co-op 3P")]
[assembly: AssemblyCopyright("Copyright (c) 2026 CodeVein Seamless Co-op")]
[assembly: AssemblyVersion("1.0.17.0")]
[assembly: AssemblyFileVersion("1.0.17.0")]

namespace CodeVeinCoopInstaller
{
    static class Program
    {
        [STAThread]
        static void Main()
        {
            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072 | SecurityProtocolType.Tls12;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }

    internal static class DrawUtil
    {
        public static GraphicsPath RoundedRect(Rectangle r, int radius)
        {
            var gp = new GraphicsPath();
            int d = radius * 2;
            if (d > r.Width) d = r.Width;
            if (d > r.Height) d = r.Height;
            gp.AddArc(r.X, r.Y, d, d, 180, 90);
            gp.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            gp.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            gp.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            gp.CloseFigure();
            return gp;
        }
    }

    internal class ModernCard : Panel
    {
        public string Title { get; set; }
        public Color BorderColor { get; set; }
        public Color TitleColor { get; set; }
        public ModernCard()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Parent != null ? Parent.BackColor : Color.FromArgb(14, 15, 22));
            var rc = new Rectangle(0, 0, Width - 1, Height - 1);
            using (var gp = DrawUtil.RoundedRect(rc, 10))
            using (var br = new SolidBrush(BackColor))
            using (var pen = new Pen(BorderColor, 1f))
            {
                g.FillPath(br, gp);
                g.DrawPath(pen, gp);
            }
            if (!string.IsNullOrEmpty(Title))
            {
                using (var f = new Font("Segoe UI Semibold", 8.0f, FontStyle.Bold))
                using (var br = new SolidBrush(TitleColor))
                    g.DrawString(Title, f, br, 15, 9);
            }
        }
    }

    internal class ModernButton : Button
    {
        private bool hovered;
        public Color BaseColor { get; set; }
        public Color HoverColor { get; set; }
        public Color BorderCol { get; set; }
        public int Radius { get; set; }

        public ModernButton()
        {
            FlatStyle = FlatStyle.Flat;
            FlatAppearance.BorderSize = 0;
            Cursor = Cursors.Hand;
            Radius = 7;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
        }
        protected override void OnMouseEnter(EventArgs e) { hovered = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hovered = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Parent != null ? Parent.BackColor : Color.FromArgb(14, 15, 22));
            Color fill = !Enabled ? Color.FromArgb(34, 36, 46) : (hovered ? HoverColor : BaseColor);
            Color fg = !Enabled ? Color.FromArgb(108, 114, 130) : ForeColor;
            var rc = new Rectangle(0, 0, Width - 1, Height - 1);
            using (var gp = DrawUtil.RoundedRect(rc, Radius))
            using (var br = new SolidBrush(fill))
            using (var pen = new Pen(!Enabled ? Color.FromArgb(46, 50, 64) : BorderCol, 1f))
            {
                g.FillPath(br, gp);
                g.DrawPath(pen, gp);
            }
            TextRenderer.DrawText(g, Text, Font, rc, fg, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        }
    }

    internal class PillBadge : Control
    {
        private Color pillColor = Color.FromArgb(240, 182, 68);
        public Color PillColor { get { return pillColor; } set { pillColor = value; Invalidate(); } }
        public PillBadge()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            BackColor = Color.Transparent;
        }
        protected override void OnTextChanged(EventArgs e) { Invalidate(); base.OnTextChanged(e); }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            var rc = new Rectangle(1, 1, Width - 3, Height - 3);
            using (var gp = DrawUtil.RoundedRect(rc, (Height - 3) / 2))
            using (var br = new SolidBrush(Color.FromArgb(38, pillColor)))
            using (var pen = new Pen(Color.FromArgb(170, pillColor), 1.2f))
            {
                g.FillPath(br, gp);
                g.DrawPath(pen, gp);
            }
            using (var dot = new SolidBrush(pillColor))
                g.FillEllipse(dot, 12, (Height - 7) / 2, 7, 7);
            var trc = new Rectangle(22, 0, Width - 26, Height);
            TextRenderer.DrawText(g, Text, Font, trc, pillColor, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }
    }

    internal class CrimsonProgressBar : Control
    {
        private int val;
        public int Value { get { return val; } set { val = Math.Max(0, Math.Min(100, value)); Invalidate(); } }
        public CrimsonProgressBar()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Parent != null ? Parent.BackColor : Color.FromArgb(14, 15, 22));
            var rc = new Rectangle(0, 0, Width - 1, Height - 1);
            using (var gp = DrawUtil.RoundedRect(rc, Height / 2))
            using (var br = new SolidBrush(Color.FromArgb(24, 26, 36)))
            using (var pen = new Pen(Color.FromArgb(52, 56, 74), 1f))
            {
                g.FillPath(br, gp);
                if (val > 0)
                {
                    int fw = Math.Max(Height, (int)(Width * (val / 100.0)));
                    if (fw > Width - 1) fw = Width - 1;
                    var frc = new Rectangle(0, 0, fw, Height - 1);
                    using (var fgp = DrawUtil.RoundedRect(frc, Height / 2))
                    using (var fbr = new LinearGradientBrush(frc, Color.FromArgb(196, 34, 58), Color.FromArgb(238, 72, 96), 0f))
                        g.FillPath(fbr, fgp);
                }
                g.DrawPath(pen, gp);
            }
        }
    }

    public class MainForm : Form
    {
        private const string DEFAULT_REPO = "https://github.com/devbywub/codevein-multiplayerbig";
        private const string DEFAULT_BRANCH = "master";
        private const string DEFAULT_DISCORD_APP_ID = "1586145802655506515";

        // Refined Code Vein obsidian & blood-crimson palette
        private static readonly Color BgDark = Color.FromArgb(13, 14, 20);
        private static readonly Color CardBg = Color.FromArgb(22, 24, 34);
        private static readonly Color InputBg = Color.FromArgb(15, 16, 24);
        private static readonly Color BorderCol = Color.FromArgb(46, 50, 68);
        private static readonly Color AccentRed = Color.FromArgb(204, 36, 60);
        private static readonly Color AccentRedHover = Color.FromArgb(228, 52, 78);
        private static readonly Color BtnDark = Color.FromArgb(35, 39, 54);
        private static readonly Color BtnDarkHover = Color.FromArgb(48, 53, 72);
        private static readonly Color TextLight = Color.FromArgb(240, 242, 248);
        private static readonly Color TextMuted = Color.FromArgb(152, 160, 182);
        private static readonly Color OkGreen = Color.FromArgb(72, 212, 128);
        private static readonly Color WarnAmber = Color.FromArgb(242, 184, 68);

        private TextBox txtGamePath, txtRepo, txtBranch, txtPassword, txtDiscordId, txtPartyKey, txtUnstuckKey;
        private ComboBox cmbMaxPlayers;
        private CheckBox chkTeleportVote, chkMemoryVote, chkPartnerVote, chkSharedRewards, chkGuestProgress, chkDiscordOn, chkCustomJukebox;
        private PillBadge badgeStatus;
        private Label lblGameDetect, lblVersionInfo;
        private ModernButton btnBrowse, btnCheckUpdate, btnInstallOnline, btnInstallLocal, btnSaveSettings, btnUninstall, btnLaunch, btnDiscordHelp, btnOpenJukebox;
        private CrimsonProgressBar progressBar;
        private TextBox txtLog;
        private bool busy;
        private string latestCommitSha = "";
        private string latestCommitMsg = "";

        public MainForm()
        {
            Text = "Code Vein Seamless Co-op 3P — Launcher & Updater";
            Size = new Size(760, 792);
            MinimumSize = new Size(760, 792);
            MaximumSize = new Size(760, 792);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = BgDark;
            ForeColor = TextLight;
            Font = new Font("Segoe UI", 9.5f);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }

            BuildUI();
            AutoDetectGame();
            RefreshInstalledInfo();
            UpdateLocalBundleButton();
        }

        private void BuildUI()
        {
            // Sleek Crimson Blood-Mist Gradient Header with Blood Crystal Emblem
            var header = new Panel { Dock = DockStyle.Top, Height = 86, BackColor = Color.FromArgb(22, 16, 26) };
            header.Paint += (s, e) =>
            {
                var g = e.Graphics;
                g.SmoothingMode = SmoothingMode.AntiAlias;
                var rc = new Rectangle(0, 0, header.Width, header.Height);
                using (var bg = new LinearGradientBrush(rc, Color.FromArgb(36, 15, 25), Color.FromArgb(15, 16, 24), 12f))
                    g.FillRectangle(bg, rc);
                // Crimson bottom accent gradient
                using (var line = new LinearGradientBrush(new Rectangle(0, header.Height - 3, header.Width, 3), AccentRed, Color.FromArgb(90, 20, 38), 0f))
                    g.FillRectangle(line, 0, header.Height - 3, header.Width, 3);
                // Blood Crystal Emblem on the left
                var diamond = new[] { new PointF(38, 17), new PointF(56, 42), new PointF(38, 67), new PointF(20, 42) };
                using (var dbr = new LinearGradientBrush(new Rectangle(20, 17, 36, 50), Color.FromArgb(238, 60, 86), Color.FromArgb(148, 18, 38), 60f))
                    g.FillPolygon(dbr, diamond);
                using (var facet = new SolidBrush(Color.FromArgb(65, 255, 220, 225)))
                    g.FillPolygon(facet, new[] { new PointF(38, 17), new PointF(38, 42), new PointF(20, 42) });
                using (var pen = new Pen(Color.FromArgb(180, 255, 145, 165), 1.4f))
                    g.DrawPolygon(pen, diamond);
            };

            var lblTitle = new Label
            {
                Text = "CODE VEIN  —  SEAMLESS CO-OP 3P",
                Font = new Font("Segoe UI Semibold", 14.5f, FontStyle.Bold),
                ForeColor = TextLight,
                BackColor = Color.Transparent,
                Location = new Point(72, 18),
                AutoSize = true
            };
            var lblSub = new Label
            {
                Text = "3-Player Story Co-op  •  Synced Party HUD  •  Discord Invites  •  Auto-Updater",
                Font = new Font("Segoe UI", 8.8f),
                ForeColor = TextMuted,
                BackColor = Color.Transparent,
                Location = new Point(74, 48),
                AutoSize = true
            };
            badgeStatus = new PillBadge
            {
                Text = "Checking...",
                Font = new Font("Segoe UI Semibold", 8.5f, FontStyle.Bold),
                PillColor = WarnAmber,
                Location = new Point(558, 28),
                Size = new Size(168, 28)
            };
            header.Controls.AddRange(new Control[] { lblTitle, lblSub, badgeStatus });
            Controls.Add(header);

            int y = 100;

            // Card 1: Game Location
            var cardGame = MakeCard(20, y, 704, 90, "01 · CODE VEIN FOLDER (Win64)");
            txtGamePath = MakeTextBox(16, 32, 566);
            txtGamePath.TextChanged += (s, e) => { ValidateGamePathUI(); LoadSettingsFromGame(); RefreshInstalledInfo(); };
            btnBrowse = MakeButton("Browse...", 592, 30, 96, 28, BtnDark, BtnDarkHover);
            btnBrowse.Click += (s, e) => BrowseGameFolder();
            lblGameDetect = new Label { Location = new Point(16, 63), Size = new Size(670, 18), Font = new Font("Segoe UI", 8.4f), ForeColor = TextMuted, BackColor = Color.Transparent };
            cardGame.Controls.AddRange(new Control[] { txtGamePath, btnBrowse, lblGameDetect });
            Controls.Add(cardGame);
            y += 102;

            // Card 2: GitHub Repository & Updates
            var cardRepo = MakeCard(20, y, 704, 92, "02 · REPOSITORY & AUTO-UPDATE");
            var lblR = MakeMutedLabel("GitHub Repo:", 16, 35);
            txtRepo = MakeTextBox(102, 32, 344);
            txtRepo.Text = DEFAULT_REPO;
            var lblB = MakeMutedLabel("Branch:", 456, 35);
            txtBranch = MakeTextBox(506, 32, 74);
            txtBranch.Text = DEFAULT_BRANCH;
            btnCheckUpdate = MakeButton("Check Updates", 590, 30, 98, 28, BtnDark, BtnDarkHover);
            btnCheckUpdate.Click += async (s, e) => await CheckForUpdatesAsync();
            lblVersionInfo = new Label { Location = new Point(16, 64), Size = new Size(670, 18), Font = new Font("Segoe UI", 8.4f), ForeColor = TextMuted, BackColor = Color.Transparent, Text = "Installed version: unknown" };
            cardRepo.Controls.AddRange(new Control[] { lblR, txtRepo, lblB, txtBranch, btnCheckUpdate, lblVersionInfo });
            Controls.Add(cardRepo);
            y += 104;

            // Card 3: Co-op & Discord Settings
            var cardSet = MakeCard(20, y, 704, 210, "03 · CO-OP & DISCORD SETTINGS (saved to seamless_coop_settings.ini)");

            var l1 = MakeMutedLabel("Max Players:", 16, 36);
            cmbMaxPlayers = new ComboBox
            {
                Location = new Point(102, 33),
                Width = 64,
                DropDownStyle = ComboBoxStyle.DropDownList,
                BackColor = InputBg,
                ForeColor = TextLight,
                FlatStyle = FlatStyle.Flat
            };
            cmbMaxPlayers.Items.AddRange(new object[] { "2", "3", "4" });
            cmbMaxPlayers.SelectedItem = "3";

            var l2 = MakeMutedLabel("Password:", 180, 36);
            txtPassword = MakeTextBox(246, 33, 178);
            txtPassword.Text = "omnitest";

            var l3 = MakeMutedLabel("Lobby Key:", 436, 36);
            txtPartyKey = MakeTextBox(504, 33, 58);
            txtPartyKey.Text = "F10";

            var l4 = MakeMutedLabel("Unstuck:", 574, 36);
            txtUnstuckKey = MakeTextBox(630, 33, 58);
            txtUnstuckKey.Text = "F8";

            var l5 = MakeMutedLabel("Discord App ID:", 16, 72);
            txtDiscordId = MakeTextBox(116, 69, 252);
            txtDiscordId.Text = DEFAULT_DISCORD_APP_ID;
            btnDiscordHelp = MakeButton("Get App ID", 376, 67, 88, 27, BtnDark, BtnDarkHover);
            btnDiscordHelp.Click += (s, e) => OpenUrl("https://discord.com/developers/applications");
            chkDiscordOn = MakeCheck("Discord Rich Presence & Invites", 478, 70, true);

            chkTeleportVote = MakeCheck("Teleport Vote", 18, 110, true);
            chkMemoryVote = MakeCheck("Memory Vote", 144, 110, true);
            chkPartnerVote = MakeCheck("Partner Vote", 270, 110, true);
            chkSharedRewards = MakeCheck("Shared Boss Rewards", 392, 110, true);
            chkGuestProgress = MakeCheck("Guest Story Progress", 554, 110, true);

            chkCustomJukebox = MakeCheck("Custom Home Base Jukebox (optional — drop .mp3/.wav in Win64\\Jukebox)", 18, 144, false);
            btnOpenJukebox = MakeButton("Open Jukebox Folder", 544, 139, 144, 26, BtnDark, BtnDarkHover);
            btnOpenJukebox.Click += (s, e) => OpenJukeboxFolder();

            var lblTip = new Label
            {
                Location = new Point(16, 178),
                Size = new Size(672, 22),
                Font = new Font("Segoe UI", 8.2f),
                ForeColor = TextMuted,
                BackColor = Color.Transparent,
                Text = "Tip: Share the same Password & Discord App ID with your squad. Updating preserves your settings automatically."
            };

            cardSet.Controls.AddRange(new Control[]
            {
                l1, cmbMaxPlayers, l2, txtPassword, l3, txtPartyKey, l4, txtUnstuckKey,
                l5, txtDiscordId, btnDiscordHelp, chkDiscordOn,
                chkTeleportVote, chkMemoryVote, chkPartnerVote, chkSharedRewards, chkGuestProgress,
                chkCustomJukebox, btnOpenJukebox, lblTip
            });
            Controls.Add(cardSet);
            y += 222;

            // Primary Action Buttons Row
            btnInstallOnline = MakeButton("Install / Update from GitHub", 20, y, 220, 40, AccentRed, AccentRedHover);
            btnInstallOnline.Font = new Font("Segoe UI Semibold", 9.6f, FontStyle.Bold);
            btnInstallOnline.BorderCol = Color.FromArgb(240, 88, 112);
            btnInstallOnline.Click += async (s, e) => await InstallFromGitHubAsync();

            btnInstallLocal = MakeButton("Local Bundle", 248, y, 118, 40, BtnDark, BtnDarkHover);
            btnInstallLocal.Click += async (s, e) => await InstallFromLocalAsync();

            btnSaveSettings = MakeButton("Save Settings", 374, y, 114, 40, BtnDark, BtnDarkHover);
            btnSaveSettings.Click += (s, e) => SaveSettingsOnly();

            btnUninstall = MakeButton("Uninstall", 496, y, 96, 40, BtnDark, BtnDarkHover);
            btnUninstall.Click += (s, e) => UninstallMod();

            btnLaunch = MakeButton("Launch Game", 600, y, 124, 40, Color.FromArgb(32, 126, 78), Color.FromArgb(42, 150, 94));
            btnLaunch.Font = new Font("Segoe UI Semibold", 9.5f, FontStyle.Bold);
            btnLaunch.BorderCol = Color.FromArgb(72, 188, 126);
            btnLaunch.Click += (s, e) => OpenUrl("steam://rungameid/678960");

            Controls.AddRange(new Control[] { btnInstallOnline, btnInstallLocal, btnSaveSettings, btnUninstall, btnLaunch });
            y += 50;

            // Smooth Crimson Progress Bar
            progressBar = new CrimsonProgressBar
            {
                Location = new Point(20, y),
                Size = new Size(704, 10)
            };
            Controls.Add(progressBar);
            y += 18;

            // Activity Console Card
            var cardLog = MakeCard(20, y, 704, 152, "ACTIVITY LOG");
            txtLog = new TextBox
            {
                Location = new Point(12, 28),
                Size = new Size(680, 114),
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                BackColor = InputBg,
                ForeColor = Color.FromArgb(202, 210, 226),
                BorderStyle = BorderStyle.None,
                Font = new Font("Consolas", 8.6f)
            };
            cardLog.Controls.Add(txtLog);
            Controls.Add(cardLog);

            Log("Ready. Confirm your Code Vein Win64 folder, then click 'Install / Update from GitHub'.");
        }

        private ModernCard MakeCard(int x, int y, int w, int h, string title)
        {
            return new ModernCard
            {
                Location = new Point(x, y),
                Size = new Size(w, h),
                BackColor = CardBg,
                BorderColor = BorderCol,
                Title = title,
                TitleColor = Color.FromArgb(228, 88, 108)
            };
        }

        private TextBox MakeTextBox(int x, int y, int w)
        {
            return new TextBox
            {
                Location = new Point(x, y),
                Width = w,
                BackColor = InputBg,
                ForeColor = TextLight,
                BorderStyle = BorderStyle.FixedSingle
            };
        }

        private Label MakeMutedLabel(string text, int x, int y)
        {
            return new Label { Text = text, Location = new Point(x, y), AutoSize = true, ForeColor = TextMuted, BackColor = Color.Transparent };
        }

        private CheckBox MakeCheck(string text, int x, int y, bool check)
        {
            return new CheckBox
            {
                Text = text,
                Location = new Point(x, y),
                AutoSize = true,
                Checked = check,
                ForeColor = TextLight,
                BackColor = Color.Transparent
            };
        }

        private ModernButton MakeButton(string text, int x, int y, int w, int h, Color bg, Color hover)
        {
            return new ModernButton
            {
                Text = text,
                Location = new Point(x, y),
                Size = new Size(w, h),
                BaseColor = bg,
                HoverColor = hover,
                BorderCol = BorderCol,
                ForeColor = TextLight
            };
        }

        private void Log(string msg)
        {
            if (InvokeRequired) { Invoke(new Action<string>(Log), msg); return; }
            txtLog.AppendText("[" + DateTime.Now.ToString("HH:mm:ss") + "] " + msg + Environment.NewLine);
        }

        private void SetProgress(int pct)
        {
            if (InvokeRequired) { Invoke(new Action<int>(SetProgress), pct); return; }
            progressBar.Value = Math.Max(0, Math.Min(100, pct));
        }

        private void SetBusy(bool isBusy)
        {
            if (InvokeRequired) { Invoke(new Action<bool>(SetBusy), isBusy); return; }
            busy = isBusy;
            btnInstallOnline.Enabled = !isBusy;
            btnCheckUpdate.Enabled = !isBusy;
            btnSaveSettings.Enabled = !isBusy;
            btnUninstall.Enabled = !isBusy;
            btnBrowse.Enabled = !isBusy;
            UpdateLocalBundleButton();
        }

        private void OpenUrl(string url)
        {
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); }
            catch (Exception ex) { Log("Could not open link: " + ex.Message); }
        }

        // ---- Steam Auto-Detection ----
        private void AutoDetectGame()
        {
            var candidates = new List<string>();
            try
            {
                string steamPath = Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath", null) as string
                    ?? Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath", null) as string;
                if (!string.IsNullOrEmpty(steamPath))
                {
                    steamPath = steamPath.Replace('/', '\\');
                    candidates.Add(Path.Combine(steamPath, @"steamapps\common\CODE VEIN\CodeVein\Binaries\Win64"));
                    string vdf = Path.Combine(steamPath, @"steamapps\libraryfolders.vdf");
                    if (File.Exists(vdf))
                    {
                        string content = File.ReadAllText(vdf);
                        foreach (Match m in Regex.Matches(content, "\"path\"\\s+\"([^\"]+)\""))
                        {
                            string lib = m.Groups[1].Value.Replace("\\\\", "\\");
                            candidates.Add(Path.Combine(lib, @"steamapps\common\CODE VEIN\CodeVein\Binaries\Win64"));
                        }
                    }
                }
            }
            catch { }

            foreach (char d in new[] { 'C', 'D', 'E', 'F', 'G' })
            {
                candidates.Add(d + @":\SteamLibrary\steamapps\common\CODE VEIN\CodeVein\Binaries\Win64");
                candidates.Add(d + @":\Program Files (x86)\Steam\steamapps\common\CODE VEIN\CodeVein\Binaries\Win64");
                candidates.Add(d + @":\Games\CODE VEIN\CodeVein\Binaries\Win64");
            }

            foreach (string c in candidates.Distinct(StringComparer.OrdinalIgnoreCase))
            {
                if (IsValidWin64(c))
                {
                    txtGamePath.Text = c;
                    Log("Auto-detected Code Vein at: " + c);
                    return;
                }
            }
            ValidateGamePathUI();
        }

        private static bool IsValidWin64(string dir)
        {
            return !string.IsNullOrWhiteSpace(dir) && File.Exists(Path.Combine(dir, "CodeVein-Win64-Shipping.exe"));
        }

        private void ValidateGamePathUI()
        {
            string p = txtGamePath.Text.Trim();
            if (IsValidWin64(p))
            {
                lblGameDetect.Text = "Found CodeVein-Win64-Shipping.exe";
                lblGameDetect.ForeColor = OkGreen;
            }
            else
            {
                lblGameDetect.Text = "Select the folder containing CodeVein-Win64-Shipping.exe (...\\CODE VEIN\\CodeVein\\Binaries\\Win64)";
                lblGameDetect.ForeColor = WarnAmber;
            }
        }

        private void BrowseGameFolder()
        {
            using (var dlg = new FolderBrowserDialog())
            {
                dlg.Description = "Select Code Vein's Binaries\\Win64 folder (or main CODE VEIN folder)";
                if (Directory.Exists(txtGamePath.Text)) dlg.SelectedPath = txtGamePath.Text;
                if (dlg.ShowDialog() == DialogResult.OK)
                {
                    string sel = dlg.SelectedPath;
                    string sub = Path.Combine(sel, @"CodeVein\Binaries\Win64");
                    if (!IsValidWin64(sel) && IsValidWin64(sub)) sel = sub;
                    txtGamePath.Text = sel;
                }
            }
        }

        private string FindLocalBundleRoot()
        {
            string exeDir = AppDomain.CurrentDomain.BaseDirectory;
            string[] probes = new[]
            {
                Path.Combine(exeDir, "friends_bundle"),
                Path.Combine(exeDir, "ready_to_install"),
                Path.Combine(exeDir, "..", "friends_bundle"),
                Path.Combine(exeDir, "..", "ready_to_install"),
                exeDir
            };
            foreach (string p in probes)
            {
                try
                {
                    string full = Path.GetFullPath(p);
                    if (File.Exists(Path.Combine(full, @"plugins\CoopNative.asi")) &&
                        Directory.Exists(Path.Combine(full, @"ue4ss\Mods\CoopProbe")))
                        return full;
                }
                catch { }
            }
            return null;
        }

        private void UpdateLocalBundleButton()
        {
            string local = FindLocalBundleRoot();
            btnInstallLocal.Enabled = !busy && local != null;
        }

        private void RefreshInstalledInfo()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w))
            {
                badgeStatus.Text = "Game Not Selected";
                badgeStatus.PillColor = WarnAmber;
                lblVersionInfo.Text = "Installed version: —";
                return;
            }
            bool hasAsi = File.Exists(Path.Combine(w, @"plugins\CoopNative.asi"));
            bool hasUe4ss = File.Exists(Path.Combine(w, @"ue4ss\UE4SS.dll")) && File.Exists(Path.Combine(w, "dwmapi.dll"));
            bool hasLoader = File.Exists(Path.Combine(w, "winmm.dll")) || File.Exists(Path.Combine(w, "dinput8.dll"));
            bool hasMods = Directory.Exists(Path.Combine(w, @"ue4ss\Mods\CoopProbe"));

            string verFile = Path.Combine(w, @"plugins\CoopRepoVersion.txt");
            string ver = File.Exists(verFile) ? File.ReadAllText(verFile).Trim() : (hasAsi ? "installed (untracked)" : "not installed");
            lblVersionInfo.Text = "Installed: " + ver + (string.IsNullOrEmpty(latestCommitSha) ? "" : "   |   Latest GitHub: " + latestCommitSha.Substring(0, Math.Min(7, latestCommitSha.Length)));

            if (hasAsi && hasUe4ss && hasLoader && hasMods)
            {
                if (!string.IsNullOrEmpty(latestCommitSha) && !ver.StartsWith(latestCommitSha.Substring(0, Math.Min(7, latestCommitSha.Length)), StringComparison.OrdinalIgnoreCase))
                {
                    badgeStatus.Text = "Update Available";
                    badgeStatus.PillColor = WarnAmber;
                }
                else
                {
                    badgeStatus.Text = "Installed & Ready";
                    badgeStatus.PillColor = OkGreen;
                }
            }
            else if (hasAsi || hasMods)
            {
                badgeStatus.Text = "Incomplete Install";
                badgeStatus.PillColor = WarnAmber;
            }
            else
            {
                badgeStatus.Text = "Not Installed";
                badgeStatus.PillColor = TextMuted;
            }
        }

        // ---- Settings Read / Write ----
        private void LoadSettingsFromGame()
        {
            string iniPath = Path.Combine(txtGamePath.Text.Trim(), "seamless_coop_settings.ini");
            if (!File.Exists(iniPath)) return;
            var map = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (string raw in File.ReadAllLines(iniPath))
            {
                string line = raw.Trim();
                if (line.Length == 0 || line.StartsWith(";") || line.StartsWith("#") || line.StartsWith("[")) continue;
                int eq = line.IndexOf('=');
                if (eq <= 0) continue;
                map[line.Substring(0, eq).Trim()] = line.Substring(eq + 1).Trim();
            }
            string v;
            if (map.TryGetValue("max_players", out v) && cmbMaxPlayers.Items.Contains(v)) cmbMaxPlayers.SelectedItem = v;
            if (map.TryGetValue("cooperative_password", out v)) txtPassword.Text = v;
            if (map.TryGetValue("party_menu_key", out v) && v.Length > 0) txtPartyKey.Text = v;
            if (map.TryGetValue("unstuck_key", out v) && v.Length > 0) txtUnstuckKey.Text = v;
            if (map.TryGetValue("discord_app_id", out v)) txtDiscordId.Text = string.IsNullOrWhiteSpace(v) ? DEFAULT_DISCORD_APP_ID : v;
            if (map.TryGetValue("discord_rich_presence", out v)) chkDiscordOn.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            if (map.TryGetValue("teleport_vote", out v)) chkTeleportVote.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            if (map.TryGetValue("memory_vote", out v)) chkMemoryVote.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            if (map.TryGetValue("partner_vote", out v)) chkPartnerVote.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            if (map.TryGetValue("shared_boss_rewards", out v)) chkSharedRewards.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            if (map.TryGetValue("guest_story_progress", out v)) chkGuestProgress.Checked = !v.Equals("off", StringComparison.OrdinalIgnoreCase);
            string jbEn = Path.Combine(txtGamePath.Text.Trim(), @"ue4ss\Mods\CoopJukebox\enabled.txt");
            chkCustomJukebox.Checked = File.Exists(jbEn);
        }

        private void EnsureJukeboxFolder(string win64)
        {
            string jbDir = Path.Combine(win64, "Jukebox");
            Directory.CreateDirectory(jbDir);
            string jbIni = Path.Combine(jbDir, "jukebox.ini");
            if (!File.Exists(jbIni))
            {
                File.WriteAllText(jbIni,
                    "[Jukebox]\r\n" +
                    "; Volume for custom Home Base Jukebox music (0 to 100)\r\n" +
                    "volume = 40\r\n" +
                    "; 1 = 3D spatial falloff around the Jukebox, 0 = constant volume everywhere in Home Base\r\n" +
                    "spatial_3d = 1\r\n" +
                    "; 1 = shuffle playlist randomly, 0 = alphabetical order\r\n" +
                    "shuffle = 0\r\n" +
                    "; 1 = auto-start music when entering Home Base, 0 = only play when you interact with the Jukebox\r\n" +
                    "autoplay = 0\r\n",
                    Encoding.ASCII);
            }
            string jbReadme = Path.Combine(jbDir, "README.txt");
            if (!File.Exists(jbReadme))
            {
                File.WriteAllText(jbReadme,
                    "Code Vein Custom Home Base Jukebox\r\n" +
                    "==================================\r\n\r\n" +
                    "1. Drop any .mp3, .wav, or .wma songs into this folder (Win64\\Jukebox\\).\r\n" +
                    "2. Make sure 'Custom Home Base Jukebox' is checked in the Installer (click Save Settings).\r\n" +
                    "3. Walk up to the Jukebox in Home Base and interact to play your custom playlist!\r\n" +
                    "   - Press PageDown inside Home Base to skip to the next track anytime.\r\n" +
                    "   - Edit jukebox.ini to change volume, 3D falloff, shuffle, or autoplay.\r\n" +
                    "   - Leave this folder empty to keep the original Code Vein Jukebox music.\r\n",
                    Encoding.ASCII);
            }
        }

        private void OpenJukeboxFolder()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w)) { MessageBox.Show("Please select a valid Code Vein Win64 folder first.", "Invalid Folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            EnsureJukeboxFolder(w);
            OpenUrl(Path.Combine(w, "Jukebox"));
        }

        private void ApplyOptionalJukeboxState(string win64, bool enabled)
        {
            string jbMod = Path.Combine(win64, @"ue4ss\Mods\CoopJukebox");
            string jbEn = Path.Combine(jbMod, "enabled.txt");
            if (Directory.Exists(jbMod))
            {
                if (enabled)
                {
                    File.WriteAllText(jbEn, "");
                    EnsureJukeboxFolder(win64);
                }
                else if (File.Exists(jbEn))
                {
                    File.Delete(jbEn);
                }
            }
            string modsTxt = Path.Combine(win64, @"ue4ss\Mods\mods.txt");
            if (File.Exists(modsTxt)) EnsureModsTxt(modsTxt, enabled);
        }

        private void ApplySettingsToIni(string iniPath)
        {
            var updates = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "max_players", (cmbMaxPlayers.SelectedItem ?? "3").ToString() },
                { "cooperative_password", txtPassword.Text.Trim() },
                { "party_menu_key", string.IsNullOrWhiteSpace(txtPartyKey.Text) ? "F10" : txtPartyKey.Text.Trim() },
                { "unstuck_key", string.IsNullOrWhiteSpace(txtUnstuckKey.Text) ? "F8" : txtUnstuckKey.Text.Trim() },
                { "discord_rich_presence", chkDiscordOn.Checked ? "on" : "off" },
                { "discord_app_id", txtDiscordId.Text.Trim() },
                { "teleport_vote", chkTeleportVote.Checked ? "on" : "off" },
                { "memory_vote", chkMemoryVote.Checked ? "on" : "off" },
                { "partner_vote", chkPartnerVote.Checked ? "on" : "off" },
                { "shared_boss_rewards", chkSharedRewards.Checked ? "on" : "off" },
                { "guest_story_progress", chkGuestProgress.Checked ? "on" : "off" },
            };

            var lines = File.Exists(iniPath) ? File.ReadAllLines(iniPath).ToList() : new List<string>();
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            for (int i = 0; i < lines.Count; i++)
            {
                string tr = lines[i].Trim();
                if (tr.Length == 0 || tr.StartsWith(";") || tr.StartsWith("#") || tr.StartsWith("[")) continue;
                int eq = tr.IndexOf('=');
                if (eq <= 0) continue;
                string key = tr.Substring(0, eq).Trim();
                string newVal;
                if (updates.TryGetValue(key, out newVal))
                {
                    lines[i] = key + " = " + newVal;
                    seen.Add(key);
                }
            }
            foreach (var kv in updates)
            {
                if (!seen.Contains(kv.Key)) lines.Add(kv.Key + " = " + kv.Value);
            }
            File.WriteAllLines(iniPath, lines, Encoding.ASCII);
        }

        private void SaveSettingsOnly()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w)) { MessageBox.Show("Please select a valid Code Vein Win64 folder first.", "Invalid Folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            string iniPath = Path.Combine(w, "seamless_coop_settings.ini");
            ApplySettingsToIni(iniPath);
            ApplyOptionalJukeboxState(w, chkCustomJukebox.Checked);
            Log("Saved settings to " + iniPath + (chkCustomJukebox.Checked ? " (Custom Home Base Jukebox: ON)" : " (Custom Home Base Jukebox: OFF)"));
            MessageBox.Show("Settings saved!", "Saved", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }

        // ---- GitHub API Helpers ----
        private bool ParseGitHubRepo(out string owner, out string repo, out string branch)
        {
            owner = repo = "";
            branch = string.IsNullOrWhiteSpace(txtBranch.Text) ? DEFAULT_BRANCH : txtBranch.Text.Trim();
            string u = txtRepo.Text.Trim().TrimEnd('/');
            var m = Regex.Match(u, @"github\.com/([^/]+)/([^/\.]+)", RegexOptions.IgnoreCase);
            if (!m.Success) return false;
            owner = m.Groups[1].Value;
            repo = m.Groups[2].Value;
            return true;
        }

        private WebClient MakeWebClient()
        {
            var wc = new WebClient();
            wc.Headers.Add("User-Agent", "CodeVeinCoopInstaller/1.0");
            return wc;
        }

        private async Task CheckForUpdatesAsync()
        {
            string owner, repo, branch;
            if (!ParseGitHubRepo(out owner, out repo, out branch))
            {
                Log("Invalid GitHub URL. Expected: https://github.com/<owner>/<repo>");
                return;
            }
            SetBusy(true);
            SetProgress(20);
            try
            {
                string apiUrl = string.Format("https://api.github.com/repos/{0}/{1}/commits/{2}", owner, repo, branch);
                Log("Checking GitHub: " + apiUrl);
                string json;
                using (var wc = MakeWebClient()) json = await wc.DownloadStringTaskAsync(apiUrl);
                var shaM = Regex.Match(json, "\"sha\"\\s*:\\s*\"([0-9a-fA-F]{7,40})\"");
                var msgM = Regex.Match(json, "\"message\"\\s*:\\s*\"([^\"\\\\]*(?:\\\\.[^\"\\\\]*)*)\"");
                if (shaM.Success)
                {
                    latestCommitSha = shaM.Groups[1].Value;
                    latestCommitMsg = msgM.Success ? msgM.Groups[1].Value.Split(new[] { "\\n" }, StringSplitOptions.None)[0] : "";
                    Log("Latest GitHub commit: " + latestCommitSha.Substring(0, 7) + " — " + latestCommitMsg);
                }
                else
                {
                    Log("Could not parse commit info from GitHub response.");
                }
                SetProgress(100);
                RefreshInstalledInfo();
            }
            catch (Exception ex)
            {
                Log("Update check failed: " + ex.Message);
                SetProgress(0);
            }
            finally { SetBusy(false); }
        }

        private bool IsGameRunning()
        {
            return Process.GetProcessesByName("CodeVein-Win64-Shipping").Length > 0;
        }

        // ---- Install / Update from GitHub ----
        private async Task InstallFromGitHubAsync()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w)) { MessageBox.Show("Please select a valid Code Vein Win64 folder first.", "Invalid Folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            if (IsGameRunning()) { MessageBox.Show("Please close Code Vein before installing or updating.", "Game Running", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }

            string owner, repo, branch;
            if (!ParseGitHubRepo(out owner, out repo, out branch)) { MessageBox.Show("Invalid GitHub repository URL.", "Invalid Repo", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }

            SetBusy(true);
            SetProgress(5);
            string tempDir = Path.Combine(Path.GetTempPath(), "cv_coop_upd_" + Guid.NewGuid().ToString("N").Substring(0, 8));
            Directory.CreateDirectory(tempDir);

            try
            {
                // Fetch latest commit SHA for version tracking
                try
                {
                    string apiUrl = string.Format("https://api.github.com/repos/{0}/{1}/commits/{2}", owner, repo, branch);
                    using (var wc = MakeWebClient())
                    {
                        string json = await wc.DownloadStringTaskAsync(apiUrl);
                        var shaM = Regex.Match(json, "\"sha\"\\s*:\\s*\"([0-9a-fA-F]{7,40})\"");
                        if (shaM.Success) latestCommitSha = shaM.Groups[1].Value;
                    }
                }
                catch { }

                string zipUrl = string.Format("https://github.com/{0}/{1}/archive/refs/heads/{2}.zip", owner, repo, branch);
                string zipFile = Path.Combine(tempDir, "repo.zip");
                Log("Downloading repository archive: " + zipUrl);

                using (var wc = MakeWebClient())
                {
                    wc.DownloadProgressChanged += (s, e) => SetProgress(10 + (int)(e.ProgressPercentage * 0.45));
                    await wc.DownloadFileTaskAsync(new Uri(zipUrl), zipFile);
                }

                SetProgress(60);
                string extractDir = Path.Combine(tempDir, "extract");
                Log("Extracting archive...");
                await Task.Run(() => ZipFile.ExtractToDirectory(zipFile, extractDir));

                string[] roots = Directory.GetDirectories(extractDir);
                string repoRoot = roots.Length > 0 ? roots[0] : extractDir;

                string srcDir = null;
                if (File.Exists(Path.Combine(repoRoot, @"friends_bundle\plugins\CoopNative.asi")))
                    srcDir = Path.Combine(repoRoot, "friends_bundle");
                else if (File.Exists(Path.Combine(repoRoot, @"ready_to_install\plugins\CoopNative.asi")))
                    srcDir = Path.Combine(repoRoot, "ready_to_install");
                else if (File.Exists(Path.Combine(repoRoot, @"assets\old_sources\native\build\CoopNative.asi")))
                    srcDir = BuildStageFromOldSources(Path.Combine(repoRoot, @"assets\old_sources"), Path.Combine(tempDir, "stage"));

                if (srcDir == null)
                    throw new Exception("Repository archive does not contain CoopNative.asi (push ready_to_install/ or assets/old_sources/ to GitHub first).");

                SetProgress(70);
                await Task.Run(() => InstallFromDirectory(srcDir, w));

                // Ensure UE4SS & Ultimate ASI Loader exist; download automatically if missing
                await EnsurePrerequisitesAsync(w, tempDir);

                string verTag = !string.IsNullOrEmpty(latestCommitSha)
                    ? latestCommitSha.Substring(0, Math.Min(7, latestCommitSha.Length)) + " (" + DateTime.Now.ToString("yyyy-MM-dd") + ")"
                    : "github-" + DateTime.Now.ToString("yyyy-MM-dd");
                File.WriteAllText(Path.Combine(w, @"plugins\CoopRepoVersion.txt"), verTag + Environment.NewLine, Encoding.ASCII);

                SetProgress(100);
                RefreshInstalledInfo();
                Log("SUCCESS! Code Vein Seamless Co-op 3P updated to " + verTag + ".");
                MessageBox.Show("Install / Update complete!\n\nVersion: " + verTag + "\nF10: Co-op Lobby  |  F8: Unstuck", "Success", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                Log("ERROR: " + ex.Message);
                SetProgress(0);
                MessageBox.Show("Install/Update failed:\n" + ex.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                try { if (Directory.Exists(tempDir)) Directory.Delete(tempDir, true); } catch { }
                SetBusy(false);
            }
        }

        // ---- Install from Local Bundle ----
        private async Task InstallFromLocalAsync()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w)) { MessageBox.Show("Please select a valid Code Vein Win64 folder first.", "Invalid Folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            if (IsGameRunning()) { MessageBox.Show("Please close Code Vein before installing.", "Game Running", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            string src = FindLocalBundleRoot();
            if (src == null) { MessageBox.Show("No local bundle found next to the installer.", "Not Found", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }

            SetBusy(true);
            SetProgress(15);
            string tempDir = Path.Combine(Path.GetTempPath(), "cv_coop_loc_" + Guid.NewGuid().ToString("N").Substring(0, 8));
            Directory.CreateDirectory(tempDir);
            try
            {
                Log("Installing from local bundle: " + src);
                await Task.Run(() => InstallFromDirectory(src, w));
                SetProgress(75);
                await EnsurePrerequisitesAsync(w, tempDir);
                File.WriteAllText(Path.Combine(w, @"plugins\CoopRepoVersion.txt"), "local-bundle (" + DateTime.Now.ToString("yyyy-MM-dd") + ")" + Environment.NewLine, Encoding.ASCII);
                SetProgress(100);
                RefreshInstalledInfo();
                Log("SUCCESS! Local bundle installed cleanly.");
                MessageBox.Show("Install complete!\n\nPress F10 in-game for the Co-op Lobby menu, F8 for Unstuck.", "Success", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                Log("ERROR: " + ex.Message);
                SetProgress(0);
                MessageBox.Show("Install failed:\n" + ex.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                try { if (Directory.Exists(tempDir)) Directory.Delete(tempDir, true); } catch { }
                SetBusy(false);
            }
        }

        private string BuildStageFromOldSources(string oldSrc, string stageDir)
        {
            Directory.CreateDirectory(Path.Combine(stageDir, "plugins"));
            Directory.CreateDirectory(Path.Combine(stageDir, @"ue4ss\Mods"));
            File.Copy(Path.Combine(oldSrc, @"native\build\CoopNative.asi"), Path.Combine(stageDir, @"plugins\CoopNative.asi"), true);
            File.Copy(Path.Combine(oldSrc, @"kit\CoopNative.ini.example"), Path.Combine(stageDir, @"plugins\CoopNative.ini"), true);
            File.Copy(Path.Combine(oldSrc, "seamless_coop_settings.ini.example"), Path.Combine(stageDir, "seamless_coop_settings.ini"), true);
            foreach (string m in new[] { "CoopProbe", "CoopSeamless", "CoopProgress" })
            {
                CopyDirectory(Path.Combine(oldSrc, @"mods\" + m), Path.Combine(stageDir, @"ue4ss\Mods\" + m));
                File.WriteAllText(Path.Combine(stageDir, @"ue4ss\Mods\" + m + @"\enabled.txt"), "");
            }
            string jbSrc = Path.Combine(oldSrc, @"mods\CoopJukebox");
            if (Directory.Exists(jbSrc))
                CopyDirectory(jbSrc, Path.Combine(stageDir, @"ue4ss\Mods\CoopJukebox"));
            return stageDir;
        }

        private void InstallFromDirectory(string srcDir, string win64)
        {
            // Fix misplaced ue4ss\winmm.dll if user had it in the wrong folder
            string badWinmm = Path.Combine(win64, @"ue4ss\winmm.dll");
            string goodWinmm = Path.Combine(win64, "winmm.dll");
            if (File.Exists(badWinmm))
            {
                if (!File.Exists(goodWinmm)) File.Move(badWinmm, goodWinmm);
                else File.Delete(badWinmm);
                Log("Fixed misplaced ue4ss\\winmm.dll -> Win64\\winmm.dll");
            }

            // Copy loaders if present in source bundle
            foreach (string dll in new[] { "dwmapi.dll", "winmm.dll" })
            {
                string s = Path.Combine(srcDir, dll);
                if (File.Exists(s))
                {
                    File.Copy(s, Path.Combine(win64, dll), true);
                    Log("Installed " + dll);
                }
            }

            // Copy UE4SS core if present in source bundle (skipping logs)
            string srcUe4ss = Path.Combine(srcDir, "ue4ss");
            if (Directory.Exists(srcUe4ss))
            {
                string dstUe4ss = Path.Combine(win64, "ue4ss");
                Directory.CreateDirectory(dstUe4ss);
                foreach (string f in Directory.GetFiles(srcUe4ss))
                {
                    string fn = Path.GetFileName(f);
                    if (fn.EndsWith(".log", StringComparison.OrdinalIgnoreCase) || fn.Equals("winmm.dll", StringComparison.OrdinalIgnoreCase)) continue;
                    File.Copy(f, Path.Combine(dstUe4ss, fn), true);
                }
                string sdkSrc = Path.Combine(srcUe4ss, "UE4SS_SDK_Backends");
                if (Directory.Exists(sdkSrc)) CopyDirectory(sdkSrc, Path.Combine(dstUe4ss, "UE4SS_SDK_Backends"));

                // Copy non-coop UE4SS helper mods if missing
                string modsSrc = Path.Combine(srcUe4ss, "Mods");
                string modsDst = Path.Combine(dstUe4ss, "Mods");
                Directory.CreateDirectory(modsDst);
                if (Directory.Exists(modsSrc))
                {
                    foreach (string md in Directory.GetDirectories(modsSrc))
                    {
                        string mn = Path.GetFileName(md);
                        bool isCoop = mn.Equals("CoopProbe", StringComparison.OrdinalIgnoreCase) ||
                                      mn.Equals("CoopSeamless", StringComparison.OrdinalIgnoreCase) ||
                                      mn.Equals("CoopProgress", StringComparison.OrdinalIgnoreCase) ||
                                      mn.Equals("CoopJukebox", StringComparison.OrdinalIgnoreCase);
                        if (isCoop || !Directory.Exists(Path.Combine(modsDst, mn)))
                        {
                            CopyDirectory(md, Path.Combine(modsDst, mn));
                            Log("Installed mod: " + mn);
                        }
                    }
                }
            }

            // Install plugins\CoopNative.asi + CoopNative.ini (cleaning stale runtime files)
            string dstPlugins = Path.Combine(win64, "plugins");
            Directory.CreateDirectory(dstPlugins);
            foreach (string f in Directory.GetFiles(dstPlugins, "CoopNative.*"))
            {
                string fn = Path.GetFileName(f);
                if (!fn.Equals("CoopNative.asi", StringComparison.OrdinalIgnoreCase) &&
                    !fn.Equals("CoopNative.ini", StringComparison.OrdinalIgnoreCase) &&
                    !fn.Equals("CoopRepoVersion.txt", StringComparison.OrdinalIgnoreCase))
                {
                    try { File.Delete(f); } catch { }
                }
            }
            File.Copy(Path.Combine(srcDir, @"plugins\CoopNative.asi"), Path.Combine(dstPlugins, "CoopNative.asi"), true);
            File.Copy(Path.Combine(srcDir, @"plugins\CoopNative.ini"), Path.Combine(dstPlugins, "CoopNative.ini"), true);
            Log("Installed plugins\\CoopNative.asi and CoopNative.ini");

            // Copy extra plugin assets silently
            string srcExtra = Path.Combine(srcDir, @"plugins\Emotes");
            if (Directory.Exists(srcExtra))
            {
                CopyDirectory(srcExtra, Path.Combine(dstPlugins, "Emotes"));
            }

            // Ensure enabled.txt on all 3 Coop mods and apply optional CoopJukebox state (unchecked by default)
            string modsPath = Path.Combine(win64, @"ue4ss\Mods");
            foreach (string m in new[] { "CoopProbe", "CoopSeamless", "CoopProgress" })
            {
                string mp = Path.Combine(modsPath, m);
                if (Directory.Exists(mp)) File.WriteAllText(Path.Combine(mp, "enabled.txt"), "");
            }
            bool jbOn = false;
            Invoke(new Action(() => jbOn = chkCustomJukebox.Checked));
            ApplyOptionalJukeboxState(win64, jbOn);
            EnsureModsTxt(Path.Combine(modsPath, "mods.txt"), jbOn);
            EnsureUe4ssSettings(Path.Combine(win64, @"ue4ss\UE4SS-settings.ini"));

            // Install template seamless_coop_settings.ini then apply user's UI settings
            string dstIni = Path.Combine(win64, "seamless_coop_settings.ini");
            string srcIni = Path.Combine(srcDir, "seamless_coop_settings.ini");
            if (File.Exists(srcIni)) File.Copy(srcIni, dstIni, true);
            Invoke(new Action(() => ApplySettingsToIni(dstIni)));
            Log("Applied settings to seamless_coop_settings.ini");

            EnsureEngineNetTimeouts();
        }

        private void EnsureEngineNetTimeouts()
        {
            try
            {
                string cfgDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"CodeVein\Saved\Config\WindowsNoEditor");
                Directory.CreateDirectory(cfgDir);
                string engPath = Path.Combine(cfgDir, "Engine.ini");
                string text = File.Exists(engPath) ? File.ReadAllText(engPath) : "";
                string[] sections = new[] { "[/Script/OnlineSubsystemSteam.SteamNetDriver]", "[/Script/OnlineSubsystemUtils.IpNetDriver]" };
                bool changed = false;
                var lines = text.Length > 0 ? text.Replace("\r\n", "\n").Split('\n').ToList() : new List<string>();
                foreach (string sec in sections)
                {
                    int idx = lines.FindIndex(l => l.Trim().Equals(sec, StringComparison.OrdinalIgnoreCase));
                    if (idx < 0)
                    {
                        if (lines.Count > 0 && lines[lines.Count - 1].Trim().Length > 0) lines.Add("");
                        lines.Add(sec);
                        lines.Add("InitialConnectTimeout=60.0");
                        lines.Add("ConnectionTimeout=45.0");
                        changed = true;
                    }
                    else
                    {
                        int end = idx + 1;
                        while (end < lines.Count && !lines[end].TrimStart().StartsWith("[")) end++;
                        bool hasIc = false, hasCt = false;
                        for (int j = idx + 1; j < end; j++)
                        {
                            string tr = lines[j].Trim();
                            if (tr.StartsWith("InitialConnectTimeout=", StringComparison.OrdinalIgnoreCase))
                            {
                                hasIc = true;
                                if (!tr.Equals("InitialConnectTimeout=60.0", StringComparison.OrdinalIgnoreCase)) { lines[j] = "InitialConnectTimeout=60.0"; changed = true; }
                            }
                            else if (tr.StartsWith("ConnectionTimeout=", StringComparison.OrdinalIgnoreCase))
                            {
                                hasCt = true;
                                if (!tr.Equals("ConnectionTimeout=45.0", StringComparison.OrdinalIgnoreCase)) { lines[j] = "ConnectionTimeout=45.0"; changed = true; }
                            }
                        }
                        if (!hasIc) { lines.Insert(end++, "InitialConnectTimeout=60.0"); changed = true; }
                        if (!hasCt) { lines.Insert(end++, "ConnectionTimeout=45.0"); changed = true; }
                    }
                }
                if (changed)
                {
                    File.WriteAllText(engPath, string.Join("\r\n", lines) + "\r\n", Encoding.ASCII);
                    Log("Updated Engine.ini network timeouts (InitialConnectTimeout=60s, ConnectionTimeout=45s)");
                }
            }
            catch (Exception ex)
            {
                Log("Warning: could not update Engine.ini timeouts: " + ex.Message);
            }
        }

        private void EnsureUe4ssSettings(string iniPath)
        {
            if (!File.Exists(iniPath)) return;
            try
            {
                var lines = File.ReadAllLines(iniPath).ToList();
                bool changed = false;
                bool hasHookLoadMap = false;
                for (int i = 0; i < lines.Count; i++)
                {
                    string t = lines[i].Trim();
                    if (Regex.IsMatch(t, @"^HookLoadMap\s*=", RegexOptions.IgnoreCase))
                    {
                        hasHookLoadMap = true;
                        if (!Regex.IsMatch(t, @"^HookLoadMap\s*=\s*0$", RegexOptions.IgnoreCase)) { lines[i] = "HookLoadMap = 0"; changed = true; }
                    }
                    else if (Regex.IsMatch(t, @"^bUseUObjectArrayCache\s*=", RegexOptions.IgnoreCase))
                    {
                        if (!Regex.IsMatch(t, @"^bUseUObjectArrayCache\s*=\s*false$", RegexOptions.IgnoreCase)) { lines[i] = "bUseUObjectArrayCache = false"; changed = true; }
                    }
                    else if (Regex.IsMatch(t, @"^ConsoleEnabled\s*=", RegexOptions.IgnoreCase))
                    {
                        if (!Regex.IsMatch(t, @"^ConsoleEnabled\s*=\s*0$", RegexOptions.IgnoreCase)) { lines[i] = "ConsoleEnabled = 0"; changed = true; }
                    }
                    else if (Regex.IsMatch(t, @"^GuiConsoleEnabled\s*=", RegexOptions.IgnoreCase))
                    {
                        if (!Regex.IsMatch(t, @"^GuiConsoleEnabled\s*=\s*0$", RegexOptions.IgnoreCase)) { lines[i] = "GuiConsoleEnabled = 0"; changed = true; }
                    }
                }
                if (!hasHookLoadMap)
                {
                    int idx = lines.FindIndex(l => l.Trim().Equals("[Hooks]", StringComparison.OrdinalIgnoreCase));
                    if (idx >= 0) lines.Insert(idx + 1, "HookLoadMap = 0");
                    else { lines.Add(""); lines.Add("[Hooks]"); lines.Add("HookLoadMap = 0"); }
                    changed = true;
                }
                if (changed)
                {
                    File.WriteAllLines(iniPath, lines, Encoding.ASCII);
                    Log("Updated UE4SS-settings.ini (HookLoadMap = 0, bUseUObjectArrayCache = false)");
                }
            }
            catch (Exception ex) { Log("Warning: could not patch UE4SS-settings.ini: " + ex.Message); }
        }

        private void EnsureModsTxt(string modsTxtPath, bool jukeboxEnabled = false)
        {
            string jbLine = "CoopJukebox : " + (jukeboxEnabled ? "1" : "0");
            if (!File.Exists(modsTxtPath))
            {
                File.WriteAllText(modsTxtPath,
                    "CheatManagerEnablerMod : 1\r\nConsoleCommandsMod : 1\r\nConsoleEnablerMod : 0\r\n" +
                    "SplitScreenMod : 0\r\nLineTraceMod : 0\r\nBPML_GenericFunctions : 1\r\nBPModLoaderMod : 1\r\n" +
                    "CoopSeamless : 1\r\nCoopProbe : 1\r\nCoopProgress : 1\r\n" + jbLine + "\r\n\r\n; Built-in keybinds, do not move up!\r\nKeybinds : 1\r\n",
                    Encoding.ASCII);
                return;
            }
            var lines = File.ReadAllLines(modsTxtPath).ToList();
            bool hasS = false, hasP = false, hasPr = false, hasJb = false;
            for (int i = 0; i < lines.Count; i++)
            {
                string t = lines[i].Trim();
                if (Regex.IsMatch(t, @"^ConsoleEnablerMod\s*:", RegexOptions.IgnoreCase)) lines[i] = "ConsoleEnablerMod : 0";
                if (Regex.IsMatch(t, @"^CoopSeamless\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopSeamless : 1"; hasS = true; }
                if (Regex.IsMatch(t, @"^CoopProbe\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopProbe : 1"; hasP = true; }
                if (Regex.IsMatch(t, @"^CoopProgress\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopProgress : 1"; hasPr = true; }
                if (Regex.IsMatch(t, @"^CoopJukebox\s*:", RegexOptions.IgnoreCase)) { lines[i] = jbLine; hasJb = true; }
            }
            int kbIdx = lines.FindIndex(l => Regex.IsMatch(l.Trim(), @"^Keybinds\s*:", RegexOptions.IgnoreCase));
            int ins = kbIdx >= 0 ? kbIdx : lines.Count;
            if (!hasS) lines.Insert(ins++, "CoopSeamless : 1");
            if (!hasP) lines.Insert(ins++, "CoopProbe : 1");
            if (!hasPr) lines.Insert(ins++, "CoopProgress : 1");
            if (!hasJb) lines.Insert(ins++, jbLine);
            File.WriteAllLines(modsTxtPath, lines, Encoding.ASCII);
        }

        private async Task EnsurePrerequisitesAsync(string win64, string tempDir)
        {
            // 1. Check Ultimate ASI Loader (winmm.dll)
            if (!File.Exists(Path.Combine(win64, "winmm.dll")) && !File.Exists(Path.Combine(win64, "dinput8.dll")))
            {
                Log("Ultimate ASI Loader (winmm.dll) missing -> downloading x64 release from GitHub...");
                try
                {
                    using (var wc = MakeWebClient())
                    {
                        string rel = await wc.DownloadStringTaskAsync("https://api.github.com/repos/ThirteenAG/Ultimate-ASI-Loader/releases/latest");
                        var m = Regex.Match(rel, "\"browser_download_url\"\\s*:\\s*\"([^\"]*Ultimate-ASI-Loader_x64\\.zip)\"", RegexOptions.IgnoreCase);
                        if (m.Success)
                        {
                            string z = Path.Combine(tempDir, "asi.zip");
                            await wc.DownloadFileTaskAsync(new Uri(m.Groups[1].Value), z);
                            string ex = Path.Combine(tempDir, "asi");
                            ZipFile.ExtractToDirectory(z, ex);
                            string d8 = Directory.GetFiles(ex, "dinput8.dll", SearchOption.AllDirectories).FirstOrDefault();
                            if (d8 != null)
                            {
                                File.Copy(d8, Path.Combine(win64, "winmm.dll"), true);
                                Log("Installed Ultimate ASI Loader as Win64\\winmm.dll");
                            }
                        }
                    }
                }
                catch (Exception ex) { Log("Warning: could not auto-download Ultimate ASI Loader: " + ex.Message); }
            }

            // 2. Check UE4SS (dwmapi.dll + ue4ss\UE4SS.dll)
            if (!File.Exists(Path.Combine(win64, "dwmapi.dll")) || !File.Exists(Path.Combine(win64, @"ue4ss\UE4SS.dll")))
            {
                Log("UE4SS missing -> downloading latest release from GitHub...");
                try
                {
                    using (var wc = MakeWebClient())
                    {
                        string rel = await wc.DownloadStringTaskAsync("https://api.github.com/repos/UE4SS-RE/RE-UE4SS/releases/latest");
                        var m = Regex.Match(rel, "\"browser_download_url\"\\s*:\\s*\"([^\"]*UE4SS_v[^\"]*\\.zip)\"", RegexOptions.IgnoreCase);
                        if (m.Success)
                        {
                            string z = Path.Combine(tempDir, "ue4ss.zip");
                            await wc.DownloadFileTaskAsync(new Uri(m.Groups[1].Value), z);
                            string ex = Path.Combine(tempDir, "ue4ss_ext");
                            ZipFile.ExtractToDirectory(z, ex);
                            string dwm = Directory.GetFiles(ex, "dwmapi.dll", SearchOption.AllDirectories).FirstOrDefault();
                            if (dwm != null) File.Copy(dwm, Path.Combine(win64, "dwmapi.dll"), true);
                            string uDll = Directory.GetFiles(ex, "UE4SS.dll", SearchOption.AllDirectories).FirstOrDefault();
                            if (uDll != null)
                            {
                                string uDir = Path.GetDirectoryName(uDll);
                                string dstU = Path.Combine(win64, "ue4ss");
                                Directory.CreateDirectory(dstU);
                                foreach (string f in Directory.GetFiles(uDir))
                                    File.Copy(f, Path.Combine(dstU, Path.GetFileName(f)), true);
                                foreach (string d in Directory.GetDirectories(uDir))
                                {
                                    string dn = Path.GetFileName(d);
                                    if (dn.Equals("Mods", StringComparison.OrdinalIgnoreCase))
                                    {
                                        foreach (string md in Directory.GetDirectories(d))
                                        {
                                            string mn = Path.GetFileName(md);
                                            if (!Directory.Exists(Path.Combine(dstU, "Mods", mn)))
                                                CopyDirectory(md, Path.Combine(dstU, "Mods", mn));
                                        }
                                    }
                                    else CopyDirectory(d, Path.Combine(dstU, dn));
                                }
                                EnsureModsTxt(Path.Combine(dstU, @"Mods\mods.txt"));
                                EnsureUe4ssSettings(Path.Combine(dstU, "UE4SS-settings.ini"));
                                Log("Installed UE4SS automatically.");
                            }
                        }
                    }
                }
                catch (Exception ex) { Log("Warning: could not auto-download UE4SS: " + ex.Message); }
            }
        }

        private static void CopyDirectory(string src, string dst)
        {
            Directory.CreateDirectory(dst);
            foreach (string f in Directory.GetFiles(src))
                File.Copy(f, Path.Combine(dst, Path.GetFileName(f)), true);
            foreach (string d in Directory.GetDirectories(src))
                CopyDirectory(d, Path.Combine(dst, Path.GetFileName(d)));
        }

        // ---- Uninstall ----
        private void UninstallMod()
        {
            string w = txtGamePath.Text.Trim();
            if (!IsValidWin64(w)) { MessageBox.Show("Please select a valid Code Vein Win64 folder first.", "Invalid Folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            if (IsGameRunning()) { MessageBox.Show("Please close Code Vein before uninstalling.", "Game Running", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
            if (MessageBox.Show("Remove Code Vein Seamless Co-op mod files from:\n" + w + "\n\n(Your game files and save backups are kept safe.)",
                "Confirm Uninstall", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;

            try
            {
                string[] files = new[]
                {
                    Path.Combine(w, "seamless_coop_settings.ini"),
                    Path.Combine(w, @"plugins\CoopNative.asi"),
                    Path.Combine(w, @"plugins\CoopNative.ini"),
                    Path.Combine(w, @"plugins\CoopRepoVersion.txt")
                };
                foreach (string f in files) if (File.Exists(f)) File.Delete(f);
                foreach (string m in new[] { "CoopProbe", "CoopSeamless", "CoopJukebox" })
                {
                    string d = Path.Combine(w, @"ue4ss\Mods\" + m);
                    if (Directory.Exists(d)) Directory.Delete(d, true);
                }
                // For CoopProgress, preserve backups\ if present
                string cp = Path.Combine(w, @"ue4ss\Mods\CoopProgress");
                if (Directory.Exists(cp))
                {
                    foreach (string f in Directory.GetFiles(cp)) File.Delete(f);
                    string sc = Path.Combine(cp, "Scripts");
                    if (Directory.Exists(sc)) Directory.Delete(sc, true);
                }
                Log("Seamless Co-op mod files uninstalled.");
                RefreshInstalledInfo();
                MessageBox.Show("Mod uninstalled cleanly.", "Uninstalled", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                Log("Uninstall error: " + ex.Message);
                MessageBox.Show("Uninstall failed:\n" + ex.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }
}
