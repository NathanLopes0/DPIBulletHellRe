//
// Os andares em volta do aluno (Andares.h).
//

#include "Andares.h"

#include <algorithm>
#include <array>

namespace Aprendizados {

    namespace {
        constexpr std::array<Andares::Vez, 3> kVezes{Andares::Vez::Colado, Andares::Vez::Sempre, Andares::Vez::SoAoAgir};
    }

    int Andares::Reservar(const float largura, const float altura, const Vez vez) {
        mAndares.push_back({largura, altura, vez});
        Arrumar();
        return static_cast<int>(mAndares.size()) - 1;
    }

    void Andares::Livrar(const float ate) {
        mComeca = std::max(mComeca, ate);
        Arrumar();
    }

    void Andares::Arrumar() {
        std::vector<bool> dentro(mAndares.size(), false);
        for (const Vez vez : kVezes) {
            for (std::size_t k = 0; k < mAndares.size(); ++k) {
                if (mAndares[k].vez != vez) continue;
                dentro[k] = true;
                const std::vector<Lugar> lugares = Empilhar(dentro);
                dentro[k] = std::all_of(lugares.begin(), lugares.end(),
                                        [this](const Lugar& l) { return l.pe + l.altura <= mLimite; });
            }
        }
        const std::vector<Lugar> lugares = Empilhar(dentro);
        mLugares.assign(mAndares.size(), std::nullopt);
        for (std::size_t k = 0; k < mAndares.size(); ++k) {
            if (dentro[k]) mLugares[k] = lugares[k];
        }
    }

    std::vector<Andares::Lugar> Andares::Empilhar(const std::vector<bool>& quem) const {
        std::vector<std::size_t> ordem;
        for (std::size_t k = 0; k < mAndares.size(); ++k) {
            if (quem[k]) ordem.push_back(k);
        }
        const bool umPorFileira = mFileira <= 0.0f;
        std::stable_sort(ordem.begin(), ordem.end(), [&](const std::size_t a, const std::size_t b) {
            if (umPorFileira) return mAndares[a].altura < mAndares[b].altura;
            return mAndares[a].vez < mAndares[b].vez;
        });

        struct Fileira {
            Vez vez = Vez::Sempre;
            float largura = 0.0f;
            float altura = 0.0f;
            std::vector<std::size_t> quem;
        };
        std::vector<Fileira> fileiras;
        for (const std::size_t k : ordem) {
            const Andar& a = mAndares[k];
            // A primeira fileira da vez dele em que ele cabe; o colado fica sozinho.
            auto onde = std::find_if(fileiras.begin(), fileiras.end(), [&](const Fileira& f) {
                return a.vez != Vez::Colado && f.vez == a.vez && f.largura + kVao + a.largura <= mFileira;
            });
            if (onde == fileiras.end()) onde = fileiras.insert(onde, Fileira{a.vez, -kVao, 0.0f, {}});
            onde->largura += kVao + a.largura;
            onde->altura = std::max(onde->altura, a.altura);
            onde->quem.push_back(k);
        }

        std::vector<Lugar> lugares(mAndares.size());
        float pe = mComeca;
        for (const Fileira& f : fileiras) {
            float x = -0.5f * f.largura;
            for (const std::size_t k : f.quem) {
                const Andar& a = mAndares[k];
                lugares[k] = {x + 0.5f * a.largura, pe, a.largura, a.altura};
                x += a.largura + kVao;
            }
            pe += f.altura;
        }
        return lugares;
    }

    float Andares::Topo() const {
        float topo = mComeca;
        for (const std::optional<Lugar>& l : mLugares) {
            if (l) topo = std::max(topo, l->pe + l->altura);
        }
        return topo;
    }

    std::optional<int> Andares::Linha(const void* quem, const float agora, const float dura) {
        auto linha = std::find_if(mTomadas.begin(), mTomadas.end(),
                                  [&](const Tomada& t) { return t.quem == quem && t.ate > agora; });
        if (linha == mTomadas.end()) {
            linha = std::find_if(mTomadas.begin(), mTomadas.end(), [agora](const Tomada& t) { return t.ate <= agora; });
        }
        if (linha == mTomadas.end()) {
            if (mTomadas.size() >= kLinhas) return std::nullopt;
            linha = mTomadas.insert(linha, Tomada{});
        }
        *linha = {quem, agora + dura};
        return static_cast<int>(linha - mTomadas.begin());
    }

    int Andares::Linhas(const float agora) const {
        std::size_t k = mTomadas.size();
        while (k > 0 && mTomadas[k - 1].ate <= agora) --k;
        return static_cast<int>(k);
    }
}
