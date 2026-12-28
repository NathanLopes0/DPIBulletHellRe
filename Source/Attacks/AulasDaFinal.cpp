//
// O que cada professor do semestre faz no atualizar(dt) da Fase Final (AulasDaFinal.h).
//

#include "AulasDaFinal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <set>

namespace AulasDaFinal {

    namespace {
        /// O que um padrao tem na mao em cada passo.
        struct Quadro {
            int passo;
            Casa professor;
            Casa aluno;
            Memoria& m;
            Variacao::Sorteio& s;
            int colunas;
            int linhas;
        };
        using Blocos = std::vector<Bloco>;

        const std::vector<Trecho> kCai = {{0, 1, 0}};
        constexpr int kMaisQueUmPasso = 3;

        bool PertoDeAlguem(const Casa k, const std::vector<Casa>& alunos) {
            return std::any_of(alunos.begin(), alunos.end(), [&](const Casa a) {
                return std::max(std::abs(a.coluna - k.coluna), std::abs(a.linha - k.linha)) < kLongeDeQuemJoga;
            });
        }

        int Sinal(const int x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }
        /// O resto que nunca e negativo.
        int Resto(const int x, const int n) { return ((x % n) + n) % n; }

        void Retangulo(Blocos& b, const Casa de, const int largura, const int altura, const int rascunho, const std::vector<Trecho>& caminho, const int dura = 0) {
            for (int l = 0; l < altura; ++l) {
                for (int k = 0; k < largura; ++k) b.push_back(Bloco{Casa{de.coluna + k, de.linha + l}, rascunho, caminho, dura, {}});
            }
        }

        /// Um que desce de lado ate a coluna de quem joga, e dai cai.
        Bloco Atras(const Casa de, const Casa aluno) {
            const int longe = aluno.coluna - de.coluna, rumo = Sinal(longe), desce = std::max(1, aluno.linha - de.linha);
            Bloco b{de, 1, {}, 0, {}};
            // Longe demais para a diagonal: antes ele anda reto para o lado.
            if (std::abs(longe) > desce) b.caminho.push_back(Trecho{rumo, 0, std::abs(longe) - desce});
            if (longe != 0) b.caminho.push_back(Trecho{rumo, 1, std::min(std::abs(longe), desce)});
            b.caminho.push_back(Trecho{0, 1, 0});
            return b;
        }

        // INF 110: for (int i = 0; i <= n; i++). O i corre o chao, de quatro em quatro casas, e de cada uma sobe um par;
        // na volta seguinte ele passa pelas que faltaram.
        Blocos Andre(const Quadro& q) {
            Blocos b;
            const int volta = q.passo / 8, i = q.passo % 8;
            for (const int indice : {i, i + 4}) {
                const int coluna = Resto(4 * indice + 2 * (volta % 2), q.colunas + 2);
                Retangulo(b, Casa{volta % 4 < 2 ? coluna : q.colunas - 2 - coluna, q.linhas - 1}, 2, 1, 2, {{0, -1, 0}});
            }
            return b;
        }

        // INF 213: a arvore binaria. Cada nivel nasce um passo depois do de cima, e ela cai inteira.
        Blocos Salles(const Quadro& q) {
            Blocos b;
            if (q.passo % 7 != 0) return b;
            // Os nos ficam de duas em duas colunas: com a raiz na mesma paridade, um deles cai em quem joga.
            int raiz = q.colunas / 2 + q.s.Inteiro(-2, 1);
            if ((q.aluno.coluna - raiz) % 2 != 0) ++raiz;
            std::vector<int> nivel = {raiz};
            for (int n = 0, abre = 8; n < 4; ++n, abre /= 2) {
                std::vector<int> filhos;
                for (std::size_t k = 0; k < nivel.size(); ++k) {
                    Bloco no{Casa{nivel[k], 2 * n}, 1 + n, {{0, 0, 3 - n}, {0, 1, 0}}, 0, {}};
                    if (n == 3) no.caminho = kCai;
                    if (n > 0) no.liga = Casa{k % 2 == 0 ? 2 * abre : -2 * abre, -2};
                    b.push_back(no);
                    filhos.push_back(nivel[k] - abre);
                    filhos.push_back(nivel[k] + abre);
                }
                nivel = filhos;
            }
            return b;
        }

        // INF 250: os registradores. Cada um e uma palavra de bits que desce deslocando, um para a esquerda e o
        // seguinte para a direita.
        Blocos Ricardo(const Quadro& q) {
            Blocos b;
            if (q.passo % 4 != 0) return b;
            const int rumo = (q.passo / 4) % 2 == 0 ? -1 : 1, fora = q.linhas + 2;
            int k = -fora;
            while (k < q.colunas + fora) {
                const int uns = q.s.Inteiro(2, 4);
                Retangulo(b, Casa{k, 0}, uns, 1, 1, {{rumo, 1, 0}});
                k += uns + q.s.Inteiro(3, 4);
            }
            return b;
        }

        // INF 220: SELECT * FROM blocos WHERE. A consulta varre a coluna em que quem joga esta, e outra; depois, a linha.
        Blocos Thiago(const Quadro& q) {
            Blocos b;
            const int k = q.passo % 6;
            if (k == 0) {
                const int uma = q.aluno.coluna + q.s.Inteiro(-1, 1), outra = Resto(uma + q.s.Inteiro(9, q.colunas - 9), q.colunas);
                for (const int meio : {uma, outra}) {
                    for (int l = 2; l < q.linhas; ++l) Retangulo(b, Casa{meio - 2, l}, 5, 1, 2 + l / 6, {{0, 0, 0}}, 1);
                }
            } else if (k == 3) {
                Retangulo(b, Casa{0, std::clamp(q.aluno.linha - q.s.Inteiro(0, 1), 5, q.linhas - 2)}, q.colunas, 2, 3, {{0, 0, 0}}, 1);
            }
            return b;
        }

        // INF 340: while true do gira. Quatro bracos saem dele, um rumo adiante a cada passo: a espiral.
        Blocos Luizinho(const Quadro& q) {
            constexpr std::array<std::array<int, 2>, 16> kRumos = {{{2, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 2}, {-1, 2}, {-1, 1}, {-2, 1},
                                                                    {-2, 0}, {-2, -1}, {-1, -1}, {-1, -2}, {0, -2}, {1, -2}, {1, -1}, {2, -1}}};
            Blocos b;
            // repeat until: depois de doze passos ela gira para o outro lado.
            const int volta = q.passo % 24, k = volta < 12 ? volta : 24 - volta;
            for (int braco = 0; braco < 4; ++braco) {
                const auto& r = kRumos[static_cast<std::size_t>((k + 4 * braco) % 16)];
                b.push_back(Bloco{Casa{q.professor.coluna + r[0], q.professor.linha + r[1]}, 1, {{r[0], r[1], 0}}, 0, {}});
            }
            // E, de quatro em quatro, um que vai buscar quem joga.
            if (q.passo % 4 == 0) b.push_back(Atras(q.professor, q.aluno));
            return b;
        }

        // INF 331: a maquina de Turing dele, o castor mais ocupado de quatro estados. A cabeca corre a fita, duas casas
        // da grade por casa dela; o 1 que ela escreve cai reto, e o 0 persegue.
        Blocos Vladimir(const Quadro& q) {
            struct Regra {
                int escreve, anda, estado;
            };
            constexpr std::array<std::array<Regra, 2>, 4> kRegras = {{{{{1, 1, 1}, {1, -1, 1}}}, {{{1, -1, 0}, {0, -1, 2}}},
                                                                      {{{1, 1, -1}, {1, -1, 3}}}, {{{1, 1, 3}, {0, 1, 0}}}}};
            Blocos b;
            const int casas = q.colunas / 2;
            if (!q.m.comecou) {
                q.m.fila.assign(static_cast<std::size_t>(casas), 0);
                q.m.a = casas / 2;
            }
            for (int vez = 0; vez < 2; ++vez) {
                int& lido = q.m.fila[static_cast<std::size_t>(q.m.a)];
                const Regra& r = kRegras[static_cast<std::size_t>(q.m.b)][static_cast<std::size_t>(lido)];
                const Casa cabeca{2 * q.m.a, 3};
                lido = r.escreve;
                if (r.escreve == 1) {
                    Retangulo(b, cabeca, 2, 1, 1, kCai);
                } else {
                    b.push_back(Atras(cabeca, q.aluno));
                }
                q.m.a = Resto(q.m.a + r.anda, casas);
                // Parou: a fita e apagada, e ela recomeca.
                if (r.estado < 0) std::fill(q.m.fila.begin(), q.m.fila.end(), 0);
                q.m.b = std::max(0, r.estado);
            }
            return b;
        }

        // INF 420: o proximo token. O modelo chuta onde quem joga vai estar, e manda para la o mais provavel; os outros
        // dois da lista caem dos lados.
        Blocos Julio(const Quadro& q) {
            Blocos b;
            if (q.passo % 3 != 0) return b;
            const int vai = std::clamp(q.aluno.coluna + (q.aluno.coluna - q.m.antes.coluna) * 4, 1, q.colunas - 2);
            Retangulo(b, Casa{vai - 1, 0}, 3, 2, 2, {{0, 2, 0}});
            Retangulo(b, Casa{vai - q.s.Inteiro(5, 9), 0}, 2, 1, 2, {{0, 2, 0}});
            Retangulo(b, Casa{vai + q.s.Inteiro(4, 8), 0}, 2, 1, 2, {{0, 2, 0}});
            return b;
        }

        // INF 221: a cascata. Cada etapa comeca um passo depois da anterior, um degrau abaixo - e sempre falta uma, que e
        // por onde se passa.
        Blocos MariaLucia(const Quadro& q) {
            constexpr int kEtapas = 6;
            Blocos b;
            if (q.passo % 8 != 0) return b;
            const int largura = q.colunas / kEtapas;
            const bool volta = (q.passo / 8) % 2 != 0;
            // A que falta fica ao lado da ultima que faltou; a primeira, perto de quem joga.
            if (!q.m.comecou) q.m.a = q.aluno.coluna / largura;
            else q.m.a += q.s.Chance(0.5f) ? 1 : -1;
            q.m.a = q.m.a < 0 ? 1 : q.m.a >= kEtapas ? kEtapas - 2 : q.m.a;
            for (int j = 0; j < kEtapas; ++j) {
                const int etapa = volta ? kEtapas - 1 - j : j;
                if (etapa == q.m.a) continue;
                Retangulo(b, Casa{etapa * largura, j}, largura, 1, 1 + j, kCai);
            }
            return b;
        }

        // INF 321: display: grid. As caixas aparecem todas de uma vez, no campo inteiro, com o espaco entre elas; na
        // seguinte, a grade inteira esta noutro lugar.
        Blocos Lucas(const Quadro& q) {
            constexpr int kCaixa = 2, kEspaco = 3;
            Blocos b;
            if (q.passo % 5 != 0) return b;
            // Uma caixa sempre em cima de quem joga.
            const int c0 = Resto(q.aluno.coluna - q.s.Inteiro(0, 1), kCaixa + kEspaco), l0 = Resto(q.aluno.linha - q.s.Inteiro(0, 1), kCaixa + kEspaco);
            for (int c = c0 - kCaixa - kEspaco; c < q.colunas; c += kCaixa + kEspaco) {
                for (int l = l0; l < q.linhas; l += kCaixa + kEspaco) Retangulo(b, Casa{c, l}, kCaixa, kCaixa, 3, {{0, 0, 0}}, 2);
            }
            return b;
        }

        // INF 310: a barreira. As threads chegam cada uma a seu tempo e esperam na porta; quando a ultima chega, o V(s)
        // solta todas de uma vez.
        Blocos Vitor(const Quadro& q) {
            constexpr int kThreads = 5, kEntre = 6, kSolta = 8;
            Blocos b;
            const int k = q.passo % 7;
            if (k == 0) {
                q.m.fila.resize(kThreads);
                std::iota(q.m.fila.begin(), q.m.fila.end(), 0);
                q.s.Embaralhar(q.m.fila);
                if (!q.m.comecou) q.m.a = q.s.Inteiro(0, kEntre - 1);
                else q.m.a = Resto(q.m.a + (q.s.Chance(0.5f) ? 2 : -2), kEntre);
            }
            if (k >= kThreads) return b;
            const int coluna = q.m.a + kEntre * q.m.fila[static_cast<std::size_t>(k)];
            const std::vector<Trecho> caminho = {{0, 3, 2}, {0, 0, kSolta - k - 3}, {0, 2, 0}};
            Retangulo(b, Casa{coluna, 0}, 4, 2, 1, caminho);
            // A que passa da borda entra pelo outro lado.
            if (coluna + 4 > q.colunas) Retangulo(b, Casa{coluna - q.colunas, 0}, 4, 2, 1, caminho);
            return b;
        }

        // INF 332: T(n) = 2T(n/2) + n. A barra desce, se parte no meio, e cada metade se parte de novo, ate sobrar o par.
        Blocos Arroyo(const Quadro& q) {
            Blocos b;
            if (q.passo % 6 != 0) return b;
            // O meio fica vazio: quem joga esta embaixo do primeiro par de um dos lados.
            const int meio = std::clamp(q.aluno.coluna + (q.s.Chance(0.5f) ? 2 : -1), 9, q.colunas - 9);
            for (int k = 0; k < 16; ++k) {
                const int metade = k < 8 ? -1 : 1, quarto = k % 8 < 4 ? -1 : 1, par = k % 4 < 2 ? -1 : 1;
                b.push_back(Bloco{Casa{meio - 8 + k, 0}, 1, {{0, 1, 1}, {metade, 1, 4}, {quarto, 1, 2}, {par, 1, 1}, {0, 1, 0}}, 0, {}});
            }
            return b;
        }

        // INF 451: Round Robin. As colunas sao sete processos, e a cada quantum o da vez roda: o bloco dele despenca. Um
        // em cada tres e o de quem joga.
        Blocos Goulart(const Quadro& q) {
            constexpr int kProcessos = 7, kLargura = 4;
            Blocos b;
            if (q.passo % 3 != 0) return b;
            if (!q.m.comecou) {
                q.m.fila.resize(kProcessos);
                std::iota(q.m.fila.begin(), q.m.fila.end(), 0);
                q.s.Embaralhar(q.m.fila);
            }
            const int quantum = q.passo / 3, beirada = (q.colunas - kProcessos * kLargura) / 2;
            const int dele = std::clamp((q.aluno.coluna - beirada) / kLargura, 0, kProcessos - 1);
            const int uma = quantum % 3 == 0 ? dele : q.m.fila[static_cast<std::size_t>(quantum % kProcessos)];
            const int outra = q.m.fila[static_cast<std::size_t>((quantum + 3) % kProcessos)];
            Retangulo(b, Casa{beirada + kLargura * uma, 0}, kLargura, 2, 2, {{0, 2, 0}});
            // Nunca dois vizinhos: dos dois lados de quem despenca ha para onde ir.
            if (std::abs(outra - uma) > 1) Retangulo(b, Casa{beirada + kLargura * outra, 0}, kLargura, 2, 2, {{0, 2, 0}});
            return b;
        }

        // INF 425: as k-medias. Os pontos de cada grupo andam para o centroide dele - um deles, quem joga.
        Blocos Daniel(const Quadro& q) {
            Blocos b;
            if (q.passo % 4 != 0) return b;
            const Casa outro{q.s.Inteiro(4, q.colunas - 5), q.s.Inteiro(7, q.linhas - 4)};
            const Casa espelho{q.colunas - 1 - outro.coluna, q.s.Inteiro(7, q.linhas - 4)};
            for (const Casa centro : {q.aluno, outro, espelho}) {
                for (int dc = -1; dc <= 1; ++dc) {
                    for (int dl = -1; dl <= 1; ++dl) {
                        if (dc == 0 && dl == 0) continue;
                        // Os da diagonal estao mais longe: ficam uma casa mais perto, e esperam.
                        const int longe = dc != 0 && dl != 0 ? 4 : 5;
                        b.push_back(Bloco{Casa{centro.coluna + dc * longe, centro.linha + dl * longe}, 2, {{0, 0, 6 - longe}, {-dc, -dl, 0}}, 7, {}});
                    }
                }
            }
            return b;
        }

        // INF 429: a convolucao. O kernel de 3 x 3 varre a imagem de tres em tres: de lado na faixa de quem joga, e depois
        // de cima para baixo.
        Blocos Michel(const Quadro& q) {
            Blocos b;
            if (q.passo % 3 != 0) return b;
            const int vez = q.passo / 3;
            if (vez % 2 == 0) {
                const bool daDireita = vez % 4 != 0;
                const int linha = std::clamp(q.aluno.linha - q.s.Inteiro(0, 2), 5, q.linhas - 3);
                Retangulo(b, Casa{daDireita ? q.colunas - 3 : 0, linha}, 3, 3, 2, {{daDireita ? -3 : 3, 0, 0}});
            } else {
                const int coluna = std::clamp(q.aluno.coluna - q.s.Inteiro(0, 2), 0, q.colunas - 3);
                Retangulo(b, Casa{coluna, 0}, 3, 3, 2, {{0, 3, 0}});
                Retangulo(b, Casa{Resto(coluna + q.s.Inteiro(8, q.colunas - 10), q.colunas - 2), 0}, 3, 3, 2, {{0, 3, 0}});
            }
            return b;
        }

        // INF 491: a dupla helice. Tres moleculas descem torcendo, com as bases ligando as duas fitas, e andam de lado.
        Blocos Sabrina(const Quadro& q) {
            constexpr int kMoleculas = 3;
            Blocos b;
            const float t = static_cast<float>(q.passo);
            const int abre = static_cast<int>(std::lround(3.0f * std::sin(t * 0.55f)));
            const int desvio = static_cast<int>(std::lround(3.0f * std::sin(t * 0.17f)));
            for (int k = 0; k < kMoleculas; ++k) {
                const int meio = q.colunas * (2 * k + 1) / (2 * kMoleculas) + desvio;
                b.push_back(Bloco{Casa{meio - abre, 0}, 1, kCai, 0, Casa{2 * abre, 0}});
                if (abre != 0) b.push_back(Bloco{Casa{meio + abre, 0}, 1, kCai, 0, {}});
            }
            return b;
        }

        // INF 281: s.a. a <= x <= b. As restricoes enchem o campo inteiro, menos a regiao viavel, que anda.
        Blocos Mauro(const Quadro& q) {
            constexpr int kMeia = 2;
            Blocos b;
            if (q.passo % 4 != 0) return b;
            const int de = kMeia, ate = q.colunas - 1 - kMeia;
            q.m.a = std::clamp((q.m.comecou ? q.m.a : q.aluno.coluna) + q.s.Inteiro(1, 3) * (q.s.Chance(0.5f) ? 1 : -1), de, ate);
            for (int k = 0; k < q.colunas; ++k) {
                if (std::abs(k - q.m.a) > kMeia) b.push_back(Bloco{Casa{k, 0}, 1, kCai, 0, {}});
            }
            return b;
        }

        struct Aula {
            const char* chefe;
            const char* lema;
            Blocos (*passo)(const Quadro&);
        };
        constexpr std::array<Aula, 16> kAulas = {{{"andre", "for (int i = 0; i <= n; i++)", Andre},
                                                  {"salles", "raiz = inserir(raiz, bloco);", Salles},
                                                  {"ricardo", "r0 <<= 1;   r1 >>= 1;", Ricardo},
                                                  {"thiago", "SELECT * FROM blocos WHERE ...", Thiago},
                                                  {"luizinho", "while true do gira;", Luizinho},
                                                  {"vladimir", "(A, 0) -> (B, 1, direita)", Vladimir},
                                                  {"julio", "token = argmax(p);", Julio},
                                                  {"marialucia", "requisitos > projeto > testes", MariaLucia},
                                                  {"lucas", "display: grid;  gap: 3;", Lucas},
                                                  {"vitor", "P(s);  barreira();  V(s);", Vitor},
                                                  {"arroyo", "T(n) = 2T(n/2) + n", Arroyo},
                                                  {"goulart", "Round Robin, quantum = 3", Goulart},
                                                  {"daniel", "KMeans(n_clusters=3)", Daniel},
                                                  {"michel", "Conv2d(kernel=3, stride=3)", Michel},
                                                  {"sabrina", "A-T  C-G  G-C  T-A", Sabrina},
                                                  {"mauro", "s.a.  a <= x <= b", Mauro}}};

        const Aula* AulaDe(const std::string& chefe) {
            const auto it = std::find_if(kAulas.begin(), kAulas.end(), [&](const Aula& a) { return chefe == a.chefe; });
            return it == kAulas.end() ? nullptr : &*it;
        }
    }

    // ---- Um bloco ----

    bool Valendo(const Bloco& b, const int idade) {
        return idade >= b.rascunho && (b.dura <= 0 || idade < b.rascunho + b.dura);
    }

    Trecho Andando(const Bloco& b, const int idade) {
        int andou = idade - b.rascunho;
        if (andou < 0) return Trecho{0, 0, 0};
        for (const Trecho& t : b.caminho) {
            if (t.passos <= 0 || andou < t.passos) return t;
            andou -= t.passos;
        }
        return Trecho{0, 0, 0};
    }

    Casa Onde(const Bloco& b, const int idade) {
        int falta = idade - b.rascunho;
        Casa k = b.onde;
        for (const Trecho& t : b.caminho) {
            if (falta <= 0) break;
            const int passos = t.passos <= 0 ? falta : std::min(falta, t.passos);
            k.coluna += t.dc * passos;
            k.linha += t.dl * passos;
            falta -= passos;
        }
        return k;
    }

    bool Acabou(const Bloco& b, const int idade, const Campo& c) {
        if (idade < 0 || (b.dura > 0 && idade >= b.rascunho + b.dura)) return true;
        const Casa k = Onde(b, idade);
        const Trecho v = idade < b.rascunho && !b.caminho.empty() ? b.caminho.front() : Andando(b, idade);
        return (k.coluna < 0 && v.dc <= 0) || (k.coluna >= MotorDoJogo::Colunas(c) && v.dc >= 0) ||
               (k.linha < 0 && v.dl <= 0) || (k.linha >= MotorDoJogo::Linhas(c) && v.dl >= 0);
    }

    Bloco DoMotor(const MotorDoJogo::Andante& a) { return Bloco{a.onde, 0, {{a.dc, a.dl, 0}}, 0, {}}; }

    // ---- As aulas ----

    std::vector<Bloco> NoPasso(const std::string& chefe, const int passo, const Casa professor, const Casa aluno, Memoria& m,
                               Variacao::Sorteio& s, const Campo& c) {
        const Aula* a = AulaDe(chefe);
        if (!a) return {};
        // Na dupla a aula troca de aluno: ninguem anda tantas casas num passo, e entao e o outro.
        if (!m.comecou || std::max(std::abs(aluno.coluna - m.antes.coluna), std::abs(aluno.linha - m.antes.linha)) > kMaisQueUmPasso) m.antes = aluno;
        std::vector<Bloco> b = a->passo(Quadro{passo, professor, aluno, m, s, MotorDoJogo::Colunas(c), MotorDoJogo::Linhas(c)});
        m.comecou = true;
        m.antes = aluno;
        return b;
    }

    bool TemAula(const std::string& chefe) { return AulaDe(chefe) != nullptr; }

    const char* LemaDa(const std::string& chefe) {
        const Aula* a = AulaDe(chefe);
        return a ? a->lema : "";
    }

    std::vector<std::string> Quem() {
        std::vector<std::string> quem;
        for (const Aula& a : kAulas) quem.emplace_back(a.chefe);
        return quem;
    }

    // ---- Mais de um ----

    bool VemOutro(const int passosDesdeOUltimo, const std::size_t emCampo, const float te) {
        if (passosDesdeOUltimo < kEntreProfessores || emCampo >= kDeUmaVez || te > kUltimoProfessor) return false;
        return std::none_of(MotorDoJogo::kPicos.begin(), MotorDoJogo::kPicos.end(), [te](const float p) { return te < p && te > p - kAntesDoPico; });
    }

    bool VemOutroNoLaco(const int passosDesdeOUltimo, const std::size_t emCampo, const int volta, const float falta) {
        if (emCampo >= kDeUmaVez || falta < kCabeNoLaco) return false;
        const std::size_t v = std::min(static_cast<std::size_t>(std::max(0, volta)), kEntreProfessoresNoLaco.size() - 1);
        return emCampo == 0 || passosDesdeOUltimo >= kEntreProfessoresNoLaco[v];
    }

    const char* CaraDaVaga(const int vaga) {
        constexpr std::array<const char*, kDeUmaVez> kCaras = {"Quadro", "QuadroAzul", "QuadroRosa"};
        return vaga < 0 || vaga >= static_cast<int>(kCaras.size()) ? kCaras.front() : kCaras[static_cast<std::size_t>(vaga)];
    }

    namespace {
        /// O campo abaixo dos professores, nos proximos kAdiante passos: quanto custa estar em cada casa em cada um deles.
        class Terreno {
        public:
            /// O que ja esta la custa mais que qualquer volta; andar, quase nada.
            static constexpr int kNovo = 100;
            static constexpr int kJaEsta = 100000;

            explicit Terreno(const Campo& c)
                : mColunas(MotorDoJogo::Colunas(c)), mAlto(kLinhaDoProfessor + 2), mLinhas(MotorDoJogo::Linhas(c) - mAlto),
                  mPeso(static_cast<std::size_t>(mColunas * mLinhas * (kAdiante + 1)), 0) {}

            void Por(const Bloco& b, const int idade, const int peso, const Pulo& pulo = {}) {
                Ocupa(b, idade, pulo, [&](const std::size_t k) { mPeso[k] += peso; });
            }

            /// Uma casa de cada passo, a primeira a de agora; e o que ele custa em blocos.
            std::vector<Casa> Caminho(const Casa aluno, const int quer, int& blocos) const {
                constexpr int kLonge = 1 << 30;
                std::vector<int> custo(mPeso.size(), kLonge);
                std::vector<std::size_t> veio(mPeso.size(), 0);
                const int linha = std::clamp(aluno.linha - mAlto, 0, mLinhas - 1);
                for (const int coluna : {aluno.coluna - 1, aluno.coluna}) custo[Em(0, std::clamp(coluna, 0, mColunas - 2), linha)] = 0;
                for (int passo = 0; passo < kAdiante; ++passo) {
                    for (int l = 0; l < mLinhas; ++l) {
                        for (int k = 0; k + 1 < mColunas; ++k) {
                            const std::size_t de = Em(passo, k, l);
                            if (custo[de] >= kLonge) continue;
                            for (int dl = -1; dl <= 1; ++dl) {
                                for (int dc = -1; dc <= 1; ++dc) {
                                    if (l + dl < 0 || l + dl >= mLinhas || k + dc < 0 || k + dc + 1 >= mColunas) continue;
                                    // Entre um passo e o outro ele tem de caber onde vai estar, antes e depois.
                                    const std::size_t antes = Em(passo, k + dc, l + dl), depois = Em(passo + 1, k + dc, l + dl);
                                    const int total = custo[de] + mPeso[antes] + mPeso[antes + 1] + mPeso[depois] + mPeso[depois + 1] +
                                                      std::abs(dc) + std::abs(dl) + (quer < 0 ? 0 : std::abs(k + dc - quer) / 2);
                                    if (total >= custo[depois]) continue;
                                    custo[depois] = total;
                                    veio[depois] = de;
                                }
                            }
                        }
                    }
                }
                std::size_t aqui = static_cast<std::size_t>(std::min_element(custo.begin() + static_cast<std::ptrdiff_t>(Em(kAdiante, 0, 0)), custo.end()) - custo.begin());
                std::vector<Casa> casas(static_cast<std::size_t>(kAdiante) + 1);
                blocos = 0;
                for (int passo = kAdiante; passo >= 0; --passo) {
                    casas[static_cast<std::size_t>(passo)] = CasaEm(passo, aqui);
                    if (passo == 0) break;
                    const std::size_t antes = aqui - Em(1, 0, 0);
                    blocos += mPeso[antes] + mPeso[antes + 1] + mPeso[aqui] + mPeso[aqui + 1];
                    aqui = veio[aqui];
                }
                return casas;
            }

            /// Se o bloco 'b', que agora tem 'idade', fica no meio do caminho.
            [[nodiscard]] bool Fecha(const Bloco& b, const int idade, const std::vector<Casa>& caminho, const Pulo& pulo = {}) const {
                bool fecha = false;
                Ocupa(b, idade, pulo, [&](const std::size_t k) {
                    const int passo = static_cast<int>(k / Em(1, 0, 0));
                    const Casa onde = CasaEm(passo, k);
                    // A casa de um passo e tambem a de quem chegou nela no meio do anterior.
                    for (const int p : {passo, passo + 1}) {
                        if (p == 0 || p > kAdiante) continue;
                        const Casa la = caminho[static_cast<std::size_t>(p)];
                        fecha = fecha || (la.linha == onde.linha && (la.coluna == onde.coluna || la.coluna + 1 == onde.coluna));
                    }
                });
                return fecha;
            }

        private:
            [[nodiscard]] std::size_t Em(const int passo, const int coluna, const int linha) const {
                return static_cast<std::size_t>((passo * mLinhas + linha) * mColunas + coluna);
            }
            [[nodiscard]] Casa CasaEm(const int passo, const std::size_t k) const {
                const int resto = static_cast<int>(k - Em(passo, 0, 0));
                return Casa{resto % mColunas, mAlto + resto / mColunas};
            }
            /// Cada casa dali que o bloco ocupa, e em que passo.
            template <typename F>
            void Ocupa(const Bloco& b, const int idade, const Pulo& pulo, const F& faz) const {
                for (int passo = 0; passo <= kAdiante; ++passo) {
                    const int entao = pulo.Idade(idade, passo);
                    if (!Valendo(b, entao)) continue;
                    const Casa k = Onde(b, entao);
                    if (k.coluna >= 0 && k.coluna < mColunas && k.linha >= mAlto && k.linha < mAlto + mLinhas) faz(Em(passo, k.coluna, k.linha - mAlto));
                }
            }

            int mColunas;
            int mAlto;
            int mLinhas;
            std::vector<int> mPeso;
        };
    }

    std::vector<Casa> Caminho(const std::vector<NaGrade>& naGrade, const Casa aluno, const Campo& c, const Pulo& pulo, const int quer) {
        Terreno t(c);
        for (const NaGrade& v : naGrade) t.Por(*v.b, v.idade, Terreno::kJaEsta, pulo);
        int blocos = 0;
        return t.Caminho(aluno, quer, blocos);
    }

    std::vector<Bloco> ComSaida(std::vector<Bloco> novos, const std::vector<NaGrade>& naGrade, const std::vector<Casa>& alunos, const Campo& c) {
        Terreno fixo(c);
        for (const NaGrade& v : naGrade) fixo.Por(*v.b, v.idade, Terreno::kJaEsta);
        for (const Casa& aluno : alunos) {
            Terreno t = fixo;
            for (const Bloco& b : novos) t.Por(b, 0, Terreno::kNovo);
            int blocos = 0;
            const std::vector<Casa> caminho = t.Caminho(aluno, -1, blocos);
            if (blocos == 0) continue;
            novos.erase(std::remove_if(novos.begin(), novos.end(), [&](const Bloco& b) { return t.Fecha(b, 0, caminho); }), novos.end());
        }
        return novos;
    }

    std::vector<std::size_t> QuemFecha(const std::vector<NaGrade>& naGrade, const std::vector<Casa>& alunos, const Campo& c, const Pulo& pulo) {
        Terreno t(c);
        for (const NaGrade& v : naGrade) t.Por(*v.b, v.idade, Terreno::kJaEsta, pulo);
        std::set<std::size_t> fecham;
        for (const Casa& aluno : alunos) {
            int blocos = 0;
            const std::vector<Casa> caminho = t.Caminho(aluno, -1, blocos);
            if (blocos == 0) continue;
            for (std::size_t k = 0; k < naGrade.size(); ++k) {
                if (t.Fecha(*naGrade[k].b, naGrade[k].idade, caminho, pulo)) fecham.insert(k);
            }
        }
        return {fecham.begin(), fecham.end()};
    }

    // ---- Onde ele fica ----

    Casa EntradaDa(const std::vector<Casa>& alunos, const Campo& c, const std::vector<Casa>& outros) {
        const int colunas = MotorDoJogo::Colunas(c);
        const bool naDireita = !alunos.empty() && alunos.front().coluna * 2 >= colunas;
        const Casa esquerda{colunas / 4, kLinhaDoProfessor}, direita{colunas - 1 - colunas / 4, kLinhaDoProfessor};
        // Do lado de longe, do de perto, ou no meio; e, sem lugar bom, o que ficar mais longe dos outros.
        Casa melhor = naDireita ? esquerda : direita;
        int maior = -1;
        for (const Casa onde : {melhor, naDireita ? direita : esquerda, Casa{colunas / 2, kLinhaDoProfessor}}) {
            if (PertoDeAlguem(onde, alunos)) continue;
            int perto = colunas;
            for (const Casa o : outros) perto = std::min(perto, std::abs(o.coluna - onde.coluna));
            // Com folga dos dois lados, a ordem manda.
            perto = std::min(perto, 2 * kEntreEles - 1);
            if (perto <= maior) continue;
            maior = perto;
            melhor = onde;
        }
        return melhor;
    }

    float RestaDele(const float levou, const float vida, const int passos, const int minimo) {
        const float cheio = 1.0f - levou / std::max(1.0f, vida);
        const float piso = 1.0f - static_cast<float>(passos) / static_cast<float>(std::max(1, minimo));
        return std::clamp(std::max(cheio, piso), 0.0f, 1.0f);
    }

    Casa Passear(const Casa onde, int& rumo, const std::vector<Casa>& alunos, const Campo& c, const std::vector<Casa>& outros) {
        const int colunas = MotorDoJogo::Colunas(c), de = colunas / 4, ate = colunas - 1 - colunas / 4;
        if (onde.coluna <= de) rumo = 1;
        if (onde.coluna >= ate) rumo = -1;
        const int vai = rumo < 0 ? -1 : 1;
        const Casa para{onde.coluna + vai, onde.linha};
        // Outro no caminho: meia-volta, na vez seguinte.
        if (std::any_of(outros.begin(), outros.end(), [&](const Casa& o) { return (o.coluna - onde.coluna) * vai > 0 && std::abs(o.coluna - para.coluna) < kEntreEles; })) {
            rumo = -vai;
            return onde;
        }
        return PertoDeAlguem(para, alunos) ? onde : para;
    }
}
