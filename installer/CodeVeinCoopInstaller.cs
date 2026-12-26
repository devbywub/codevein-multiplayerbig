using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32;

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

    public class MainForm : Form
    {
        private const string DEFAULT_REPO = "https://github.com/devbywub/codevein-multiplayerbig";
        private const string DEFAULT_BRANCH = "master";
        private const string DEFAULT_DISCORD_APP_ID = "1586145802655506515";

        // Theme colors (Code Vein crimson & obsidian)
        private static readonly Color BgDark = Color.FromArgb(18, 19, 26);
        private static readonly Color CardBg = Color.FromArgb(27, 29, 40);
        private static readonly Color InputBg = Color.FromArgb(16, 17, 24);
        private static readonly Color BorderCol = Color.FromArgb(52, 56, 74);
        private static readonly Color AccentRed = Color.FromArgb(201, 42, 62);
        private static readonly Color AccentRedHover = Color.FromArgb(224, 58, 79);
        private static readonly Color BtnDark = Color.FromArgb(42, 46, 62);
        private static readonly Color TextLight = Color.FromArgb(238, 240, 246);
        private static readonly Color TextMuted = Color.FromArgb(156, 163, 182);
        private static readonly Color OkGreen = Color.FromArgb(74, 210, 126);
        private static readonly Color WarnAmber = Color.FromArgb(240, 182, 68);

        private TextBox txtGamePath, txtRepo, txtBranch, txtPassword, txtDiscordId, txtPartyKey, txtUnstuckKey;
        private ComboBox cmbMaxPlayers;
        private CheckBox chkTeleportVote, chkMemoryVote, chkPartnerVote, chkSharedRewards, chkGuestProgress, chkDiscordOn;
        private Label lblStatusBadge, lblGameDetect, lblVersionInfo;
        private Button btnBrowse, btnCheckUpdate, btnInstallOnline, btnInstallLocal, btnSaveSettings, btnUninstall, btnLaunch, btnDiscordHelp;
        private ProgressBar progressBar;
        private TextBox txtLog;
        private bool busy;
        private string latestCommitSha = "";
        private string latestCommitMsg = "";

        public MainForm()
        {
            Text = "Code Vein Seamless Co-op 3P — Installer & Updater";
            Size = new Size(740, 740);
            MinimumSize = new Size(740, 740);
            MaximumSize = new Size(740, 740);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = BgDark;
            ForeColor = TextLight;
            Font = new Font("Segoe UI", 9.5f);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;

            BuildUI();
            AutoDetectGame();
            RefreshInstalledInfo();
            UpdateLocalBundleButton();
        }

        private void BuildUI()
        {
            // Header panel
            var header = new Panel { Dock = DockStyle.Top, Height = 72, BackColor = Color.FromArgb(24, 20, 28) };
            var accentBar = new Panel { Dock = DockStyle.Bottom, Height = 3, BackColor = AccentRed };
            header.Controls.Add(accentBar);

            var lblTitle = new Label
            {
                Text = "CODE VEIN — SEAMLESS CO-OP (3P)",
                Font = new Font("Segoe UI Semibold", 15f, FontStyle.Bold),
                ForeColor = TextLight,
                Location = new Point(20, 12),
                AutoSize = true
            };
            var lblSub = new Label
            {
                Text = "3-Player Co-op  •  F10 Lobby  •  F7 / LB+Down Emotes  •  Discord Invites",
                Font = new Font("Segoe UI", 8.8f),
                ForeColor = TextMuted,
                Location = new Point(22, 42),
                AutoSize = true
            };
            lblStatusBadge = new Label
            {
                Text = "Checking...",
                Font = new Font("Segoe UI Semibold", 9f, FontStyle.Bold),
                ForeColor = WarnAmber,
                AutoSize = false,
                TextAlign = ContentAlignment.MiddleRight,
                Location = new Point(470, 22),
                Size = new Size(240, 24)
            };
            header.Controls.AddRange(new Control[] { lblTitle, lblSub, lblStatusBadge });
            Controls.Add(header);

            int y = 86;

            // Card 1: Game Location
            var cardGame = MakeCard(18, y, 688, 86, "1. CODE VEIN FOLDER (Win64)");
            txtGamePath = MakeTextBox(14, 30, 560);
            txtGamePath.TextChanged += (s, e) => { ValidateGamePathUI(); LoadSettingsFromGame(); RefreshInstalledInfo(); };
            btnBrowse = MakeButton("Browse...", 582, 29, 92, 27, BtnDark);
            btnBrowse.Click += (s, e) => BrowseGameFolder();
            lblGameDetect = new Label { Location = new Point(14, 60), Size = new Size(660, 18), Font = new Font("Segoe UI", 8.5f), ForeColor = TextMuted };
            cardGame.Controls.AddRange(new Control[] { txtGamePath, btnBrowse, lblGameDetect });
            Controls.Add(cardGame);
            y += 96;

            // Card 2: GitHub Repository & Updates
            var cardRepo = MakeCard(18, y, 688, 88, "2. REPOSITORY & AUTO-UPDATE");
            var lblR = MakeMutedLabel("GitHub Repo:", 14, 32);
            txtRepo = MakeTextBox(98, 29, 340);
            txtRepo.Text = DEFAULT_REPO;
            var lblB = MakeMutedLabel("Branch:", 446, 32);
            txtBranch = MakeTextBox(496, 29, 76);
            txtBranch.Text = DEFAULT_BRANCH;
            btnCheckUpdate = MakeButton("Check Updates", 578, 28, 98, 27, BtnDark);
            btnCheckUpdate.Click += async (s, e) => await CheckForUpdatesAsync();
            lblVersionInfo = new Label { Location = new Point(14, 61), Size = new Size(660, 18), Font = new Font("Segoe UI", 8.5f), ForeColor = TextMuted, Text = "Installed version: unknown" };
            cardRepo.Controls.AddRange(new Control[] { lblR, txtRepo, lblB, txtBranch, btnCheckUpdate, lblVersionInfo });
            Controls.Add(cardRepo);
            y += 98;

            // Card 3: Co-op & Discord Settings
            var cardSet = MakeCard(18, y, 688, 174, "3. CO-OP & DISCORD SETTINGS (saved to seamless_coop_settings.ini)");

            var l1 = MakeMutedLabel("Max Players:", 14, 34);
            cmbMaxPlayers = new ComboBox
            {
                Location = new Point(98, 31),
                Width = 64,
                DropDownStyle = ComboBoxStyle.DropDownList,
                BackColor = InputBg,
                ForeColor = TextLight,
                FlatStyle = FlatStyle.Flat
            };
            cmbMaxPlayers.Items.AddRange(new object[] { "2", "3", "4" });
            cmbMaxPlayers.SelectedItem = "3";

            var l2 = MakeMutedLabel("Password:", 176, 34);
            txtPassword = MakeTextBox(242, 31, 172);
            txtPassword.Text = "omnitest";

            var l3 = MakeMutedLabel("Lobby Key:", 428, 34);
            txtPartyKey = MakeTextBox(496, 31, 56);
            txtPartyKey.Text = "F10";

            var l4 = MakeMutedLabel("Unstuck:", 562, 34);
            txtUnstuckKey = MakeTextBox(618, 31, 56);
            txtUnstuckKey.Text = "F8";

            var l5 = MakeMutedLabel("Discord App ID:", 14, 68);
            txtDiscordId = MakeTextBox(112, 65, 250);
            txtDiscordId.Text = DEFAULT_DISCORD_APP_ID;
            btnDiscordHelp = MakeButton("Get App ID", 370, 64, 88, 26, BtnDark);
            btnDiscordHelp.Click += (s, e) => OpenUrl("https://discord.com/developers/applications");
            chkDiscordOn = MakeCheck("Discord Rich Presence & Invites", 472, 67, true);

            chkTeleportVote = MakeCheck("Teleport Vote", 16, 106, true);
            chkMemoryVote = MakeCheck("Memory Vote", 142, 106, true);
            chkPartnerVote = MakeCheck("Partner Vote", 268, 106, true);
            chkSharedRewards = MakeCheck("Shared Boss Rewards", 390, 106, true);
            chkGuestProgress = MakeCheck("Guest Story Progress", 548, 106, true);

            var lblTip = new Label
            {
                Location = new Point(14, 140),
                Size = new Size(660, 22),
                Font = new Font("Segoe UI", 8.2f),
                ForeColor = TextMuted,
                Text = "Tip: Share the same Password & Discord App ID with all friends. Updating preserves your existing settings."
            };

            cardSet.Controls.AddRange(new Control[]
            {
                l1, cmbMaxPlayers, l2, txtPassword, l3, txtPartyKey, l4, txtUnstuckKey,
                l5, txtDiscordId, btnDiscordHelp, chkDiscordOn,
                chkTeleportVote, chkMemoryVote, chkPartnerVote, chkSharedRewards, chkGuestProgress, lblTip
            });
            Controls.Add(cardSet);
            y += 184;

            // Action Buttons Row
            btnInstallOnline = MakeButton("Install / Update from GitHub", 18, y, 210, 38, AccentRed);
            btnInstallOnline.Font = new Font("Segoe UI Semibold", 9.5f, FontStyle.Bold);
            btnInstallOnline.MouseEnter += (s, e) => { if (btnInstallOnline.Enabled) btnInstallOnline.BackColor = AccentRedHover; };
            btnInstallOnline.MouseLeave += (s, e) => { btnInstallOnline.BackColor = AccentRed; };
            btnInstallOnline.Click += async (s, e) => await InstallFromGitHubAsync();

            btnInstallLocal = MakeButton("Install Local Bundle", 236, y, 142, 38, BtnDark);
            btnInstallLocal.Click += async (s, e) => await InstallFromLocalAsync();

            btnSaveSettings = MakeButton("Save Settings", 386, y, 106, 38, BtnDark);
            btnSaveSettings.Click += (s, e) => SaveSettingsOnly();

            btnUninstall = MakeButton("Uninstall", 500, y, 92, 38, BtnDark);
            btnUninstall.Click += (s, e) => UninstallMod();

            btnLaunch = MakeButton("Launch Game", 600, y, 106, 38, Color.FromArgb(38, 118, 76));
            btnLaunch.Click += (s, e) => OpenUrl("steam://rungameid/678960");

            Controls.AddRange(new Control[] { btnInstallOnline, btnInstallLocal, btnSaveSettings, btnUninstall, btnLaunch });
            y += 48;

            // Progress bar
            progressBar = new ProgressBar
            {
                Location = new Point(18, y),
                Size = new Size(688, 14),
                Style = ProgressBarStyle.Continuous
            };
            Controls.Add(progressBar);
            y += 22;

            // Log output
            txtLog = new TextBox
            {
                Location = new Point(18, y),
                Size = new Size(688, 174),
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                BackColor = InputBg,
                ForeColor = Color.FromArgb(205, 212, 226),
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Consolas", 8.8f)
            };
            Controls.Add(txtLog);

            Log("Ready. Select or confirm your Code Vein Win64 folder, then click 'Install / Update from GitHub' or 'Install Local Bundle'.");
        }

        private Panel MakeCard(int x, int y, int w, int h, string title)
        {
            var p = new Panel { Location = new Point(x, y), Size = new Size(w, h), BackColor = CardBg };
            p.Paint += (s, e) =>
            {
                using (var pen = new Pen(BorderCol))
                    e.Graphics.DrawRectangle(pen, 0, 0, p.Width - 1, p.Height - 1);
            };
            var lbl = new Label
            {
                Text = title,
                Font = new Font("Segoe UI Semibold", 8.2f, FontStyle.Bold),
                ForeColor = Color.FromArgb(224, 96, 112),
                Location = new Point(12, 8),
                AutoSize = true
            };
            p.Controls.Add(lbl);
            return p;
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
            return new Label { Text = text, Location = new Point(x, y), AutoSize = true, ForeColor = TextMuted };
        }

        private CheckBox MakeCheck(string text, int x, int y, bool check)
        {
            return new CheckBox
            {
                Text = text,
                Location = new Point(x, y),
                AutoSize = true,
                Checked = check,
                ForeColor = TextLight
            };
        }

        private Button MakeButton(string text, int x, int y, int w, int h, Color bg)
        {
            var b = new Button
            {
                Text = text,
                Location = new Point(x, y),
                Size = new Size(w, h),
                BackColor = bg,
                ForeColor = TextLight,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand
            };
            b.FlatAppearance.BorderColor = BorderCol;
            b.FlatAppearance.BorderSize = 1;
            return b;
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
                lblStatusBadge.Text = "Game Not Selected";
                lblStatusBadge.ForeColor = WarnAmber;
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
                    lblStatusBadge.Text = "Update Available!";
                    lblStatusBadge.ForeColor = WarnAmber;
                }
                else
                {
                    lblStatusBadge.Text = "Installed & Ready";
                    lblStatusBadge.ForeColor = OkGreen;
                }
            }
            else if (hasAsi || hasMods)
            {
                lblStatusBadge.Text = "Incomplete Install";
                lblStatusBadge.ForeColor = WarnAmber;
            }
            else
            {
                lblStatusBadge.Text = "Mod Not Installed";
                lblStatusBadge.ForeColor = TextMuted;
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
            Log("Saved settings to " + iniPath);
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
                MessageBox.Show("Install / Update complete!\n\nVersion: " + verTag + "\nF10: Co-op Lobby  |  F7 / LB+Down: Fortnite Emotes  |  F8: Unstuck", "Success", MessageBoxButtons.OK, MessageBoxIcon.Information);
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
                                      mn.Equals("CoopProgress", StringComparison.OrdinalIgnoreCase);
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

            // Copy custom emotes folder if present in plugins\Emotes
            string srcEmotes = Path.Combine(srcDir, @"plugins\Emotes");
            if (Directory.Exists(srcEmotes))
            {
                string dstEmotes = Path.Combine(dstPlugins, "Emotes");
                CopyDirectory(srcEmotes, dstEmotes);
                Log("Installed plugins\\Emotes");
            }

            // Ensure enabled.txt on all 3 Coop mods and disable ConsoleEnablerMod in mods.txt to prevent F10 collision
            string modsPath = Path.Combine(win64, @"ue4ss\Mods");
            foreach (string m in new[] { "CoopProbe", "CoopSeamless", "CoopProgress" })
            {
                string mp = Path.Combine(modsPath, m);
                if (Directory.Exists(mp)) File.WriteAllText(Path.Combine(mp, "enabled.txt"), "");
            }
            EnsureModsTxt(Path.Combine(modsPath, "mods.txt"));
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

        private void EnsureModsTxt(string modsTxtPath)
        {
            if (!File.Exists(modsTxtPath))
            {
                File.WriteAllText(modsTxtPath,
                    "CheatManagerEnablerMod : 1\r\nConsoleCommandsMod : 1\r\nConsoleEnablerMod : 0\r\n" +
                    "SplitScreenMod : 0\r\nLineTraceMod : 0\r\nBPML_GenericFunctions : 1\r\nBPModLoaderMod : 1\r\n" +
                    "CoopSeamless : 1\r\nCoopProbe : 1\r\nCoopProgress : 1\r\n\r\n; Built-in keybinds, do not move up!\r\nKeybinds : 1\r\n",
                    Encoding.ASCII);
                return;
            }
            var lines = File.ReadAllLines(modsTxtPath).ToList();
            bool hasS = false, hasP = false, hasPr = false;
            for (int i = 0; i < lines.Count; i++)
            {
                string t = lines[i].Trim();
                if (Regex.IsMatch(t, @"^ConsoleEnablerMod\s*:", RegexOptions.IgnoreCase)) lines[i] = "ConsoleEnablerMod : 0";
                if (Regex.IsMatch(t, @"^CoopSeamless\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopSeamless : 1"; hasS = true; }
                if (Regex.IsMatch(t, @"^CoopProbe\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopProbe : 1"; hasP = true; }
                if (Regex.IsMatch(t, @"^CoopProgress\s*:", RegexOptions.IgnoreCase)) { lines[i] = "CoopProgress : 1"; hasPr = true; }
            }
            int kbIdx = lines.FindIndex(l => Regex.IsMatch(l.Trim(), @"^Keybinds\s*:", RegexOptions.IgnoreCase));
            int ins = kbIdx >= 0 ? kbIdx : lines.Count;
            if (!hasS) lines.Insert(ins++, "CoopSeamless : 1");
            if (!hasP) lines.Insert(ins++, "CoopProbe : 1");
            if (!hasPr) lines.Insert(ins++, "CoopProgress : 1");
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
                foreach (string m in new[] { "CoopProbe", "CoopSeamless" })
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
