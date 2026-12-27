//
// O jogo rodando sozinho, para medir e fotografar.
//

#include "Simulacao.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <utility>

namespace Simulacao {

    namespace {

        bool LerInteiro(const std::string& texto, long& valor) {
            if (texto.empty()) return false;
            char* fim = nullptr;
            errno = 0;
            valor = std::strtol(texto.c_str(), &fim, 10);
            return errno == 0 && fim == texto.c_str() + texto.size();
        }

        bool LerSemSinal(const std::string& texto, unsigned& valor) {
            if (texto.empty() || texto[0] == '-') return false;
            char* fim = nullptr;
            errno = 0;
            const unsigned long v = std::strtoul(texto.c_str(), &fim, 10);
            if (errno != 0 || fim != texto.c_str() + texto.size()) return false;
            valor = static_cast<unsigned>(v);
            return true;
        }

        /// Como o arnes antigo lia o passo (std::atof e a conversao para float): o mesmo numero,
        /// bit a bit, para as medidas de antes e de depois continuarem comparaveis.
        bool LerReal(const std::string& texto, float& valor) {
            if (texto.empty()) return false;
            char* fim = nullptr;
            const double v = std::strtod(texto.c_str(), &fim);
            if (fim != texto.c_str() + texto.size()) return false;
            valor = static_cast<float>(v);
            return true;
        }

        /// A parte do aluno 'quem' num texto de partes separadas por ';', ou a ultima.
        std::string ParteDe(std::string resto, const std::size_t quem) {
            for (std::size_t k = 0;; ++k) {
                const std::size_t corte = resto.find(';');
                if (k == quem || corte == std::string::npos) return resto.substr(0, corte);
                resto = resto.substr(corte + 1);
            }
        }
    }

    bool Configuracao::Ativa() const {
        return !batalha.empty() || semente || variacao || passo > 0.0f || piloto != Piloto::Nenhum ||
               atira || emFoco || poder || relatorio || sairNoFim || imortal || conferirDesenhos ||
               !teclas.empty() || !fotos.empty() ||
               larguraDaJanela > 0 || fimNoQuadro >= 0 || pausaNoQuadro >= 0 || focoNoQuadro >= 0 ||
               !estado.empty() || ajuste >= 0 || !tutorial.empty() || semestre || !aprendizados.empty() ||
               focoSegurado > 0.0f || etapa > 0;
    }

    bool NoCicloDoFoco(const int quadro, const float passo, const float segurado, const float solto) {
        if (segurado <= 0.0f) return false;
        // Sem --passo, o relogio de verdade anda uns 60 quadros por segundo.
        const float segundos = static_cast<float>(quadro) * (passo > 0.0f ? passo : 1.0f / 60.0f);
        return std::fmod(segundos, segurado + std::max(0.0f, solto)) < segurado;
    }

    bool Configuracao::FocoDoPiloto(const int quadro) const {
        if (emFoco) return true;
        return NoCicloDoFoco(quadro, passo, focoSegurado, focoSolto);
    }

    std::string Configuracao::CadernoDe(const std::size_t quem) const { return ParteDe(aprendizados, quem); }
    std::string Configuracao::MelhoriasDe(const std::size_t quem) const { return ParteDe(melhorias, quem); }
    std::string Configuracao::CosmeticosDe(const std::size_t quem) const { return ParteDe(cosmeticos, quem); }

    std::vector<int> LerQuadros(const std::string& lista, std::vector<std::string>* problemas) {
        std::vector<int> quadros;
        size_t i = 0;
        while (i <= lista.size()) {
            size_t j = lista.find(',', i);
            if (j == std::string::npos) j = lista.size();
            const std::string item = lista.substr(i, j - i);
            i = j + 1;
            if (item.empty()) continue;
            long q = 0;
            if (LerInteiro(item, q) && q >= 0) quadros.push_back(static_cast<int>(q));
            else if (problemas) problemas->push_back("quadro que nao se le: \"" + item + "\"");
        }
        return quadros;
    }

    std::vector<Tecla> LerTeclas(const std::string& roteiro, std::vector<std::string>* problemas) {
        std::vector<Tecla> teclas;
        size_t i = 0;
        while (i <= roteiro.size()) {
            size_t j = roteiro.find(',', i);
            if (j == std::string::npos) j = roteiro.size();
            const std::string item = roteiro.substr(i, j - i);
            i = j + 1;
            if (item.empty()) continue;
            const size_t arroba = item.rfind('@');
            long quadro = 0;
            if (arroba == std::string::npos || arroba == 0 || !LerInteiro(item.substr(arroba + 1), quadro) ||
                quadro < 0) {
                if (problemas) problemas->push_back("tecla sem quadro: \"" + item + "\"");
                continue;
            }
            teclas.push_back(Tecla{item.substr(0, arroba), static_cast<int>(quadro)});
        }
        return teclas;
    }

    bool Apertada(const Tecla& tecla, const int quadro) {
        return quadro >= tecla.quadro && quadro < tecla.quadro + kQuadrosDeTecla;
    }

    int Direcao(const float atual, const float alvo) {
        const float d = alvo - atual;
        if (d > 2.0f) return 1;
        if (d < -2.0f) return -1;
        return 0;
    }

    float SentidoDoVaiVem(const float x, const float sentido) {
        if (x > kVaiVemDireita) return -1.0f;
        if (x < kVaiVemEsquerda) return 1.0f;
        return sentido;
    }

    std::optional<float> MiraDaCaca(const float x, const float y, const std::vector<Presa>& presas) {
        std::optional<float> mira;
        float melhor = kAlcanceDaCaca * kAlcanceDaCaca;
        for (const Presa& p : presas) {
            // O tiro sobe reto: o que ja passou por ele nao se pega mais.
            if (p.y >= y) continue;
            const float dx = p.x - x, dy = p.y - y;
            const float d = dx * dx + dy * dy;
            if (d > melhor || (mira && d == melhor)) continue;
            melhor = d;
            mira = p.x;
        }
        return mira;
    }

    bool GastarPontoExtra(const int noBolso, const int cabem, const int perto, const int aVista) {
        return perto >= kAperto || (noBolso >= cabem && aVista >= kValeAPena);
    }

    namespace {
        /// Se ('x', 'y') esta na zona, com 'folga' (px) para fora dela.
        bool Na(const ZonaVista& z, const float x, const float y, const float folga) {
            return x > z.esquerda - folga && x < z.direita + folga && y > z.topo - folga && y < z.chao + folga;
        }
        bool EmAlguma(const std::vector<ZonaVista>& zonas, const float x, const float y, const float folga) {
            return std::any_of(zonas.begin(), zonas.end(), [&](const ZonaVista& z) { return Na(z, x, y, folga); });
        }
    }

    Destino ForaDasZonas(const float x, const float y, const float alvoX, const float alvoY, const float rapidez,
                         const std::vector<ZonaVista>& zonas, const Faixa& faixa) {
        constexpr int kColunas = 36;
        constexpr int kLinhas = 16;
        const bool dentro = EmAlguma(zonas, x, y, kFolgaDaZona);
        const float ax = std::clamp(alvoX, faixa.esquerda, faixa.direita);
        const float ay = std::clamp(alvoY, faixa.topo, faixa.chao);
        if (!dentro && !EmAlguma(zonas, ax, ay, kFolgaDaZona)) return {alvoX, alvoY, false, 0.0f};
        // Quando a dele comeca a machucar; as que acabam antes disso, com folga para entrar, estao abertas.
        float vale = std::numeric_limits<float>::max();
        for (const ZonaVista& z : zonas) {
            if (Na(z, x, y, kFolgaDaZona)) vale = std::min(vale, z.vale);
        }
        std::vector<ZonaVista> fechadas;
        std::copy_if(zonas.begin(), zonas.end(), std::back_inserter(fechadas),
                     [&](const ZonaVista& z) { return !dentro || z.some + kTrocaDeZona > vale; });
        // Se o caminho reto ate (cx, cy) passa por dentro de uma que machuca quando ele chega la. Nas abertas,
        // ele espera na beira.
        const auto atravessa = [&](const float cx, const float cy) {
            const float tempo = std::hypot(cx - x, cy - y) / std::max(1.0f, rapidez);
            for (int k = 1; k <= 8; ++k) {
                const float u = static_cast<float>(k) / 8.0f;
                const float t = tempo * u;
                for (const ZonaVista& z : fechadas) {
                    if (t >= z.vale && t < z.some && Na(z, x + (cx - x) * u, y + (cy - y) * u, 2.0f)) return true;
                }
            }
            return false;
        };
        Destino melhor{x, y, dentro, 0.0f};
        float menor = std::numeric_limits<float>::max();
        for (int c = 0; c <= kColunas; ++c) {
            for (int l = 0; l <= kLinhas; ++l) {
                const float cx = faixa.esquerda + (faixa.direita - faixa.esquerda) * static_cast<float>(c) / kColunas;
                const float cy = faixa.topo + (faixa.chao - faixa.topo) * static_cast<float>(l) / kLinhas;
                if (EmAlguma(fechadas, cx, cy, kFolgaDaZona)) continue;
                const float daqui = std::hypot(cx - x, cy - y);
                const float aoAlvo = std::hypot(cx - ax, cy - ay);
                float custo = dentro ? daqui + 0.3f * aoAlvo : aoAlvo + 0.3f * daqui;
                if (custo >= menor) continue;
                if (atravessa(cx, cy)) custo += 5000.0f;
                if (custo >= menor) continue;
                menor = custo;
                melhor.x = cx;
                melhor.y = cy;
            }
        }
        if (!dentro) return melhor;
        // Quanto sobra: da primeira que machuca, das em que ele esta, tirado o tempo de sair.
        melhor.folga = vale - std::hypot(melhor.x - x, melhor.y - y) / std::max(1.0f, rapidez);
        return melhor;
    }

    Rumo Desviar(const float x, const float y, const float raio, const float rapidez, const std::vector<Ameaca>& ameacas,
                 const float alvoX, const float alvoY, const Faixa& faixa, const Rumo anterior,
                 const std::vector<ZonaVista>& zonas, const Impulso& impulso) {
        // Fugindo de uma zona, o alvo puxa mais - tanto mais quanto menos tempo sobra - e nos dois eixos.
        // Sobrando bastante, ele ainda joga onde estava.
        Destino destino{alvoX, alvoY, false, 0.0f};
        if (!zonas.empty()) {
            const Destino fora = ForaDasZonas(x, y, alvoX, alvoY, rapidez, zonas, faixa);
            if (!fora.fugindo || fora.folga < kSobraNaZona) destino = fora;
        }
        const float pressa = destino.fugindo ? std::clamp(0.03f - 0.03f * destino.folga, 0.008f, 0.03f) : 0.0f;
        const float puxaX = destino.fugindo ? pressa : 0.004f;
        const float puxaY = destino.fugindo ? pressa : 0.002f;
        // Olha quatro instantes adiante; o mais perto pesa mais. A folga e a distancia em que um tiro
        // ja comeca a preocupar.
        constexpr float kOlhar[] = {0.08f, 0.18f, 0.3f, kOlharAdiante};
        constexpr float kPeso[] = {1.6f, 1.2f, 0.8f, 0.5f};
        constexpr float kFolga = 22.0f;
        Rumo melhor = anterior;
        float menor = std::numeric_limits<float>::max(), doAnterior = menor;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const float n = (dx != 0 && dy != 0) ? 0.70710678f : 1.0f;
                // A faixa segura quem esta nela. Quem passou dela - fugindo do que vem de baixo - conta de onde
                // esta: preso a borda, todo rumo daria no mesmo lugar, e ele seguiria subindo, para tras do
                // professor, sem voltar.
                const auto onde = [&](const float t) {
                    const float anda = n * rapidez * (std::min(t, impulso.resta) + std::max(0.0f, t - impulso.resta) / impulso.fator);
                    return std::make_pair(std::clamp(x + static_cast<float>(dx) * anda, std::min(x, faixa.esquerda),
                                                     std::max(x, faixa.direita)),
                                          std::clamp(y + static_cast<float>(dy) * anda, std::min(y, faixa.topo),
                                                     std::max(y, faixa.chao)));
                };
                float custo = 0.0f;
                for (size_t k = 0; k < std::size(kOlhar); ++k) {
                    const float t = kOlhar[k];
                    const auto [px, py] = onde(t);
                    for (const Ameaca& a : ameacas) {
                        const float d = std::hypot(px - (a.x + a.vx * t), py - (a.y + a.vy * t)) - (raio + a.raio);
                        if (d >= kFolga) continue;
                        const float u = (kFolga - d) / kFolga;
                        custo += kPeso[k] * u * u * (d < 0.0f ? 4.0f : 1.0f);
                    }
                    // A zona que machuca custa como um tiro em cima dele.
                    for (const ZonaVista& z : zonas) {
                        if (t >= z.vale - 0.05f && t < z.some && Na(z, px, py, 4.0f)) custo += kPeso[k] * 3.0f;
                    }
                }
                // O alvo puxa de leve, e a parede empurra: encostado nela nao ha para onde fugir.
                const auto [fx, fy] = onde(0.3f);
                custo += puxaX * std::fabs(fx - destino.x) + puxaY * std::fabs(fy - destino.y);
                const float margem = std::min({fx - faixa.esquerda, faixa.direita - fx, fy - faixa.topo, faixa.chao - fy});
                if (margem < 30.0f) custo += 0.01f * (30.0f - margem);
                if (dx == anterior.dx && dy == anterior.dy) doAnterior = custo;
                if (custo < menor) {
                    menor = custo;
                    melhor = Rumo{dx, dy};
                }
            }
        }
        return doAnterior <= menor + 0.02f ? anterior : melhor;
    }

    Salto Saltar(const Vector2 p, const float queda, const bool noChao, const Plataforma::Lado l, const Chao& chao,
                 const float raio, const float rapidez, const std::vector<Ameaca>& ameacas, const float alvo,
                 const Salto anterior) {
        // Os mesmos instantes e pesos de Desviar; a fisica anda em passos curtos ate o ultimo.
        constexpr float kOlhar[] = {0.08f, 0.18f, 0.3f, kOlharAdiante};
        constexpr float kPeso[] = {1.6f, 1.2f, 0.8f, 0.5f};
        constexpr float kFolga = 22.0f;
        constexpr float kPasso = 0.02f;
        const Vector2 g = Plataforma::Direcao(l), t = Plataforma::AoLongo(l);
        Salto melhor = anterior;
        float menor = std::numeric_limits<float>::max(), doAnterior = menor;
        for (int anda = -1; anda <= 1; ++anda) {
            for (int pula = 0; pula <= 1; ++pula) {
                Plataforma::Estado e;
                e.queda = queda;
                e.noChao = noChao;
                const Vector2 intencao = t * (static_cast<float>(anda) * rapidez) + g * (pula != 0 ? -rapidez : 0.0f);
                Vector2 q = p;
                float custo = 0.0f, relogio = 0.0f;
                size_t k = 0;
                while (k < std::size(kOlhar)) {
                    const bool encostou = Vector2::Dot(q, g) >= chao.limite - 0.5f;
                    q = q + Plataforma::Passo(e, l, intencao, encostou, kPasso, rapidez) * kPasso;
                    // O chao segura, e as pontas dele tambem.
                    const float fundo = Vector2::Dot(q, g) - chao.limite;
                    if (fundo > 0.0f) q = q - g * fundo;
                    const float ao = Vector2::Dot(q, t);
                    if (ao < chao.de) q = q + t * (chao.de - ao);
                    if (ao > chao.ate) q = q - t * (ao - chao.ate);
                    relogio += kPasso;
                    if (relogio + 1e-4f < kOlhar[k]) continue;
                    for (const Ameaca& a : ameacas) {
                        const float d = std::hypot(q.x - (a.x + a.vx * relogio), q.y - (a.y + a.vy * relogio)) - (raio + a.raio);
                        if (d >= kFolga) continue;
                        const float u = (kFolga - d) / kFolga;
                        custo += kPeso[k] * u * u * (d < 0.0f ? 4.0f : 1.0f);
                    }
                    ++k;
                }
                // O alvo puxa de leve; e pular a toa custa um pouco: no ar nao se foge para o lado.
                custo += 0.004f * std::fabs(Vector2::Dot(q, t) - alvo) + (pula != 0 ? 0.01f : 0.0f);
                const bool igual = anda == anterior.anda && (pula != 0) == anterior.pula;
                if (igual) doAnterior = custo;
                if (custo < menor) {
                    menor = custo;
                    melhor = Salto{anda, pula != 0};
                }
            }
        }
        return doAnterior <= menor + 0.02f ? anterior : melhor;
    }

    namespace {
        /// Os parametros que so guardam um texto.
        constexpr std::pair<const char*, std::string Configuracao::*> kTextos[] = {
            {"--batalha", &Configuracao::batalha},           {"--orientador", &Configuracao::orientador},
            {"--candidatos", &Configuracao::candidatos},     {"--cena", &Configuracao::cena},
            {"--atividades", &Configuracao::atividades},     {"--estado", &Configuracao::estado},
            {"--fotos-em", &Configuracao::pastaDasFotos},    {"--aprendizados", &Configuracao::aprendizados},
            {"--melhorias", &Configuracao::melhorias},       {"--cosmeticos", &Configuracao::cosmeticos},
            {"--mencoes", &Configuracao::mencoes},
        };
        /// Os que so ligam alguma coisa.
        constexpr std::pair<const char*, bool Configuracao::*> kBandeiras[] = {
            {"--dificil", &Configuracao::dificil},       {"--semestre", &Configuracao::semestre},
            {"--atira", &Configuracao::atira},           {"--em-foco", &Configuracao::emFoco},
            {"--poder", &Configuracao::poder},           {"--relatorio", &Configuracao::relatorio},
            {"--sair-no-fim", &Configuracao::sairNoFim}, {"--imortal", &Configuracao::imortal},
            {"--fim-aprovado", &Configuracao::fimAprovado}, {"--conferir-desenhos", &Configuracao::conferirDesenhos},
        };

        /// O campo do parametro 'nome' em 'tabela', ou nulo.
        template <typename Campo, std::size_t N>
        Campo Configuracao::* Achar(const std::pair<const char*, Campo Configuracao::*> (&tabela)[N],
                                    const std::string& nome) {
            for (const auto& [parametro, campo] : tabela) if (nome == parametro) return campo;
            return nullptr;
        }
    }

    Configuracao Ler(const std::vector<std::string>& argumentos, std::vector<std::string>* problemas) {
        Configuracao c;
        const auto problema = [&](const std::string& p) { if (problemas) problemas->push_back(p); };

        for (size_t i = 0; i < argumentos.size(); ++i) {
            const std::string& a = argumentos[i];
            // O valor, para quem tem um; sem ele, o parametro e ignorado e dito.
            const auto valor = [&](std::string& destino) {
                if (i + 1 >= argumentos.size()) { problema(a + " sem valor"); return false; }
                destino = argumentos[++i];
                return true;
            };
            std::string v;

            if (const auto texto = Achar(kTextos, a)) { valor(c.*texto); }
            else if (const auto bandeira = Achar(kBandeiras, a)) { c.*bandeira = true; }
            else if (a == "--tutorial") {
                if (!valor(c.tutorial)) continue;
                if (c.tutorial != "solo" && c.tutorial != "dupla" && c.tutorial != "os-dois") {
                    problema(a + " precisa ser solo, dupla ou os-dois");
                    c.tutorial.clear();
                }
            }
            else if (a == "--horas") {
                long n = 0;
                if (!valor(v)) continue;
                if (LerInteiro(v, n) && n >= 0 && n <= 9999) c.horas = static_cast<int>(n);
                else problema("--horas precisa de um numero de 0 a 9999");
            }
            else if (a == "--etapa") {
                long n = 0;
                if (!valor(v)) continue;
                if (LerInteiro(v, n) && n >= 1 && n <= 99) c.etapa = static_cast<int>(n);
                else problema("--etapa precisa de um numero de 1 em diante");
            }
            else if (a == "--foco-em-ciclos") {
                if (!valor(v)) continue;
                float segurado = 0.0f;
                float solto = 0.0f;
                if (std::sscanf(v.c_str(), "%f,%f", &segurado, &solto) == 2 && segurado > 0.0f && solto > 0.0f) {
                    c.focoSegurado = segurado;
                    c.focoSolto = solto;
                } else {
                    problema(a + " precisa de dois tempos positivos, como 1.2,0.8");
                }
            }
            else if (a == "--natal") { c.natal = true; }
            else if (a == "--sem-natal") { c.natal = false; }
            else if (a == "--ajuste") {
                unsigned n = 0;
                if (!valor(v)) continue;
                if (LerSemSinal(v, n)) c.ajuste = static_cast<int>(n);
                else problema(a + " precisa de um numero inteiro sem sinal");
            }
            else if (a == "--jogadores") {
                long n = 0;
                if (!valor(v)) continue;
                if (LerInteiro(v, n) && (n == 1 || n == 2)) c.jogadores = static_cast<int>(n);
                else problema("--jogadores precisa de 1 ou 2");
            }
            else if (a == "--semente" || a == "--variacao") {
                unsigned n = 0;
                if (!valor(v)) continue;
                if (LerSemSinal(v, n)) (a == "--semente" ? c.semente : c.variacao) = n;
                else problema(a + " precisa de um numero inteiro sem sinal");
            }
            else if (a == "--passo") {
                float s = 0.0f;
                if (!valor(v)) continue;
                if (LerReal(v, s) && s > 0.0f) c.passo = s;
                else problema("--passo precisa de segundos maiores que zero");
            }
            else if (a == "--fim-nota") {
                float n = 0.0f;
                if (!valor(v)) continue;
                if (LerReal(v, n)) c.fimComNota = n;
                else problema("--fim-nota precisa de um numero");
            }
            else if (a == "--fim-em" || a == "--pausa-em" || a == "--foco-em") {
                long q = 0;
                if (!valor(v)) continue;
                if (LerInteiro(v, q) && q >= 0) {
                    (a == "--fim-em" ? c.fimNoQuadro : a == "--pausa-em" ? c.pausaNoQuadro : c.focoNoQuadro) =
                        static_cast<int>(q);
                } else problema(a + " precisa de um numero de quadro");
            }
            else if (a == "--jogadas" || a == "--adiante" || a == "--processos") {
                long n = 0;
                if (!valor(v)) continue;
                if (LerInteiro(v, n) && n >= (a == "--jogadas" ? 8 : 1) && n <= 10000) {
                    (a == "--jogadas" ? c.jogadas : a == "--adiante" ? c.adiante : c.processos) = static_cast<int>(n);
                } else problema(a + " precisa de um numero que sirva");
            }
            else if (a == "--piloto") {
                if (!valor(v)) continue;
                if (v == "segue") c.piloto = Piloto::Segue;
                else if (v == "parado") c.piloto = Piloto::Parado;
                else if (v == "vaivem") c.piloto = Piloto::VaiVem;
                else if (v == "esquiva") c.piloto = Piloto::Esquiva;
                else if (v == "caca") c.piloto = Piloto::Caca;
                else if (v == "preve") c.piloto = Piloto::Preve;
                else problema("piloto desconhecido: \"" + v + "\"");
            }
            else if (a == "--teclas") {
                if (valor(v)) {
                    for (const Tecla& t : LerTeclas(v, problemas)) c.teclas.push_back(t);
                }
            }
            else if (a == "--fotos") {
                if (valor(v)) {
                    for (const int q : LerQuadros(v, problemas)) c.fotos.push_back(q);
                }
            }
            else if (a == "--janela") {
                int l = 0, h = 0;
                char resto = 0;
                if (!valor(v)) continue;
                if (std::sscanf(v.c_str(), "%dx%d%c", &l, &h, &resto) == 2 && l > 0 && h > 0) {
                    c.larguraDaJanela = l;
                    c.alturaDaJanela = h;
                } else problema("--janela precisa de LARGURAxALTURA");
            }
            // O resto e de outro leitor (Gabinete::Ler), ou de ninguem.
        }
        return c;
    }

    Vector2 AlvoNaDupla(const NaDupla& d, const Vector2 alvo, const bool segueOChefe) {
        // 1. De branco: ate o parceiro.
        if (d.deBranco) return d.parceiro;
        // 2. O parceiro de branco: ate ele.
        if (d.parceiroDeBranco) return d.parceiro;
        // 3. O de sempre, cada um para o seu lado. O lugar exato nao se desvia - menos com --em-foco,
        // que mede o fio: ali os dois ficam um de cada lado dele, e nao empilhados no mesmo ponto.
        if (!segueOChefe && !d.emFoco) return alvo;
        const float lado = d.emFoco ? kLadoNoFio : kLadoNaDupla;
        return Vector2(alvo.x + (d.eu == 0 ? -lado : lado), alvo.y);
    }
}
