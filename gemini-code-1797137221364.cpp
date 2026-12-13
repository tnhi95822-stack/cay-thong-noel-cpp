#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>

const int WIDTH = 900;
const int HEIGHT = 700;
const double PI = 3.14159265358979323846;

struct Color {
    Uint8 r, g, b, a;
};

struct Snowflake {
    float x, y;
    float radius;
    float speedY;
    float swayAmp;
    float swayFreq;
    float phase;
    Uint8 alpha;
};

struct Ornament {
    float x, y;
    int radius;
    Color color;
    float phase;
};

struct Bulb {
    float x, y;
    Color baseColor;
    int index;
};

static const Color BG_TOP = {8, 15, 38, 255};
static const Color BG_BOTTOM = {22, 42, 78, 255};
static const Color TRUNK_COLOR = {92, 54, 28, 255};
static const Color SNOW_COLOR = {245, 250, 255, 255};
static const Color GOLD = {255, 215, 0, 255};
static const Color LIGHT_GOLD = {255, 245, 160, 255};

static const std::vector<Color> GREEN_LAYERS = {
    {20, 120, 55, 255},
    {26, 145, 65, 255},
    {34, 170, 75, 255},
    {42, 190, 85, 255},
};

static const std::vector<Color> ORNAMENT_COLORS = {
    {255, 59, 63, 255},
    {255, 195, 0, 255},
    {64, 196, 255, 255},
    {255, 105, 180, 255},
    {180, 120, 255, 255},
};

static const std::vector<Color> BULB_COLORS = {
    {255, 70, 70, 255},
    {255, 230, 70, 255},
    {70, 230, 255, 255},
    {255, 120, 220, 255},
    {120, 255, 140, 255},
};

int clampInt(int val, int lo, int hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

float randFloat(float minVal, float maxVal) {
    float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return minVal + t * (maxVal - minVal);
}

void drawFilledCircle(SDL_Renderer* renderer, int cx, int cy, int radius, Color col) {
    if (radius <= 0) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<double>(radius * radius - dy * dy)));
        SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void drawFilledTriangle(SDL_Renderer* renderer,
                        float x1, float y1,
                        float x2, float y2,
                        float x3, float y3,
                        Color col) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);

    struct Pt { float x, y; };
    Pt p[3] = {{x1, y1}, {x2, y2}, {x3, y3}};
    if (p[0].y > p[1].y) std::swap(p[0], p[1]);
    if (p[1].y > p[2].y) std::swap(p[1], p[2]);
    if (p[0].y > p[1].y) std::swap(p[0], p[1]);

    int yStart = static_cast<int>(std::ceil(p[0].y));
    int yEnd = static_cast<int>(std::floor(p[2].y));

    for (int y = yStart; y <= yEnd; ++y) {
        float fy = static_cast<float>(y);
        float xa;
        if (std::fabs(p[2].y - p[0].y) < 1e-5f) {
            xa = p[0].x;
        } else {
            xa = p[0].x + ((fy - p[0].y) / (p[2].y - p[0].y)) * (p[2].x - p[0].x);
        }

        float xb;
        if (fy < p[1].y) {
            if (std::fabs(p[1].y - p[0].y) < 1e-5f) xb = p[0].x;
            else xb = p[0].x + ((fy - p[0].y) / (p[1].y - p[0].y)) * (p[1].x - p[0].x);
        } else {
            if (std::fabs(p[2].y - p[1].y) < 1e-5f) xb = p[1].x;
            else xb = p[1].x + ((fy - p[1].y) / (p[2].y - p[1].y)) * (p[2].x - p[1].x);
        }

        if (xa > xb) std::swap(xa, xb);
        SDL_RenderDrawLine(renderer, static_cast<int>(xa), y, static_cast<int>(xb), y);
    }
}

void drawGradientSky(SDL_Renderer* renderer) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    for (int y = 0; y < HEIGHT; ++y) {
        float ratio = static_cast<float>(y) / static_cast<float>(HEIGHT);
        Uint8 r = static_cast<Uint8>(BG_TOP.r * (1.0f - ratio) + BG_BOTTOM.r * ratio);
        Uint8 g = static_cast<Uint8>(BG_TOP.g * (1.0f - ratio) + BG_BOTTOM.g * ratio);
        Uint8 b = static_cast<Uint8>(BG_TOP.b * (1.0f - ratio) + BG_BOTTOM.b * ratio);
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderDrawLine(renderer, 0, y, WIDTH, y);
    }
}

void drawStar(SDL_Renderer* renderer, float cx, float cy,
              float outerR, float innerR, float angleOffset, int glowAlpha) {
    int clampedGlow = clampInt(glowAlpha, 0, 255);
    drawFilledCircle(renderer, static_cast<int>(cx), static_cast<int>(cy),
                     static_cast<int>(outerR * 2.1f),
                     {LIGHT_GOLD.r, LIGHT_GOLD.g, LIGHT_GOLD.b, static_cast<Uint8>(clampedGlow / 4)});
    drawFilledCircle(renderer, static_cast<int>(cx), static_cast<int>(cy),
                     static_cast<int>(outerR * 1.35f),
                     {LIGHT_GOLD.r, LIGHT_GOLD.g, LIGHT_GOLD.b, static_cast<Uint8>(clampedGlow / 2)});

    struct Pt { float x, y; };
    Pt pts[10];
    for (int i = 0; i < 10; ++i) {
        float r = (i % 2 == 0) ? outerR : innerR;
        double theta = angleOffset + i * PI / 5.0 - PI / 2.0;
        pts[i].x = cx + r * static_cast<float>(std::cos(theta));
        pts[i].y = cy + r * static_cast<float>(std::sin(theta));
    }

    for (int i = 0; i < 10; ++i) {
        int next = (i + 1) % 10;
        drawFilledTriangle(renderer, cx, cy, pts[i].x, pts[i].y, pts[next].x, pts[next].y, GOLD);
    }

    SDL_SetRenderDrawColor(renderer, LIGHT_GOLD.r, LIGHT_GOLD.g, LIGHT_GOLD.b, 255);
    for (int i = 0; i < 10; ++i) {
        int next = (i + 1) % 10;
        SDL_RenderDrawLine(renderer,
                           static_cast<int>(pts[i].x), static_cast<int>(pts[i].y),
                           static_cast<int>(pts[next].x), static_cast<int>(pts[next].y));
    }
}

void resetSnowflake(Snowflake& s, bool initial) {
    s.x = randFloat(0.0f, static_cast<float>(WIDTH));
    s.y = initial ? randFloat(-static_cast<float>(HEIGHT), 0.0f) : randFloat(-30.0f, -5.0f);
    s.radius = randFloat(2.0f, 5.5f);
    s.speedY = randFloat(1.0f, 3.2f);
    s.swayAmp = randFloat(0.6f, 2.0f);
    s.swayFreq = randFloat(0.01f, 0.03f);
    s.phase = randFloat(0.0f, static_cast<float>(2.0 * PI));
    s.alpha = static_cast<Uint8>(std::rand() % 106 + 140);
}

void updateSnowflake(Snowflake& s, int tick) {
    s.y += s.speedY;
    s.x += static_cast<float>(std::sin(tick * s.swayFreq + s.phase)) * s.swayAmp * 0.4f;
    if (s.y > HEIGHT + 10.0f) {
        resetSnowflake(s, false);
    }
    if (s.x < -10.0f) {
        s.x = WIDTH + 10.0f;
    } else if (s.x > WIDTH + 10.0f) {
        s.x = -10.0f;
    }
}

void buildDecorations(float centerX, float topY, float treeHeight, float baseHalfWidth,
                      std::vector<Ornament>& ornaments, std::vector<Bulb>& bulbs) {
    ornaments.clear();
    bulbs.clear();

    for (int i = 0; i < 30; ++i) {
        float t = randFloat(0.18f, 0.94f);
        float y = topY + t * treeHeight;
        float maxW = t * baseHalfWidth * 0.85f;
        float x = centerX + randFloat(-maxW, maxW);
        Color col = ORNAMENT_COLORS[std::rand() % ORNAMENT_COLORS.size()];
        int rad = std::rand() % 5 + 7;
        ornaments.push_back({x, y, rad, col, randFloat(0.0f, static_cast<float>(2.0 * PI))});
    }

    const int numBulbs = 56;
    for (int i = 0; i < numBulbs; ++i) {
        float t = 0.12f + (static_cast<float>(i) / (numBulbs - 1)) * 0.84f;
        float y = topY + t * treeHeight;
        float wave = static_cast<float>(std::sin(i * 0.65)) * 0.82f;
        float x = centerX + wave * (t * baseHalfWidth);
        Color col = BULB_COLORS[i % BULB_COLORS.size()];
        bulbs.push_back({x, y, col, i});
    }
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    SDL_SetMainReady();
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("Loi khoi tao SDL2: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Cay Thong Noel Chuyen Dong - Dev-C++ SDL2",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIDTH,
        HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        SDL_Log("Loi tao cua so: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }

    const float centerX = WIDTH / 2.0f;
    const float topY = 125.0f;
    const float treeHeight = 430.0f;
    const float baseHalfWidth = 215.0f;

    std::vector<Snowflake> snowflakes(110);
    for (size_t i = 0; i < snowflakes.size(); ++i) {
        resetSnowflake(snowflakes[i], true);
    }

    std::vector<Ornament> ornaments;
    std::vector<Bulb> bulbs;
    buildDecorations(centerX, topY, treeHeight, baseHalfWidth, ornaments, bulbs);

    bool running = true;
    int tick = 0;

    while (running) {
        Uint32 frameStart = SDL_GetTicks();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            }
        }

        ++tick;
        drawGradientSky(renderer);

        for (int i = 0; i < 25; ++i) {
            int sx = (i * 197 + 53) % WIDTH;
            int sy = (i * 89 + 27) % (HEIGHT / 2);
            double twinkle = 120.0 + 120.0 * std::sin(tick * 0.05 + i);
            int r = (twinkle < 180.0) ? 1 : 2;
            drawFilledCircle(renderer, sx, sy, r, {255, 255, 220, 230});
        }

        int trunkW = 64;
        int trunkH = 72;
        SDL_Rect trunkRect = {
            static_cast<int>(centerX) - trunkW / 2,
            static_cast<int>(topY + treeHeight) - 15,
            trunkW,
            trunkH
        };
        SDL_SetRenderDrawColor(renderer, TRUNK_COLOR.r, TRUNK_COLOR.g, TRUNK_COLOR.b, 255);
        SDL_RenderFillRect(renderer, &trunkRect);

        const int numLayers = 4;
        for (int layer = 0; layer < numLayers; ++layer) {
            float sway = static_cast<float>(std::sin(tick * 0.03 + layer * 0.5)) * 3.5f;
            float progressStart = static_cast<float>(layer) / numLayers;
            float progressEnd = static_cast<float>(layer + 1.25f) / numLayers;

            float layerTopY = topY + progressStart * treeHeight * 0.92f;
            float layerBotY = topY + progressEnd * treeHeight * 0.92f;
            float halfW = (static_cast<float>(layer + 1) / numLayers) * baseHalfWidth;

            float tipX = centerX + sway;
            float leftX = centerX - halfW + sway;
            float rightX = centerX + halfW + sway;

            drawFilledTriangle(renderer, tipX, layerTopY, leftX, layerBotY, rightX, layerBotY,
                               GREEN_LAYERS[layer % GREEN_LAYERS.size()]);

            SDL_SetRenderDrawColor(renderer, 220, 240, 235, 255);
            SDL_RenderDrawLine(renderer, static_cast<int>(tipX), static_cast<int>(layerTopY),
                               static_cast<int>(leftX), static_cast<int>(layerBotY));
            SDL_RenderDrawLine(renderer, static_cast<int>(tipX), static_cast<int>(layerTopY),
                               static_cast<int>(rightX), static_cast<int>(layerBotY));
        }

        for (size_t i = 0; i < ornaments.size(); ++i) {
            const Ornament& orn = ornaments[i];
            float swing = static_cast<float>(std::sin(tick * 0.04 + orn.phase)) * 2.5f;
            int ox = static_cast<int>(orn.x + swing);
            int oy = static_cast<int>(orn.y);
            drawFilledCircle(renderer, ox, oy, orn.radius, orn.color);

            int hlR = std::max(2, orn.radius / 4);
            drawFilledCircle(renderer,
                             static_cast<int>(ox - orn.radius * 0.3f),
                             static_cast<int>(oy - orn.radius * 0.3f),
                             hlR,
                             {255, 255, 255, 220});
        }

        for (size_t i = 0; i < bulbs.size(); ++i) {
            const Bulb& b = bulbs[i];
            double phase = tick * 0.12 + b.index * 0.7;
            double brightness = 0.45 + 0.55 * std::sin(phase);
            Color shifted = BULB_COLORS[(b.index + tick / 25) % BULB_COLORS.size()];

            Uint8 r = static_cast<Uint8>(shifted.r * brightness);
            Uint8 g = static_cast<Uint8>(shifted.g * brightness);
            Uint8 bl = static_cast<Uint8>(shifted.b * brightness);
            Uint8 glowA = static_cast<Uint8>(clampInt(static_cast<int>(90.0 * brightness), 0, 255));

            drawFilledCircle(renderer, static_cast<int>(b.x), static_cast<int>(b.y), 11, {r, g, bl, glowA});
            drawFilledCircle(renderer, static_cast<int>(b.x), static_cast<int>(b.y), 5, {r, g, bl, 255});
        }

        float starAngle = static_cast<float>(std::sin(tick * 0.03)) * 0.25f;
        int starGlow = static_cast<int>(150.0 + 80.0 * std::sin(tick * 0.08));
        drawStar(renderer, centerX, topY - 12.0f, 28.0f, 12.0f, starAngle, starGlow);

        int snowGroundY = HEIGHT - 55;
        SDL_Rect snowBase = {0, snowGroundY, WIDTH, 60};
        SDL_SetRenderDrawColor(renderer, SNOW_COLOR.r, SNOW_COLOR.g, SNOW_COLOR.b, 255);
        SDL_RenderFillRect(renderer, &snowBase);
        for (int x = 0; x <= WIDTH + 80; x += 80) {
            drawFilledCircle(renderer, x, snowGroundY, 35, SNOW_COLOR);
        }

        for (size_t i = 0; i < snowflakes.size(); ++i) {
            Snowflake& flake = snowflakes[i];
            updateSnowflake(flake, tick);
            drawFilledCircle(renderer,
                             static_cast<int>(flake.x),
                             static_cast<int>(flake.y),
                             static_cast<int>(flake.radius),
                             {SNOW_COLOR.r, SNOW_COLOR.g, SNOW_COLOR.b, flake.alpha});
        }

        SDL_RenderPresent(renderer);

        Uint32 elapsed = SDL_GetTicks() - frameStart;
        if (elapsed < 16) {
            SDL_Delay(16 - elapsed);
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}