using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Media;
using System.Windows.Forms;

namespace CsBetau
{
    internal static class Program
    {
        [STAThread]
        private static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new GameForm());
        }
    }

    internal enum GameScreen
    {
        Menu,
        BuyPhase,
        Playing,
        RoundEnd
    }

    internal enum MenuPanel
    {
        Home,
        Briefing
    }

    internal sealed class GameForm : Form
    {
        private readonly Timer gameTimer;
        private readonly HashSet<Keys> heldKeys = new HashSet<Keys>();
        private readonly Random random = new Random();
        private readonly List<Wall> walls = new List<Wall>();
        private readonly List<Enemy> enemies = new List<Enemy>();
        private readonly List<WeaponDefinition> shopWeapons = new List<WeaponDefinition>();
        private readonly AudioLibrary audio;

        private Player player;
        private GameScreen screen;
        private DateTime lastTick;
        private DateTime lastShotAt = DateTime.MinValue;
        private DateTime reloadEndsAt = DateTime.MinValue;
        private DateTime roundEndsAt = DateTime.MinValue;
        private DateTime statusEndsAt = DateTime.MinValue;
        private float muzzleFlash;
        private float recoilVisual;
        private float floorScroll;
        private int roundNumber;
        private int menuSelection;
        private MenuPanel menuPanel;
        private bool mouseLookEnabled;
        private bool ignoreWarpMouse;
        private bool hasActiveRound;
        private bool menuOpenedFromGame;
        private string roundEndTitle = string.Empty;
        private string statusText = string.Empty;

        public GameForm()
        {
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(1280, 720);
            DoubleBuffered = true;
            KeyPreview = true;
            Text = "CS Betau";
            BackColor = Color.Black;
            FormBorderStyle = FormBorderStyle.None;
            WindowState = FormWindowState.Maximized;

            gameTimer = new Timer { Interval = 16 };
            gameTimer.Tick += GameLoop;

            MouseMove += OnMouseMove;
            KeyDown += OnKeyDown;
            KeyUp += OnKeyUp;
            MouseDown += OnMouseDown;
            Resize += OnResize;

            audio = new AudioLibrary();
            CreateWeaponCatalog();
            InitPlayer();
            BuildArena();
            OpenMenu();

            lastTick = DateTime.UtcNow;
            gameTimer.Start();
        }

        private void CreateWeaponCatalog()
        {
            shopWeapons.Clear();
            shopWeapons.Add(new WeaponDefinition("M4A1", 1, 2700, 30, 90, 110, 32, 28, 0.9915f, 0.9965f, 1.9f, false, Color.FromArgb(153, 98, 58)));
            shopWeapons.Add(new WeaponDefinition("AK-47", 2, 3100, 30, 90, 140, 38, 33, 0.9900f, 0.9960f, 2.2f, false, Color.FromArgb(171, 102, 46)));
            shopWeapons.Add(new WeaponDefinition("AWP", 3, 4750, 10, 30, 900, 118, 95, 0.9850f, 0.9940f, 2.7f, true, Color.FromArgb(94, 124, 96)));
        }

        private void InitPlayer()
        {
            player = new Player();
            player.Cash = 8000;
            EquipWeapon(shopWeapons[0], false);
        }

        private void OpenMenu()
        {
            screen = GameScreen.Menu;
            menuPanel = MenuPanel.Home;
            menuSelection = 0;
            heldKeys.Clear();
            hasActiveRound = false;
            menuOpenedFromGame = false;
            roundNumber = 0;
            roundEndTitle = string.Empty;
            UpdatePresentationState();
            audio.StopAmbient();
            SetStatus("Select an option");
        }

        private void ReturnToMenu()
        {
            screen = GameScreen.Menu;
            menuPanel = MenuPanel.Home;
            menuSelection = 0;
            heldKeys.Clear();
            reloadEndsAt = DateTime.MinValue;
            roundEndTitle = string.Empty;
            menuOpenedFromGame = true;
            UpdatePresentationState();
            SetStatus("Paused - main menu");
        }

        private void ResumeGame()
        {
            if (!hasActiveRound)
            {
                return;
            }

            if (enemies.All(delegate(Enemy enemy) { return !IsEnemyAlive(enemy); }))
            {
                screen = GameScreen.RoundEnd;
            }
            else if (DateTime.UtcNow < roundEndsAt && player.Health > 0)
            {
                screen = GameScreen.BuyPhase;
            }
            else
            {
                screen = GameScreen.Playing;
            }

            menuOpenedFromGame = false;
            UpdatePresentationState();
            audio.StartAmbient();
            SetStatus("Back in action");
        }

        private void StartNewRound()
        {
            walls.Clear();
            enemies.Clear();
            BuildArena();

            player.X = 3.2f;
            player.Y = 3.2f;
            player.Angle = 0f;
            player.Health = 100;
            player.Armor = 100;
            player.IsDead = false;
            player.KillsThisRound = 0;

            if (player.Weapon == null)
            {
                EquipWeapon(shopWeapons[0], false);
            }

            player.Ammo = player.Weapon.MagazineSize;
            player.ReserveAmmo = Math.Max(player.Weapon.ReserveAmmoDefault, player.ReserveAmmo);

            roundNumber++;
            hasActiveRound = true;
            menuOpenedFromGame = false;
            SpawnEnemies(4 + Math.Min(roundNumber, 4));

            reloadEndsAt = DateTime.MinValue;
            muzzleFlash = 0f;
            recoilVisual = 0f;
            floorScroll = 0f;

            screen = GameScreen.BuyPhase;
            roundEndsAt = DateTime.UtcNow.AddSeconds(18);
            UpdatePresentationState();
            audio.StartAmbient();
            SetStatus("Buy phase - 1 M4A1  2 AK-47  3 AWP  B armor");
        }

        private void SpawnEnemies(int count)
        {
            for (var i = 0; i < count; i++)
            {
                var spawned = false;
                for (var tries = 0; tries < 120 && !spawned; tries++)
                {
                    var x = 5f + (float)random.NextDouble() * 20f;
                    var y = 2f + (float)random.NextDouble() * 11f;
                    if (Collides(x, y, 0.45f))
                    {
                        continue;
                    }

                    if (Distance(player.X, player.Y, x, y) < 7f)
                    {
                        continue;
                    }

                    enemies.Add(new Enemy
                    {
                        X = x,
                        Y = y,
                        Health = 100,
                        Cooldown = 0.3f + (float)random.NextDouble() * 0.8f
                    });
                    spawned = true;
                }
            }
        }

        private void BuildArena()
        {
            walls.Add(new Wall(0, 0, 28, 1, WallType.Border));
            walls.Add(new Wall(0, 15, 28, 1, WallType.Border));
            walls.Add(new Wall(0, 0, 1, 16, WallType.Border));
            walls.Add(new Wall(27, 0, 1, 16, WallType.Border));

            walls.Add(new Wall(6, 2, 1, 8, WallType.Crate));
            walls.Add(new Wall(10, 6, 6, 1, WallType.Concrete));
            walls.Add(new Wall(16, 3, 1, 8, WallType.Concrete));
            walls.Add(new Wall(20, 8, 5, 1, WallType.Crate));
            walls.Add(new Wall(9, 11, 9, 1, WallType.Concrete));
            walls.Add(new Wall(21, 3, 1, 4, WallType.Metal));
            walls.Add(new Wall(12, 2, 2, 2, WallType.Crate));
            walls.Add(new Wall(18, 11, 2, 2, WallType.Metal));
            walls.Add(new Wall(23, 4, 2, 2, WallType.Crate));
        }

        private void GameLoop(object sender, EventArgs e)
        {
            var now = DateTime.UtcNow;
            var dt = (float)(now - lastTick).TotalSeconds;
            lastTick = now;
            dt = Math.Max(0.001f, Math.Min(0.033f, dt));

            UpdateState(dt, now);
            Invalidate();
        }

        private void UpdateState(float dt, DateTime now)
        {
            muzzleFlash = Math.Max(0f, muzzleFlash - dt * 5f);
            recoilVisual = Math.Max(0f, recoilVisual - dt * 4.2f);
            floorScroll += dt * 0.8f;
            if (mouseLookEnabled)
            {
                WarpMouseToCenter();
            }

            if (statusEndsAt != DateTime.MinValue && now > statusEndsAt && screen == GameScreen.Playing)
            {
                statusText = string.Empty;
                statusEndsAt = DateTime.MinValue;
            }

            if (screen == GameScreen.Menu)
            {
                return;
            }

            if (screen == GameScreen.BuyPhase)
            {
                if (now >= roundEndsAt || heldKeys.Contains(Keys.Space))
                {
                    screen = GameScreen.Playing;
                    UpdatePresentationState();
                    SetStatus("Round live");
                }
                return;
            }

            if (screen == GameScreen.RoundEnd)
            {
                if (now >= roundEndsAt || heldKeys.Contains(Keys.Enter))
                {
                    StartNewRound();
                }
                return;
            }

            UpdateMovement(dt);
            UpdateReload(now);

            foreach (var enemy in enemies.Where(IsEnemyAlive))
            {
                UpdateEnemy(enemy, dt);
            }

            if (player.Health <= 0 && !player.IsDead)
            {
                player.Health = 0;
                player.IsDead = true;
                player.Cash = Math.Max(0, player.Cash - 800);
                PlayFailSound();
                EndRound(false, "You were eliminated");
                return;
            }

            if (enemies.All(delegate(Enemy enemy) { return !IsEnemyAlive(enemy); }))
            {
                player.Cash += 3250 + player.KillsThisRound * 300;
                PlayWinSound();
                EndRound(true, "Counter-Terrorists win");
            }
        }

        private void UpdateMovement(float dt)
        {
            var moveX = 0f;
            var moveY = 0f;
            var forwardX = (float)Math.Cos(player.Angle);
            var forwardY = (float)Math.Sin(player.Angle);

            var rightX = forwardY;
            var rightY = -forwardX;

            if (heldKeys.Contains(Keys.W)) { moveX += forwardX; moveY += forwardY; }
            if (heldKeys.Contains(Keys.S)) { moveX -= forwardX; moveY -= forwardY; }
            if (heldKeys.Contains(Keys.A)) { moveX -= rightX; moveY -= rightY; }
            if (heldKeys.Contains(Keys.D)) { moveX += rightX; moveY += rightY; }

            if (heldKeys.Contains(Keys.Left)) { player.Angle -= 2.3f * dt; }
            if (heldKeys.Contains(Keys.Right)) { player.Angle += 2.3f * dt; }

            var length = (float)Math.Sqrt(moveX * moveX + moveY * moveY);
            if (length > 0.001f)
            {
                moveX /= length;
                moveY /= length;
                var speed = heldKeys.Contains(Keys.ShiftKey) ? 4.8f : 3.35f;
                TryMovePlayer(moveX * speed * dt, moveY * speed * dt);
            }
        }

        private void TryMovePlayer(float dx, float dy)
        {
            var nextX = player.X + dx;
            if (!Collides(nextX, player.Y, 0.33f))
            {
                player.X = nextX;
            }

            var nextY = player.Y + dy;
            if (!Collides(player.X, nextY, 0.33f))
            {
                player.Y = nextY;
            }
        }

        private void UpdateReload(DateTime now)
        {
            if (reloadEndsAt == DateTime.MinValue || now < reloadEndsAt)
            {
                return;
            }

            var needed = Math.Min(player.Weapon.MagazineSize - player.Ammo, player.ReserveAmmo);
            player.Ammo += needed;
            player.ReserveAmmo -= needed;
            reloadEndsAt = DateTime.MinValue;
            PlayReloadSound();
            SetStatus("Reload complete");
        }

        private void UpdateEnemy(Enemy enemy, float dt)
        {
            var dx = player.X - enemy.X;
            var dy = player.Y - enemy.Y;
            var dist = (float)Math.Sqrt(dx * dx + dy * dy);
            var seesPlayer = dist < 13f && HasLineOfSight(enemy.X, enemy.Y, player.X, player.Y);

            if (seesPlayer)
            {
                enemy.Alert = Math.Min(1f, enemy.Alert + dt * 3f);
                if (dist > 3.0f)
                {
                    var vx = dx / Math.Max(0.001f, dist);
                    var vy = dy / Math.Max(0.001f, dist);
                    TryMoveEnemy(enemy, vx * dt * 1.75f, vy * dt * 1.75f);
                }

                enemy.Cooldown -= dt;
                if (enemy.Cooldown <= 0f && dist < 10f)
                {
                    enemy.Cooldown = 0.65f + (float)random.NextDouble() * 0.7f;
                    if (random.NextDouble() < 0.78)
                    {
                        var rawDamage = 9 + random.Next(12);
                        ApplyDamageToPlayer(rawDamage);
                        PlayEnemyShotSound();
                        SetStatus("Under fire");
                    }
                }
            }
            else
            {
                enemy.Alert = Math.Max(0f, enemy.Alert - dt);
                enemy.Cooldown = Math.Max(0f, enemy.Cooldown - dt);
                enemy.WanderTime -= dt;
                if (enemy.WanderTime <= 0f)
                {
                    enemy.WanderTime = 0.8f + (float)random.NextDouble() * 1.5f;
                    enemy.WanderAngle = (float)random.NextDouble() * (float)Math.PI * 2f;
                }

                var wx = (float)Math.Cos(enemy.WanderAngle);
                var wy = (float)Math.Sin(enemy.WanderAngle);
                TryMoveEnemy(enemy, wx * dt * 0.72f, wy * dt * 0.72f);
            }
        }

        private void TryMoveEnemy(Enemy enemy, float dx, float dy)
        {
            var nextX = enemy.X + dx;
            if (!Collides(nextX, enemy.Y, 0.35f))
            {
                enemy.X = nextX;
            }
            else
            {
                enemy.WanderAngle += 1.4f;
            }

            var nextY = enemy.Y + dy;
            if (!Collides(enemy.X, nextY, 0.35f))
            {
                enemy.Y = nextY;
            }
            else
            {
                enemy.WanderAngle -= 0.8f;
            }
        }

        private void FireWeapon()
        {
            if (screen != GameScreen.Playing || reloadEndsAt != DateTime.MinValue || player.IsDead)
            {
                return;
            }

            var now = DateTime.UtcNow;
            if ((now - lastShotAt).TotalMilliseconds < player.Weapon.FireDelayMs)
            {
                return;
            }

            if (player.Ammo <= 0)
            {
                SetStatus("Magazine empty - press R");
                PlayEmptySound();
                return;
            }

            lastShotAt = now;
            player.Ammo--;
            muzzleFlash = 1f;
            recoilVisual = player.Weapon.RecoilVisual;
            PlayWeaponSound();

            Enemy bestTarget = null;
            var bestScore = player.Weapon.BodyThreshold - 0.004f;

            foreach (var enemy in enemies)
            {
                if (!IsEnemyAlive(enemy))
                {
                    continue;
                }

                var dx = enemy.X - player.X;
                var dy = enemy.Y - player.Y;
                var dist = (float)Math.Sqrt(dx * dx + dy * dy);
                if (dist > 20f)
                {
                    continue;
                }

                var dirX = dx / Math.Max(0.001f, dist);
                var dirY = dy / Math.Max(0.001f, dist);
                var aim = dirX * (float)Math.Cos(player.Angle) + dirY * (float)Math.Sin(player.Angle);
                if (aim > bestScore && HasLineOfSight(player.X, player.Y, enemy.X, enemy.Y))
                {
                    bestScore = aim;
                    bestTarget = enemy;
                }
            }

            if (bestTarget == null)
            {
                SetStatus("Miss");
                return;
            }

            var isHeadshot = bestScore >= player.Weapon.HeadThreshold;
            var damage = isHeadshot ? player.Weapon.HeadDamage : player.Weapon.BodyDamage;
            bestTarget.Health -= damage;
            bestTarget.Alert = 1f;

            if (bestTarget.Health <= 0)
            {
                player.KillsThisRound++;
                player.Cash += 300;
                PlayKillSound();
                SetStatus(isHeadshot ? "Headshot" : "Enemy down");
            }
            else
            {
                SetStatus(isHeadshot ? "Headshot hit" : "Target hit");
            }
        }

        private void ApplyDamageToPlayer(int rawDamage)
        {
            var armorAbsorb = Math.Min(player.Armor, rawDamage / 2);
            player.Armor -= armorAbsorb;
            player.Health -= rawDamage - armorAbsorb;
        }

        private void StartReload()
        {
            if (screen != GameScreen.Playing)
            {
                return;
            }

            if (reloadEndsAt != DateTime.MinValue || player.Ammo >= player.Weapon.MagazineSize || player.ReserveAmmo <= 0)
            {
                return;
            }

            reloadEndsAt = DateTime.UtcNow.AddSeconds(player.Weapon.ReloadSeconds);
            SetStatus("Reloading");
        }

        private void EquipWeapon(WeaponDefinition weapon, bool chargeMoney)
        {
            if (chargeMoney && player.Cash < weapon.Cost)
            {
                SetStatus("Not enough cash");
                PlayEmptySound();
                return;
            }

            if (chargeMoney)
            {
                player.Cash -= weapon.Cost;
            }

            player.Weapon = weapon;
            player.Ammo = weapon.MagazineSize;
            player.ReserveAmmo = weapon.ReserveAmmoDefault;
            reloadEndsAt = DateTime.MinValue;
            SetStatus(string.Format("Equipped {0}", weapon.Name));
        }

        private void BuyArmor()
        {
            if (player.Cash < 1000)
            {
                SetStatus("Not enough cash");
                PlayEmptySound();
                return;
            }

            player.Cash -= 1000;
            player.Armor = 100;
            SetStatus("Armor purchased");
        }

        private void EndRound(bool won, string subtitle)
        {
            screen = GameScreen.RoundEnd;
            roundEndTitle = won ? "COUNTER-TERRORISTS WIN" : "ROUND LOST";
            roundEndsAt = DateTime.UtcNow.AddSeconds(4.2);
            UpdatePresentationState();
            SetStatus(subtitle);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;

            if (screen == GameScreen.Menu)
            {
                DrawMenu(g);
                return;
            }

            DrawWorld(g);
            DrawHud(g);

            if (screen == GameScreen.BuyPhase)
            {
                DrawBuyOverlay(g);
            }
            else if (screen == GameScreen.RoundEnd)
            {
                DrawRoundEndOverlay(g);
            }
        }

        private void DrawMenu(Graphics g)
        {
            var rect = ClientRectangle;
            var safe = GetSafeArea(rect, 48f);
            var leftPanel = new RectangleF(safe.Left, safe.Top + 190f, safe.Width * 0.54f, safe.Height - 220f);
            var rightPanel = new RectangleF(safe.Right - safe.Width * 0.32f, safe.Top + 120f, safe.Width * 0.32f, safe.Height * 0.46f);
            var titleRect = new RectangleF(safe.Left, safe.Top + 36f, safe.Width * 0.64f, 150f);
            var introRect = new RectangleF(safe.Left, safe.Top + 150f, safe.Width * 0.58f, 88f);

            using (var bg = new LinearGradientBrush(rect, Color.FromArgb(18, 28, 42), Color.FromArgb(106, 62, 27), 45f))
            {
                g.FillRectangle(bg, rect);
            }

            using (var overlay = new HatchBrush(HatchStyle.WideDownwardDiagonal, Color.FromArgb(18, 255, 255, 255), Color.Transparent))
            {
                g.FillRectangle(overlay, rect);
            }

            using (var titleFont = new Font("Segoe UI", 38f, FontStyle.Bold))
            using (var subtitleFont = new Font("Segoe UI", 16f, FontStyle.Regular))
            using (var hintFont = new Font("Consolas", 14f, FontStyle.Bold))
            using (var menuFont = new Font("Segoe UI", 18f, FontStyle.Bold))
            using (var white = new SolidBrush(Color.White))
            using (var accent = new SolidBrush(Color.FromArgb(255, 209, 132)))
            using (var muted = new SolidBrush(Color.FromArgb(205, 221, 226, 232)))
            {
                DrawTextBlock(g, "CS BETAU", titleFont, white, titleRect, StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "Single-player tactical shooter prototype", subtitleFont, accent, new RectangleF(titleRect.Left + 6f, titleRect.Top + 68f, titleRect.Width, 28f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "Arrow keys navigate  |  Enter confirm  |  Esc back or exit", hintFont, white, new RectangleF(introRect.Left, introRect.Top, introRect.Width, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "This build includes buy phase, three weapons, armor, round economy, hit feedback, and audio cues.", subtitleFont, muted, new RectangleF(introRect.Left, introRect.Top + 34f, introRect.Width, introRect.Height - 28f), StringAlignment.Near, StringAlignment.Near, true);

                DrawPanel(g, leftPanel, Color.FromArgb(150, 0, 0, 0), Color.FromArgb(90, 255, 255, 255));
                var leftContent = InsetRect(leftPanel, 24f, 18f);
                DrawTextBlock(g, menuOpenedFromGame ? "Paused Session" : "Feature Set", subtitleFont, accent, new RectangleF(leftContent.Left, leftContent.Top, leftContent.Width, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, menuOpenedFromGame ? "Resume to re-lock the mouse and continue the current round.\nBriefing keeps controls visible while the cursor is restored.\nDeploy restarts from a fresh round and resets the current encounter.\nExit closes the game immediately from the pause menu." : "1. Start menu and deployment flow\n2. Three weapons with recoil and headshots\n3. Round loop with cash and purchases\n4. Richer arena visuals and cover blocks\n5. Weapon, reload, hit, win and lose sounds", subtitleFont, white, new RectangleF(leftContent.Left, leftContent.Top + 38f, leftContent.Width, leftContent.Height - 38f), StringAlignment.Near, StringAlignment.Near, true);

                DrawPanel(g, rightPanel, Color.FromArgb(185, 9, 15, 24), Color.FromArgb(110, 255, 255, 255));
                var menuContent = InsetRect(rightPanel, 26f, 24f);
                DrawTextBlock(g, "Operations", subtitleFont, accent, new RectangleF(menuContent.Left, menuContent.Top, menuContent.Width, 26f), StringAlignment.Near, StringAlignment.Near, false);
                DrawMenuOption(g, menuFont, menuSelection == 0 && menuPanel == MenuPanel.Home, menuOpenedFromGame ? "RESUME" : "DEPLOY", menuOpenedFromGame ? "Return to the current round" : "Start a new round immediately", new RectangleF(menuContent.Left, menuContent.Top + 54f, menuContent.Width, 58f));
                DrawMenuOption(g, menuFont, menuSelection == 1 && menuPanel == MenuPanel.Home, "BRIEFING", "View controls and systems", new RectangleF(menuContent.Left, menuContent.Top + 124f, menuContent.Width, 58f));
                DrawMenuOption(g, menuFont, menuSelection == 2 && menuPanel == MenuPanel.Home, "EXIT", "Close the game window", new RectangleF(menuContent.Left, menuContent.Top + 194f, menuContent.Width, 58f));

                if (menuPanel == MenuPanel.Briefing)
                {
                    var modal = new RectangleF(safe.Left + safe.Width * 0.18f, safe.Top + 60f, safe.Width * 0.64f, safe.Height * 0.72f);
                    DrawPanel(g, modal, Color.FromArgb(225, 16, 24, 35), Color.FromArgb(130, 255, 209, 132));
                    var modalContent = InsetRect(modal, 30f, 24f);
                    DrawTextBlock(g, "BRIEFING", menuFont, accent, new RectangleF(modalContent.Left, modalContent.Top, modalContent.Width, 28f), StringAlignment.Near, StringAlignment.Near, false);
                    DrawTextBlock(g, "WASD move, Shift sprint, Mouse or arrows turn.\nLeft click fires. R reloads. Space skips buy phase.\n1 / 2 / 3 buy weapons. B buys armor during buy phase.\nEsc returns to this menu from a live round.\nHit all hostiles before they collapse your armor and HP.\nHeadshots deal more damage, especially with the AWP.", subtitleFont, white, new RectangleF(modalContent.Left, modalContent.Top + 52f, modalContent.Width, modalContent.Height - 108f), StringAlignment.Near, StringAlignment.Near, true);
                    DrawTextBlock(g, "Press Enter or Esc to return", subtitleFont, accent, new RectangleF(modalContent.Left, modal.Bottom - 78f, modalContent.Width, 24f), StringAlignment.Near, StringAlignment.Near, false);
                }
                else
                {
                    DrawTextBlock(g, menuOpenedFromGame ? "Resume restores hidden cursor mode.\nEsc while paused closes the game from this menu." : "Use the operations panel to deploy, review the briefing, or exit.\nEsc on this page closes the game.", subtitleFont, muted, new RectangleF(rightPanel.Left, rightPanel.Bottom + 18f, rightPanel.Width, 64f), StringAlignment.Near, StringAlignment.Near, true);
                }
            }
        }

        private void DrawMenuOption(Graphics g, Font font, bool selected, string title, string subtitle, RectangleF rect)
        {
            using (var titleBrush = new SolidBrush(selected ? Color.FromArgb(255, 220, 156) : Color.White))
            using (var subBrush = new SolidBrush(selected ? Color.FromArgb(255, 237, 220, 188) : Color.FromArgb(200, 220, 228, 236)))
            using (var barBrush = new SolidBrush(selected ? Color.FromArgb(230, 165, 97, 47) : Color.FromArgb(90, 255, 255, 255)))
            using (var subFont = new Font("Segoe UI", 11f, FontStyle.Regular))
            {
                g.FillRectangle(barBrush, rect.Left, rect.Top + 4f, 8f, rect.Height - 8f);
                DrawTextBlock(g, title, font, titleBrush, new RectangleF(rect.Left + 20f, rect.Top, rect.Width - 20f, 28f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, subtitle, subFont, subBrush, new RectangleF(rect.Left + 20f, rect.Top + 28f, rect.Width - 20f, rect.Height - 24f), StringAlignment.Near, StringAlignment.Near, true);
            }
        }

        private void DrawWorld(Graphics g)
        {
            var rect = ClientRectangle;
            using (var sky = new LinearGradientBrush(new Rectangle(0, 0, rect.Width, rect.Height / 2), Color.FromArgb(96, 133, 162), Color.FromArgb(212, 225, 230), 90f))
            {
                g.FillRectangle(sky, 0, 0, rect.Width, rect.Height / 2);
            }

            using (var haze = new LinearGradientBrush(new Rectangle(0, rect.Height / 3, rect.Width, rect.Height / 4), Color.FromArgb(70, 255, 255, 255), Color.FromArgb(5, 255, 255, 255), 90f))
            {
                g.FillRectangle(haze, 0, rect.Height / 3, rect.Width, rect.Height / 4);
            }

            using (var sun = new SolidBrush(Color.FromArgb(100, 255, 231, 175)))
            {
                g.FillEllipse(sun, rect.Width - 320, 54, 150, 150);
            }

            DrawGround(g, rect);

            var drawables = new List<Drawable>();
            foreach (var wall in walls)
            {
                foreach (var segment in wall.GetSegments())
                {
                    var drawable = ProjectWall(segment.Item1, segment.Item2, wall.Type);
                    if (drawable != null)
                    {
                        drawables.Add(drawable);
                    }
                }
            }

            foreach (var enemy in enemies)
            {
                if (!IsEnemyAlive(enemy))
                {
                    continue;
                }

                var drawable = ProjectEnemy(enemy);
                if (drawable != null)
                {
                    drawables.Add(drawable);
                }
            }

            drawables.Sort(delegate(Drawable a, Drawable b)
            {
                return b.Depth.CompareTo(a.Depth);
            });

            foreach (var drawable in drawables)
            {
                drawable.Render(g);
            }

            DrawCrosshair(g);
            DrawWeapon(g);
        }

        private void DrawGround(Graphics g, Rectangle rect)
        {
            var horizon = rect.Height / 2;
            using (var ground = new LinearGradientBrush(new Rectangle(0, horizon, rect.Width, rect.Height - horizon), Color.FromArgb(143, 134, 119), Color.FromArgb(58, 56, 51), 90f))
            {
                g.FillRectangle(ground, 0, horizon, rect.Width, rect.Height - horizon);
            }

            using (var pen = new Pen(Color.FromArgb(32, 255, 255, 255), 1f))
            {
                for (var i = 0; i < 24; i++)
                {
                    var t = i / 24f;
                    var y = horizon + (int)(t * t * (rect.Height - horizon));
                    g.DrawLine(pen, 0, y, rect.Width, y);
                }
            }

            using (var pen = new Pen(Color.FromArgb(25, 237, 229, 212), 1f))
            {
                for (var i = -10; i <= 10; i++)
                {
                    var x = rect.Width / 2 + (int)((i + floorScroll % 1f) * 110);
                    g.DrawLine(pen, x, horizon, rect.Width / 2 + i * 260, rect.Height);
                }
            }

            using (var dust = new SolidBrush(Color.FromArgb(20, 255, 248, 232)))
            {
                for (var i = 0; i < 40; i++)
                {
                    var px = (i * 151 + (int)(floorScroll * 130f)) % Math.Max(1, rect.Width);
                    var py = horizon + ((i * 97) % Math.Max(1, rect.Height - horizon));
                    var size = 2 + (i % 3);
                    g.FillEllipse(dust, px, py, size, size);
                }
            }
        }

        private Drawable ProjectWall(PointF a, PointF b, WallType wallType)
        {
            var left = ToCameraSpace(a.X, a.Y);
            var right = ToCameraSpace(b.X, b.Y);
            const float near = 0.05f;

            if (left.Z < near && right.Z < near)
            {
                return null;
            }

            ClipToNearPlane(ref left, ref right, near);

            var screenA = ToScreen(left);
            var screenB = ToScreen(right);
            var topA = screenA.Y - screenA.Height;
            var topB = screenB.Y - screenB.Height;

            var poly = new PointF[4];
            poly[0] = new PointF(screenA.X, topA);
            poly[1] = new PointF(screenB.X, topB);
            poly[2] = new PointF(screenB.X, screenB.Y);
            poly[3] = new PointF(screenA.X, screenA.Y);

            var baseColor = GetWallBaseColor(wallType);
            var brightness = Math.Max(0.48f, Math.Min(1f, 1.34f - Math.Max(left.Z, right.Z) * 0.075f));
            var fillColor = ScaleColor(baseColor, brightness);
            var stripeColor = ScaleColor(baseColor, Math.Min(1.3f, brightness + 0.2f));

            return new Drawable(
                Math.Max(left.Z, right.Z),
                delegate(Graphics gfx)
                {
                    using (var brush = new SolidBrush(fillColor))
                    using (var border = new Pen(Color.FromArgb(45, 36, 32), 1.5f))
                    {
                        gfx.FillPolygon(brush, poly);
                        gfx.DrawPolygon(border, poly);
                    }

                    using (var stripePen = new Pen(Color.FromArgb(100, stripeColor), 1f))
                    {
                        for (var i = 1; i < 5; i++)
                        {
                            var t = i / 5f;
                            var top = Lerp(poly[0], poly[1], t);
                            var bottom = Lerp(poly[3], poly[2], t);
                            gfx.DrawLine(stripePen, top, bottom);
                        }
                    }

                    using (var sheenPen = new Pen(Color.FromArgb(32, 255, 255, 255), 1f))
                    {
                        gfx.DrawLine(sheenPen, poly[0], poly[1]);
                    }
                });
        }

        private Drawable ProjectEnemy(Enemy enemy)
        {
            var point = ToCameraSpace(enemy.X, enemy.Y);
            if (point.Z <= 0.05f)
            {
                return null;
            }

            var screen = ToScreen(point);
            var height = screen.Height * 0.84f;
            var width = height * 0.42f;
            var x = screen.X - width / 2f;
            var y = screen.Y - height;
            var glow = (int)(100 + enemy.Alert * 70);

            return new Drawable(
                point.Z,
                delegate(Graphics gfx)
                {
                    using (var body = new SolidBrush(Color.FromArgb(190, 60 + glow / 4, 55, 58)))
                    using (var armor = new SolidBrush(Color.FromArgb(220, 95, 99, 108)))
                    using (var visor = new SolidBrush(Color.FromArgb(220, 186, 216, 226)))
                    using (var outline = new Pen(Color.FromArgb(40, 10, 10), 2f))
                    {
                        gfx.FillEllipse(body, x, y, width, height);
                        gfx.FillRectangle(armor, x + width * 0.14f, y + height * 0.38f, width * 0.72f, height * 0.36f);
                        gfx.FillEllipse(visor, x + width * 0.26f, y + height * 0.1f, width * 0.48f, height * 0.15f);
                        gfx.DrawEllipse(outline, x, y, width, height);
                    }
                });
        }

        private CameraPoint ToCameraSpace(float worldX, float worldY)
        {
            var dx = worldX - player.X;
            var dy = worldY - player.Y;
            var sin = (float)Math.Sin(player.Angle);
            var cos = (float)Math.Cos(player.Angle);

            return new CameraPoint
            {
                X = dx * sin - dy * cos,
                Z = dx * cos + dy * sin
            };
        }

        private ScreenPoint ToScreen(CameraPoint point)
        {
            var focal = ClientSize.Width * 0.75f;
            var x = ClientSize.Width / 2f + (point.X / point.Z) * focal;
            var horizon = ClientSize.Height / 2f + 22f + recoilVisual * 4f;
            var height = Math.Min(ClientSize.Height * 2f, 2550f / point.Z);
            return new ScreenPoint { X = x, Y = horizon + height * 0.5f, Height = height };
        }

        private static void ClipToNearPlane(ref CameraPoint a, ref CameraPoint b, float near)
        {
            if (a.Z >= near && b.Z >= near)
            {
                return;
            }

            var t = (near - a.Z) / (b.Z - a.Z);
            if (a.Z < near)
            {
                a = new CameraPoint { X = a.X + (b.X - a.X) * t, Z = near };
            }
            else if (b.Z < near)
            {
                b = new CameraPoint { X = a.X + (b.X - a.X) * t, Z = near };
            }
        }

        private void DrawCrosshair(Graphics g)
        {
            var cx = ClientSize.Width / 2f;
            var cy = ClientSize.Height / 2f - recoilVisual * 3f;
            using (var pen = new Pen(Color.FromArgb(230, 240, 240, 240), 2f))
            {
                g.DrawLine(pen, cx - 12, cy, cx - 3, cy);
                g.DrawLine(pen, cx + 3, cy, cx + 12, cy);
                g.DrawLine(pen, cx, cy - 12, cx, cy - 3);
                g.DrawLine(pen, cx, cy + 3, cx, cy + 12);
            }
        }

        private void DrawWeapon(Graphics g)
        {
            var w = ClientSize.Width;
            var h = ClientSize.Height;
            var recoil = muzzleFlash * 10f + recoilVisual * 4f;
            var weaponColor = player.Weapon != null ? player.Weapon.AccentColor : Color.FromArgb(145, 92, 52);

            var body = new PointF[5];
            body[0] = new PointF(w * 0.55f, h - 100 + recoil);
            body[1] = new PointF(w * 0.82f, h - 78 + recoil);
            body[2] = new PointF(w * 0.89f, h - 30 + recoil);
            body[3] = new PointF(w * 0.66f, h - 16 + recoil);
            body[4] = new PointF(w * 0.54f, h - 46 + recoil);

            using (var brush = new SolidBrush(Color.FromArgb(52, 60, 67)))
            using (var accent = new SolidBrush(weaponColor))
            using (var stock = new SolidBrush(Color.FromArgb(74, 57, 42)))
            using (var pen = new Pen(Color.FromArgb(18, 18, 18), 2f))
            using (var metalHighlight = new SolidBrush(Color.FromArgb(70, 255, 255, 255)))
            {
                g.FillPolygon(brush, body);
                g.FillRectangle(accent, w * 0.68f, h - 60 + recoil, w * 0.08f, 14);
                g.FillRectangle(stock, w * 0.58f, h - 68 + recoil, w * 0.07f, 22);
                g.FillRectangle(metalHighlight, w * 0.63f, h - 84 + recoil, w * 0.18f, 6);
                g.DrawPolygon(pen, body);
            }

            if (muzzleFlash > 0.01f)
            {
                using (var burst = new SolidBrush(Color.FromArgb((int)(225 * muzzleFlash), 255, 224, 145)))
                using (var burstCore = new SolidBrush(Color.FromArgb((int)(245 * muzzleFlash), 255, 247, 228)))
                {
                    g.FillEllipse(burst, w * 0.87f, h - 58 + recoil, 28, 28);
                    g.FillEllipse(burstCore, w * 0.885f, h - 53 + recoil, 12, 12);
                }
            }
        }

        private void DrawHud(Graphics g)
        {
            var safe = GetSafeArea(ClientRectangle, 18f);
            var leftHud = new RectangleF(safe.Left, safe.Top, 470f, 116f);
            var rightHud = new RectangleF(safe.Right - 236f, safe.Top, 236f, 116f);
            var bottomHud = new RectangleF(safe.Left, safe.Bottom - 52f, Math.Min(760f, safe.Width - 260f), 52f);

            using (var titleFont = new Font("Segoe UI", 11f, FontStyle.Bold))
            using (var hudFont = new Font("Consolas", 16f, FontStyle.Bold))
            using (var smallFont = new Font("Segoe UI", 10f, FontStyle.Regular))
            using (var white = new SolidBrush(Color.White))
            using (var green = new SolidBrush(Color.FromArgb(110, 255, 170)))
            using (var red = new SolidBrush(Color.FromArgb(255, 110, 110)))
            using (var gold = new SolidBrush(Color.FromArgb(255, 211, 120)))
            {
                DrawPanel(g, leftHud, Color.FromArgb(135, 0, 0, 0), Color.FromArgb(90, 255, 255, 255));
                DrawPanel(g, rightHud, Color.FromArgb(135, 0, 0, 0), Color.FromArgb(90, 255, 255, 255));
                DrawPanel(g, bottomHud, Color.FromArgb(135, 0, 0, 0), Color.FromArgb(90, 255, 255, 255));

                var leftContent = InsetRect(leftHud, 14f, 10f);
                var rightContent = InsetRect(rightHud, 14f, 10f);
                var bottomContent = InsetRect(bottomHud, 12f, 10f);

                DrawTextBlock(g, "CS BETAU", titleFont, white, new RectangleF(leftContent.Left, leftContent.Top, 120f, 18f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, string.Format("HP {0:000}", player.Health), hudFont, player.Health > 35 ? green : red, new RectangleF(leftContent.Left, leftContent.Top + 24f, 102f, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, string.Format("AR {0:000}", player.Armor), hudFont, player.Armor > 35 ? green : red, new RectangleF(leftContent.Left + 115f, leftContent.Top + 24f, 102f, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, string.Format("{0:00} / {1:000}", player.Ammo, player.ReserveAmmo), hudFont, white, new RectangleF(leftContent.Left + 235f, leftContent.Top + 24f, 140f, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, player.Weapon.Name, hudFont, gold, new RectangleF(leftContent.Left, leftContent.Top + 60f, 150f, 24f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, statusText, smallFont, white, new RectangleF(leftContent.Left + 160f, leftContent.Top + 60f, leftContent.Width - 160f, 32f), StringAlignment.Near, StringAlignment.Near, true);

                DrawTextBlock(g, string.Format("Round {0}", roundNumber), titleFont, white, new RectangleF(rightContent.Left, rightContent.Top, rightContent.Width, 18f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, string.Format("${0}", player.Cash), hudFont, gold, new RectangleF(rightContent.Left, rightContent.Top + 24f, rightContent.Width, 26f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, string.Format("Enemies {0}", enemies.Count(IsEnemyAlive)), smallFont, white, new RectangleF(rightContent.Left, rightContent.Top + 62f, rightContent.Width, 20f), StringAlignment.Near, StringAlignment.Near, false);

                DrawTextBlock(g, "WASD move  Shift sprint  Mouse or arrows aim  Left click fire  R reload  Space skip buy  Esc menu", smallFont, white, bottomContent, StringAlignment.Near, StringAlignment.Near, true);
            }
        }

        private void DrawBuyOverlay(Graphics g)
        {
            var modal = new RectangleF(ClientSize.Width * 0.12f, ClientSize.Height * 0.14f, ClientSize.Width * 0.76f, ClientSize.Height * 0.72f);
            var content = InsetRect(modal, 34f, 28f);

            using (var overlay = new SolidBrush(Color.FromArgb(145, 0, 0, 0)))
            using (var titleFont = new Font("Segoe UI", 26f, FontStyle.Bold))
            using (var itemFont = new Font("Consolas", 14f, FontStyle.Bold))
            using (var itemSubFont = new Font("Segoe UI", 11f, FontStyle.Regular))
            using (var white = new SolidBrush(Color.White))
            using (var accent = new SolidBrush(Color.FromArgb(255, 209, 132)))
            {
                g.FillRectangle(overlay, 0, 0, ClientSize.Width, ClientSize.Height);
                DrawPanel(g, modal, Color.FromArgb(220, 18, 28, 42), Color.FromArgb(130, 255, 209, 132));
                DrawTextBlock(g, "BUY PHASE", titleFont, white, new RectangleF(content.Left, content.Top, content.Width, 34f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "Press 1 / 2 / 3 to buy a weapon, B for armor, Space to start the round.", itemFont, accent, new RectangleF(content.Left, content.Top + 48f, content.Width, 42f), StringAlignment.Near, StringAlignment.Near, true);

                var y = content.Top + 120f;
                foreach (var weapon in shopWeapons)
                {
                    var row = new RectangleF(content.Left, y, content.Width, 58f);
                    DrawPanel(g, row, Color.FromArgb(90, 255, 255, 255), Color.FromArgb(50, 255, 255, 255));
                    var rowContent = InsetRect(row, 16f, 10f);
                    DrawTextBlock(g, string.Format("{0}. {1}", weapon.SlotKey, weapon.Name), itemFont, white, new RectangleF(rowContent.Left, rowContent.Top, 160f, 22f), StringAlignment.Near, StringAlignment.Near, false);
                    DrawTextBlock(g, string.Format("${0}", weapon.Cost), itemFont, accent, new RectangleF(rowContent.Left + 170f, rowContent.Top, 100f, 22f), StringAlignment.Near, StringAlignment.Near, false);
                    DrawTextBlock(g, string.Format("Body {0}  Head {1}  Mag {2}", weapon.BodyDamage, weapon.HeadDamage, weapon.MagazineSize), itemSubFont, white, new RectangleF(rowContent.Left, rowContent.Top + 26f, rowContent.Width, 18f), StringAlignment.Near, StringAlignment.Near, true);
                    y += 72f;
                }

                var armorRow = new RectangleF(content.Left, y, content.Width, 58f);
                DrawPanel(g, armorRow, Color.FromArgb(90, 255, 255, 255), Color.FromArgb(50, 255, 255, 255));
                var armorContent = InsetRect(armorRow, 16f, 10f);
                DrawTextBlock(g, "B. Kevlar + Helmet", itemFont, white, new RectangleF(armorContent.Left, armorContent.Top, 210f, 22f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "$1000", itemFont, accent, new RectangleF(armorContent.Left + 220f, armorContent.Top, 100f, 22f), StringAlignment.Near, StringAlignment.Near, false);
                DrawTextBlock(g, "Restores armor to 100 and softens incoming damage.", itemSubFont, white, new RectangleF(armorContent.Left, armorContent.Top + 26f, armorContent.Width, 18f), StringAlignment.Near, StringAlignment.Near, true);
            }
        }

        private void DrawRoundEndOverlay(Graphics g)
        {
            var modal = new RectangleF(ClientSize.Width * 0.24f, ClientSize.Height * 0.28f, ClientSize.Width * 0.52f, ClientSize.Height * 0.22f);
            var content = InsetRect(modal, 28f, 22f);

            using (var overlay = new SolidBrush(Color.FromArgb(150, 0, 0, 0)))
            using (var titleFont = new Font("Segoe UI", 30f, FontStyle.Bold))
            using (var textFont = new Font("Segoe UI", 14f, FontStyle.Regular))
            using (var white = new SolidBrush(Color.White))
            using (var accent = new SolidBrush(Color.FromArgb(255, 208, 140)))
            {
                g.FillRectangle(overlay, 0, 0, ClientSize.Width, ClientSize.Height);
                DrawPanel(g, modal, Color.FromArgb(220, 10, 14, 18), Color.FromArgb(120, 255, 255, 255));
                DrawTextBlock(g, roundEndTitle, titleFont, white, new RectangleF(content.Left, content.Top, content.Width, 48f), StringAlignment.Center, StringAlignment.Center, true);
                DrawTextBlock(g, "Next round incoming. Press Enter to skip the wait.", textFont, accent, new RectangleF(content.Left, content.Top + 64f, content.Width, 24f), StringAlignment.Center, StringAlignment.Near, true);
            }
        }

        private static RectangleF GetSafeArea(Rectangle bounds, float margin)
        {
            return new RectangleF(
                bounds.Left + margin,
                bounds.Top + margin,
                Math.Max(120f, bounds.Width - margin * 2f),
                Math.Max(120f, bounds.Height - margin * 2f));
        }

        private static RectangleF InsetRect(RectangleF rect, float horizontal, float vertical)
        {
            return new RectangleF(
                rect.Left + horizontal,
                rect.Top + vertical,
                Math.Max(1f, rect.Width - horizontal * 2f),
                Math.Max(1f, rect.Height - vertical * 2f));
        }

        private static void DrawPanel(Graphics g, RectangleF rect, Color fillColor, Color borderColor)
        {
            using (var fill = new SolidBrush(fillColor))
            using (var border = new Pen(borderColor, 1.4f))
            {
                g.FillRectangle(fill, rect);
                g.DrawRectangle(border, rect.X, rect.Y, rect.Width, rect.Height);
            }
        }

        private static void DrawTextBlock(Graphics g, string text, Font font, Brush brush, RectangleF rect, StringAlignment horizontal, StringAlignment vertical, bool wrap)
        {
            using (var format = new StringFormat())
            {
                format.Alignment = horizontal;
                format.LineAlignment = vertical;
                format.Trimming = StringTrimming.EllipsisWord;
                if (!wrap)
                {
                    format.FormatFlags = StringFormatFlags.NoWrap;
                }

                g.DrawString(text, font, brush, rect, format);
            }
        }

        private void UpdatePresentationState()
        {
            var shouldLockMouse = screen != GameScreen.Menu;
            if (shouldLockMouse == mouseLookEnabled)
            {
                return;
            }

            mouseLookEnabled = shouldLockMouse;
            if (mouseLookEnabled)
            {
                Cursor.Hide();
                ignoreWarpMouse = true;
                WarpMouseToCenter();
            }
            else
            {
                Cursor.Show();
                ignoreWarpMouse = false;
            }
        }

        private void WarpMouseToCenter()
        {
            if (!Focused || !Visible || WindowState == FormWindowState.Minimized)
            {
                return;
            }

            var centerClient = new Point(ClientSize.Width / 2, ClientSize.Height / 2);
            var centerScreen = PointToScreen(centerClient);
            if (Cursor.Position != centerScreen)
            {
                ignoreWarpMouse = true;
                Cursor.Position = centerScreen;
            }
        }

        private void OnResize(object sender, EventArgs e)
        {
            if (mouseLookEnabled)
            {
                WarpMouseToCenter();
            }
        }

        private void OnKeyDown(object sender, KeyEventArgs e)
        {
            heldKeys.Add(e.KeyCode);

            if (screen == GameScreen.Menu)
            {
                HandleMenuInput(e.KeyCode);
                return;
            }

            if (e.KeyCode == Keys.Escape)
            {
                ReturnToMenu();
                return;
            }

            if (screen == GameScreen.BuyPhase)
            {
                if (e.KeyCode == Keys.D1 || e.KeyCode == Keys.NumPad1)
                {
                    EquipWeapon(shopWeapons[0], true);
                }
                else if (e.KeyCode == Keys.D2 || e.KeyCode == Keys.NumPad2)
                {
                    EquipWeapon(shopWeapons[1], true);
                }
                else if (e.KeyCode == Keys.D3 || e.KeyCode == Keys.NumPad3)
                {
                    EquipWeapon(shopWeapons[2], true);
                }
                else if (e.KeyCode == Keys.B)
                {
                    BuyArmor();
                }
            }

            if (e.KeyCode == Keys.R)
            {
                StartReload();
            }
        }

        private void OnKeyUp(object sender, KeyEventArgs e)
        {
            heldKeys.Remove(e.KeyCode);
        }

        private void OnMouseDown(object sender, MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left)
            {
                FireWeapon();
            }
        }

        private void OnMouseMove(object sender, MouseEventArgs e)
        {
            if (screen == GameScreen.Menu)
            {
                return;
            }

            if (!mouseLookEnabled)
            {
                return;
            }

            if (ignoreWarpMouse)
            {
                ignoreWarpMouse = false;
                return;
            }

            var centerX = ClientSize.Width / 2f;
            var delta = e.X - centerX;
            player.Angle -= delta / Math.Max(260f, ClientSize.Width * 0.24f);
            WarpMouseToCenter();
        }

        private void HandleMenuInput(Keys keyCode)
        {
            if (menuPanel == MenuPanel.Briefing)
            {
                if (keyCode == Keys.Escape || keyCode == Keys.Enter)
                {
                    menuPanel = MenuPanel.Home;
                    SetStatus("Select an option");
                }
                return;
            }

            if (keyCode == Keys.Up)
            {
                menuSelection = (menuSelection + 2) % 3;
                PlayReloadSound();
                return;
            }

            if (keyCode == Keys.Down)
            {
                menuSelection = (menuSelection + 1) % 3;
                PlayReloadSound();
                return;
            }

            if (keyCode == Keys.Escape)
            {
                Close();
                return;
            }

            if (keyCode != Keys.Enter)
            {
                return;
            }

            if (menuSelection == 0)
            {
                if (menuOpenedFromGame)
                {
                    ResumeGame();
                }
                else
                {
                    StartNewRound();
                }
                return;
            }

            if (menuSelection == 1)
            {
                menuPanel = MenuPanel.Briefing;
                SetStatus("Review the briefing");
                return;
            }

            Close();
        }

        private bool Collides(float x, float y, float radius)
        {
            foreach (var wall in walls)
            {
                if (wall.Intersects(x, y, radius))
                {
                    return true;
                }
            }

            return false;
        }

        private bool HasLineOfSight(float x1, float y1, float x2, float y2)
        {
            const int steps = 26;
            for (var i = 1; i < steps; i++)
            {
                var t = i / (float)steps;
                var x = x1 + (x2 - x1) * t;
                var y = y1 + (y2 - y1) * t;
                if (Collides(x, y, 0.08f))
                {
                    return false;
                }
            }

            return true;
        }

        private static bool IsEnemyAlive(Enemy enemy)
        {
            return enemy.Health > 0;
        }

        private void SetStatus(string text)
        {
            statusText = text;
            statusEndsAt = DateTime.UtcNow.AddSeconds(2.6);
        }

        private void PlayWeaponSound()
        {
            audio.PlayShot(player.Weapon);
        }

        private void PlayReloadSound()
        {
            audio.PlayReload();
        }

        private void PlayKillSound()
        {
            audio.PlayKill();
        }

        private void PlayEnemyShotSound()
        {
            audio.PlayEnemyShot();
        }

        private void PlayFailSound()
        {
            audio.PlayFail();
        }

        private void PlayWinSound()
        {
            audio.PlayWin();
        }

        private void PlayEmptySound()
        {
            audio.PlayEmpty();
        }

        private static float Distance(float x1, float y1, float x2, float y2)
        {
            var dx = x2 - x1;
            var dy = y2 - y1;
            return (float)Math.Sqrt(dx * dx + dy * dy);
        }

        private static Color GetWallBaseColor(WallType wallType)
        {
            if (wallType == WallType.Crate)
            {
                return Color.FromArgb(158, 114, 62);
            }

            if (wallType == WallType.Metal)
            {
                return Color.FromArgb(136, 149, 158);
            }

            if (wallType == WallType.Border)
            {
                return Color.FromArgb(176, 172, 164);
            }

            return Color.FromArgb(190, 184, 174);
        }

        private static Color ScaleColor(Color color, float scale)
        {
            var r = Math.Max(0, Math.Min(255, (int)(color.R * scale)));
            var g = Math.Max(0, Math.Min(255, (int)(color.G * scale)));
            var b = Math.Max(0, Math.Min(255, (int)(color.B * scale)));
            return Color.FromArgb(r, g, b);
        }

        private static PointF Lerp(PointF a, PointF b, float t)
        {
            return new PointF(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t);
        }
    }

    internal sealed class Player
    {
        public float X;
        public float Y;
        public float Angle;
        public int Health;
        public int Armor;
        public int Ammo;
        public int ReserveAmmo;
        public int Cash;
        public int KillsThisRound;
        public bool IsDead;
        public WeaponDefinition Weapon;
    }

    internal sealed class Enemy
    {
        public float X;
        public float Y;
        public int Health;
        public float Cooldown;
        public float WanderTime;
        public float WanderAngle;
        public float Alert;
    }

    internal enum WallType
    {
        Concrete,
        Crate,
        Metal,
        Border
    }

    internal sealed class Wall
    {
        private readonly RectangleF rect;
        public readonly WallType Type;

        public Wall(float x, float y, float width, float height, WallType type)
        {
            rect = new RectangleF(x, y, width, height);
            Type = type;
        }

        public bool Intersects(float x, float y, float radius)
        {
            var nearestX = Math.Max(rect.Left, Math.Min(x, rect.Right));
            var nearestY = Math.Max(rect.Top, Math.Min(y, rect.Bottom));
            var dx = x - nearestX;
            var dy = y - nearestY;
            return dx * dx + dy * dy < radius * radius;
        }

        public IEnumerable<Tuple<PointF, PointF>> GetSegments()
        {
            var tl = new PointF(rect.Left, rect.Top);
            var tr = new PointF(rect.Right, rect.Top);
            var bl = new PointF(rect.Left, rect.Bottom);
            var br = new PointF(rect.Right, rect.Bottom);

            yield return Tuple.Create(tl, tr);
            yield return Tuple.Create(tr, br);
            yield return Tuple.Create(br, bl);
            yield return Tuple.Create(bl, tl);
        }
    }

    internal sealed class WeaponDefinition
    {
        public readonly string Name;
        public readonly int SlotKey;
        public readonly int Cost;
        public readonly int MagazineSize;
        public readonly int ReserveAmmoDefault;
        public readonly int FireDelayMs;
        public readonly int BodyDamage;
        public readonly int HeadDamage;
        public readonly float BodyThreshold;
        public readonly float HeadThreshold;
        public readonly float ReloadSeconds;
        public readonly bool IsSniper;
        public readonly Color AccentColor;

        public WeaponDefinition(string name, int slotKey, int cost, int magazineSize, int reserveAmmoDefault, int fireDelayMs, int bodyDamage, int headDamage, float bodyThreshold, float headThreshold, float reloadSeconds, bool isSniper, Color accentColor)
        {
            Name = name;
            SlotKey = slotKey;
            Cost = cost;
            MagazineSize = magazineSize;
            ReserveAmmoDefault = reserveAmmoDefault;
            FireDelayMs = fireDelayMs;
            BodyDamage = bodyDamage;
            HeadDamage = headDamage;
            BodyThreshold = bodyThreshold;
            HeadThreshold = headThreshold;
            ReloadSeconds = reloadSeconds;
            IsSniper = isSniper;
            AccentColor = accentColor;
        }

        public float RecoilVisual
        {
            get { return IsSniper ? 1.8f : 1.0f; }
        }
    }

    internal sealed class Drawable
    {
        public readonly float Depth;
        public readonly Action<Graphics> Render;

        public Drawable(float depth, Action<Graphics> render)
        {
            Depth = depth;
            Render = render;
        }
    }

    internal sealed class AudioLibrary
    {
        private readonly SoundPlayer rifleShot;
        private readonly SoundPlayer sniperShot;
        private readonly SoundPlayer reload;
        private readonly SoundPlayer kill;
        private readonly SoundPlayer enemyShot;
        private readonly SoundPlayer fail;
        private readonly SoundPlayer win;
        private readonly SoundPlayer empty;
        private readonly SoundPlayer ambient;

        public AudioLibrary()
        {
            var dir = Path.Combine(Path.GetTempPath(), "cs_betau_audio");
            Directory.CreateDirectory(dir);

            rifleShot = CreatePlayer(Path.Combine(dir, "rifle.wav"), BuildToneMix(22050, 0.11f, 0.45f, 180, 90, true));
            sniperShot = CreatePlayer(Path.Combine(dir, "sniper.wav"), BuildToneMix(22050, 0.18f, 0.55f, 95, 55, true));
            reload = CreatePlayer(Path.Combine(dir, "reload.wav"), BuildToneMix(22050, 0.14f, 0.20f, 420, 360, false));
            kill = CreatePlayer(Path.Combine(dir, "kill.wav"), BuildChord(22050, 0.18f, 740, 988));
            enemyShot = CreatePlayer(Path.Combine(dir, "enemy.wav"), BuildToneMix(22050, 0.08f, 0.35f, 150, 84, true));
            fail = CreatePlayer(Path.Combine(dir, "fail.wav"), BuildChord(22050, 0.24f, 190, 140));
            win = CreatePlayer(Path.Combine(dir, "win.wav"), BuildChord(22050, 0.26f, 660, 880));
            empty = CreatePlayer(Path.Combine(dir, "empty.wav"), BuildToneMix(22050, 0.05f, 0.14f, 460, 420, false));
            ambient = CreatePlayer(Path.Combine(dir, "ambient.wav"), BuildAmbientLoop(22050, 1.4f));
        }

        public void PlayShot(WeaponDefinition weapon)
        {
            if (weapon != null && weapon.IsSniper)
            {
                sniperShot.Play();
                return;
            }

            rifleShot.Play();
        }

        public void PlayReload()
        {
            reload.Play();
        }

        public void PlayKill()
        {
            kill.Play();
        }

        public void PlayEnemyShot()
        {
            enemyShot.Play();
        }

        public void PlayFail()
        {
            fail.Play();
        }

        public void PlayWin()
        {
            win.Play();
        }

        public void PlayEmpty()
        {
            empty.Play();
        }

        public void StartAmbient()
        {
            ambient.PlayLooping();
        }

        public void StopAmbient()
        {
            ambient.Stop();
        }

        private static SoundPlayer CreatePlayer(string path, byte[] wav)
        {
            File.WriteAllBytes(path, wav);
            return new SoundPlayer(path);
        }

        private static byte[] BuildToneMix(int sampleRate, float durationSeconds, float volume, float lowFrequency, float highFrequency, bool addNoise)
        {
            var sampleCount = (int)(sampleRate * durationSeconds);
            var samples = new short[sampleCount];
            var random = new Random((int)(lowFrequency * 10 + highFrequency));

            for (var i = 0; i < sampleCount; i++)
            {
                var t = i / (float)sampleRate;
                var env = 1f - i / (float)sampleCount;
                env *= env;
                var sample =
                    (float)Math.Sin(2 * Math.PI * lowFrequency * t) * 0.65f +
                    (float)Math.Sin(2 * Math.PI * highFrequency * t) * 0.35f;

                if (addNoise)
                {
                    sample += ((float)random.NextDouble() * 2f - 1f) * 0.28f * env;
                }

                samples[i] = ClampToShort(sample * env * volume);
            }

            return BuildWav(sampleRate, samples);
        }

        private static byte[] BuildChord(int sampleRate, float durationSeconds, float freqA, float freqB)
        {
            var sampleCount = (int)(sampleRate * durationSeconds);
            var samples = new short[sampleCount];

            for (var i = 0; i < sampleCount; i++)
            {
                var t = i / (float)sampleRate;
                var env = 1f - i / (float)sampleCount;
                var sample =
                    (float)Math.Sin(2 * Math.PI * freqA * t) * 0.42f +
                    (float)Math.Sin(2 * Math.PI * freqB * t) * 0.38f;
                samples[i] = ClampToShort(sample * env * 0.34f);
            }

            return BuildWav(sampleRate, samples);
        }

        private static byte[] BuildAmbientLoop(int sampleRate, float durationSeconds)
        {
            var sampleCount = (int)(sampleRate * durationSeconds);
            var samples = new short[sampleCount];
            var random = new Random(42);

            for (var i = 0; i < sampleCount; i++)
            {
                var t = i / (float)sampleRate;
                var swell = 0.55f + 0.45f * (float)Math.Sin(2 * Math.PI * 0.5f * t);
                var sample =
                    (float)Math.Sin(2 * Math.PI * 58 * t) * 0.18f +
                    (float)Math.Sin(2 * Math.PI * 116 * t) * 0.1f +
                    ((float)random.NextDouble() * 2f - 1f) * 0.025f;
                samples[i] = ClampToShort(sample * swell * 0.18f);
            }

            return BuildWav(sampleRate, samples);
        }

        private static byte[] BuildWav(int sampleRate, short[] samples)
        {
            var dataLength = samples.Length * sizeof(short);
            using (var stream = new MemoryStream(44 + dataLength))
            using (var writer = new BinaryWriter(stream))
            {
                writer.Write(new[] { 'R', 'I', 'F', 'F' });
                writer.Write(36 + dataLength);
                writer.Write(new[] { 'W', 'A', 'V', 'E' });
                writer.Write(new[] { 'f', 'm', 't', ' ' });
                writer.Write(16);
                writer.Write((short)1);
                writer.Write((short)1);
                writer.Write(sampleRate);
                writer.Write(sampleRate * sizeof(short));
                writer.Write((short)sizeof(short));
                writer.Write((short)16);
                writer.Write(new[] { 'd', 'a', 't', 'a' });
                writer.Write(dataLength);
                for (var i = 0; i < samples.Length; i++)
                {
                    writer.Write(samples[i]);
                }

                writer.Flush();
                return stream.ToArray();
            }
        }

        private static short ClampToShort(float value)
        {
            var scaled = (int)(value * short.MaxValue);
            if (scaled > short.MaxValue)
            {
                return short.MaxValue;
            }

            if (scaled < short.MinValue)
            {
                return short.MinValue;
            }

            return (short)scaled;
        }
    }

    internal struct CameraPoint
    {
        public float X;
        public float Z;
    }

    internal struct ScreenPoint
    {
        public float X;
        public float Y;
        public float Height;
    }
}
