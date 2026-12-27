//
// A prova da cobra na prova final do semestre (CobrasDaFinal.h).
//

#include "CobrasDaFinal.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace CobrasDaFinal {

    using RegrasTrocadas::DistanciaNaVolta;
    using RegrasTrocadas::Vizinha;

    namespace {
        bool Tem(const std::vector<Celula>& quais, const Celula k) { return std::find(quais.begin(), quais.end(), k) != quais.end(); }
    }

    Celula NasceAMaca(Variacao::Sorteio& s, const Celula aluno, const std::vector<const Cobra*>& cobras, const Grade g) {
        // Longe das bordas, por onde as cobras entram, e do alto, que e do professor.
        const int c0 = std::min(3, g.colunas - 1), c1 = std::max(c0, g.colunas - 4), l0 = g.linhas / 3, l1 = std::max(l0, g.linhas - 3);
        Celula k = aluno;
        for (int vez = 0; vez < 24; ++vez) {
            k = Celula{s.Inteiro(std::max(c0, std::min(c1, aluno.coluna - kAlcanceDaMaca)), std::min(c1, std::max(c0, aluno.coluna + kAlcanceDaMaca))),
                       s.Inteiro(l0, l1)};
            const bool perto = std::abs(k.coluna - aluno.coluna) + std::abs(k.linha - aluno.linha) < 4;
            const bool livre = std::none_of(cobras.begin(), cobras.end(), [&](const Cobra* c) { return c && Tem(c->corpo, k); });
            if (!perto && livre) break;
        }
        return k;
    }

    std::vector<Celula> EmMacas(const Cobra& c) {
        std::vector<Celula> macas;
        for (std::size_t i = 1; i < c.corpo.size(); i += kCelulasPorMaca) macas.push_back(c.corpo[i]);
        return macas;
    }

    int OndeBateNoRabo(const Vector2 cabeca, const std::vector<Vector2>& rabo) {
        constexpr float kPerto = RegrasTrocadas::kCelula / 2.0f + kPedaco * 0.6f;
        for (std::size_t k = 2; k < rabo.size(); ++k) {
            if ((rabo[k] - cabeca).LengthSq() < kPerto * kPerto) return static_cast<int>(k);
        }
        return -1;
    }

    Celula AlvoDa(const Cobra& c, const Celula aluno, const std::vector<Celula>& macas, const Grade g) {
        if (c.corpo.empty()) return aluno;
        const Celula cabeca = c.corpo.front();
        Celula alvo = aluno;
        int perto = DistanciaNaVolta(cabeca, aluno, g) / 2;
        for (const Celula& m : macas) {
            const int d = DistanciaNaVolta(cabeca, m, g);
            if (d >= perto) continue;
            perto = d;
            alvo = m;
        }
        return alvo;
    }

    void Andar(Cobra& c, const Celula alvo, const std::vector<Celula>& ocupadas, const Grade g, Variacao::Sorteio& s) {
        if (c.corpo.empty()) return;
        const Celula cabeca = c.corpo.front();
        // Na reta obrigatoria, ou com o caminho de sempre livre, ela anda como sempre.
        Cobra tenta = c;
        RegrasTrocadas::Andar(tenta, alvo, g, s);
        if (c.reta < RegrasTrocadas::kReta || !Tem(ocupadas, tenta.corpo.front())) {
            c = std::move(tenta);
            return;
        }
        int melhor = 1 << 30, escolhido = -1;
        for (const int r : {c.rumo, (c.rumo + 3) % 4, (c.rumo + 1) % 4}) {
            const Celula k = Vizinha(cabeca, r, g);
            if (Tem(ocupadas, k) || Tem(c.corpo, k)) continue;
            const int d = DistanciaNaVolta(k, alvo, g);
            if (d >= melhor) continue;
            melhor = d;
            escolhido = r;
        }
        if (escolhido < 0) {
            // Cercada: bate.
            c = std::move(tenta);
            return;
        }
        c.reta = escolhido == c.rumo ? c.reta + 1 : 1;
        c.rumo = escolhido;
        c.corpo.insert(c.corpo.begin(), Vizinha(cabeca, escolhido, g));
        while (static_cast<int>(c.corpo.size()) > c.comprimento) c.corpo.pop_back();
    }

    bool Come(const Cobra& c, const Celula maca) {
        return !c.corpo.empty() && std::max(std::abs(c.corpo.front().coluna - maca.coluna), std::abs(c.corpo.front().linha - maca.linha)) <= 1;
    }

    std::vector<std::size_t> QuemBateu(const std::vector<const Cobra*>& cobras) {
        std::vector<std::size_t> batidas;
        for (std::size_t a = 0; a < cobras.size(); ++a) {
            if (!cobras[a] || cobras[a]->corpo.empty()) continue;
            for (std::size_t b = 0; b < cobras.size(); ++b) {
                if (a == b || !cobras[b] || !Tem(cobras[b]->corpo, cobras[a]->corpo.front())) continue;
                batidas.push_back(a);
                break;
            }
        }
        return batidas;
    }
}
