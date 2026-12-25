// PROTOTIPO: os fundos tematicos das batalhas (nao publicado).
#include "FundoDaMateria.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Font.h"
#include "../../Motor/Fontes.h"
namespace FundoDaMateria {
namespace {
using S = std::string;
constexpr float PI = 3.14159265f;
struct Cor { float r, g, b; };
Cor Mix(Cor a, Cor b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
float Acaso(int n) { float s = std::sin(float(n) * 127.1f + 311.7f) * 43758.5453f; return s - std::floor(s); }
float Suave(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
float Mod(float a, float b) { float m = std::fmod(a, b); return m < 0 ? m + b : m; }
struct Tema { Cor topo, base, a, b; };
const std::map<S, Tema> kTemas{
    {"INF110", {{26, 28, 48}, {10, 10, 22}, {120, 190, 255}, {255, 180, 110}}},
    {"INF213", {{16, 34, 36}, {7, 13, 17}, {110, 220, 160}, {255, 215, 110}}},
    {"INF250", {{12, 38, 32}, {5, 14, 14}, {90, 225, 160}, {240, 210, 110}}},
    {"INF220", {{18, 30, 54}, {8, 11, 24}, {110, 170, 255}, {130, 235, 200}}},
    {"INF340", {{18, 36, 34}, {8, 13, 18}, {140, 235, 170}, {200, 170, 255}}},
    {"INF331", {{36, 30, 28}, {14, 11, 14}, {255, 210, 110}, {150, 200, 255}}},
    {"INF420", {{34, 24, 56}, {12, 8, 24}, {185, 140, 255}, {120, 225, 255}}},
    {"INF221", {{32, 32, 44}, {12, 12, 20}, {255, 220, 110}, {140, 200, 255}}},
    {"INF321", {{32, 26, 54}, {12, 10, 24}, {190, 155, 255}, {255, 160, 190}}},
    {"INF310", {{38, 24, 36}, {14, 9, 17}, {255, 130, 140}, {120, 200, 255}}},
    {"TCC", {{36, 26, 32}, {14, 10, 14}, {235, 215, 180}, {240, 110, 110}}},
    {"INF332", {{20, 30, 46}, {9, 11, 20}, {130, 205, 255}, {255, 200, 100}}},
    {"INF451", {{24, 32, 42}, {9, 12, 18}, {170, 195, 225}, {120, 235, 150}}},
    {"INF425", {{38, 28, 28}, {14, 10, 15}, {255, 170, 90}, {110, 205, 255}}},
    {"INF429", {{26, 34, 44}, {10, 12, 18}, {140, 220, 235}, {255, 160, 200}}},
    {"INF491", {{18, 32, 50}, {8, 11, 22}, {100, 195, 255}, {255, 130, 175}}},
    {"INF216", {{34, 28, 66}, {16, 14, 32}, {150, 130, 255}, {110, 230, 190}}},
    {"INF191", {{20, 38, 34}, {8, 15, 15}, {215, 235, 220}, {255, 225, 140}}},
};
struct Texto { SDL_Texture* t; float w, h; };
Font* Fonte() { static Font* f = [] { auto* n = new Font(); n->Load(Caminhos::Asset(Fontes::kJogo)); return n; }(); return f; }
struct Tela {
    SDL_Renderer* R; SDL_FRect c; float e, t, W, H, calor; Tema m; float forca = 1;
    // no terco de baixo, onde o aluno desvia, o desenho apaga um pouco
    float Al(float a, float y) const { float k = std::clamp((y / H - .45f) / .5f, 0.f, 1.f); return std::clamp(a * forca * (1 - .45f * k), 0.f, 1.f) * 255; }
    SDL_Vertex V(float x, float y, Cor k, float a) const { return {{c.x + x, c.y + y}, {Uint8(k.r), Uint8(k.g), Uint8(k.b), Uint8(a)}, {0, 0}}; }
    void L(float x0, float y0, float x1, float y1, float a, Cor k, float w = 2) const {
        float dx = x1 - x0, dy = y1 - y0, n = std::hypot(dx, dy); if (n < .01f) return;
        float nx = -dy / n, ny = dx / n, p[4] = {-w / 2 - .6f, -w / 2 + .4f, w / 2 - .4f, w / 2 + .6f}; SDL_Vertex v[8]; int ix[18], q = 0;
        for (int i = 0; i < 4; ++i) { bool f = i == 0 || i == 3; v[i * 2] = V(x0 + nx * p[i], y0 + ny * p[i], k, f ? 0 : Al(a, y0)); v[i * 2 + 1] = V(x1 + nx * p[i], y1 + ny * p[i], k, f ? 0 : Al(a, y1)); }
        for (int i = 0; i < 3; ++i) for (int j : {0, 1, 2, 1, 2, 3}) ix[q++] = i * 2 + j;
        SDL_RenderGeometry(R, nullptr, v, 8, ix, 18);
    }
    void Q(float x, float y, float w, float h, float a, Cor k) const { SDL_SetRenderDrawColor(R, Uint8(k.r), Uint8(k.g), Uint8(k.b), Uint8(Al(a, y + h / 2))); SDL_FRect q{c.x + x, c.y + y, w, h}; SDL_RenderFillRectF(R, &q); }
    void M(float x, float y, float w, float h, float a, Cor k, float g = 2) const { Q(x, y, w, g, a, k); Q(x, y + h - g, w, g, a, k); Q(x, y + g, g, h - 2 * g, a, k); Q(x + w - g, y + g, g, h - 2 * g, a, k); }
    void O(float x, float y, float r, float a, Cor k, float w = 2, float de = 0, float ate = 2 * PI) const { int n = std::max(10, int(r / 2.2f)); for (int i = 0; i < n; ++i) { float p = de + (ate - de) * i / n, q = de + (ate - de) * (i + 1) / n; L(x + r * std::cos(p), y + r * std::sin(p), x + r * std::cos(q), y + r * std::sin(q), a, k, w); } }
    /// Um disco que apaga na borda (borda=1: um clarao).
    void D(float x, float y, float r, float a, Cor k, bool clarao = false) const {
        const int n = 28; std::vector<SDL_Vertex> v{V(x, y, k, Al(a, y))}; std::vector<int> ix; float r0 = clarao ? 0 : r - .8f;
        for (int i = 0; i < n; ++i) { float p = 2 * PI * i / n; v.push_back(V(x + r0 * std::cos(p), y + r0 * std::sin(p), k, Al(a, y))); v.push_back(V(x + (r + .8f) * std::cos(p), y + (r + .8f) * std::sin(p), k, 0)); }
        for (int i = 0; i < n; ++i) { int a0 = 1 + 2 * i, b0 = 1 + 2 * ((i + 1) % n); for (int j : {0, a0, b0, a0, a0 + 1, b0, a0 + 1, b0, b0 + 1}) ix.push_back(j); }
        SDL_RenderGeometry(R, nullptr, v.data(), int(v.size()), ix.data(), int(ix.size()));
    }
    void Seta(float x0, float y0, float x1, float y1, float a, Cor k, float w = 2) const { L(x0, y0, x1, y1, a, k, w); float g = std::atan2(y1 - y0, x1 - x0); for (float s : {2.6f, -2.6f}) L(x1, y1, x1 + 11 * std::cos(g + s), y1 + 11 * std::sin(g + s), a, k, w); }
    float T(const S& s, float x, float y, int tam, float a, Cor k, bool meio = false, float parte = 1) const {
        static std::map<S, Texto> guarda; auto& g = guarda[s + "|" + std::to_string(tam)];
        if (!g.t) { g.t = Fonte()->RenderText(R, s, Vector3(1, 1, 1), tam, 0, e); if (!g.t) return 0; int w, h; SDL_QueryTexture(g.t, nullptr, nullptr, &w, &h); g.w = float(w) / e; g.h = float(h) / e; }
        SDL_SetTextureBlendMode(g.t, SDL_BLENDMODE_BLEND); SDL_SetTextureColorMod(g.t, Uint8(k.r), Uint8(k.g), Uint8(k.b)); SDL_SetTextureAlphaMod(g.t, Uint8(Al(a, y)));
        parte = std::clamp(parte, 0.f, 1.f); SDL_Rect de{0, 0, int(g.w * e * parte), int(g.h * e)}; SDL_FRect p{c.x + x - (meio ? g.w / 2 : 0), c.y + y - (meio ? g.h / 2 : 0), g.w * parte, g.h}; if (de.w > 0) SDL_RenderCopyF(R, g.t, &de, &p); return g.w * parte;
    }
    void Grade(float a = 1) const { for (int i = 1; i * 40 < W; ++i) Q(float(i * 40), 0, 1, H, (i % 5 ? .05f : .10f) * a, m.a); for (int i = 1; i * 40 < H; ++i) Q(0, float(i * 40), W, 1, (i % 5 ? .05f : .10f) * a, m.a); }
};
// ------------------------------------------------------------------ o caderno tematico
void Algoritmos(const Tela& s) { // INF110: o programa que se escreve sozinho e o fluxograma dele
    const std::vector<std::pair<int, S>> cod{{0, "#include <iostream>"}, {0, "using namespace std;"}, {0, "int main() {"}, {1, "int n, soma = 0;"}, {1, "cin >> n;"}, {1, "for (int i = 1; i <= n; i++) {"}, {2, "if (i % 2 == 0)"}, {3, "soma += i;"}, {1, "}"}, {1, "cout << soma << endl;"}, {1, "return 0;"}, {0, "}"}};
    float ciclo = Mod(s.t * 1.6f, 17); bool cursor = std::sin(s.t * 7) > 0;
    for (int i = 0; i < 12; ++i) { float p = ciclo - float(i); if (p <= 0) break; float y = 170 + float(i) * 44, x = 70 + float(cod[i].first) * 38; s.T(std::to_string(i + 1), 34, y + 3, 17, .16f, s.m.a); float w = s.T(cod[i].second, x, y, 25, .30f, (i == 5 || i == 6) ? s.m.b : s.m.a, false, p); if ((p < 1 || i == 11) && cursor) s.Q(x + w + 3, y + 4, 11, 26, .35f, s.m.b); }
    float u = Mod(s.t * .8f, 9); int viva = u < 5 ? int(u) : std::max(0, 8 - int(u)); // fatorial(4): abre caixa dentro de caixa e volta com o resultado
    const S v[5] = {"= 24", "= 6", "= 2", "= 1", "= 1"}; for (int i = 0; i < 5; ++i) { bool on = i <= viva, foco = i == viva; float x = 660 + 26 * float(i), y = 180 + 62 * float(i), w = 480 - 52 * float(i), h = 440 - 88 * float(i); s.M(x, y, w, h, foco ? .34f : on ? .2f : .07f, foco ? s.m.b : s.m.a); s.T("fatorial(" + std::to_string(4 - i) + ")", x + 16, y + 14, 24, foco ? .36f : on ? .24f : .08f, foco ? s.m.b : s.m.a); if (u > 5 && i > viva - 1) s.T(v[i], x + w - 70, y + 14, 24, .34f, s.m.b); }
}
void Estruturas(const Tela& s) { // INF213: a busca desce a arvore; embaixo, a lista encadeada
    const int v[15] = {50, 25, 75, 12, 37, 62, 88, 6, 18, 31, 43, 56, 69, 81, 94}; const int alvos[4] = {10, 7, 13, 12};
    auto X = [&](int i) { int n = i < 1 ? 0 : i < 3 ? 1 : i < 7 ? 2 : 3; float q = float(1 << n), k = float(i - ((1 << n) - 1)); return s.W * (k + .5f) / q * .94f + s.W * .03f; }; auto Y = [&](int i) { return 130.f + (i < 1 ? 0 : i < 3 ? 1 : i < 7 ? 2 : 3) * 125.f; };
    float c = Mod(s.t, 5); int alvo = alvos[int(s.t / 5) % 4]; bool cam[15] = {}; for (int i = alvo;; i = (i - 1) / 2) { cam[i] = true; if (!i) break; }
    for (int i = 1; i < 15; ++i) { int p = (i - 1) / 2; int n = i < 3 ? 1 : i < 7 ? 2 : 3; float f = cam[i] ? std::clamp(c - float(n) * .9f + .9f, 0.f, 1.f) : 0; float g = std::atan2(Y(i) - Y(p), X(i) - X(p)); float x0 = X(p) + 27 * std::cos(g), y0 = Y(p) + 27 * std::sin(g), x1 = X(i) - 27 * std::cos(g), y1 = Y(i) - 27 * std::sin(g); s.L(x0, y0, x1, y1, .18f, s.m.a); if (f > 0) s.L(x0, y0, x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, .42f, s.m.b, 3); }
    for (int i = 0; i < 15; ++i) { int n = i < 1 ? 0 : i < 3 ? 1 : i < 7 ? 2 : 3; bool on = cam[i] && c > float(n) * .9f; if (on) s.D(X(i), Y(i), 60, .10f, s.m.b, true); s.O(X(i), Y(i), 26, on ? .5f : .24f, on ? s.m.b : s.m.a, on ? 3.f : 2.f); s.T(std::to_string(v[i]), X(i), Y(i), 23, on ? .5f : .26f, on ? s.m.b : s.m.a, true); }
    float d = Mod(s.t * 22, 170); for (int i = -1; i < 9; ++i) { float x = float(i) * 170 + d, y = 660; int id = i - int(s.t * 22 / 170) + 9000; s.M(x, y, 100, 50, .24f, s.m.a); s.Q(x + 70, y, 2, 50, .24f, s.m.a); s.T(std::to_string(int(Acaso(id) * 90) + 10), x + 35, y + 25, 22, .26f, s.m.a, true); s.D(x + 85, y + 25, 4, .35f, s.m.a); s.Seta(x + 85, y + 25, x + 166, y + 25, .24f, s.m.a); }
}
void Circuito(const Tela& s) { // INF250: trilhas de uma placa, com os sinais correndo
    float cx = s.W / 2, cy = 330; s.M(cx - 120, cy - 120, 240, 240, .28f, s.m.a, 3); s.M(cx - 96, cy - 96, 192, 192, .14f, s.m.a); s.O(cx - 78, cy - 78, 7, .28f, s.m.a); s.T("CPU", cx, cy - 12, 44, .25f, s.m.a, true); s.T(std::fmod(s.t, 1.f) < .5f ? "clock 1" : "clock 0", cx, cy + 34, 19, .28f, s.m.b, true);
    for (int k = 0; k < 28; ++k) { int lado = k / 7, i = k % 7; float o = float(i - 3) * 30, dg = float(i - 3); std::vector<SDL_FPoint> p; float q = 90 + std::fabs(dg) * 16; float ab = dg * 62;
        auto P = [&](float a, float b) { switch (lado) { case 0: return SDL_FPoint{cx + a, cy + b}; case 1: return SDL_FPoint{cx - a, cy + b}; case 2: return SDL_FPoint{cx + b * 1.35f, cy + a}; default: return SDL_FPoint{cx + b * 1.35f, cy - a}; } };
        p = {P(120, o), P(120 + q, o), P(120 + q + std::fabs(ab - o), ab), P(120 + q + std::fabs(ab - o) + (lado < 2 ? 130 + 60 * Acaso(k) : 60), ab)};
        float tot = 0; for (int j = 0; j < 3; ++j) { s.L(p[j].x, p[j].y, p[j + 1].x, p[j + 1].y, .2f, s.m.a, 2); tot += std::hypot(p[j + 1].x - p[j].x, p[j + 1].y - p[j].y); }
        s.O(p[3].x, p[3].y, 7, .3f, s.m.b); s.Q(p[0].x - 4, p[0].y - 4, 8, 8, .3f, s.m.a);
        float u = Mod(s.t * 210 + Acaso(k + 50) * 1500, 1300); if (k % 2) u = tot - u; for (int j = 0; j < 3; ++j) { float n = std::hypot(p[j + 1].x - p[j].x, p[j + 1].y - p[j].y); if (u >= 0 && u < n) { float x = p[j].x + (p[j + 1].x - p[j].x) * u / n, y = p[j].y + (p[j + 1].y - p[j].y) * u / n; s.D(x, y, 22, .28f, s.m.b, true); s.D(x, y, 4, .6f, s.m.b); } u -= n; } }
}
void Banco(const Tela& s) { // INF220: tres bancos em replica, com os registros indo de um para o outro
    const SDL_FPoint p[3] = {{600, 200}, {250, 420}, {950, 420}}; auto cil = [&](float x, float y, float r, float h, int k) { for (int d = 0; d < 4; ++d) { float yy = y + h * float(d) / 3; for (int i = 0; i < 40; ++i) { float a = 2 * PI * float(i) / 40, b = 2 * PI * float(i + 1) / 40; if (d && a >= PI) continue; s.L(x + r * std::cos(a), yy + r * .28f * std::sin(a), x + r * std::cos(b), yy + r * .28f * std::sin(b), .3f, s.m.a, 2.6f); } } s.L(x - r, y, x - r, y + h, .3f, s.m.a, 2.6f); s.L(x + r, y, x + r, y + h, .3f, s.m.a, 2.6f); for (int d = 0; d < 3; ++d) { bool on = int(s.t * 3 + float(k * 2)) % 3 == d; s.Q(x + r - 44, y + h * (float(d) + .72f) / 3, 24, 6, on ? .5f : .16f, s.m.b); } };
    for (int k = 1; k < 3; ++k) { float sx = k == 1 ? -1.f : 1.f; for (int i = 0; i < 9; ++i) { float f = Mod(float(i) / 9 + s.t * .12f, 1), g = 1 - f, x0 = p[0].x + sx * 125, y0 = p[0].y + 90, cx = p[k].x, cy = y0, x1 = p[k].x, y1 = p[k].y - 45; float x = g * g * x0 + 2 * g * f * cx + f * f * x1, y = g * g * y0 + 2 * g * f * cy + f * f * y1; s.M(x - 24, y - 8, 48, 16, .28f * std::sin(f * PI), s.m.b); s.Q(x - 16, y - 1, 30, 2, .28f * std::sin(f * PI), s.m.b); } }
    cil(p[0].x, p[0].y, 110, 160, 0); cil(p[1].x, p[1].y, 95, 140, 1); cil(p[2].x, p[2].y, 95, 140, 2);
    const S sql[3] = {"BEGIN;", "UPDATE conta SET saldo = saldo - 10;", "COMMIT;"}; float c = Mod(s.t * .8f, 6); for (int i = 0; i < 3; ++i) s.T(sql[i], 400, 500 + 40 * float(i), 23, .28f, i == 1 ? s.m.a : s.m.b, false, (c - float(i)) * 1.4f);
}
void Linguagens(const Tela& s) { // INF340: pedacos de varias linguagens, em tres profundidades
    const std::vector<S> p{"\\x -> x + 1", "x := 10", "begin … end", "(car '(a b c))", "fn main() {}", "pai(X, Y) :-", "map (+1) xs", "std::move(x)", "try { }", "let rec f =", "yield", "class A : B", "lambda n: n", "T extends U", "goto fim", "match x with", "a -> b -> c", "PROCEDURE"};
    for (int c = 0; c < 6; ++c) for (int i = 0; i < 6; ++i) { int n = (c * 2) % 3; float y = Mod(float(i) * 150 + 60 * float(c) - s.t * (10 + 9 * float(n)), 900) - 60; s.T(p[size_t(c * 5 + i * 7) % p.size()], 30 + float(c) * 196, y, 18 + 5 * n, .13f + .07f * float(n), (c + i) % 4 ? s.m.a : s.m.b); }
    float cx = s.W / 2, cy = 340, u = .5f + .5f * std::sin(s.t * 1.2f); s.D(cx, cy, 260, .06f + .03f * u, s.m.a, true); s.L(cx - 95, cy - 150, cx - 40, cy - 150, .16f, s.m.a, 16); s.L(cx - 40, cy - 150, cx + 105, cy + 150, .16f, s.m.a, 16); s.L(cx + 15, cy - 35, cx - 105, cy + 150, .16f, s.m.a, 16);
}
void Automato(const Tela& s) { // INF331: a hierarquia de Chomsky, com as palavras chegando, e a fita que anda (o automato ja e dos ataques)
    const S n[4] = {"regulares", "livres de contexto", "sensíveis ao contexto", "recursivamente enumeráveis"}; const S ex[4] = {"a*b", "((a)(b))", "aabbcc", "parada"}; float o = Mod(s.t * .5f, 4); int k = int(o);
    for (int i = 0; i < 4; ++i) { float rx = 170 + 125 * float(i), ry = 62 + 58 * float(i), cy = 520 - ry; bool on = i == k; for (int j = 0; j < 72; ++j) { float a = 2 * PI * float(j) / 72, b = 2 * PI * float(j + 1) / 72; s.L(600 + rx * std::cos(a), cy + ry * std::sin(a), 600 + rx * std::cos(b), cy + ry * std::sin(b), on ? .42f : .2f, on ? s.m.b : s.m.a, on ? 3.f : 2.f); } s.T(n[i], 600, cy - ry + (i ? 26 : 34), 20, on ? .44f : .26f, on ? s.m.b : s.m.a, true); }
    float f = o - float(k), y = k ? 520 - 116 * float(k) + 6 : 470; s.T(ex[k], 600, y + 14 + 26 * (1 - Suave(f * 3)), 34, .5f * std::min(1.f, 4 * (1 - f)) * Suave(f * 3), s.m.b, true);
    float q = std::floor(s.t * .8f) + Suave(Mod(s.t * .8f, 1) * 1.5f), of = q * 64; for (int i = -1; i < 21; ++i) { float x = float(i) * 64 - Mod(of, 64); int id = i + int(of / 64); s.M(x, 610, 64, 60, .2f, s.m.a); s.T(Acaso(id * 3) < .4f ? "0" : Acaso(id * 3) < .8f ? "1" : "_", x + 32, 640, 28, .28f, s.m.a, true); } s.M(s.W / 2 - 40, 602, 80, 76, .4f, s.m.b, 3);
}
void Rede(const Tela& s) { // INF420: a rede neural, camada por camada
    const int n[5] = {5, 7, 8, 7, 4}; auto X = [&](int c) { return 130 + float(c) * 235; }; auto Y = [&](int c, int i) { return 345 + (float(i) - float(n[c] - 1) / 2) * 76.f + 6 * std::sin(s.t * .7f + float(c * 9 + i)); };
    float o = Mod(s.t * 1.5f, 6.5f); int vez = int(s.t * 1.5f / 6.5f); auto At = [&](int c, int i) { float p = 1 - std::fabs(o - float(c)) / .8f; return std::max(0.f, p) * Acaso(vez * 97 + c * 13 + i); };
    for (int c = 0; c < 4; ++c) for (int i = 0; i < n[c]; ++i) for (int j = 0; j < n[c + 1]; ++j) { float peso = Acaso(c * 100 + i * 10 + j), x0 = X(c) + 15, y0 = Y(c, i), x1 = X(c + 1) - 15, y1 = Y(c + 1, j); float f = o - float(c); bool on = f > 0 && f < 1 && Acaso(vez * 97 + c * 13 + i) * peso > .38f; s.L(x0, y0, x1, y1, .05f + .1f * peso * peso, s.m.a, 1.4f); if (on) { float x = x0 + (x1 - x0) * f, y = y0 + (y1 - y0) * f; s.L(x0, y0, x, y, .24f, s.m.b, 1.6f); s.D(x, y, 3.5f, .55f, s.m.b); } }
    for (int c = 0; c < 5; ++c) for (int i = 0; i < n[c]; ++i) { float a = At(c, i), x = X(c), y = Y(c, i); if (a > .1f) { s.D(x, y, 44, .22f * a, s.m.b, true); s.D(x, y, 13, .45f * a, s.m.b); } s.O(x, y, 14, .3f + .2f * a, a > .3f ? s.m.b : s.m.a, 2.4f); }
    int saida = vez % 4; const S r[4] = {"gato", "capivara", "cachorro", "prova"}; for (int i = 0; i < 4; ++i) s.T(r[i], X(4) + 28, Y(4, i) - 13, 20, i == saida && o > 4 ? .5f : .2f, i == saida && o > 4 ? s.m.b : s.m.a, false);
}
void Kanban(const Tela& s) { // INF221: o quadro do time, com um cartao que anda
    const S col[4] = {"A fazer", "Fazendo", "Em revisão", "Pronto"}; const Cor pos[4] = {{255, 220, 110}, {140, 200, 255}, {255, 160, 170}, {150, 230, 160}}; float lw = 270; auto X = [&](int c) { return 48 + float(c) * (lw + 8); };
    for (int c = 0; c < 4; ++c) { s.M(X(c), 130, lw, 560, .2f, s.m.b); s.Q(X(c), 130, lw, 46, .08f, s.m.b); s.T(col[c], X(c) + lw / 2, 153, 23, .34f, s.m.b, true); }
    auto cart = [&](float x, float y, int k, float a) { Cor p = pos[k % 4]; s.Q(x, y, 112, 92, .13f * a, p); s.M(x, y, 112, 92, .28f * a, p); for (int i = 0; i < 3; ++i) s.Q(x + 12, y + 22 + 18 * float(i), 40 + 48 * Acaso(k * 7 + i), 5, .28f * a, p); };
    const int nc[4] = {5, 3, 2, 4}; for (int c = 0; c < 4; ++c) for (int i = 0; i < nc[c]; ++i) cart(X(c) + 16 + 126 * float(i % 2), 196 + 112 * float(i / 2) , c * 5 + i, 1);
    float p = Mod(s.t * .55f, 4); int k = int(p); float f = Suave((p - float(k)) * 1.8f); if (k < 3) { float x0 = X(k) + 142, x1 = X(k + 1) + 142; cart(x0 + (x1 - x0) * f, 420 + 60 * float(k) * 0 - 70 * std::sin(f * PI), int(s.t * .55f / 4), 1.5f); } else { cart(X(3) + 142, 420, int(s.t * .55f / 4), 1.5f * (1 - f)); s.T("feito!", X(3) + 198, 400 - 30 * f, 24, .5f * (1 - f), pos[3], true); }
    float bx = 80, by = 560; (void)bx; for (int i = 0; i < 12; ++i) { float h0 = 90 * (1 - float(i) / 12) + 14 * Acaso(i), h1 = 90 * (1 - float(i + 1) / 12) + (i < 11 ? 14 * Acaso(i + 1) : 0); s.L(X(1) + 20 + 19 * float(i), by + 20 + 90 - h0, X(1) + 39 + 19 * float(i), by + 20 + 90 - h1, .32f, s.m.a, 2.5f); } s.L(X(1) + 18, by + 14, X(1) + 18, by + 112, .24f, s.m.b); s.L(X(1) + 18, by + 112, X(1) + 252, by + 112, .24f, s.m.b);
}
void Web(const Tela& s) { // INF321: as janelas do navegador, em wireframe
    auto jan = [&](float x, float y, float w, float h, const S& u, int k, float a) { s.Q(x, y, w, h, .04f * a, s.m.a); s.M(x, y, w, h, .26f * a, s.m.a); s.Q(x, y, w, 34, .1f * a, s.m.a); for (int i = 0; i < 3; ++i) s.D(x + 18 + 18 * float(i), y + 17, 5, .4f * a, i == 0 ? Cor{255, 110, 110} : i == 1 ? Cor{255, 210, 110} : Cor{130, 225, 140}); s.M(x + 76, y + 7, w - 92, 21, .2f * a, s.m.a, 1); s.T(u, x + 86, y + 8, 14, .36f * a, s.m.a);
        SDL_Rect cl{int(s.c.x + x + 2), int(s.c.y + y + 35), int(w - 4), int(h - 37)}; SDL_RenderSetClipRect(s.R, &cl); float ro = Suave(std::fabs(Mod(s.t * .13f + .3f * float(k), 2) - 1)) * 260, Y = y + 52 - ro; s.Q(x + 20, Y, w - 40, 74, .10f * a, s.m.b); s.L(x + 20, Y, x + w - 20, Y + 74, .14f * a, s.m.b, 1.4f); s.L(x + w - 20, Y, x + 20, Y + 74, .14f * a, s.m.b, 1.4f); Y += 92; for (int l = 0; l < 4; ++l) { float cw = (w - 60) / 3; for (int c = 0; c < 3; ++c) s.M(x + 20 + (cw + 10) * float(c), Y, cw, 62, .22f * a, s.m.a); for (int i = 0; i < 3; ++i) s.Q(x + 20, Y + 76 + 15 * float(i), (w - 40) * (.5f + .5f * Acaso(k * 30 + l * 4 + i)), 6, .16f * a, s.m.a); Y += 136; } SDL_RenderSetClipRect(s.R, nullptr); };
    jan(50, 140, 330, 380, "dpi.ufv.br", 0, 1); jan(425, 190, 350, 430, "localhost:3000", 1, 1); jan(820, 140, 330, 380, "github.com", 2, 1);
    const S tg[8] = {"<html>", "<div>", "<a href>", "</div>", "{ }", "404", "=>", "</body>"}; for (int i = 0; i < 12; ++i) s.T(tg[i % 8], 40 + float((i * 5) % 12) * 96, Mod(Acaso(i) * 860 - s.t * (15 + 12 * Acaso(i + 9)), 860) - 40, 22, .2f, i % 3 ? s.m.a : s.m.b);
}
void Threads(const Tela& s) { // INF310: os fios correm soltos e se trancam uns nos outros, como uma tranca
    const Cor c[3] = {s.m.a, s.m.b, {255, 205, 110}}; for (int g = 0; g < 3; ++g) { float cy = 210 + 170 * float(g); for (float x = 0; x < s.W; x += 20) for (int k = 0; k < 3; ++k) { auto Y = [&](float u) { float ab = .5f + .5f * std::sin(u * .0042f + float(g) * 1.9f - s.t * .35f); return cy + (14 + 48 * ab) * std::sin(u * .012f - s.t * .9f + float(k) * 2 * PI / 3 + float(g)); }; float z = std::cos(x * .012f - s.t * .9f + float(k) * 2 * PI / 3 + float(g)); s.L(x, Y(x), x + 20, Y(x + 20), .2f + .1f * z, c[k], 3.4f); }
        for (int k = 0; k < 3; ++k) { float x = Mod(s.t * (70 + 25 * float(k)) + 400 * float(k) + 230 * float(g), s.W), ab = .5f + .5f * std::sin(x * .0042f + float(g) * 1.9f - s.t * .35f), y = cy + (14 + 48 * ab) * std::sin(x * .012f - s.t * .9f + float(k) * 2 * PI / 3 + float(g)); s.D(x, y, 26, .3f, c[k], true); } }
    const S t[3] = {"fork()", "lock()", "join()"}; for (int g = 0; g < 3; ++g) s.T(t[g], 60 + 420 * float(g), 640, 24, .2f, s.m.a);
}
void Monografia(const Tela& s) { // TCC: as paginas do trabalho e a revisao em vermelho
    for (int i = 0; i < 7; ++i) { float x = 20 + float(i) * 168 + 10 * std::sin(s.t * .3f + float(i) * 2), y = Mod(Acaso(i * 5 + 2) * 1100 - s.t * (13 + 9 * Acaso(i)), 1100) - 260, w = 178, h = 246, a = i % 2 ? .8f : 1.2f; s.Q(x, y, w, h, .045f * a, s.m.a); s.M(x, y, w, h, .22f * a, s.m.a); s.Q(x + 38, y + 20, w - 76, 8, .28f * a, s.m.a); for (int l = 0; l < 12; ++l) { if (i % 3 == 1 && l > 3 && l < 9) continue; s.Q(x + 18, y + 46 + 15 * float(l), (w - 36) * (l % 5 == 4 ? .55f : 1), 4, .17f * a, s.m.a); }
        if (i % 3 == 1) { for (int b = 0; b < 5; ++b) { float hb = 14 + 40 * Acaso(i * 9 + b); s.Q(x + 32 + 24 * float(b), y + 172 - hb, 15, hb, .22f * a, s.m.a); } s.Q(x + 26, y + 173, 126, 2, .26f * a, s.m.a); }
        if (i % 3 == 0) { float r = Mod(s.t * .5f + float(i), 4); s.O(x + 95, y + 98, 44, .5f, s.m.b, 3, -2.f, -2.f + 6.4f * std::clamp(r, 0.f, 1.f)); if (r > 1) s.T("citar!", x + 98, y + 142, 24, .5f, s.m.b, false, (r - 1) * 2); } if (i % 3 == 2) { float r = Mod(s.t * .5f + float(i), 4); s.L(x + 18, y + 108, x + 18 + 142 * std::clamp(r, 0.f, 1.f), y + 108, .5f, s.m.b, 3); if (r > 1) s.T("?", x + 150, y + 78, 32, .5f, s.m.b); } }
}
void Algoritmica(const Tela& s) { // INF332: a ordenacao anda e as curvas de complexidade sobem
    const int N = 24; static std::vector<std::vector<int>> pass; static std::vector<std::pair<int, int>> par; if (pass.empty()) { std::vector<int> v(N); for (int i = 0; i < N; ++i) v[size_t(i)] = i + 1; for (int i = N - 1; i > 0; --i) std::swap(v[size_t(i)], v[size_t(Acaso(i * 7) * float(i + 1))]); for (int i = 0; i < N; ++i) for (int j = i; j > 0 && v[size_t(j)] < v[size_t(j - 1)]; --j) { pass.push_back(v); par.emplace_back(j, j - 1); std::swap(v[size_t(j)], v[size_t(j - 1)]); } pass.push_back(v); par.emplace_back(-1, -1); }
    int k = int(Mod(s.t * 22, float(pass.size()) + 40)); k = std::min(k, int(pass.size()) - 1); for (int i = 0; i < N; ++i) { bool on = i == par[size_t(k)].first || i == par[size_t(k)].second; float h = float(pass[size_t(k)][size_t(i)]) * 11.5f, x = 50 + float(i) * 46; s.Q(x, 700 - h, 36, h, on ? .3f : .11f, on ? s.m.b : s.m.a); s.M(x, 700 - h, 36, h, on ? .5f : .24f, on ? s.m.b : s.m.a); }
    s.L(110, 130, 110, 400, .3f, s.m.a); s.L(110, 400, 1080, 400, .3f, s.m.a); float f = Suave(Mod(s.t * .16f, 1.3f)); const S n[4] = {"O(n³)", "O(n²)", "O(n log n)", "O(n)"}; for (int c = 0; c < 4; ++c) { float x0 = 110, y0 = 400; for (int i = 1; i <= int(60 * f); ++i) { float u = float(i) / 60, g = c == 0 ? (std::exp2(u * 9) - 1) / 60 : c == 1 ? u * u * 1.9f : c == 2 ? u * (.35f + .45f * u) : u * .3f, x = 110 + u * 940, y = 400 - g * 260; if (y < 130) { s.T(n[c], x + 8, 132, 21, .36f, c < 2 ? s.m.b : s.m.a); break; } s.L(x0, y0, x, y, .3f, c < 2 ? s.m.b : s.m.a, 2.6f); x0 = x; y0 = y; if (i == 60) s.T(n[c], x - 40, y - 34, 21, .36f, s.m.a); } }
}
void Memoria(const Tela& s) { // INF451: os quadros da memoria, com as paginas entrando e saindo, e o ponteiro do relogio
    int mao = int(s.t * 9) % 264; for (int l = 0; l < 12; ++l) for (int c = 0; c < 22; ++c) { int i = l * 22 + c; float x = 46 + float(c) * 50.5f, y = 120 + float(l) * 46, v = Mod(s.t * .35f + Acaso(i) * 6, 6); int d = int(Acaso(i * 3 + int(s.t * .35f + Acaso(i) * 6) / 6) * 5); Cor k = d == 1 ? s.m.b : d == 2 ? Cor{255, 180, 110} : d == 3 ? Cor{140, 170, 255} : s.m.a; float br = v < .5f ? 1 - v * 2 : 0; if (d) s.Q(x, y, 44, 40, .09f + .22f * br, k); s.M(x, y, 44, 40, .13f + .18f * br, k); if (i == mao) s.M(x - 3, y - 3, 50, 46, .45f, s.m.b, 3); }
}
void Dados(const Tela& s) { // INF425: a amostra cai, o histograma cresce e a curva aparece (os pontos e os eixos ja sao dos ataques)
    const int N = 26; float ap = Mod(s.t * .13f, 1.5f); auto G = [&](float u) { float a = (u - .36f) / .13f, b = (u - .72f) / .09f; return std::exp(-a * a / 2) * .82f + std::exp(-b * b / 2) * .6f; };
    for (int i = 0; i < N; ++i) { float u = (float(i) + .5f) / N, x = 46 + float(i) * 42.8f, al = G(u) * (.82f + .36f * Acaso(i)) * 430 * Suave(ap * 1.6f - .3f * Acaso(i + 40)); bool alto = u > .56f; s.Q(x, 690 - al, 37, al, .12f, alto ? s.m.b : s.m.a); s.M(x, 690 - al, 37, al + 2, .24f, alto ? s.m.b : s.m.a); }
    int n = int(80 * Suave(ap * 2 - 1)); for (int i = 0; i < n; ++i) { float u = float(i) / 80, w = float(i + 1) / 80; s.L(46 + u * 1110, 684 - G(u) * 430, 46 + w * 1110, 684 - G(w) * 430, .38f, {255, 240, 220}, 3); } if (n > 30) { s.L(446, 684, 446, 300, .22f, {255, 240, 220}); s.T("µ1", 456, 292, 24, .34f, s.m.a); } if (n > 66) { s.L(845, 684, 845, 400, .22f, {255, 240, 220}); s.T("µ2", 855, 392, 24, .34f, s.m.b); }
}
void Visao(const Tela& s) { // INF429: o olho em pixels e a janela da convolucao que o varre
    const int NC = 22, NL = 12; const float p = 42, x0 = (s.W - NC * p) / 2, y0 = 130; float o = Mod(s.t * 14, float((NC - 2) * (NL - 2))); int jc = int(o) % (NC - 2), jl = int(o) / (NC - 2);
    for (int l = 0; l < NL; ++l) for (int c = 0; c < NC; ++c) { float u = (float(c) + .5f - NC / 2.f) / (NC / 2.f), v = (float(l) + .5f - NL / 2.f) / (NL / 2.f), ab = 1 - u * u, d = std::hypot(u * 2.0f, v * 1.05f), i = std::fabs(v) < ab * .95f ? .32f : .04f; if (d < .78f && i > .1f) i = .20f; if (d < .36f) i = .03f; if (c == 12 && l == 4) i = .7f; bool lido = l < jl + 1 || (l < jl + 3 && c < jc + 1); s.Q(x0 + float(c) * p, y0 + float(l) * p, p - 3, p - 3, i * .6f, d < .78f && lido ? s.m.b : s.m.a); }
    s.M(x0 + float(jc) * p - 3, y0 + float(jl) * p - 3, 3 * p + 3, 3 * p + 3, .6f, s.m.b, 3); const S k[9] = {"-1", "0", "1", "-2", "0", "2", "-1", "0", "1"}; for (int i = 0; i < 9; ++i) s.T(k[i], x0 + (float(jc + i % 3) + .5f) * p, y0 + (float(jl + i / 3) + .5f) * p, 17, .55f, s.m.b, true);
    for (auto [x, y, a, b] : {std::array<float, 4>{x0 - 18, y0 - 18, 1, 1}, {x0 + NC * p + 15, y0 - 18, -1, 1}, {x0 - 18, y0 + NL * p + 15, 1, -1}, {x0 + NC * p + 15, y0 + NL * p + 15, -1, -1}}) { s.L(x, y, x + 40 * a, y, .4f, s.m.a, 3); s.L(x, y, x, y + 40 * b, .4f, s.m.a, 3); }
}
void Dna(const Tela& s) { // INF491: o alinhamento das sequencias e a arvore das especies (a helice ja e dos ataques)
    const S b[5] = {"A", "T", "C", "G", "-"}; const Cor cb[5] = {{255, 205, 110}, {140, 230, 160}, s.m.a, s.m.b, {160, 170, 190}}; float vel = s.t * 26, d = Mod(vel, 42); int b0 = int(vel / 42);
    for (int c = 0; c < 18; ++c) { int id = c + b0; float x = 480 + float(c) * 42 - d; if (x < 480 || x > 1165) continue; int base = int(Acaso(id * 5) * 4); bool igual = Acaso(id * 7) < .55f; if (igual) s.Q(x - 19, 140, 38, 512, .07f, cb[base]); for (int l = 0; l < 8; ++l) { int k = igual ? base : int(Acaso(id * 31 + l * 3) * 5); s.T(b[k], x, 172 + float(l) * 64, 26, igual ? .36f : .2f, cb[k], true); } }
    float y[15]; float cres = Mod(s.t * .35f, 7); auto R = [&](float x0, float y0, float x1, float y1, float n) { float f = Suave(cres - n); if (f > 0) { s.L(x0, y0, x0, y0 + (y1 - y0) * std::min(1.f, f * 2), .3f, s.m.a, 2.6f); if (f > .5f) s.L(x0, y1, x0 + (x1 - x0) * (f * 2 - 1), y1, .3f, s.m.a, 2.6f); } }; for (int l = 0; l < 8; ++l) y[7 + l] = 172 + float(l) * 64; for (int i = 6; i >= 0; --i) y[i] = (y[2 * i + 1] + y[2 * i + 2]) / 2;
    s.L(40, y[0], 80, y[0], .3f, s.m.a, 2.6f); for (int i = 0; i < 7; ++i) { int n = i < 1 ? 0 : i < 3 ? 1 : 2; float x = 80 + 110 * float(n); for (int j : {1, 2}) R(x, y[i], x + (n == 2 ? 130.f : 110.f), y[2 * i + j], float(n)); } if (cres > 3) for (int l = 0; l < 8; ++l) s.D(436, y[7 + l], 5, .4f, s.m.b);
}
void Plataforma(const Tela& s) { // INF216: a fase de plataforma, em tres camadas que andam em velocidades diferentes
    const float P = 8; auto B = [&](float x, float y, float w, float h, float a, Cor k) { s.Q(std::floor(x / P) * P, std::floor(y / P) * P, w, h, a, k); };
    for (int i = 0; i < 46; ++i) s.Q(Acaso(i) * s.W, Acaso(i + 99) * 420 + 60, 4, 4, .25f + .2f * std::sin(s.t * 2 + float(i)), {255, 255, 255}); s.D(960, 210, 130, .10f, {255, 240, 200}, true); for (int l = -6; l <= 6; ++l) { float w = std::floor(std::sqrt(42.f - float(l * l)) + .5f) * P; s.Q(960 - w, 210 + float(l) * P, 2 * w, P, .3f, {255, 240, 200}); }
    for (int camada = 0; camada < 3; ++camada) { float v = 8 + 20 * float(camada), o = std::floor(s.t * v / P) * P; Cor k = Mix({70, 60, 130}, {24, 20, 48}, float(camada) / 2); for (int i = 0; i <= int(s.W / P); ++i) { float x = float(i) * P + o, h = camada == 0 ? 190 + 80 * std::sin(x * .006f) + 40 * std::sin(x * .013f) : camada == 1 ? 130 + 50 * std::sin(x * .009f + 2) + 24 * std::sin(x * .021f) : 70 + 24 * std::sin(x * .012f + 4); h = std::floor(h / P) * P; s.Q(float(i) * P, s.H - h - 60, P, h + 60, .85f, k); s.Q(float(i) * P, s.H - h - 60, P, P, .5f, Mix(k, s.m.b, .45f)); } }
    float o = s.t * 60; for (int i = -1; i < 6; ++i) { float x = float(i) * 300 - Mod(o, 300); int id = i + int(o / 300); float y = 300 + 190 * Acaso(id * 3); int n = 3 + int(Acaso(id) * 3); for (int j = 0; j < n; ++j) { B(x + float(j) * 40, y, 38, 32, .22f, s.m.a); B(x + float(j) * 40, y, 38, 8, .35f, s.m.b); } for (int j = 0; j < 3; ++j) { float w = 4 + 12 * std::fabs(std::sin(s.t * 3 + float(j) * .4f)); s.Q(x + 30 + float(j) * 36 - w / 2, y - 44, w, 20, .45f, {255, 215, 100}); } }
}
void Lousa(const Tela& s) { // INF191: a lousa da primeira aula
    s.M(24, 100, s.W - 48, 600, .32f, {190, 140, 90}, 10); for (int i = 0; i < 9; ++i) s.L(120 + 118 * float(i), 180 + 380 * Acaso(i), 250 + 118 * float(i), 160 + 380 * Acaso(i), .04f, s.m.a, 34); float c = Mod(s.t, 14); s.T("Olá, mundo!", 90, 150, 58, .32f, s.m.a, false, c * .8f); s.L(92, 226, 92 + 300 * std::clamp(c - 1.3f, 0.f, 1.f), 222, .3f, s.m.b, 4);
    int n = int(s.t) % 16; s.T("decimal", 90, 270, 24, .24f, s.m.a); s.T(std::to_string(n), 200, 262, 34, .36f, s.m.b); s.T("binário", 90, 330, 24, .24f, s.m.a); for (int i = 0; i < 4; ++i) { bool on = n >> (3 - i) & 1; s.M(200 + 52 * float(i), 322, 44, 48, .28f, s.m.a); s.T(on ? "1" : "0", 222 + 52 * float(i), 346, 32, on ? .42f : .22f, on ? s.m.b : s.m.a, true); }
    float x = 860, y = 300; s.M(x - 130, y - 110, 260, 180, .3f, s.m.a, 3); s.L(x - 30, y + 72, x - 46, y + 110, .3f, s.m.a, 3); s.L(x + 30, y + 72, x + 46, y + 110, .3f, s.m.a, 3); s.L(x - 80, y + 110, x + 80, y + 110, .3f, s.m.a, 3); s.T(">_", x - 100, y - 90, 38, std::sin(s.t * 5) > 0 ? .4f : .2f, s.m.b); s.T("entrada", 130, 520, 26, .28f, s.m.a); s.Seta(235, 536, 330, 536, .3f, s.m.a, 3); s.M(345, 500, 220, 70, .3f, s.m.b, 3); s.T("processamento", 455, 535, 25, .32f, s.m.b, true); s.Seta(580, 536, 675, 536, .3f, s.m.a, 3); s.T("saída", 690, 520, 26, .28f, s.m.a); float d = Mod(s.t * 130, 445); s.D(235 + d, 536, 7, .55f, s.m.b);
}
// ------------------------------------------------------------------ o cenario (pixels de 4x4)
struct Pix { const Tela& s; void B(float x, float y, float w, float h, Cor k, float a = 1) const { SDL_SetRenderDrawColor(s.R, Uint8(k.r), Uint8(k.g), Uint8(k.b), Uint8(255 * a)); SDL_FRect q{s.c.x + std::round(x / 4) * 4, s.c.y + std::round(y / 4) * 4, std::round(w / 4) * 4, std::round(h / 4) * 4}; SDL_RenderFillRectF(s.R, &q); } };
void SalaDeAula(Tela& s) { Pix p{s}; p.B(0, 0, s.W, 620, {30, 34, 50}); p.B(0, 600, s.W, 20, {42, 46, 66}); for (int i = 0; i < 12; ++i) for (int j = 0; j < 3; ++j) p.B(float(i) * 120 - (j % 2 ? 60 : 0), 620 + float(j) * 60, 116, 56, {20, 20, 32}); p.B(0, 620, s.W, 180, {14, 14, 24}, .45f);
    p.B(250, 110, 700, 330, {74, 54, 42}); p.B(262, 122, 676, 306, {20, 50, 44}); p.B(262, 122, 676, 306, {40, 80, 70}, .12f); p.B(420, 440, 360, 12, {90, 66, 50}); for (int i = 0; i < 4; ++i) p.B(450 + float(i) * 60, 434, 24, 6, i % 2 ? Cor{160, 160, 170} : Cor{170, 120, 120}); s.forca = 1.1f; const S t[5] = {"INF 110", "for (i = 0; i < n; i++)", "    soma += v[i];", "x = (a + b) / 2", "prova: hoje!"}; float c = Mod(s.t * .9f, 11); for (int i = 0; i < 5; ++i) s.T(t[i], 296, 142 + float(i) * 54, i ? 28 : 38, .34f, i == 4 ? Cor{255, 200, 120} : Cor{215, 235, 225}, false, c - float(i)); s.O(810, 300, 60, .25f, {215, 235, 225}, 3); s.L(810, 300, 810 + 60 * std::cos(s.t * .5f), 300 + 60 * std::sin(s.t * .5f), .25f, {215, 235, 225}, 3);
    for (float x : {40.f, 1000.f}) { p.B(x, 130, 160, 240, {60, 62, 84}); p.B(x + 10, 140, 140, 220, {16, 24, 56}); for (int i = 0; i < 12; ++i) p.B(x + 14 + 130 * Acaso(i + int(x)), 146 + 120 * Acaso(i + 70), 4, 4, {220, 225, 255}, .3f + .3f * std::sin(s.t * 1.5f + float(i))); p.B(x + 10, 310, 140, 50, {10, 28, 34}); for (int i = 0; i < 4; ++i) p.B(x + 14 + 34 * float(i), 296 + 8 * float(i % 2), 24, 20, {10, 28, 34}); p.B(x + 76, 140, 8, 220, {60, 62, 84}); p.B(x + 10, 244, 140, 8, {60, 62, 84}); }
    s.D(1000, 60, 1, 0, {0, 0, 0}); p.B(576, 50, 48, 48, {70, 72, 94}); p.B(582, 56, 36, 36, {170, 172, 186}, .5f); s.L(600, 74, 600 + 13 * std::cos(s.t), 74 + 13 * std::sin(s.t), .8f, {30, 30, 44}, 3);
    for (int l = 0; l < 2; ++l) for (int i = 0; i < 5; ++i) { float x = 60 + float(i) * 240 + (l ? 0.f : 30.f), y = 560 + float(l) * 110, w = 130 + 20 * float(l); p.B(x, y, w, 14, {74, 58, 50}); p.B(x, y + 14, w, 6, {48, 38, 36}); p.B(x + 8, y + 20, 8, 50, {36, 36, 48}); p.B(x + w - 16, y + 20, 8, 50, {36, 36, 48}); if ((i + l) % 2) p.B(x + 30, y - 6, 40, 6, {130, 130, 145}); } }
void Servidores(Tela& s) { Pix p{s}; p.B(0, 0, s.W, s.H, {14, 18, 28}); for (int i = 0; i < 9; ++i) { float f = float(i) / 9; p.B(0, 540 + 260 * f * f, s.W, 4, {34, 44, 62}); } for (int i = -8; i <= 8; ++i) s.L(600 + float(i) * 60, 540, 600 + float(i) * 240, 800, .5f, {34, 44, 62}); p.B(0, 536, s.W, 6, {44, 56, 78}); s.D(600, 300, 380, .16f, {90, 150, 230}, true);
    for (int k = 0; k < 6; ++k) { float x = k < 3 ? 24 + float(k) * 152 : 720 + float(k - 3) * 152, t = 90, w = 144, h = 480; p.B(x - 4, t - 4, w + 8, h + 8, {8, 10, 16}); p.B(x, t, w, h, {30, 36, 50}); for (int u = 0; u < 15; ++u) { float y = t + 10 + float(u) * 31; p.B(x + 8, y, w - 16, 26, {20, 24, 36}); p.B(x + 8, y, w - 16, 3, {48, 56, 76}); for (int j = 0; j < 7; ++j) p.B(x + 56 + float(j) * 10, y + 9, 5, 12, {12, 14, 22}); for (int j = 0; j < 3; ++j) { int id = k * 100 + u * 5 + j; bool on = Acaso(id + int(s.t * (2 + 5 * Acaso(id))) * 31) > .45f; Cor c = j == 0 ? Cor{90, 220, 130} : j == 1 ? Cor{90, 170, 250} : Cor{250, 170, 80}; p.B(x + 16 + float(j) * 12, y + 11, 6, 6, on ? c : Cor{30, 36, 50}, on ? .75f : 1); } } }
    for (int i = 0; i < 9; ++i) { float x = 490 + float(i) * 26; for (int j = 0; j < 20; ++j) { float y = 40 + float(j) * 4; p.B(x + 10 * std::sin(float(i) + float(j) * .12f), y, 5, 5, Mix({200, 90, 90}, {80, 130, 210}, float(i % 3) / 2), .3f); } } p.B(0, 28, s.W, 12, {40, 48, 66}); p.B(0, 40, s.W, 4, {8, 10, 16}); s.M(500, 200, 200, 130, .5f, {90, 110, 150}, 4); s.Q(504, 204, 192, 122, .9f, {8, 16, 20}); const S l[4] = {"$ ps aux", "$ top", "$ kill -9 42", "$ fork()"}; int q = int(s.t * .7f); for (int i = 0; i < 4; ++i) s.T(l[(q + i) % 4], 514, 212 + float(i) * 26, 18, .5f, {120, 235, 150}, false, i == 3 ? Mod(s.t * .7f, 1) * 2 : 1); }
void Biblioteca(Tela& s) { Pix p{s}; p.B(0, 0, s.W, s.H, {24, 18, 22}); const Cor lv[6] = {{96, 40, 46}, {44, 60, 92}, {48, 78, 58}, {106, 82, 46}, {70, 50, 84}, {82, 76, 72}}; for (int k = 0; k < 5; ++k) { float x = 14 + float(k) * 238; if (k == 2) continue; p.B(x, 70, 224, 520, {54, 36, 30}); p.B(x + 10, 80, 204, 500, {18, 12, 14}); for (int l = 0; l < 5; ++l) { float y = 80 + float(l) * 100; p.B(x + 10, y + 92, 204, 8, {66, 46, 36}); float bx = x + 14; for (int i = 0; bx < x + 200; ++i) { int id = k * 1000 + l * 50 + i; float w = 12 + 4 * float(int(Acaso(id) * 4)), h = 56 + 32 * Acaso(id + 7); if (bx + w > x + 212) break; if (Acaso(id + 3) > .08f) { Cor c = lv[int(Acaso(id + 5) * 6)]; p.B(bx, y + 92 - h, w, h, c, .8f); p.B(bx, y + 92 - h + 12, w, 4, Mix(c, {240, 210, 140}, .5f), .7f); } bx += w + 2; } } }
    p.B(490, 90, 220, 330, {58, 44, 42}); p.B(502, 102, 196, 306, {18, 26, 58}); for (int i = 0; i < 22; ++i) p.B(506 + 186 * Acaso(i), 108 + 190 * Acaso(i + 30), 4, 4, {225, 228, 255}, .35f + .3f * std::sin(s.t * 1.4f + float(i))); s.D(640, 170, 22, .7f, {240, 235, 205}); s.D(640, 170, 90, .14f, {240, 235, 205}, true); p.B(596, 102, 8, 306, {58, 44, 42}); p.B(502, 250, 196, 8, {58, 44, 42}); p.B(0, 590, s.W, 210, {38, 26, 26}); for (int i = 0; i < 6; ++i) p.B(0, 590 + float(i) * 36, s.W, 4, {28, 18, 20}); p.B(340, 560, 520, 18, {88, 60, 46}); p.B(356, 578, 14, 110, {60, 40, 34}); p.B(830, 578, 14, 110, {60, 40, 34}); float br = .16f + .02f * std::sin(s.t * 3); for (float x : {430.f, 770.f}) { p.B(x - 4, 512, 8, 48, {130, 104, 60}); p.B(x - 30, 494, 60, 22, {60, 120, 90}); s.D(x, 540, 170, br, {255, 215, 140}, true); } p.B(520, 548, 80, 12, {120, 40, 50}); p.B(528, 536, 70, 12, {50, 80, 120}); p.B(640, 552, 70, 8, {210, 205, 190}, .7f);
    for (int i = 0; i < 26; ++i) s.D(Mod(Acaso(i) * 1200 + 20 * std::sin(s.t * .4f + float(i)), 1200), Mod(Acaso(i + 60) * 700 - s.t * 9, 700), 2.2f, .3f, {255, 225, 170}); }
}
bool Desenhar(SDL_Renderer* R, const SDL_FRect& campo, float e) {
    static const char* est = std::getenv("FUNDO_ESTILO"); static const char* mat = std::getenv("FUNDO_MATERIA"); static const char* em = std::getenv("FUNDO_FASE_EM"); if (!est || !mat) return false; auto it = kTemas.find(mat); if (it == kTemas.end()) return false;
    static float t = 0, rel = 0; static Uint32 ini = 0; (void)ini; rel += .016f; float calor = em ? Suave((rel - float(std::atof(em))) / 1.2f) : 0; t += .016f * (1 + 1.1f * calor); if (rel < .02f) t = 3;
    SDL_BlendMode ant; SDL_GetRenderDrawBlendMode(R, &ant); SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    Tela s{R, campo, e, t, campo.w, campo.h, calor, it->second}; const Cor q{255, 95, 80}; s.m.topo = Mix(s.m.topo, {62, 18, 26}, calor * .8f); s.m.a = Mix(s.m.a, q, calor * .45f); s.m.b = Mix(s.m.b, {255, 200, 120}, calor * .5f); s.forca = 1 + .25f * calor;
    SDL_Vertex v[4] = {s.V(0, 0, s.m.topo, 255), s.V(s.W, 0, s.m.topo, 255), s.V(0, s.H, s.m.base, 255), s.V(s.W, s.H, s.m.base, 255)}; const int ix[6] = {0, 1, 2, 1, 2, 3}; SDL_RenderGeometry(R, nullptr, v, 4, ix, 6); S k = mat;
    if (est[0] == '2') { if (k == "INF110") SalaDeAula(s); else if (k == "INF451") Servidores(s); else Biblioteca(s); s.forca = 1; SDL_Vertex w[4] = {s.V(0, 300, {6, 7, 14}, 40), s.V(s.W, 300, {6, 7, 14}, 40), s.V(0, s.H, {6, 7, 14}, 170), s.V(s.W, s.H, {6, 7, 14}, 170)}; SDL_RenderGeometry(R, nullptr, w, 4, ix, 6); s.H = campo.h; }
    else { if (k != "INF216") s.Grade(); if (k == "INF331" || k == "INF221") s.forca *= .78f; static const std::map<S, void (*)(const Tela&)> d{{"INF110", Algoritmos}, {"INF213", Estruturas}, {"INF250", Circuito}, {"INF220", Banco}, {"INF340", Linguagens}, {"INF331", Automato}, {"INF420", Rede}, {"INF221", Kanban}, {"INF321", Web}, {"INF310", Threads}, {"TCC", Monografia}, {"INF332", Algoritmica}, {"INF451", Memoria}, {"INF425", Dados}, {"INF429", Visao}, {"INF491", Dna}, {"INF216", Plataforma}, {"INF191", Lousa}}; d.at(k)(s); }
    SDL_SetRenderDrawBlendMode(R, ant); return true;
}
}
