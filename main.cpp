// =====================================================================
// Flood Escape - Expanded Cartoon 2D Edition (15x15 Map + Sound FX)
// C++ / OpenGL / FreeGLUT / WinMM Procedural Audio
//
// Features:
//  1. 15 x 15 grid map with complex branching roads, cartoon houses,
//     animated flood water, and an elevated cartoonized flood shelter.
//  2. Random valid player spawn position on every new game / restart.
//  3. Overhead 1-second contextual signs (No-Move sign & Danger sign).
//  4. Navbar Status Indicators:
//     - SAFE LEVEL (MAXIMUM inside shelter, PROXIMITY SAFE when horizontal
//       with shelter, else HIGH / MEDIUM / LOW / FAR based on steps)
//     - DANGER LEVEL (HIGH / MEDIUM / LOW / NEUTRAL based on flood steps)
//  5. Pause / Resume ('P', top-bar P button, or clickable PAUSED prompt)
//     & Toggleable Info Panel (Play button) rendered ON TOP of PAUSED.
//  6. BFS (Breadth-First Search) computes the shortest safe path in real time.
//  7. Relatable procedural sound effects (no external .wav files needed)
//     with 'M' key Mute / Unmute toggle.
//  8. Presentation-ready window: DPI-aware, sized to fit any screen,
//     aspect ratio kept on resize, 'F' key fullscreen with larger text.
//
// Controls: Arrow keys = move | P = pause | M = mute | R = restart
//           F = fullscreen | Esc = quit
// =====================================================================

#include <windows.h>
#include <mmsystem.h>
#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <queue>
#include <utility>
#include <vector>
using namespace std;

const float PI = 3.14159265f;

// ---------------------------------------------------------------------
// PROCEDURAL IN-MEMORY SOUND ENGINE (NO EXTERNAL .WAV FILES REQUIRED)
// ---------------------------------------------------------------------
bool soundMuted = false;

vector<unsigned char> wavStep;
vector<unsigned char> wavBlocked;
vector<unsigned char> wavDanger;
vector<unsigned char> wavFlood;
vector<unsigned char> wavClick;
vector<unsigned char> wavWin;
vector<unsigned char> wavLose;

enum GameSound
{
    SND_STEP,
    SND_BLOCKED,
    SND_DANGER,
    SND_FLOOD,
    SND_CLICK,
    SND_WIN,
    SND_LOSE
};

void appendU32(vector<unsigned char>& buf, unsigned int v)
{
    buf.push_back((unsigned char)(v & 0xFF));
    buf.push_back((unsigned char)((v >> 8) & 0xFF));
    buf.push_back((unsigned char)((v >> 16) & 0xFF));
    buf.push_back((unsigned char)((v >> 24) & 0xFF));
}

void appendU16(vector<unsigned char>& buf, unsigned short v)
{
    buf.push_back((unsigned char)(v & 0xFF));
    buf.push_back((unsigned char)((v >> 8) & 0xFF));
}

// Synthesize a 16-bit mono 22050Hz WAV buffer from frequency segments
vector<unsigned char> buildWav(const vector<float>& freqs, const vector<float>& durs, float volume, int waveType)
{
    const int sampleRate = 22050;
    vector<short> samples;

    for (size_t seg = 0; seg < freqs.size(); seg++)
    {
        int count = (int)(sampleRate * durs[seg]);
        float f = freqs[seg];
        for (int i = 0; i < count; i++)
        {
            float t = (float)i / sampleRate;
            float progress = (float)i / (float)count;

            // Smooth attack & decay envelope to prevent clicking
            float env = 1.0f;
            if (progress < 0.08f) env = progress / 0.08f;
            else env = powf(1.0f - progress, 1.3f);

            float s = 0.0f;
            if (f > 0.0f)
            {
                float phase = 2.0f * PI * f * t;
                if (waveType == 0)
                {
                    // Soft sine wave
                    s = sinf(phase);
                }
                else if (waveType == 1)
                {
                    // Triangle / mellow chime
                    s = (2.0f / PI) * asinf(sinf(phase));
                }
                else if (waveType == 2)
                {
                    // Softened square buzz (for blocked/warning)
                    s = (sinf(phase) >= 0.0f ? 0.65f : -0.65f) + 0.35f * sinf(phase);
                }
                else
                {
                    // Water rumble (low wave + pseudo-noise)
                    float noise = ((rand() % 2000) / 1000.0f - 1.0f) * 0.35f;
                    s = 0.65f * sinf(phase) + noise;
                }
            }
            short val = (short)(s * env * volume * 32767.0f);
            samples.push_back(val);
        }
    }

    unsigned int dataBytes = (unsigned int)(samples.size() * 2);
    vector<unsigned char> wav;
    wav.reserve(44 + dataBytes);

    // RIFF header
    wav.push_back('R');
    wav.push_back('I');
    wav.push_back('F');
    wav.push_back('F');
    appendU32(wav, 36 + dataBytes);
    wav.push_back('W');
    wav.push_back('A');
    wav.push_back('V');
    wav.push_back('E');

    // fmt chunk
    wav.push_back('f');
    wav.push_back('m');
    wav.push_back('t');
    wav.push_back(' ');
    appendU32(wav, 16);
    appendU16(wav, 1);              // PCM
    appendU16(wav, 1);              // Mono
    appendU32(wav, sampleRate);
    appendU32(wav, sampleRate * 2); // Byte rate
    appendU16(wav, 2);              // Block align
    appendU16(wav, 16);             // Bits per sample

    // data chunk
    wav.push_back('d');
    wav.push_back('a');
    wav.push_back('t');
    wav.push_back('a');
    appendU32(wav, dataBytes);
    for (size_t i = 0; i < samples.size(); i++)
    {
        appendU16(wav, (unsigned short)samples[i]);
    }
    return wav;
}

void initSounds()
{
    // 1. Footstep: short crisp pop
    wavStep = buildWav({320.0f, 440.0f}, {0.025f, 0.030f}, 0.25f, 1);

    // 2. Blocked (No-Move sign): low double-thud
    wavBlocked = buildWav({155.0f, 0.0f, 125.0f}, {0.065f, 0.025f, 0.085f}, 0.35f, 2);

    // 3. Danger (moving toward flood): urgent two-tone chirp
    wavDanger = buildWav({760.0f, 540.0f}, {0.075f, 0.095f}, 0.35f, 2);

    // 4. Flood rising: low water surge
    wavFlood = buildWav({115.0f, 92.0f, 78.0f}, {0.10f, 0.12f, 0.14f}, 0.32f, 3);

    // 5. UI Button click
    wavClick = buildWav({620.0f, 840.0f}, {0.02f, 0.025f}, 0.25f, 0);

    // 6. Victory fanfare (YOU ESCAPED!)
    wavWin = buildWav({523.25f, 659.25f, 783.99f, 1046.50f}, {0.09f, 0.09f, 0.09f, 0.28f}, 0.40f, 1);

    // 7. Game Over descending sad tones
    wavLose = buildWav({392.00f, 349.23f, 311.13f, 261.63f}, {0.13f, 0.13f, 0.13f, 0.32f}, 0.38f, 2);
}

void playGameSound(GameSound snd)
{
    if (soundMuted) return;
    const vector<unsigned char>* target = NULL;
    switch (snd)
    {
    case SND_STEP:
        target = &wavStep;
        break;
    case SND_BLOCKED:
        target = &wavBlocked;
        break;
    case SND_DANGER:
        target = &wavDanger;
        break;
    case SND_FLOOD:
        target = &wavFlood;
        break;
    case SND_CLICK:
        target = &wavClick;
        break;
    case SND_WIN:
        target = &wavWin;
        break;
    case SND_LOSE:
        target = &wavLose;
        break;
    }
    if (target && !target->empty())
    {
        PlaySoundA((LPCSTR)target->data(), NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
}

// ---------------------------------------------------------------------
// SETTINGS AND GLOBAL DATA
// ---------------------------------------------------------------------
const int N = 15;           // 15 x 15 grid
const int RISE_SEC = 5;     // flood rises every 5 seconds

const float WORLD_W = 15.0f;
const float WORLD_H = 16.2f;

// cell types
const int GROUND = 0, HOUSE = 1, ROAD = 2, SHELTER = 4;

// Complex 15x15 map written top-to-bottom (row 0 = top, y = 14)
int layout[N][N] =
{
    {0,0,0,0,0,0,0,0,0,0,0,0,4,0,0},
    {0,1,2,2,2,2,2,2,2,1,1,0,2,0,0},
    {0,1,2,0,1,1,0,2,0,1,1,0,2,1,0},
    {0,0,2,0,1,1,0,2,2,2,2,2,2,1,0},
    {2,2,2,2,2,0,0,2,0,0,1,0,2,0,0},
    {0,1,0,1,2,0,1,2,0,1,1,0,2,2,2},
    {0,1,0,1,2,2,2,2,2,2,0,0,1,0,2},
    {0,0,0,0,2,0,1,0,0,2,1,1,1,0,2},
    {2,2,2,2,2,0,1,1,0,2,2,2,2,2,2},
    {0,1,2,0,0,0,0,0,0,2,0,1,1,0,0},
    {0,1,2,1,1,2,2,2,2,2,0,1,1,0,0},
    {0,0,2,1,1,2,0,1,0,2,0,0,0,0,0},
    {0,2,2,2,2,2,0,1,0,2,2,2,2,2,0},
    {0,1,1,0,2,0,0,0,0,0,1,1,0,2,0},
    {0,1,1,0,2,2,2,2,2,0,1,1,0,2,0}
};

int  cellType[N][N];
bool flooded[N][N];
bool onPath[N][N];

int  playerX, playerY;
int  lastSpawnX = -1, lastSpawnY = -1;
const int shelterX = 12, shelterY = 14;

int  waterLevel;
int  secondsLeft;
int  moves;
int  pathLen;
bool pathFound;
int  state;             // 0 = playing, 1 = escaped, 2 = game over
bool isPaused = false;

float animTime = 0.0f;

// Overhead 1-second character sign
// 0 = none, 1 = blocked ("not move"), 2 = moving toward flood ("danger")
int   overheadSign = 0;
float signTimer    = 0.0f;

// Top-bar buttons (smaller than 1.0x1.0 house)
bool showSidePanel = false;
const float btnSize   = 0.72f;
const float pauseBtnX = 13.10f, pauseBtnY = 15.24f;  // Pause ('P') button
const float btnX      = 14.00f, btnY      = 15.24f;  // Play / Info Panel button

// Dynamic clickable button bounds (centered with equal left/right padding)
float restartBoxX = 4.60f, restartBoxY = 6.28f, restartBoxW = 5.80f, restartBoxH = 0.65f;
float resumeBoxX  = 3.80f, resumeBoxY  = 6.68f, resumeBoxW  = 7.40f, resumeBoxH  = 0.65f;

// Viewport (letterboxed so the map never stretches when the window is resized)
const int BASE_WIN_W = 780, BASE_WIN_H = 840;   // original design size
int   vpX = 0, vpY = 0, vpW = BASE_WIN_W, vpH = BASE_WIN_H;
float uiScale = 1.0f;                           // vpH / BASE_WIN_H
bool  isFullscreen = false;
int   savedWinW = BASE_WIN_W, savedWinH = BASE_WIN_H;

// ---------------------------------------------------------------------
// GAME LOGIC
// ---------------------------------------------------------------------

void updateFlood()
{
    for (int y = 0; y < waterLevel; y++)
        for (int x = 0; x < N; x++)
            if (cellType[x][y] != SHELTER)
                flooded[x][y] = true;
}

// BFS (Breadth-First Search) for shortest safe path
void findPath()
{
    memset(onPath, 0, sizeof(onPath));
    pathFound = false;
    pathLen = 0;

    bool visited[N][N];
    int  dist[N][N];
    int  parX[N][N], parY[N][N];
    memset(visited, 0, sizeof(visited));

    queue< pair<int,int> > q;
    q.push(make_pair(playerX, playerY));
    visited[playerX][playerY] = true;
    dist[playerX][playerY] = 0;

    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};

    while (!q.empty())
    {
        pair<int,int> cur = q.front();
        q.pop();
        for (int i = 0; i < 4; i++)
        {
            int nx = cur.first  + dx[i];
            int ny = cur.second + dy[i];
            if (nx < 0 || ny < 0 || nx >= N || ny >= N) continue;
            if (visited[nx][ny]) continue;
            if (flooded[nx][ny]) continue;
            if (cellType[nx][ny] == HOUSE) continue;
            visited[nx][ny] = true;
            dist[nx][ny] = dist[cur.first][cur.second] + 1;
            parX[nx][ny] = cur.first;
            parY[nx][ny] = cur.second;
            q.push(make_pair(nx, ny));
        }
    }

    if (visited[shelterX][shelterY])
    {
        pathFound = true;
        pathLen = dist[shelterX][shelterY];
        int x = shelterX, y = shelterY;
        while (!(x == playerX && y == playerY))
        {
            onPath[x][y] = true;
            int px = parX[x][y], py = parY[x][y];
            x = px;
            y = py;
        }
    }
}

void initGame()
{
    for (int r = 0; r < N; r++)
        for (int x = 0; x < N; x++)
            cellType[x][N - 1 - r] = layout[r][x];

    memset(flooded, 0, sizeof(flooded));
    waterLevel = 1;
    secondsLeft = RISE_SEC;
    moves = 0;
    state = 0;
    isPaused = false;
    overheadSign = 0;
    signTimer = 0.0f;
    updateFlood();

    // Collect valid random spawn positions in lower-to-mid rows (y = 1..6)
    vector< pair<int,int> > candidates;
    for (int y = 1; y <= 6; y++)
    {
        for (int x = 0; x < N; x++)
        {
            if (cellType[x][y] != HOUSE && !flooded[x][y] &&
                    !(x == shelterX && y == shelterY) &&
                    !(x == lastSpawnX && y == lastSpawnY))
            {
                candidates.push_back(make_pair(x, y));
            }
        }
    }

    if (!candidates.empty())
    {
        for (int tries = 0; tries < 30; tries++)
        {
            int idx = rand() % candidates.size();
            playerX = candidates[idx].first;
            playerY = candidates[idx].second;
            findPath();
            if (pathFound) break;
        }
    }
    else
    {
        playerX = 2;
        playerY = 2;
        findPath();
    }

    lastSpawnX = playerX;
    lastSpawnY = playerY;
}

void riseWater()
{
    if (waterLevel < N - 1)
    {
        waterLevel++;
        updateFlood();
    }
    if (flooded[playerX][playerY])
    {
        state = 2;
        playGameSound(SND_LOSE);
    }
    else
    {
        playGameSound(SND_FLOOD);
    }
    findPath();
}

void tick(int v)
{
    if (state == 0 && !isPaused)
    {
        secondsLeft--;
        if (secondsLeft <= 0)
        {
            riseWater();
            secondsLeft = RISE_SEC;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(1000, tick, 0);
}

void animTick(int v)
{
    if (!isPaused || state != 0)
    {
        animTime += 0.05f;
        if (signTimer > 0.0f)
        {
            signTimer -= 0.05f;
            if (signTimer <= 0.0f)
            {
                signTimer = 0.0f;
                overheadSign = 0;
            }
        }
    }
    glutPostRedisplay();
    glutTimerFunc(50, animTick, 0);
}

void movePlayer(int dx, int dy)
{
    if (state != 0 || isPaused) return;
    int nx = playerX + dx, ny = playerY + dy;

    // Blocked by map edge or house -> show "not move" sign + blocked sound
    if (nx < 0 || ny < 0 || nx >= N || ny >= N || cellType[nx][ny] == HOUSE)
    {
        overheadSign = 1;
        signTimer = 1.0f;
        playGameSound(SND_BLOCKED);
        return;
    }

    playerX = nx;
    playerY = ny;
    moves++;

    if (flooded[nx][ny])
    {
        state = 2;
        playGameSound(SND_LOSE);
    }
    else if (nx == shelterX && ny == shelterY)
    {
        state = 1;
        playGameSound(SND_WIN);
    }
    else if (dy < 0)
    {
        // Moving downward (toward the flood) -> show "danger" sign + warning sound
        overheadSign = 2;
        signTimer = 1.0f;
        playGameSound(SND_DANGER);
    }
    else
    {
        playGameSound(SND_STEP);
    }

    findPath();
}

// ---------------------------------------------------------------------
// BASIC DRAWING PRIMITIVES & CENTERED TEXT HELPERS
// ---------------------------------------------------------------------

void drawRect(float x, float y, float w, float h, float r, float g, float b, float a = 1.0f)
{
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x,     y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x,     y + h);
    glEnd();
}

void drawRectOutline(float x, float y, float w, float h, float r, float g, float b, float lw = 1.4f)
{
    glLineWidth(lw);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x,     y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x,     y + h);
    glEnd();
}

void drawCircle(float cx, float cy, float rad, float r, float g, float b, float a = 1.0f, int segs = 18)
{
    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segs; i++)
    {
        float ang = 2.0f * PI * i / segs;
        glVertex2f(cx + cos(ang) * rad, cy + sin(ang) * rad);
    }
    glEnd();
}

void drawCircleOutline(float cx, float cy, float rad, float r, float g, float b, float lw = 1.4f, int segs = 18)
{
    glLineWidth(lw);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segs; i++)
    {
        float ang = 2.0f * PI * i / segs;
        glVertex2f(cx + cos(ang) * rad, cy + sin(ang) * rad);
    }
    glEnd();
}

// Bitmap fonts have a fixed pixel size, so on a big (fullscreen / projector)
// window we switch to the next larger GLUT font to keep text readable.
void* scaledFont(void* font)
{
    if (uiScale < 1.25f) return font;
    if (font == GLUT_BITMAP_HELVETICA_10) return GLUT_BITMAP_HELVETICA_12;
    if (font == GLUT_BITMAP_HELVETICA_12) return GLUT_BITMAP_HELVETICA_18;
    if (font == GLUT_BITMAP_HELVETICA_18) return GLUT_BITMAP_TIMES_ROMAN_24;
    return font;
}

void drawText(float x, float y, const char* s, void* font)
{
    font = scaledFont(font);
    glRasterPos2f(x, y);
    for (; *s; s++) glutBitmapCharacter(font, *s);
}

float textWorldWidth(const char* s, void* font)
{
    font = scaledFont(font);
    int pxW = glutBitmapLength(font, (const unsigned char*)s);
    return (float)pxW / (float)(vpW > 0 ? vpW : BASE_WIN_W) * WORLD_W;
}

void drawCenteredText(float cx, float y, const char* s, void* font)
{
    float w = textWorldWidth(s, font);
    drawText(cx - w * 0.5f, y, s, font);
}

// ---------------------------------------------------------------------
// CARTOONIZED TILE & OBJECT RENDERERS
// ---------------------------------------------------------------------

void drawGroundTile(int x, int y)
{
    bool alt = ((x + y) % 2 == 0);
    if (alt) drawRect(x, y, 1.0f, 1.0f, 0.36f, 0.72f, 0.32f);
    else     drawRect(x, y, 1.0f, 1.0f, 0.33f, 0.68f, 0.29f);

    int seed = (x * 17 + y * 31) % 8;
    glLineWidth(1.3f);
    glColor3f(0.22f, 0.52f, 0.18f);
    if (seed == 1 || seed == 4)
    {
        float gx = x + 0.25f, gy = y + 0.25f;
        glBegin(GL_LINES);
        glVertex2f(gx, gy);
        glVertex2f(gx - 0.06f, gy + 0.12f);
        glVertex2f(gx, gy);
        glVertex2f(gx,         gy + 0.14f);
        glVertex2f(gx, gy);
        glVertex2f(gx + 0.06f, gy + 0.11f);
        glEnd();
    }
    if (seed == 2 || seed == 5)
    {
        float gx = x + 0.72f, gy = y + 0.68f;
        glBegin(GL_LINES);
        glVertex2f(gx, gy);
        glVertex2f(gx - 0.05f, gy + 0.10f);
        glVertex2f(gx, gy);
        glVertex2f(gx + 0.05f, gy + 0.10f);
        glEnd();
    }
    if (seed == 3)
    {
        drawCircle(x + 0.24f, y + 0.74f, 0.09f, 0.18f, 0.50f, 0.18f);
        drawCircle(x + 0.32f, y + 0.76f, 0.08f, 0.22f, 0.58f, 0.20f);
    }
    if (seed == 6)
    {
        drawCircle(x + 0.75f, y + 0.25f, 0.045f, 1.0f, 0.92f, 0.25f);
        drawCircle(x + 0.75f, y + 0.25f, 0.02f,  0.95f, 0.55f, 0.1f);
    }
}

bool isRoadOrShelter(int x, int y)
{
    if (x < 0 || y < 0 || x >= N || y >= N) return false;
    return (cellType[x][y] == ROAD || cellType[x][y] == SHELTER);
}

void drawRoadTile(int x, int y)
{
    drawRect(x, y, 1.0f, 1.0f, 0.68f, 0.68f, 0.66f);
    drawRect(x + 0.06f, y + 0.06f, 0.88f, 0.88f, 0.30f, 0.32f, 0.36f);

    bool left  = isRoadOrShelter(x - 1, y);
    bool right = isRoadOrShelter(x + 1, y);
    bool up    = isRoadOrShelter(x, y + 1);
    bool down  = isRoadOrShelter(x, y - 1);

    if (left)  drawRect(x,         y + 0.06f, 0.08f, 0.88f, 0.30f, 0.32f, 0.36f);
    if (right) drawRect(x + 0.92f, y + 0.06f, 0.08f, 0.88f, 0.30f, 0.32f, 0.36f);
    if (down)  drawRect(x + 0.06f, y,         0.88f, 0.08f, 0.30f, 0.32f, 0.36f);
    if (up)    drawRect(x + 0.06f, y + 0.92f, 0.88f, 0.08f, 0.30f, 0.32f, 0.36f);

    float mr = 0.98f, mg = 0.84f, mb = 0.22f;
    if ((left || right) && !(up || down))
    {
        drawRect(x + 0.12f, y + 0.47f, 0.28f, 0.06f, mr, mg, mb);
        drawRect(x + 0.60f, y + 0.47f, 0.28f, 0.06f, mr, mg, mb);
    }
    else if ((up || down) && !(left || right))
    {
        drawRect(x + 0.47f, y + 0.12f, 0.06f, 0.28f, mr, mg, mb);
        drawRect(x + 0.47f, y + 0.60f, 0.06f, 0.28f, mr, mg, mb);
    }
    else
    {
        drawRect(x + 0.45f, y + 0.45f, 0.10f, 0.10f, mr, mg, mb);
        if (left)  drawRect(x + 0.08f, y + 0.47f, 0.22f, 0.06f, mr, mg, mb);
        if (right) drawRect(x + 0.70f, y + 0.47f, 0.22f, 0.06f, mr, mg, mb);
        if (down)  drawRect(x + 0.47f, y + 0.08f, 0.06f, 0.22f, mr, mg, mb);
        if (up)    drawRect(x + 0.47f, y + 0.70f, 0.06f, 0.22f, mr, mg, mb);
    }
}

void drawHouseTile(int x, int y)
{
    drawGroundTile(x, y);
    drawRect(x + 0.14f, y + 0.06f, 0.78f, 0.14f, 0.0f, 0.0f, 0.0f, 0.22f);

    bool altRoof = ((x + y) % 2 == 0);
    float rr = altRoof ? 0.82f : 0.72f;
    float rg = altRoof ? 0.26f : 0.34f;
    float rb = altRoof ? 0.22f : 0.20f;

    drawRect(x + 0.66f, y + 0.66f, 0.12f, 0.22f, 0.55f, 0.25f, 0.20f);
    drawRectOutline(x + 0.66f, y + 0.66f, 0.12f, 0.22f, 0.15f, 0.1f, 0.1f, 1.1f);

    drawRect(x + 0.14f, y + 0.12f, 0.72f, 0.44f, 0.96f, 0.90f, 0.78f);
    drawRectOutline(x + 0.14f, y + 0.12f, 0.72f, 0.44f, 0.20f, 0.15f, 0.12f, 1.4f);

    drawRect(x + 0.42f, y + 0.12f, 0.16f, 0.26f, 0.52f, 0.30f, 0.16f);
    drawRectOutline(x + 0.42f, y + 0.12f, 0.16f, 0.26f, 0.20f, 0.12f, 0.08f, 1.1f);
    drawCircle(x + 0.54f, y + 0.24f, 0.02f, 0.98f, 0.85f, 0.2f);

    float wx[2] = { x + 0.20f, x + 0.64f };
    for (int i = 0; i < 2; i++)
    {
        drawRect(wx[i], y + 0.26f, 0.16f, 0.16f, 0.58f, 0.84f, 0.96f);
        drawRectOutline(wx[i], y + 0.26f, 0.16f, 0.16f, 0.20f, 0.15f, 0.12f, 1.1f);
        glLineWidth(1.0f);
        glColor3f(0.25f, 0.20f, 0.18f);
        glBegin(GL_LINES);
        glVertex2f(wx[i] + 0.08f, y + 0.26f);
        glVertex2f(wx[i] + 0.08f, y + 0.42f);
        glVertex2f(wx[i],         y + 0.34f);
        glVertex2f(wx[i] + 0.16f, y + 0.34f);
        glEnd();
    }

    glColor3f(rr, rg, rb);
    glBegin(GL_TRIANGLES);
    glVertex2f(x + 0.06f, y + 0.55f);
    glVertex2f(x + 0.94f, y + 0.55f);
    glVertex2f(x + 0.50f, y + 0.92f);
    glEnd();
    glLineWidth(1.6f);
    glColor3f(0.18f, 0.10f, 0.08f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x + 0.06f, y + 0.55f);
    glVertex2f(x + 0.94f, y + 0.55f);
    glVertex2f(x + 0.50f, y + 0.92f);
    glEnd();
}

void drawShelterTile(int x, int y)
{
    drawRect(x, y, 1.0f, 1.0f, 0.78f, 0.80f, 0.76f);
    drawRectOutline(x + 0.02f, y + 0.02f, 0.96f, 0.96f, 1.0f, 0.82f, 0.12f, 2.2f);

    drawRect(x + 0.14f, y + 0.06f, 0.76f, 0.18f, 0.22f, 0.24f, 0.28f, 0.85f);

    float px[4] = { x + 0.18f, x + 0.38f, x + 0.58f, x + 0.78f };
    for (int i = 0; i < 4; i++)
    {
        drawRect(px[i], y + 0.06f, 0.07f, 0.20f, 0.76f, 0.78f, 0.82f);
        drawRectOutline(px[i], y + 0.06f, 0.07f, 0.20f, 0.20f, 0.22f, 0.26f, 1.0f);
    }

    for (int s = 0; s < 4; s++)
    {
        float sx = x + 0.05f + s * 0.03f;
        float sy = y + 0.06f + s * 0.05f;
        drawRect(sx, sy, 0.12f, 0.05f, 0.68f, 0.70f, 0.74f);
        drawRectOutline(sx, sy, 0.12f, 0.05f, 0.22f, 0.24f, 0.28f, 0.9f);
    }

    drawRect(x + 0.10f, y + 0.24f, 0.82f, 0.06f, 0.60f, 0.64f, 0.70f);
    drawRectOutline(x + 0.10f, y + 0.24f, 0.82f, 0.06f, 0.18f, 0.20f, 0.25f, 1.1f);

    drawRect(x + 0.14f, y + 0.30f, 0.74f, 0.44f, 0.98f, 0.96f, 0.90f);
    drawRectOutline(x + 0.14f, y + 0.30f, 0.74f, 0.44f, 0.15f, 0.18f, 0.24f, 1.5f);

    drawRect(x + 0.12f, y + 0.50f, 0.78f, 0.04f, 0.20f, 0.52f, 0.78f);
    glLineWidth(1.0f);
    glColor3f(0.25f, 0.30f, 0.36f);
    glBegin(GL_LINES);
    for (int r = 0; r <= 6; r++)
    {
        float rx = x + 0.16f + r * 0.115f;
        glVertex2f(rx, y + 0.54f);
        glVertex2f(rx, y + 0.59f);
    }
    glVertex2f(x + 0.15f, y + 0.59f);
    glVertex2f(x + 0.86f, y + 0.59f);
    glEnd();

    drawRect(x + 0.42f, y + 0.30f, 0.18f, 0.20f, 0.18f, 0.48f, 0.76f);
    drawRectOutline(x + 0.42f, y + 0.30f, 0.18f, 0.20f, 0.12f, 0.20f, 0.30f, 1.1f);
    glBegin(GL_LINES);
    glVertex2f(x + 0.51f, y + 0.30f);
    glVertex2f(x + 0.51f, y + 0.50f);
    glEnd();

    drawRect(x + 0.20f, y + 0.35f, 0.15f, 0.11f, 0.62f, 0.86f, 0.98f);
    drawRectOutline(x + 0.20f, y + 0.35f, 0.15f, 0.11f, 0.18f, 0.22f, 0.28f, 1.0f);
    drawRect(x + 0.67f, y + 0.35f, 0.15f, 0.11f, 0.62f, 0.86f, 0.98f);
    drawRectOutline(x + 0.67f, y + 0.35f, 0.15f, 0.11f, 0.18f, 0.22f, 0.28f, 1.0f);

    drawRect(x + 0.20f, y + 0.60f, 0.15f, 0.10f, 0.62f, 0.86f, 0.98f);
    drawRectOutline(x + 0.20f, y + 0.60f, 0.15f, 0.10f, 0.18f, 0.22f, 0.28f, 1.0f);
    drawRect(x + 0.67f, y + 0.60f, 0.15f, 0.10f, 0.62f, 0.86f, 0.98f);
    drawRectOutline(x + 0.67f, y + 0.60f, 0.15f, 0.10f, 0.18f, 0.22f, 0.28f, 1.0f);

    drawCircle(x + 0.51f, y + 0.64f, 0.085f, 1.0f, 1.0f, 1.0f);
    drawCircleOutline(x + 0.51f, y + 0.64f, 0.085f, 0.85f, 0.15f, 0.15f, 1.2f);
    drawRect(x + 0.49f, y + 0.585f, 0.04f, 0.11f, 0.88f, 0.12f, 0.12f);
    drawRect(x + 0.455f, y + 0.62f, 0.11f, 0.04f, 0.88f, 0.12f, 0.12f);

    drawRect(x + 0.10f, y + 0.74f, 0.82f, 0.08f, 1.0f, 0.76f, 0.12f);
    drawRectOutline(x + 0.10f, y + 0.74f, 0.82f, 0.08f, 0.22f, 0.16f, 0.06f, 1.3f);

    drawRect(x + 0.18f, y + 0.82f, 0.16f, 0.12f, 0.16f, 0.58f, 0.88f);
    drawRectOutline(x + 0.18f, y + 0.82f, 0.16f, 0.12f, 0.10f, 0.22f, 0.35f, 1.1f);

    float wave = sin(animTime * 4.0f) * 0.025f;
    glLineWidth(1.8f);
    glColor3f(0.22f, 0.22f, 0.25f);
    glBegin(GL_LINES);
    glVertex2f(x + 0.52f, y + 0.82f);
    glVertex2f(x + 0.52f, y + 0.98f);
    glEnd();

    glColor3f(0.14f, 0.80f, 0.30f);
    glBegin(GL_TRIANGLES);
    glVertex2f(x + 0.52f, y + 0.98f);
    glVertex2f(x + 0.76f, y + 0.93f + wave);
    glVertex2f(x + 0.52f, y + 0.88f);
    glEnd();
}

void drawFloodOverlay(int x, int y)
{
    drawRect(x, y, 1.0f, 1.0f, 0.12f, 0.48f, 0.86f, 0.84f);

    float shift = sin(animTime * 2.5f + x * 1.1f + y * 0.7f) * 0.04f;
    glLineWidth(1.8f);
    glColor4f(0.65f, 0.88f, 1.0f, 0.85f);

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 8; i++)
    {
        float t = i / 8.0f;
        float wx = x + 0.10f + t * 0.80f;
        float wy = y + 0.30f + sin(t * 2.0f * PI + animTime * 3.0f + x) * 0.04f + shift;
        glVertex2f(wx, wy);
    }
    glEnd();

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 8; i++)
    {
        float t = i / 8.0f;
        float wx = x + 0.15f + t * 0.70f;
        float wy = y + 0.70f + cos(t * 2.0f * PI + animTime * 2.6f + y) * 0.04f - shift;
        glVertex2f(wx, wy);
    }
    glEnd();

    if (y == waterLevel - 1)
    {
        for (int i = 0; i < 4; i++)
        {
            float fx = x + 0.12f + i * 0.25f;
            float fy = y + 0.94f + sin(animTime * 4.0f + i + x) * 0.025f;
            drawCircle(fx, fy, 0.065f, 0.88f, 0.96f, 1.0f, 0.90f, 12);
        }
    }
}

void drawPlayer(int px, int py)
{
    float bob = (state == 0 && !isPaused) ? fabs(sin(animTime * 4.5f)) * 0.04f : 0.0f;
    float cx = px + 0.50f;
    float by = py + 0.10f;

    drawCircle(cx, by + 0.04f, 0.24f, 0.0f, 0.0f, 0.0f, 0.28f, 16);

    drawRect(cx - 0.13f, by + 0.04f, 0.10f, 0.22f, 0.16f, 0.24f, 0.45f);
    drawRect(cx + 0.03f, by + 0.04f, 0.10f, 0.22f, 0.16f, 0.24f, 0.45f);
    drawRect(cx - 0.15f, by + 0.02f, 0.12f, 0.06f, 0.15f, 0.15f, 0.15f);
    drawRect(cx + 0.03f, by + 0.02f, 0.12f, 0.06f, 0.15f, 0.15f, 0.15f);

    drawRect(cx - 0.16f, by + 0.24f + bob, 0.32f, 0.28f, 0.92f, 0.18f, 0.18f);
    drawRectOutline(cx - 0.16f, by + 0.24f + bob, 0.32f, 0.28f, 0.20f, 0.05f, 0.05f, 1.3f);

    drawRect(cx - 0.24f, by + 0.28f + bob, 0.08f, 0.22f, 0.92f, 0.18f, 0.18f);
    drawRect(cx + 0.16f, by + 0.28f + bob, 0.08f, 0.22f, 0.92f, 0.18f, 0.18f);
    drawCircle(cx - 0.20f, by + 0.26f + bob, 0.045f, 0.98f, 0.80f, 0.64f);
    drawCircle(cx + 0.20f, by + 0.26f + bob, 0.045f, 0.98f, 0.80f, 0.64f);

    float hy = by + 0.66f + bob;
    drawCircle(cx, hy, 0.16f, 0.98f, 0.80f, 0.64f);
    drawCircleOutline(cx, hy, 0.16f, 0.25f, 0.15f, 0.10f, 1.3f);

    glColor3f(0.18f, 0.12f, 0.08f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, hy + 0.04f);
    for (int i = 0; i <= 12; i++)
    {
        float ang = PI * i / 12.0f;
        glVertex2f(cx + cos(ang) * 0.165f, hy + 0.03f + sin(ang) * 0.15f);
    }
    glEnd();

    drawCircle(cx - 0.055f, hy + 0.01f, 0.025f, 0.1f, 0.1f, 0.1f);
    drawCircle(cx + 0.055f, hy + 0.01f, 0.025f, 0.1f, 0.1f, 0.1f);

    glLineWidth(1.4f);
    glColor3f(0.25f, 0.10f, 0.10f);
    if (playerY == waterLevel && state == 0)
    {
        drawCircleOutline(cx, hy - 0.06f, 0.03f, 0.25f, 0.1f, 0.1f, 1.3f, 12);
    }
    else
    {
        glBegin(GL_LINE_STRIP);
        glVertex2f(cx - 0.05f, hy - 0.05f);
        glVertex2f(cx,         hy - 0.08f);
        glVertex2f(cx + 0.05f, hy - 0.05f);
        glEnd();
    }
}

void drawOverheadSign()
{
    if (overheadSign == 0 || signTimer <= 0.0f || state != 0) return;

    float cx = playerX + 0.50f;
    float cy = playerY + 1.28f;
    if (cy > N - 0.35f) cy = N - 0.35f;

    if (overheadSign == 1)
    {
        drawCircle(cx, cy, 0.28f, 1.0f, 1.0f, 1.0f, 0.96f, 20);
        drawCircleOutline(cx, cy, 0.28f, 0.20f, 0.20f, 0.25f, 1.4f, 20);
        drawCircleOutline(cx, cy, 0.19f, 0.92f, 0.14f, 0.14f, 3.0f, 20);
        glLineWidth(3.0f);
        glColor3f(0.92f, 0.14f, 0.14f);
        glBegin(GL_LINES);
        glVertex2f(cx - 0.13f, cy + 0.13f);
        glVertex2f(cx + 0.13f, cy - 0.13f);
        glEnd();
    }
    else if (overheadSign == 2)
    {
        glColor4f(1.0f, 0.80f, 0.10f, 0.96f);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx - 0.28f, cy - 0.20f);
        glVertex2f(cx + 0.28f, cy - 0.20f);
        glVertex2f(cx,         cy + 0.28f);
        glEnd();

        glLineWidth(2.0f);
        glColor3f(0.88f, 0.12f, 0.10f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(cx - 0.28f, cy - 0.20f);
        glVertex2f(cx + 0.28f, cy - 0.20f);
        glVertex2f(cx,         cy + 0.28f);
        glEnd();

        drawRect(cx - 0.03f, cy - 0.04f, 0.06f, 0.18f, 0.15f, 0.05f, 0.05f);
        drawCircle(cx, cy - 0.12f, 0.035f, 0.15f, 0.05f, 0.05f);
    }
}

void drawPathDot(int x, int y)
{
    float pulse = 0.02f * sin(animTime * 5.0f + (x + y) * 0.5f);
    drawCircle(x + 0.5f, y + 0.5f, 0.18f + pulse, 1.0f, 1.0f, 0.35f, 0.45f, 14);
    drawCircle(x + 0.5f, y + 0.5f, 0.10f + pulse * 0.5f, 1.0f, 1.0f, 1.0f, 0.95f, 14);
    drawCircleOutline(x + 0.5f, y + 0.5f, 0.10f + pulse * 0.5f, 0.15f, 0.55f, 0.20f, 1.1f, 14);
}

// ---------------------------------------------------------------------
// NAVBAR: SAFE LEVEL + DANGER LEVEL + BUTTONS
// ---------------------------------------------------------------------

void drawSafeLevelBoxes()
{
    int step = pathFound ? pathLen : (abs(playerX - shelterX) + abs(playerY - shelterY));

    const char* levelText = "FAR";
    float r = 0.35f, g = 0.42f, b = 0.55f;

    // 1. Inside shelter house -> MAXIMUM
    // 2. Horizontally aligned with shelter (outside shelter) -> PROXIMITY SAFE
    // 3. Otherwise based on steps to shelter
    if (playerX == shelterX && playerY == shelterY)
    {
        levelText = "MAXIMUM";
        r = 0.12f;
        g = 0.78f;
        b = 0.30f;
    }
    else if (playerY == shelterY)
    {
        levelText = "PROXIMITY SAFE";
        r = 0.10f;
        g = 0.72f;
        b = 0.58f;
    }
    else if (step <= 1)
    {
        levelText = "HIGH";
        r = 0.16f;
        g = 0.74f;
        b = 0.34f;
    }
    else if (step == 2)
    {
        levelText = "MEDIUM";
        r = 0.58f;
        g = 0.74f;
        b = 0.18f;
    }
    else if (step == 3)
    {
        levelText = "LOW";
        r = 0.85f;
        g = 0.62f;
        b = 0.14f;
    }

    float y = 15.24f, h = 0.72f;
    float leftX  = 4.10f, leftW  = 1.90f;
    float rightX = 6.00f, rightW = 2.35f;

    // Left rectangle: "SAFE LEVEL"
    drawRect(leftX, y, leftW, h, 0.22f, 0.27f, 0.36f);
    drawRectOutline(leftX, y, leftW, h, 0.75f, 0.80f, 0.88f, 1.5f);
    glColor3f(0.45f, 1.0f, 0.65f);
    drawCenteredText(leftX + leftW * 0.5f, y + 0.25f, "SAFE LEVEL", GLUT_BITMAP_HELVETICA_12);

    // Right adjacent rectangle: dynamic safe level text
    drawRect(rightX, y, rightW, h, r, g, b);
    drawRectOutline(rightX, y, rightW, h, 0.95f, 0.95f, 0.98f, 1.5f);
    glColor3f(1.0f, 1.0f, 1.0f);
    void* font = (playerY == shelterY && playerX != shelterX) ? GLUT_BITMAP_HELVETICA_10 : GLUT_BITMAP_HELVETICA_12;
    drawCenteredText(rightX + rightW * 0.5f, y + 0.26f, levelText, font);
}

void drawDangerLevelBoxes()
{
    int step = playerY - (waterLevel - 1);

    const char* levelText = "NEUTRAL";
    float r = 0.18f, g = 0.68f, b = 0.36f;

    if (step <= 1)
    {
        levelText = "HIGH";
        r = 0.88f;
        g = 0.18f;
        b = 0.18f;
    }
    else if (step == 2)
    {
        levelText = "MEDIUM";
        r = 0.94f;
        g = 0.52f;
        b = 0.12f;
    }
    else if (step == 3)
    {
        levelText = "LOW";
        r = 0.82f;
        g = 0.72f;
        b = 0.14f;
    }

    float y = 15.24f, h = 0.72f;
    float leftX  = 8.55f,  leftW  = 2.30f;
    float rightX = 10.85f, rightW = 2.00f;

    // Left rectangle: "DANGER LEVEL"
    drawRect(leftX, y, leftW, h, 0.22f, 0.27f, 0.36f);
    drawRectOutline(leftX, y, leftW, h, 0.75f, 0.80f, 0.88f, 1.5f);
    glColor3f(1.0f, 0.90f, 0.35f);
    drawCenteredText(leftX + leftW * 0.5f, y + 0.25f, "DANGER LEVEL", GLUT_BITMAP_HELVETICA_12);

    // Right adjacent rectangle: dynamic danger level text
    drawRect(rightX, y, rightW, h, r, g, b);
    drawRectOutline(rightX, y, rightW, h, 0.95f, 0.95f, 0.98f, 1.5f);
    glColor3f(1.0f, 1.0f, 1.0f);
    drawCenteredText(rightX + rightW * 0.5f, y + 0.25f, levelText, GLUT_BITMAP_HELVETICA_12);
}

void drawPauseButton()
{
    if (!isPaused)
    {
        drawRect(pauseBtnX, pauseBtnY, btnSize, btnSize, 0.18f, 0.24f, 0.34f);
        drawRectOutline(pauseBtnX, pauseBtnY, btnSize, btnSize, 1.0f, 0.86f, 0.25f, 2.0f);
        glColor3f(1.0f, 0.88f, 0.28f);
    }
    else
    {
        drawRect(pauseBtnX, pauseBtnY, btnSize, btnSize, 1.0f, 0.42f, 0.22f);
        drawRectOutline(pauseBtnX, pauseBtnY, btnSize, btnSize, 1.0f, 1.0f, 1.0f, 2.0f);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    drawCenteredText(pauseBtnX + btnSize * 0.5f, pauseBtnY + 0.22f, "P", GLUT_BITMAP_HELVETICA_18);
}

void drawPlayButton()
{
    if (!showSidePanel)
    {
        drawRect(btnX, btnY, btnSize, btnSize, 0.18f, 0.24f, 0.34f);
        drawRectOutline(btnX, btnY, btnSize, btnSize, 1.0f, 0.86f, 0.25f, 2.0f);
        glColor3f(1.0f, 0.88f, 0.28f);
    }
    else
    {
        drawRect(btnX, btnY, btnSize, btnSize, 1.0f, 0.84f, 0.22f);
        drawRectOutline(btnX, btnY, btnSize, btnSize, 1.0f, 1.0f, 1.0f, 2.0f);
        glColor3f(0.12f, 0.16f, 0.24f);
    }

    glBegin(GL_TRIANGLES);
    glVertex2f(btnX + 0.23f, btnY + 0.16f);
    glVertex2f(btnX + 0.23f, btnY + 0.56f);
    glVertex2f(btnX + 0.56f, btnY + 0.36f);
    glEnd();
}

void legendItem(float px, float y, float r, float g, float b, const char* label)
{
    drawRect(px + 0.35f, y - 0.08f, 0.40f, 0.40f, r, g, b);
    drawRectOutline(px + 0.35f, y - 0.08f, 0.40f, 0.40f, 0.9f, 0.9f, 0.9f, 1.0f);
    glColor3f(0.92f, 0.92f, 0.95f);
    drawText(px + 0.92f, y + 0.02f, label, GLUT_BITMAP_HELVETICA_12);
}

void drawToggleSidePanel()
{
    if (!showSidePanel) return;

    char buf[96];
    float px = 9.75f;
    float pw = 5.15f;

    drawRect(px, 0.10f, pw, 14.80f, 0.14f, 0.17f, 0.23f, 0.96f);
    drawRectOutline(px, 0.10f, pw, 14.80f, 0.45f, 0.52f, 0.65f, 1.8f);

    drawRect(px + 0.22f, 14.08f, pw - 0.44f, 0.60f, 0.22f, 0.28f, 0.38f);
    glColor3f(1.0f, 0.90f, 0.35f);
    drawText(px + 0.40f, 14.26f, "STATUS", GLUT_BITMAP_HELVETICA_18);

    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buf, "Flooded rows : %d of %d", waterLevel, N - 1);
    drawText(px + 0.40f, 13.45f, buf, GLUT_BITMAP_HELVETICA_12);

    if (state == 0 && waterLevel < N - 1) sprintf(buf, "Next rise in : %d sec", secondsLeft);
    else                                  sprintf(buf, "Next rise in : -");
    drawText(px + 0.40f, 12.88f, buf, GLUT_BITMAP_HELVETICA_12);

    sprintf(buf, "Moves taken  : %d", moves);
    drawText(px + 0.40f, 12.31f, buf, GLUT_BITMAP_HELVETICA_12);

    if (pathFound)
    {
        glColor3f(0.45f, 1.0f, 0.50f);
        sprintf(buf, "Safe path    : %d steps", pathLen);
    }
    else
    {
        glColor3f(1.0f, 0.42f, 0.42f);
        sprintf(buf, "Safe path    : NONE!");
    }
    drawText(px + 0.40f, 11.74f, buf, GLUT_BITMAP_HELVETICA_12);

    if (state == 0 && playerY == waterLevel && waterLevel < N - 1)
    {
        drawRect(px + 0.22f, 10.42f, pw - 0.44f, 1.00f, 0.55f, 0.12f, 0.12f, 0.92f);
        drawRectOutline(px + 0.22f, 10.42f, pw - 0.44f, 1.00f, 1.0f, 0.35f, 0.35f, 1.5f);
        glColor3f(1.0f, 0.95f, 0.85f);
        drawText(px + 0.40f, 11.02f, "DANGER! Next rise will", GLUT_BITMAP_HELVETICA_12);
        drawText(px + 0.40f, 10.60f, "flood your row. Move UP!", GLUT_BITMAP_HELVETICA_12);
    }

    drawRect(px + 0.22f, 9.48f, pw - 0.44f, 0.60f, 0.22f, 0.28f, 0.38f);
    glColor3f(1.0f, 0.90f, 0.35f);
    drawText(px + 0.40f, 9.66f, "MAP GUIDE", GLUT_BITMAP_HELVETICA_18);

    legendItem(px, 8.75f, 0.36f, 0.72f, 0.32f, "Grass / Ground (walk)");
    legendItem(px, 8.05f, 0.82f, 0.26f, 0.22f, "House (blocked)");
    legendItem(px, 7.35f, 0.30f, 0.32f, 0.36f, "Road (walk)");
    legendItem(px, 6.65f, 0.12f, 0.48f, 0.86f, "Flood water (deadly)");
    legendItem(px, 5.95f, 1.00f, 0.76f, 0.12f, "Flood Shelter (goal)");
    legendItem(px, 5.25f, 0.92f, 0.18f, 0.18f, "You (character)");
    legendItem(px, 4.55f, 1.00f, 1.00f, 0.65f, "Safe path (BFS)");

    drawRect(px + 0.22f, 3.35f, pw - 0.44f, 0.58f, 0.22f, 0.28f, 0.38f);
    glColor3f(1.0f, 0.90f, 0.35f);
    drawText(px + 0.40f, 3.53f, "CONTROLS", GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.90f, 0.92f, 0.96f);
    drawText(px + 0.40f, 2.92f, "Arrow keys : Move", GLUT_BITMAP_HELVETICA_12);
    drawText(px + 0.40f, 2.50f, "P          : Pause / Resume", GLUT_BITMAP_HELVETICA_12);
    sprintf(buf, "M          : Sound (%s)", soundMuted ? "OFF" : "ON");
    drawText(px + 0.40f, 2.08f, buf, GLUT_BITMAP_HELVETICA_12);
    drawText(px + 0.40f, 1.66f, "R          : Restart", GLUT_BITMAP_HELVETICA_12);
    drawText(px + 0.40f, 1.24f, "F          : Fullscreen", GLUT_BITMAP_HELVETICA_12);
    drawText(px + 0.40f, 0.82f, "Esc        : Quit", GLUT_BITMAP_HELVETICA_12);
    glColor3f(1.0f, 0.88f, 0.35f);
    drawText(px + 0.40f, 0.34f, "Click Play Button to hide", GLUT_BITMAP_HELVETICA_12);
}

// ---------------------------------------------------------------------
// MAIN DISPLAY FUNCTION
// ---------------------------------------------------------------------
void display()
{
    glClearColor(0.10f, 0.12f, 0.16f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    char buf[96];

    // ---- 1. Draw the 15x15 Cartoon Map ----
    for (int x = 0; x < N; x++)
    {
        for (int y = 0; y < N; y++)
        {
            if (cellType[x][y] == HOUSE)        drawHouseTile(x, y);
            else if (cellType[x][y] == ROAD)    drawRoadTile(x, y);
            else if (cellType[x][y] == SHELTER) drawShelterTile(x, y);
            else                                drawGroundTile(x, y);

            if (flooded[x][y]) drawFloodOverlay(x, y);

            if (onPath[x][y] && state == 0 && !(x == shelterX && y == shelterY))
            {
                drawPathDot(x, y);
            }
        }
    }

    drawRectOutline(0.0f, 0.0f, (float)N, (float)N, 0.85f, 0.88f, 0.92f, 2.0f);

    // ---- 2. Draw Cartoon Player + Overhead 1-sec Sign ----
    drawPlayer(playerX, playerY);
    drawOverheadSign();

    // ---- 3. Top Navbar: Title + Subtitle below + Safe/Danger Boxes + Buttons ----
    drawRect(0.0f, 15.05f, WORLD_W, 1.15f, 0.14f, 0.18f, 0.25f);
    glColor3f(1.0f, 0.88f, 0.30f);
    drawText(0.22f, 15.65f, "FLOOD ESCAPE", GLUT_BITMAP_HELVETICA_18);
    glColor3f(0.85f, 0.90f, 0.96f);
    drawText(0.22f, 15.22f, "- Reach the Shelter! (Play: Info)", GLUT_BITMAP_HELVETICA_10);

    drawSafeLevelBoxes();
    drawDangerLevelBoxes();
    drawPauseButton();
    drawPlayButton();

    float mapCenterX = N * 0.5f;   // 7.5f

    // ---- 4. Paused Overlay Card (Centered 2 lines + Symmetric Clickable Toggle) ----
    if (isPaused && state == 0)
    {
        drawRect(0.0f, 0.0f, (float)N, (float)N, 0.0f, 0.0f, 0.0f, 0.45f);
        drawRect(3.1f, 6.2f, 8.8f, 2.6f, 0.12f, 0.15f, 0.22f, 0.96f);
        drawRectOutline(3.1f, 6.2f, 8.8f, 2.6f, 1.0f, 0.84f, 0.22f, 2.5f);

        // Line 1: Centered PAUSED
        glColor3f(1.0f, 0.88f, 0.30f);
        drawCenteredText(mapCenterX, 7.95f, "PAUSED", GLUT_BITMAP_HELVETICA_18);

        // Line 2: Centered Clickable Toggle Button with equal left/right space
        const char* pausePrompt = "Press 'P' or click P button to resume.";
        float tw = textWorldWidth(pausePrompt, GLUT_BITMAP_HELVETICA_12);
        float padX = 0.55f;
        resumeBoxW = tw + 2.0f * padX;
        resumeBoxX = mapCenterX - resumeBoxW * 0.5f;
        resumeBoxY = 6.68f;
        resumeBoxH = 0.65f;

        drawRect(resumeBoxX, resumeBoxY, resumeBoxW, resumeBoxH, 0.18f, 0.24f, 0.32f, 0.95f);
        drawRectOutline(resumeBoxX, resumeBoxY, resumeBoxW, resumeBoxH, 1.0f, 0.88f, 0.30f, 1.8f);
        glColor3f(0.96f, 0.96f, 0.98f);
        drawCenteredText(mapCenterX, resumeBoxY + 0.24f, pausePrompt, GLUT_BITMAP_HELVETICA_12);
    }

    // ---- 5. Toggleable Side Panel Overlay (drawn ON TOP of PAUSED) ----
    drawToggleSidePanel();

    // ---- 6. Win / Lose Overlay Card (Centered 3 lines + Symmetric Clickable Box) ----
    if (state == 1 || state == 2)
    {
        drawRect(0.0f, 0.0f, (float)N, (float)N, 0.0f, 0.0f, 0.0f, 0.45f);

        // Continuous Yellow (1.0, 1.0, 0.10) <-> Green (0.10, 1.0, 0.25) pulsation
        float pulse = 0.5f + 0.5f * sin(animTime * 5.0f);
        float pr = 0.10f + 0.90f * pulse;
        float pg = 1.00f;
        float pb = 0.25f - 0.15f * pulse;

        drawRect(2.6f, 6.0f, 9.8f, 3.0f, 0.12f, 0.15f, 0.22f, 0.96f);

        const char* promptText = (state == 1) ? "Press R to play again." : "Press R to try again.";
        float tw = textWorldWidth(promptText, GLUT_BITMAP_HELVETICA_12);
        float padX = 0.55f;
        restartBoxW = tw + 2.0f * padX;
        restartBoxX = mapCenterX - restartBoxW * 0.5f;
        restartBoxY = 6.28f;
        restartBoxH = 0.65f;

        if (state == 1)
        {
            drawRectOutline(2.6f, 6.0f, 9.8f, 3.0f, 0.25f, 0.95f, 0.35f, 2.5f);
            glColor3f(0.30f, 1.0f, 0.40f);
            drawCenteredText(mapCenterX, 8.15f, "YOU ESCAPED!", GLUT_BITMAP_HELVETICA_18);
            glColor3f(1.0f, 1.0f, 1.0f);
            sprintf(buf, "Reached the flood shelter safely in %d moves.", moves);
            drawCenteredText(mapCenterX, 7.40f, buf, GLUT_BITMAP_HELVETICA_12);
        }
        else
        {
            drawRectOutline(2.6f, 6.0f, 9.8f, 3.0f, 1.0f, 0.28f, 0.28f, 2.5f);
            glColor3f(1.0f, 0.30f, 0.30f);
            drawCenteredText(mapCenterX, 8.15f, "GAME OVER", GLUT_BITMAP_HELVETICA_18);
            glColor3f(1.0f, 1.0f, 1.0f);
            drawCenteredText(mapCenterX, 7.40f, "The rising flood caught you!", GLUT_BITMAP_HELVETICA_12);
        }

        // Centered Clickable Restart Button Box with equal left/right space
        drawRect(restartBoxX, restartBoxY, restartBoxW, restartBoxH, 0.18f, 0.24f, 0.32f, 0.95f);
        drawRectOutline(restartBoxX, restartBoxY, restartBoxW, restartBoxH, pr, pg, pb, 1.8f);
        glColor3f(pr, pg, pb);
        drawCenteredText(mapCenterX, restartBoxY + 0.24f, promptText, GLUT_BITMAP_HELVETICA_12);
    }

    glutSwapBuffers();
}

// ---------------------------------------------------------------------
// INPUT (KEYBOARD + MOUSE)
// ---------------------------------------------------------------------
void specialKeys(int key, int x, int y)
{
    if (key == GLUT_KEY_UP)    movePlayer(0, 1);
    if (key == GLUT_KEY_DOWN)  movePlayer(0, -1);
    if (key == GLUT_KEY_LEFT)  movePlayer(-1, 0);
    if (key == GLUT_KEY_RIGHT) movePlayer(1, 0);
    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y)
{
    if (key == 'r' || key == 'R')
    {
        playGameSound(SND_CLICK);
        initGame();
    }
    if ((key == 'p' || key == 'P') && state == 0)
    {
        playGameSound(SND_CLICK);
        isPaused = !isPaused;
    }
    if (key == 'm' || key == 'M')
    {
        soundMuted = !soundMuted;
        if (!soundMuted) playGameSound(SND_CLICK);
    }
    if (key == 'f' || key == 'F')
    {
        playGameSound(SND_CLICK);
        if (!isFullscreen)
        {
            savedWinW = glutGet(GLUT_WINDOW_WIDTH);
            savedWinH = glutGet(GLUT_WINDOW_HEIGHT);
            glutFullScreen();
        }
        else
        {
            glutReshapeWindow(savedWinW, savedWinH);
            glutPositionWindow((glutGet(GLUT_SCREEN_WIDTH)  - savedWinW) / 2,
                               (glutGet(GLUT_SCREEN_HEIGHT) - savedWinH) / 2);
        }
        isFullscreen = !isFullscreen;
    }
    if (key == 27) exit(0);
    glutPostRedisplay();
}

// Keep the world's aspect ratio: fit the largest centred viewport into the
// window (letterbox). Without this, maximizing stretched the map and text.
void reshape(int w, int h)
{
    if (w <= 0 || h <= 0) return;
    float aspect = WORLD_W / WORLD_H;
    if ((float)w / (float)h > aspect)
    {
        vpH = h;
        vpW = (int)(h * aspect + 0.5f);
    }
    else
    {
        vpW = w;
        vpH = (int)(w / aspect + 0.5f);
    }
    vpX = (w - vpW) / 2;
    vpY = (h - vpH) / 2;
    uiScale = (float)vpH / (float)BASE_WIN_H;

    glViewport(vpX, vpY, vpW, vpH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WORLD_W, 0, WORLD_H);
    glMatrixMode(GL_MODELVIEW);
}

void mouseClick(int button, int btnState, int mx, int my)
{
    if (button == GLUT_LEFT_BUTTON && btnState == GLUT_DOWN)
    {
        int winH = glutGet(GLUT_WINDOW_HEIGHT);

        // Window pixels -> world units through the letterboxed viewport
        float wx = (float)(mx - vpX) / vpW * WORLD_W;
        float wy = (float)(winH - my - vpY) / vpH * WORLD_H;

        // Clickable Restart button on Win / Game Over
        if ((state == 1 || state == 2) &&
                wx >= restartBoxX && wx <= restartBoxX + restartBoxW &&
                wy >= restartBoxY && wy <= restartBoxY + restartBoxH)
        {
            playGameSound(SND_CLICK);
            initGame();
            glutPostRedisplay();
            return;
        }

        // Clickable Resume button on PAUSED overlay
        if (isPaused && state == 0 &&
                wx >= resumeBoxX && wx <= resumeBoxX + resumeBoxW &&
                wy >= resumeBoxY && wy <= resumeBoxY + resumeBoxH)
        {
            playGameSound(SND_CLICK);
            isPaused = false;
            glutPostRedisplay();
            return;
        }

        // Play / Info Panel button
        if (wx >= btnX && wx <= btnX + btnSize &&
                wy >= btnY && wy <= btnY + btnSize)
        {
            playGameSound(SND_CLICK);
            showSidePanel = !showSidePanel;
            glutPostRedisplay();
        }
        // Pause ('P') button
        if (wx >= pauseBtnX && wx <= pauseBtnX + btnSize &&
                wy >= pauseBtnY && wy <= pauseBtnY + btnSize && state == 0)
        {
            playGameSound(SND_CLICK);
            isPaused = !isPaused;
            glutPostRedisplay();
        }
    }
}

// ---------------------------------------------------------------------
// MAIN
// ---------------------------------------------------------------------
int main(int argc, char** argv)
{
    srand((unsigned)time(0));
    initSounds();

    // Render at real screen pixels on high-DPI laptops (125% / 150% scaling)
    // instead of letting Windows blur-stretch the window.
    SetProcessDPIAware();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);

    // The design size is 780 x 840. On short screens (e.g. 1366x768 or a
    // 1080p laptop) that window did not fit, so shrink it to 88% of the
    // screen height, keep the aspect ratio, and centre it.
    int scrW = glutGet(GLUT_SCREEN_WIDTH), scrH = glutGet(GLUT_SCREEN_HEIGHT);
    int winH = BASE_WIN_H, winW = BASE_WIN_W;
    if (scrH > 0 && winH > (int)(scrH * 0.88f))
    {
        winH = (int)(scrH * 0.88f);
        winW = (int)(winH * (float)BASE_WIN_W / BASE_WIN_H);
    }
    glutInitWindowSize(winW, winH);
    if (scrW > 0 && scrH > 0)
        glutInitWindowPosition((scrW - winW) / 2, (scrH - winH) / 2 - 20 > 0 ? (scrH - winH) / 2 - 20 : 0);
    glutCreateWindow("Flood Escape - Cartoon 2D Edition");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    reshape(winW, winH);

    initGame();

    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouseClick);
    glutTimerFunc(1000, tick, 0);
    glutTimerFunc(50, animTick, 0);
    glutMainLoop();
    return 0;
}
