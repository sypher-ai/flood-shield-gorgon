#include "Application.h"

#include <Gorgon/Main.h>
#include <Gorgon/Time.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
    const std::string SECRET = "GORGON_WALEED_KEY_2026";
    const float SHIELD_X = 430.f, SERVER_X = 640.f;
    const float LEGIT_RATE = 20.f;

    const Rgb BG      {  8,  12,  20}, PANEL  { 12,  18,  32}, GRID   { 30,  58,  95};
    const Rgb BORDER  { 51,  65,  85}, WHITE  {226, 232, 240}, MUTED  {100, 116, 139};
    const Rgb SKY     { 56, 189, 248}, CYAN   { 34, 211, 238}, GREEN  { 52, 211, 153};
    const Rgb AMBER   {251, 191,  36}, ORANGE {249, 115,  22}, RED    {248, 113, 113};

    // 5x7 bitmap font: each glyph is five columns, bit 0 is the top row.
    const char FONT_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:/%#()-[]+|";
    const std::uint8_t FONT[][5] = {
        {126,17,17,17,126}, {127,73,73,73,54},  {62,65,65,65,34},   {127,65,65,34,28},
        {127,73,73,73,65},  {127,9,9,9,1},      {62,65,73,73,122},  {127,8,8,8,127},
        {0,65,127,65,0},    {32,64,65,63,1},    {127,8,20,34,65},   {127,64,64,64,64},
        {127,2,12,2,127},   {127,4,8,16,127},   {62,65,65,65,62},   {127,9,9,9,6},
        {62,65,81,33,94},   {127,9,25,41,70},   {70,73,73,73,49},   {1,1,127,1,1},
        {63,64,64,64,63},   {31,32,64,32,31},   {63,64,56,64,63},   {99,20,8,20,99},
        {7,8,112,8,7},      {97,81,73,69,67},   {62,81,73,69,62},   {0,66,127,64,0},
        {66,97,81,73,70},   {33,65,69,75,49},   {24,20,18,127,16},  {39,69,69,69,57},
        {60,74,73,73,48},   {1,113,9,5,3},      {54,73,73,73,54},   {6,73,73,41,30},
        {0,0,0,0,0},        {0,96,96,0,0},      {0,54,54,0,0},      {32,16,8,4,2},
        {35,19,8,100,98},   {20,127,20,127,20}, {0,28,34,65,0},     {0,65,34,28,0},
        {8,8,8,8,8},        {0,127,65,65,0},    {0,65,65,127,0},    {8,8,62,8,8},
        {0,0,127,0,0}
    };

    std::string Hex4(std::uint64_t v) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%04X", unsigned(v & 0xFFFF));
        return buf;
    }
}

// ---------------------------------------------------------------------------
// Application setup
// ---------------------------------------------------------------------------
Application::Application(UI::Window &window) : window(window) {
    window.Add(side);
    side.SetInteriorWidth(8_u);
    side.SetHeight(100_perc);
    side.AttachOrganizer(sideorganizer);

    window.AddNextTo(layerbox);
    layerbox.SetWidth(window.GetInteriorSize().Width - layerbox.GetCurrentLocation().X);
    layerbox.SetHeight(100_perc);

    window.ResizedEvent.Register([this] {
        layerbox.SetWidth(this->window.GetInteriorSize().Width - layerbox.GetCurrentLocation().X);
        Redraw();
    });

    layerbox.GetLayer().Add(targetlayer);
    bitmap.Resize(WIDTH, HEIGHT, Gorgon::Graphics::ColorMode::RGBA);

    buildsettingsui();
    Run();

    Gorgon::BeforeFrameEvent.Register([this] {
        this->DoFrame(Gorgon::Time::DeltaTime());
    });
}

void Application::buildsettingsui() {
    pause.ClickEvent.Register([this] { paused = !paused; UpdateButtons(); });
    step.ClickEvent.Register([this] {
        for(int i = 0; i < 10; i++) Step();
        Render();
        Redraw();
    });
    bots.ClickEvent.Register([this] {
        botsOn = !botsOn;
        botRate = botsOn ? 200.f : 0.f;
        UpdateButtons();
    });
    botsUp.ClickEvent.Register([this] {
        botsOn = true;
        botRate = std::min(500.f, botRate + 50.f);
        UpdateButtons();
    });
    botsDown.ClickEvent.Register([this] {
        botRate = std::max(0.f, botRate - 50.f);
        botsOn = botRate > 0.f;
        UpdateButtons();
    });
    capUp.ClickEvent.Register([this] { capacity = std::min(300.f, capacity + 15.f); });
    capDown.ClickEvent.Register([this] { capacity = std::max(20.f, capacity - 15.f); });
    shield.ClickEvent.Register([this] { shieldOn = !shieldOn; UpdateButtons(); });
    limiter.ClickEvent.Register([this] { limiterOn = !limiterOn; UpdateButtons(); });
    scale.ClickEvent.Register([this] { scaleOn = !scaleOn; UpdateButtons(); });
    reset.ClickEvent.Register([this] { Run(); });

    step.Text = "Step +10";
    botsUp.Text = "Bots +50";
    botsDown.Text = "Bots -50";
    capUp.Text = "Cap +15";
    capDown.Text = "Cap -15";
    reset.Text = "Reset All";

    for(auto *b : {&pause, &step, &bots, &shield, &limiter, &scale, &reset})
        b->SetWidth(8);
    for(auto *b : {&botsUp, &botsDown, &capUp, &capDown})
        b->SetWidth(4);

    sideorganizer << pause << sideorganizer.Break
                  << step << sideorganizer.Break
                  << bots << sideorganizer.Break
                  << botsUp << botsDown << sideorganizer.Break
                  << capUp << capDown << sideorganizer.Break
                  << shield << sideorganizer.Break
                  << limiter << sideorganizer.Break
                  << scale << sideorganizer.Break
                  << reset;
}

void Application::UpdateButtons() {
    pause.Text = paused ? "Play" : "Pause";
    bots.Text = botsOn ? "Bot Flood: ON" : "Bot Flood: OFF";
    shield.Text = shieldOn ? "Shield: ON" : "Shield: OFF";
    limiter.Text = limiterOn ? "Rate Limit: ON" : "Rate Limit: OFF";
    scale.Text = scaleOn ? "Auto-Scale: ON" : "Auto-Scale: OFF";
}

void Application::Run() {
    paused = botsOn = shieldOn = limiterOn = scaleOn = false;
    botRate = 0.f;
    capacity = 50.f;

    packets.clear();
    sparks.clear();
    waves.clear();
    queue.clear();
    admitted.clear();
    chain.clear();
    windowCounts.clear();
    history.assign(160, 0);
    rng.seed(2026);
    nonce = 1;
    legitOk = legitDrop = botOk = botDrop = blocked = 0;
    pending = admittedNow = ticks = 0;
    legitAcc = botAcc = procAcc = frameAcc = load = time = 0.f;

    AppendBlock(0); // genesis block
    UpdateButtons();
    Render();
    Redraw();
}

void Application::DoFrame(unsigned int delta) {
    if(paused)
        return;

    // Fixed time step: the simulation speed does not depend on the frame rate.
    const float dt = 1.f / TICKS;
    frameAcc += std::min(delta / 1000.f, 0.1f);
    bool updated = false;
    while(frameAcc >= dt) {
        frameAcc -= dt;
        Step();
        updated = true;
    }

    if(updated) {
        Render();
        Redraw();
    }
}

bool Application::Quit() {
    return true;
}

void Application::Redraw() {
    targetlayer.Clear();
    bitmap.Prepare();

    // Fit the canvas into the available area and keep its aspect ratio.
    int areaWidth = window.GetInteriorSize().Width - layerbox.GetCurrentLocation().X;
    int areaHeight = layerbox.GetCurrentSize().Height;
    float factor = std::min(float(areaWidth) / WIDTH, float(areaHeight) / HEIGHT);
    bitmap.DrawStretched(targetlayer, 0, 0, int(WIDTH * factor), int(HEIGHT * factor));
}

// ---------------------------------------------------------------------------
// Simulation
// ---------------------------------------------------------------------------
std::uint64_t Application::Fnv1a(const std::string &text) {
    std::uint64_t hash = 14695981039346656037ULL;
    for(unsigned char c : text) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    return hash;
}

std::uint64_t Application::Sign(const Packet &p, const std::string &secret) {
    return Fnv1a(secret + "|" + std::to_string(p.nonce) + "|" + p.payload);
}

float Application::Random(float from, float to) {
    return std::uniform_real_distribution<float>(from, to)(rng);
}

void Application::AppendBlock(int count) {
    std::uint64_t prev = chain.empty() ? 0 : chain.back().hash;
    int index = chain.empty() ? 0 : chain.back().index + 1;
    std::uint64_t hash = Fnv1a(std::to_string(index) + "|" + std::to_string(count) +
                               "|" + std::to_string(prev));
    chain.push_back({index, count, prev, hash});
    if(chain.size() > 8)
        chain.pop_front();
}

void Application::Spawn(bool bot) {
    int slot = std::uniform_int_distribution<int>(0, 3)(rng);

    Packet p;
    p.pos = {64.f, (bot ? 330.f : 130.f) + slot * 45.f};
    p.vel = bot ? Point2{Random(7.8f, 9.8f), Random(-0.6f, -0.1f)}
                : Point2{Random(6.5f, 8.f), Random(-0.22f, 0.22f)};
    p.sourceId = (bot ? 101 : 1) + slot;
    p.payload = bot ? "FLOOD /api/data" : "GET /api/data";
    p.nonce = nonce++;
    p.signature = Sign(p, bot ? "WRONG_BOT_SECRET" : SECRET);
    p.isBot = bot;
    p.checked = false;
    packets.push_back(p);
}

// Defence checkpoint. It never reads p.isBot.
void Application::CheckPacket(Packet &p) {
    p.checked = true;

    bool badSignature = shieldOn && p.signature != Sign(p, SECRET);
    bool tooFast = !badSignature && limiterOn && ++windowCounts[p.sourceId] > RATE_LIMIT;

    if(!badSignature && !tooFast) {
        admittedNow++;
        return;
    }

    blocked++;
    if(++pending >= 25) {
        AppendBlock(pending);
        pending = 0;
    }

    Rgb color = badSignature ? CYAN : AMBER;
    waves.push_back({{SHIELD_X, p.pos.y}, 4.f, 1.f, color});
    for(int i = 0; i < 5; i++)
        sparks.push_back({{SHIELD_X, p.pos.y}, {Random(-6.f, -2.2f), Random(-3.4f, 2.6f)}, 1.f, color});

    p.pos.x = -100.f; // marks the packet for removal
}

void Application::Step() {
    const float dt = 1.f / TICKS;

    if(ticks++ % TICKS == 0)
        windowCounts.clear(); // new one-second rate limit window

    if(scaleOn) {
        if(load > 85.f || queue.size() > 25)
            capacity = std::min(300.f, capacity + 1.5f);
        else if(load < 45.f && queue.size() < 10)
            capacity = std::max(50.f, capacity - 0.8f);
    }

    for(legitAcc += LEGIT_RATE * dt; legitAcc >= 1.f; legitAcc -= 1.f)
        Spawn(false);
    if(botsOn)
        for(botAcc += botRate * dt; botAcc >= 1.f; botAcc -= 1.f)
            Spawn(true);

    admittedNow = 0;
    for(auto &p : packets) {
        p.trail.push_back(p.pos);
        if(p.trail.size() > 7)
            p.trail.pop_front();
        p.pos.x += p.vel.x;
        p.pos.y += p.vel.y;

        if(!p.checked && p.pos.x >= SHIELD_X)
            CheckPacket(p);

        if(p.pos.x >= SERVER_X) {
            if(int(queue.size()) < MAX_QUEUE)
                queue.push_back(p.isBot);
            else
                (p.isBot ? botDrop : legitDrop)++;
        }
    }
    packets.erase(std::remove_if(packets.begin(), packets.end(), [](const Packet &p) {
        return p.pos.x < 0.f || p.pos.x >= SERVER_X;
    }), packets.end());

    // The server drains the queue in first-in, first-out order.
    for(procAcc += capacity * dt; procAcc >= 1.f; procAcc -= 1.f) {
        if(queue.empty())
            continue;
        (queue.front() ? botOk : legitOk)++;
        queue.pop_front();
    }

    // Load = requests that passed the defences in the last second / capacity.
    admitted.push_back(admittedNow);
    if(int(admitted.size()) > TICKS)
        admitted.pop_front();
    int sum = 0;
    for(int n : admitted)
        sum += n;
    load = 100.f * sum * TICKS / admitted.size() / capacity;

    for(auto &s : sparks) {
        s.pos.x += s.vel.x;
        s.pos.y += s.vel.y;
        s.vel.y += 0.16f; // gravity
        s.life -= 0.055f;
    }
    sparks.erase(std::remove_if(sparks.begin(), sparks.end(),
                 [](const Spark &s) { return s.life <= 0.f; }), sparks.end());

    for(auto &w : waves) {
        w.radius += 1.9f;
        w.life -= 0.07f;
    }
    waves.erase(std::remove_if(waves.begin(), waves.end(),
                [](const Shockwave &w) { return w.life <= 0.f; }), waves.end());

    history.pop_front();
    history.push_back(int(queue.size()));
    time += dt;
}

// ---------------------------------------------------------------------------
// Raster primitives
// ---------------------------------------------------------------------------
void Application::Blend(int x, int y, Rgb c, float alpha) {
    if(x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT)
        return;
    alpha = std::max(0.f, std::min(1.f, alpha));
    const int src[3] = {c.r, c.g, c.b};
    for(int i = 0; i < 3; i++) // result = source * a + destination * (1 - a)
        bitmap(x, y, i) = Gorgon::Byte(src[i] * alpha + bitmap(x, y, i) * (1.f - alpha));
    bitmap(x, y, 3) = 255;
}

void Application::FillRect(int x, int y, int w, int h, Rgb c, float alpha) {
    for(int j = y; j < y + h; j++)
        for(int i = x; i < x + w; i++)
            Blend(i, j, c, alpha);
}

// Vertical linear interpolation between two colours.
void Application::GradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom) {
    for(int j = 0; j < h; j++) {
        float t = h > 1 ? float(j) / (h - 1) : 0.f;
        Rgb c {int(top.r + (bottom.r - top.r) * t),
               int(top.g + (bottom.g - top.g) * t),
               int(top.b + (bottom.b - top.b) * t)};
        FillRect(x, y + j, w, 1, c);
    }
}

void Application::RectOutline(int x, int y, int w, int h, Rgb c, int t) {
    FillRect(x, y, w, t, c);
    FillRect(x, y + h - t, w, t, c);
    FillRect(x, y + t, t, h - 2 * t, c);
    FillRect(x + w - t, y + t, t, h - 2 * t, c);
}

// Bresenham's line algorithm (integer arithmetic only).
void Application::Line(int x0, int y0, int x1, int y1, Rgb c, float alpha) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while(true) {
        Blend(x0, y0, c, alpha);
        if(x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Midpoint circle algorithm: computes one octant and mirrors it eight times.
void Application::Circle(int cx, int cy, int radius, Rgb c, float alpha) {
    int x = radius, y = 0, d = 1 - radius;
    while(x >= y) {
        const int px[8] = {x, y, -y, -x, -x, -y, y, x};
        const int py[8] = {y, x, x, y, -y, -x, -x, -y};
        for(int i = 0; i < 8; i++)
            Blend(cx + px[i], cy + py[i], c, alpha);
        y++;
        if(d < 0)
            d += 2 * y + 1;
        else
            d += 2 * (y - --x) + 1;
    }
}

// Filled disc with a one pixel soft (anti-aliased) edge.
void Application::FillCircle(float cx, float cy, float radius, Rgb c, float alpha) {
    for(int y = int(cy - radius) - 1; y <= int(cy + radius) + 1; y++)
        for(int x = int(cx - radius) - 1; x <= int(cx + radius) + 1; x++) {
            float cover = radius + 0.5f - std::hypot(x - cx, y - cy);
            if(cover > 0.f)
                Blend(x, y, c, alpha * std::min(1.f, cover));
        }
}

// Radial gradient: opacity falls linearly with the distance from the centre.
void Application::Glow(int cx, int cy, int radius, Rgb c, float strength) {
    for(int y = -radius; y <= radius; y++)
        for(int x = -radius; x <= radius; x++) {
            float d = std::hypot(float(x), float(y));
            if(d < radius)
                Blend(cx + x, cy + y, c, strength * (1.f - d / radius));
        }
}

void Application::Text(int x, int y, const std::string &text, Rgb c, int scale) {
    for(char ch : text) {
        if(ch >= 'a' && ch <= 'z')
            ch = char(ch - 'a' + 'A');
        for(int g = 0; FONT_CHARS[g]; g++) {
            if(FONT_CHARS[g] != ch)
                continue;
            for(int col = 0; col < 5; col++)
                for(int row = 0; row < 7; row++)
                    if(FONT[g][col] & (1 << row))
                        FillRect(x + col * scale, y + row * scale, scale, scale, c);
            break;
        }
        x += 6 * scale;
    }
}

void Application::TextCentered(int cx, int y, const std::string &text, Rgb c, int scale) {
    Text(cx - int(text.size()) * 3 * scale, y, text, c, scale);
}

// ---------------------------------------------------------------------------
// Scene
// ---------------------------------------------------------------------------
void Application::Render() {
    DrawBackground();
    DrawHeader();
    DrawSources();
    DrawPackets();
    DrawShield();
    DrawServer();
    DrawHistory();
    DrawLedger();
}

void Application::DrawBackground() {
    FillRect(0, 0, WIDTH, HEIGHT, BG);

    // Scrolling grid
    for(int x = int(time * 14) % 40; x < WIDTH; x += 40)
        Line(x, 56, x, 515, GRID, 0.25f);
    for(int y = 80; y < 516; y += 40)
        Line(0, y, WIDTH - 1, y, GRID, 0.25f);

    // Radar scan beam
    int scan = 90 + int(time * 48) % 400;
    for(int i = -26; i <= 26; i++)
        Line(0, scan + i, WIDTH - 1, scan + i, CYAN, 0.07f * (1.f - std::abs(i) / 26.f));

    // Guide paths
    for(int i = 0; i < 4; i++) {
        Line(55, 130 + i * 45, int(SERVER_X), 130 + i * 45, SKY, 0.16f);
        Line(55, 330 + i * 45, int(SERVER_X), 265 + i * 45, botsOn ? ORANGE : MUTED, 0.18f);
    }
}

void Application::DrawHeader() {
    int size = int(queue.size());
    bool over = size >= 85 || load > 150.f;
    bool degraded = !over && (size >= 35 || load > 90.f);
    Rgb color = over ? RED : degraded ? AMBER : GREEN;
    long long total = legitOk + legitDrop;
    int served = total ? int(std::lround(100.0 * legitOk / total)) : 100;

    FillRect(0, 0, WIDTH, 56, PANEL);
    RectOutline(12, 10, 164, 36, color, 2);
    TextCentered(94, 21, over ? "OVERLOADED" : degraded ? "DEGRADED" : "HEALTHY", color, 2);

    char buf[160];
    std::snprintf(buf, sizeof(buf),
        "LOAD %d%%   CAPACITY %d/S   LATENCY %d MS   LEGIT %d/S   BOTS %d/S",
        int(std::lround(load)), int(std::lround(capacity)), 20 + size * 1980 / MAX_QUEUE,
        int(LEGIT_RATE), int(botRate));
    Text(196, 16, buf, WHITE);
    std::snprintf(buf, sizeof(buf),
        "LEGIT OK/DROP %lld/%lld   BOTS OK/DROP %lld/%lld   BLOCKED %lld   SERVED %d%%",
        legitOk, legitDrop, botOk, botDrop, blocked, served);
    Text(196, 34, buf, CYAN);
}

void Application::DrawSources() {
    float pulse = 0.5f + 0.5f * std::sin(time * 4.5f);
    Text(20, 90, "LEGIT SOURCES (1-4)", SKY);
    Text(20, 296, "BOT SOURCES (101-104)", botsOn ? ORANGE : MUTED);

    for(int i = 0; i < 4; i++) {
        int y = 130 + i * 45;
        Glow(55, y, 24 + int(pulse * 6), SKY, 0.6f);
        Circle(55, y, 13 + int(pulse * 3), SKY, 0.6f);
        FillCircle(55, float(y), 6.5f, WHITE);

        y = 330 + i * 45;
        if(botsOn) {
            Glow(55, y, 24 + int(pulse * 7), ORANGE, 0.7f);
            Circle(55, y, 13 + int(pulse * 4), ORANGE, 0.7f);
        }
        FillCircle(55, float(y), 6.5f, botsOn ? ORANGE : BORDER);
    }
}

void Application::DrawPackets() {
    for(const auto &p : packets) {
        Rgb c = p.isBot ? ORANGE : SKY;
        for(std::size_t i = 0; i < p.trail.size(); i++) { // comet tail
            float t = float(i + 1) / p.trail.size();
            FillCircle(p.trail[i].x, p.trail[i].y, 0.8f + 2.f * t, c, 0.55f * t);
        }
        FillCircle(p.pos.x, p.pos.y, 3.6f, WHITE);
        Circle(int(p.pos.x), int(p.pos.y), 4, c);
    }
}

void Application::DrawShield() {
    int x = int(SHIELD_X);

    if(!shieldOn && !limiterOn) {
        for(int y = 90; y < 510; y += 12)
            FillRect(x, y, 2, 6, MUTED);
        TextCentered(x, 66, "DEFENSE BYPASSED", MUTED);
    }
    else {
        Rgb c = shieldOn ? CYAN : AMBER;
        for(int i = -28; i <= 28; i++) // soft energy field
            FillRect(x + i, 80, 1, 430, c, 0.2f * (1.f - std::abs(i) / 28.f));
        FillRect(x - 2, 80, 5, 430, c);
        for(int y = 80 + int(time * 42) % 14; y < 504; y += 14) {
            FillRect(x - 13, y, 2, 7, c, 0.6f);
            FillRect(x + 12, y, 2, 7, c, 0.6f);
        }
        int beam = 115 + int(time * 190) % 360;
        for(int i = -35; i <= 35; i++)
            FillRect(x - 3, beam + i, 7, 1, WHITE, 1.f - std::abs(i) / 35.f);

        TextCentered(x, 66, shieldOn && limiterOn ? "SHIELD + RATE LIMITER"
                          : shieldOn ? "FNV-1A INTEGRITY SHIELD"
                          : "RATE LIMITER (12/S)", c);
    }

    for(const auto &w : waves) {
        Circle(int(w.center.x), int(w.center.y), int(w.radius), w.color, w.life);
        Circle(int(w.center.x), int(w.center.y), int(w.radius) + 1, w.color, w.life * 0.5f);
    }
    for(const auto &s : sparks)
        for(int k = 0; k < 2; k++)
            Line(int(s.pos.x), int(s.pos.y) + k,
                 int(s.pos.x - s.vel.x), int(s.pos.y - s.vel.y) + k, s.color, s.life);
}

void Application::DrawServer() {
    int size = int(queue.size());
    bool over = size >= 85 || load > 150.f;
    bool degraded = !over && (size >= 35 || load > 90.f);
    int x = 640 + (over ? int(std::lround(std::sin(time * 68) * 3)) : 0); // shake

    GradientRect(x, 100, 160, 380, {18, 28, 50}, PANEL);
    for(int y = 128; y < 465; y += 26)
        Line(x + 12, y, x + 148, y, BORDER, 0.6f);

    int fill = size * 370 / MAX_QUEUE;
    if(fill > 0) {
        Rgb top = size > 70 ? ORANGE : size > 35 ? AMBER : GREEN;
        Rgb bottom = size > 70 ? Rgb{239, 68, 68} : size > 35 ? Rgb{217, 119, 6} : Rgb{14, 165, 233};
        GradientRect(x + 6, 475 - fill, 148, fill, top, bottom);
    }

    RectOutline(x, 100, 160, 380, over ? RED : degraded ? AMBER : GREEN, 3);
    TextCentered(x + 80, 84, "FIFO SERVER QUEUE", WHITE);
    TextCentered(x + 80, 456, std::to_string(size) + " / " + std::to_string(MAX_QUEUE), WHITE, 2);
}

// Area chart of the queue length over the last 160 ticks.
void Application::DrawHistory() {
    const int gx = 40, gy = 530, gw = 800, gh = 108;
    int last = history.back();
    Rgb c = last > 70 ? RED : last > 35 ? AMBER : GREEN;

    FillRect(gx, gy, gw, gh, PANEL);
    for(int i = 1; i <= 3; i++)
        Line(gx, gy + gh * i / 4, gx + gw - 1, gy + gh * i / 4, BORDER, 0.5f);

    int n = int(history.size());
    int prevX = 0, prevY = 0;
    for(int i = 0; i < n; i++) {
        int px = gx + i * (gw - 1) / (n - 1);
        int py = gy + gh - 4 - history[i] * (gh - 24) / MAX_QUEUE;
        if(i > 0) {
            for(int x = prevX; x < px; x++) { // fill under the line
                int y = prevY + (py - prevY) * (x - prevX) / (px - prevX);
                for(int j = y; j < gy + gh; j++)
                    Blend(x, j, c, 0.35f * (1.f - float(j - y) / gh));
            }
            Line(prevX, prevY, px, py, c);
            Line(prevX, prevY + 1, px, py + 1, c);
        }
        prevX = px;
        prevY = py;
    }
    FillCircle(float(prevX), float(prevY), 4.f, c);

    RectOutline(gx, gy, gw, gh, BORDER);
    Text(gx + 10, gy + 8, "QUEUE LENGTH HISTORY", MUTED);
}

// The last eight blocks of the audit ledger.
void Application::DrawLedger() {
    const int bw = 80, bh = 42, gap = 22, y = 660;
    Text(40, 646, "HASH-CHAINED AUDIT LEDGER  #INDEX (BLOCKED) HASH", MUTED);

    for(std::size_t i = 0; i < chain.size(); i++) {
        const AuditBlock &b = chain[i];
        int x = 40 + int(i) * (bw + gap);
        if(i > 0)
            FillRect(x - gap, y + bh / 2, gap, 2, CYAN);
        FillRect(x, y, bw, bh, PANEL);
        RectOutline(x, y, bw, bh, CYAN, 2);
        TextCentered(x + bw / 2, y + 10, "#" + std::to_string(b.index) +
                     " (" + std::to_string(b.blocked) + ")", SKY);
        TextCentered(x + bw / 2, y + 26, Hex4(b.hash), GREEN);
    }
}
