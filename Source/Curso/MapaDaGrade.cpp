//
// Onde fica cada coluna da grade.
//

#include "MapaDaGrade.h"

#include <algorithm>
#include <cmath>

namespace MapaDaGrade {

namespace {

    /// A margem dos dois lados da pagina.
    float Margem(const Tela& tela) { return tela.largura / 12.0f; }

    float LarguraDa(const Coluna& c) { return kLarguraDoBotao + (c.zigueZague ? 2.0f * kDesvio : 0.0f); }

    /// A esquerda de cada coluna de uma pagina, com o mesmo vao entre elas. A coluna que ficaria com so a
    /// ponta em cima do cartao da esquerda sai de cima dele, se as que vem depois ainda couberem: assim ela
    /// continua podendo ir ate o fundo da pagina.
    std::vector<float> Espalhar(const std::vector<float>& larguras, const float inicio, const float fim,
                                const float vaoMaximo, const Tela& tela) {
        const auto encostar = [&](std::vector<float>& xs, const size_t de, const size_t ate, float x, const float vao) {
            for (size_t i = de; i < ate; ++i) { xs[i] = x; x += larguras[i] + vao; }
        };
        const auto soma = [&](const size_t de, const size_t ate) {
            float s = 0.0f;
            for (size_t i = de; i < ate; ++i) s += larguras[i];
            return s;
        };
        const size_t n = larguras.size();
        std::vector<float> xs(n, inicio);
        const float vao = n > 1 ? std::min(vaoMaximo, (fim - inicio - soma(0, n)) / static_cast<float>(n - 1)) : 0.0f;
        encostar(xs, 0, n, inicio, vao);
        for (const Cartao& cartao : tela.cartoes) {
            const float beira = cartao.direita + kFolgaDoCartao;
            for (size_t k = 1; k + 1 < n; ++k) {
                if (xs[k] >= beira || xs[k] + larguras[k] / 2.0f < beira) continue;
                const float vaoDepois = (fim - beira - soma(k, n)) / static_cast<float>(n - 1 - k);
                if (vaoDepois < kVaoMinimo) continue;
                encostar(xs, 0, k, inicio, (beira - inicio - soma(0, k)) / static_cast<float>(k));
                encostar(xs, k, n, beira, std::min(vao, vaoDepois));
                break;
            }
        }
        return xs;
    }

    /// As obrigatorias, da esquerda para a direita: cada pagina leva as que couberem, ate 'limite'. Devolve o
    /// meio de cada coluna (o das vazias fica em 0) e poe a pagina nelas.
    std::vector<float> PorNasPaginas(const std::vector<Pedido>& pedidos, std::vector<Coluna>& colunas, const Tela& tela,
                                     const size_t limite) {
        std::vector<float> meios(colunas.size(), 0.0f);
        const float fim = tela.largura - Margem(tela);
        int pagina = 0;
        // A primeira pagina vai de margem a margem; as outras seguem o vao dela.
        float vaoMaximo = tela.largura;
        for (size_t c = 0; c < colunas.size();) {
            const float inicio = Margem(tela) + (pagina > 0 ? kLugarDaSeta : 0.0f);
            std::vector<size_t> nesta;
            std::vector<float> larguras;
            float soma = 0.0f;
            for (; c < colunas.size(); ++c) {
                if (pedidos[c].optativa || pedidos[c].materias <= 0) continue;
                const float comEla = soma + LarguraDa(colunas[c]) + kVaoMinimo * static_cast<float>(nesta.size());
                if (!nesta.empty() && (nesta.size() >= limite || comEla > fim - inicio + 0.5f)) break;
                soma += LarguraDa(colunas[c]);
                larguras.push_back(LarguraDa(colunas[c]));
                nesta.push_back(c);
            }
            if (nesta.empty()) break;
            const std::vector<float> xs = Espalhar(larguras, inicio, fim, vaoMaximo, tela);
            for (size_t i = 0; i < nesta.size(); ++i) {
                colunas[nesta[i]].pagina = pagina;
                meios[nesta[i]] = static_cast<float>(pagina) * tela.largura + xs[i] + larguras[i] / 2.0f;
            }
            if (pagina == 0 && nesta.size() > 1) {
                vaoMaximo = std::max(kVaoMinimo, (fim - inicio - soma) / static_cast<float>(nesta.size() - 1));
            }
            ++pagina;
        }

        // A ala das optativas, depois da ultima pagina das obrigatorias.
        const float primeiroMeio = Margem(tela) + kLarguraDoBotao / 2.0f;
        const float passo = (tela.largura - 2.0f * primeiroMeio) / static_cast<float>(kOptativasPorLinha);
        int k = 0;
        for (size_t c = 0; c < colunas.size(); ++c) {
            if (!pedidos[c].optativa || pedidos[c].materias <= 0) continue;
            colunas[c].pagina = std::max(1, pagina) + k / kOptativasPorLinha;
            meios[c] = static_cast<float>(colunas[c].pagina) * tela.largura + primeiroMeio +
                       passo * static_cast<float>(1 + k % kOptativasPorLinha);
            ++k;
        }
        return meios;
    }

    /// As materias da coluna, de cima para baixo. Devolve o passo que coube.
    float Empilhar(Coluna& coluna, const float meio, const int materias, const Tela& tela) {
        const float topo = tela.altura * kTopo;
        const float fundoDaPagina = tela.altura * (coluna.optativa ? kFundoDasOptativas : kFundo);
        // O cartao que esta embaixo da coluna a encurta.
        const float x = meio - static_cast<float>(coluna.pagina) * tela.largura;
        const float metade = LarguraDa(coluna) / 2.0f;
        float fundo = fundoDaPagina;
        for (const Cartao& cartao : tela.cartoes) {
            if (x + metade > cartao.esquerda && x - metade < cartao.direita) {
                fundo = std::min(fundo, cartao.topo - kAbaixoDoCentro);
            }
        }
        const float vaos = static_cast<float>(materias - 1);
        const float passo = materias > 1 ? std::min(kPassoMaximo, (fundo - topo) / vaos) : 0.0f;
        // Em volta do meio da pagina, e mais para cima se o cartao pedir.
        const float primeira = std::min((topo + fundoDaPagina) / 2.0f, fundo - passo * vaos / 2.0f) - passo * vaos / 2.0f;
        coluna.lugares.clear();
        for (int i = 0; i < materias; ++i) {
            const float lado = !coluna.zigueZague ? 0.0f : (i % 2 == 0 ? -kDesvio : kDesvio);
            coluna.lugares.push_back({meio + lado, std::round(primeira + passo * static_cast<float>(i))});
        }
        return passo;
    }

    /// A grade com no maximo 'limite' colunas de obrigatorias em cada pagina.
    std::vector<Coluna> MontarCom(const std::vector<Pedido>& pedidos, const Tela& tela, const size_t limite) {
        std::vector<Coluna> colunas(pedidos.size());
        for (size_t c = 0; c < pedidos.size(); ++c) colunas[c].optativa = pedidos[c].optativa;

        // O zigue-zague alarga a coluna, e isso empurra as outras: refaz ate nenhuma mais precisar.
        for (bool mudou = true; mudou;) {
            mudou = false;
            const std::vector<float> meios = PorNasPaginas(pedidos, colunas, tela, limite);
            for (size_t c = 0; c < colunas.size(); ++c) {
                if (pedidos[c].materias <= 0) continue;
                const float passo = Empilhar(colunas[c], meios[c], pedidos[c].materias, tela);
                if (pedidos[c].materias < 2) continue;
                if (!colunas[c].zigueZague && passo < kPassoMinimo) colunas[c].zigueZague = mudou = true;
                colunas[c].apertada = colunas[c].zigueZague && passo < kPassoMinimoEmZigueZague;
            }
        }
        return colunas;
    }

}

std::vector<Coluna> Montar(const std::vector<Pedido>& pedidos, const Tela& tela) {
    const std::vector<Coluna> cheia = MontarCom(pedidos, tela, pedidos.size());
    std::vector<Coluna> colunas = cheia;
    const auto aperta = [&] { return std::any_of(colunas.begin(), colunas.end(), [](const Coluna& c) { return c.apertada; }); };
    for (size_t limite = pedidos.size(); aperta() && limite > 2; --limite) colunas = MontarCom(pedidos, tela, limite - 1);
    return aperta() ? cheia : colunas;
}

int ColunaDaOptativa(const int lugar) {
    constexpr int kPorPagina = kOptativasPorLinha * kLinhasDasOptativas;
    return lugar / kPorPagina * kOptativasPorLinha + lugar % kOptativasPorLinha;
}

int Paginas(const std::vector<Coluna>& colunas) {
    int maior = 0;
    for (const Coluna& c : colunas) maior = std::max(maior, c.pagina);
    return maior + 1;
}

float DeslocamentoDa(const int pagina, const float largura) {
    return -static_cast<float>(pagina) * largura;
}

float Aproximar(const float atual, const float alvo, const float deltaTime) {
    const float novo = alvo + (atual - alvo) * std::exp(-kRapidez * std::max(0.0f, deltaTime));
    return std::fabs(novo - alvo) < 0.5f ? alvo : novo;
}

}

std::vector<MapaDaGrade::Aceso> MapaDaGrade::Caminho(const std::vector<Trecho>& trechos, const int anterior,
                                                     const int novo, const float passo) {
    auto toca = [&](const int botao, const int tronco) {
        for (const Trecho& t : trechos) if (t.botao == botao && t.tronco == tronco) return true;
        return false;
    };
    // O tronco comum de maior numero: na mesma coluna, o da direita.
    int comum = -1;
    if (anterior >= 0 && anterior != novo) {
        for (const Trecho& t : trechos) {
            if (t.botao == novo && toca(anterior, t.tronco) && t.tronco > comum) comum = t.tronco;
        }
    }
    std::vector<Aceso> acesos;
    if (comum < 0) return acesos;
    float yDe = 0.0f, yPara = 0.0f;
    for (const Trecho& t : trechos) {
        if (t.tronco != comum) continue;
        if (t.botao == anterior) yDe = t.y0;
        if (t.botao == novo) yPara = t.y0;
    }
    const float baixo = yDe < yPara ? yDe : yPara;
    const float alto = yDe < yPara ? yPara : yDe;
    const float distancia = alto - baixo;
    constexpr float kFolga = 0.5f;
    for (size_t i = 0; i < trechos.size(); ++i) {
        const Trecho& t = trechos[i];
        if (t.tronco != comum) continue;
        if (t.botao == anterior) acesos.push_back({i, 0.0f});
        else if (t.botao == novo) acesos.push_back({i, 2.0f * passo});
        else if (t.botao == -1 && t.y0 >= baixo - kFolga && t.y1 <= alto + kFolga && distancia > 0.0f) {
            // O pedaco mais perto de quem saiu acende antes.
            const float meio = (t.y0 + t.y1) / 2.0f;
            const float ida = (meio > yDe ? meio - yDe : yDe - meio) / distancia;
            acesos.push_back({i, passo * (0.5f + ida)});
        }
    }
    return acesos;
}

float MapaDaGrade::Luz(const float t) {
    if (t < 0.0f) return 0.0f;
    if (t < kSubidaDaLuz) return t / kSubidaDaLuz;
    if (t < kSubidaDaLuz + kLuzCheia) return 1.0f;
    const float descendo = (t - kSubidaDaLuz - kLuzCheia) / kDescidaDaLuz;
    if (descendo >= 1.0f) return 0.0f;
    // Some depressa no comeco e devagar no fim, como um brilho que esfria.
    return (1.0f - descendo) * (1.0f - descendo);
}
