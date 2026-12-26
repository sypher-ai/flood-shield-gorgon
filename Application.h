#pragma once

#include <Gorgon/Graphics/Bitmap.h>
#include <Gorgon/Graphics/Layer.h>
#include <Gorgon/UI/Organizers/Flow.h>
#include <Gorgon/UI/Window.h>
#include <Gorgon/Widgets/Button.h>
#include <Gorgon/Widgets/Layerbox.h>
#include <Gorgon/Widgets/Panel.h>

#include <cstdint>
#include <deque>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace UI = Gorgon::UI;
namespace Widgets = Gorgon::Widgets;

using namespace Gorgon::UI::literals;

struct Rgb {
    int r, g, b;
};

struct Point2 {
    float x, y;
};

// One network request travelling from a source to the server.
struct Packet {
    Point2 pos, vel;
    int sourceId;
    std::string payload;
    std::uint64_t nonce, signature;
    bool isBot;   // used only for colours and statistics, never by the defences
    bool checked; // already passed the defence checkpoint
    std::deque<Point2> trail;
};

struct Spark {
    Point2 pos, vel;
    float life;
    Rgb color;
};

struct Shockwave {
    Point2 center;
    float radius, life;
    Rgb color;
};

// One block of the hash-chained audit ledger.
struct AuditBlock {
    int index, blocked;
    std::uint64_t prevHash, hash;
};

class Application {
public:
    Application(UI::Window &window);

    // Restarts the simulation from its initial state.
    void Run();

    // Called before every frame, delta is in milliseconds.
    void DoFrame(unsigned int delta);

    bool Quit();

    // Draws the canvas bitmap on the layer, scaled to fit.
    void Redraw();

private:
    static constexpr int WIDTH = 880;
    static constexpr int HEIGHT = 720;
    static constexpr int MAX_QUEUE = 100;
    static constexpr int RATE_LIMIT = 12; // requests per source per second
    static constexpr int TICKS = 30;      // simulation ticks per second

    void buildsettingsui();
    void UpdateButtons();

    // Simulation
    void Step();
    void Spawn(bool bot);
    void CheckPacket(Packet &p);
    void AppendBlock(int blocked);
    static std::uint64_t Fnv1a(const std::string &text);
    static std::uint64_t Sign(const Packet &p, const std::string &secret);
    float Random(float from, float to);

    // Raster primitives
    void Blend(int x, int y, Rgb c, float alpha = 1.f);
    void FillRect(int x, int y, int w, int h, Rgb c, float alpha = 1.f);
    void GradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom);
    void RectOutline(int x, int y, int w, int h, Rgb c, int thickness = 1);
    void Line(int x0, int y0, int x1, int y1, Rgb c, float alpha = 1.f);
    void Circle(int cx, int cy, int radius, Rgb c, float alpha = 1.f);
    void FillCircle(float cx, float cy, float radius, Rgb c, float alpha = 1.f);
    void Glow(int cx, int cy, int radius, Rgb c, float strength);
    void Text(int x, int y, const std::string &text, Rgb c, int scale = 1);
    void TextCentered(int cx, int y, const std::string &text, Rgb c, int scale = 1);

    // Scene
    void Render();
    void DrawBackground();
    void DrawHeader();
    void DrawSources();
    void DrawPackets();
    void DrawShield();
    void DrawServer();
    void DrawHistory();
    void DrawLedger();

    // Settings
    bool paused = false, botsOn = false, shieldOn = false,
         limiterOn = false, scaleOn = false;
    float botRate = 0.f, capacity = 50.f;

    // Simulation state
    std::vector<Packet> packets;
    std::vector<Spark> sparks;
    std::vector<Shockwave> waves;
    std::deque<bool> queue; // FIFO, stores "is bot" for statistics only
    std::deque<int> history, admitted;
    std::deque<AuditBlock> chain;
    std::map<int, int> windowCounts;
    std::mt19937 rng;
    std::uint64_t nonce = 1;
    long long legitOk = 0, legitDrop = 0, botOk = 0, botDrop = 0, blocked = 0;
    int pending = 0, admittedNow = 0, ticks = 0;
    float legitAcc = 0.f, botAcc = 0.f, procAcc = 0.f, frameAcc = 0.f;
    float load = 0.f, time = 0.f;

    // User interface
    Widgets::Panel side;
    UI::Organizers::Flow sideorganizer;
    Widgets::Layerbox layerbox;
    Widgets::Button pause, step, bots, botsUp, botsDown, capUp, capDown,
                    shield, limiter, scale, reset;

    Gorgon::Graphics::Layer targetlayer;
    Gorgon::Graphics::Bitmap bitmap;

    UI::Window &window;
};
