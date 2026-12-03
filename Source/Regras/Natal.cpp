//
// O Natal: em dezembro, os professores de gorro, o D do titulo tambem, e neve na selecao de fases.
//

#include "Natal.h"

#include <algorithm>
#include <cmath>

namespace Natal {

namespace {
    constexpr float kVolta = 6.28318530718f;

    /// A cabeca de quem tem corpo: a aba um pouco mais larga que ela, descendo um terco dela, e o
    /// gorro so um pouco torto.
    constexpr float kAbaPorCabeca = 1.12f;
    constexpr float kDescidaPorCabeca = 0.30f;
    constexpr float kInclinacaoNaCabeca = -6.0f;

    /// O cartao: o gorro pendurado no canto de cima, a esquerda, bem torto.
    constexpr float kMeioNoCartao = 0.22f;      ///< da largura do quadro, a partir da borda esquerda
    constexpr float kDescidaNoCartao = 0.10f;
    constexpr float kAbaNoCartao = 0.34f;
    constexpr float kInclinacaoNoCartao = -20.0f;

    /// A primeira letra do titulo, em fracoes da largura dela: o gorro em cima da letra, um pouco
    /// para a esquerda e pouco torto, como na cabeca de um professor.
    constexpr float kMeioNaLetra = 0.4f;
    constexpr float kDescidaNaLetra = 0.2f;
    constexpr float kAbaNaLetra = 0.62f;
    constexpr float kInclinacaoNaLetra = -12.0f;
    /// O que sobra entre a ponta do gorro e a borda de cima da tela, em pixels da imagem.
    constexpr float kFolgaNoAlto = 4.0f;
}

bool Ativo(const int mes, const std::optional<bool> forcado, const bool simulando) {
    if (forcado) return *forcado;
    if (simulando) return false;
    return mes == 12;
}

bool FolhaDeProfessor(const std::string& caminho) {
    std::string c = caminho;
    std::replace(c.begin(), c.end(), '\\', '/');
    const std::string pasta = "Teachers/";
    const size_t onde = c.rfind(pasta + "DPIBH");
    if (onde == std::string::npos) return false;
    const std::string arquivo = c.substr(onde + pasta.size());
    const std::string png = ".png";
    return arquivo.find('/') == std::string::npos && arquivo.size() > png.size() &&
           arquivo.compare(arquivo.size() - png.size(), png.size(), png) == 0;
}

bool Alfa::Cheio(const int x, const int y) const {
    if (x < 0 || y < 0 || x >= largura || y >= altura) return false;
    const auto i = static_cast<size_t>(y) * static_cast<size_t>(largura) + static_cast<size_t>(x);
    return i < valores.size() && valores[i] >= 128;
}

std::optional<Gorro> NaCabeca(const Alfa& quadro) {
    int topo = -1;
    for (int y = 0; y < quadro.altura && topo < 0; ++y) {
        for (int x = 0; x < quadro.largura; ++x) {
            if (quadro.Cheio(x, y)) { topo = y; break; }
        }
    }
    if (topo < 0) return std::nullopt;

    // A largura da cabeca: o que esta desenhado na faixa de cima.
    const int faixa = std::max(3, static_cast<int>(std::lround(static_cast<float>(quadro.altura) * kFaixaDaCabeca)));
    int esquerda = quadro.largura, direita = -1;
    for (int y = topo; y < std::min(quadro.altura, topo + faixa); ++y) {
        for (int x = 0; x < quadro.largura; ++x) {
            if (!quadro.Cheio(x, y)) continue;
            esquerda = std::min(esquerda, x);
            direita = std::max(direita, x);
        }
    }
    const auto largura = static_cast<float>(direita - esquerda + 1);
    const auto doQuadro = static_cast<float>(quadro.largura);

    if (largura >= kLarguraDeCartao * doQuadro) {
        return Gorro{static_cast<float>(esquerda) + kMeioNoCartao * doQuadro,
                     static_cast<float>(topo) + kDescidaNoCartao * doQuadro, kAbaNoCartao * doQuadro,
                     kInclinacaoNoCartao};
    }
    return Gorro{static_cast<float>(esquerda + direita + 1) / 2.0f,
                 static_cast<float>(topo) + kDescidaPorCabeca * largura, kAbaPorCabeca * largura,
                 kInclinacaoNaCabeca};
}

std::optional<Gorro> NaPrimeiraLetra(const Alfa& imagem, const float topoVisivel) {
    const int limite = imagem.altura / 2;
    const auto temAlgo = [&](const int x) {
        for (int y = 0; y < limite; ++y) {
            if (imagem.Cheio(x, y)) return true;
        }
        return false;
    };
    int de = -1;
    for (int x = 0; x < imagem.largura; ++x) {
        if (temAlgo(x)) { de = x; break; }
    }
    if (de < 0) return std::nullopt;
    // A letra acaba na primeira coluna vazia.
    int ate = de;
    while (ate + 1 < imagem.largura && temAlgo(ate + 1)) ++ate;

    int topo = 0;
    for (int y = 0; y < limite; ++y) {
        bool achou = false;
        for (int x = de; x <= ate && !achou; ++x) achou = imagem.Cheio(x, y);
        if (achou) { topo = y; break; }
    }
    const auto largura = static_cast<float>(ate - de + 1);
    const float aba = kAbaNaLetra * largura;
    // Em cima da letra, se couber; se nao, so o que precisa descer para a ponta aparecer.
    const float altura = aba * kAlturaDaImagem / (kAbaAte - kAbaDe);
    const float base = std::max(static_cast<float>(topo) + kDescidaNaLetra * largura, topoVisivel + kFolgaNoAlto + altura);
    return Gorro{static_cast<float>(de) + kMeioNaLetra * largura, base, aba, kInclinacaoNaLetra};
}

NaTelaDoGorro NaTela(const Gorro& g, const Desenho& desenho, const int larguraDaImagem, const int alturaDaImagem) {
    const float escala = desenho.larguraDoQuadro > 0.0f ? desenho.w / desenho.larguraDoQuadro : 1.0f;
    float centro = g.centroX;
    double inclinacao = g.angulo;
    if (desenho.espelhado) {
        centro = desenho.larguraDoQuadro - centro;
        inclinacao = -inclinacao;
    }

    // O pe da aba na tela, e depois girado com o desenho, em volta do meio dele.
    const float px = desenho.x + centro * escala;
    const float py = desenho.y + g.baseY * escala;
    const float mx = desenho.x + desenho.w / 2.0f;
    const float my = desenho.y + desenho.h / 2.0f;
    const double rad = desenho.angulo * 3.14159265358979 / 180.0;
    const double dx = px - mx, dy = py - my;
    const double ax = mx + dx * std::cos(rad) - dy * std::sin(rad);
    const double ay = my + dx * std::sin(rad) + dy * std::cos(rad);

    // A imagem inteira na escala em que a aba fica com a largura pedida.
    const double k = static_cast<double>(g.largura) * escala / static_cast<double>(kAbaAte - kAbaDe);
    const double w = larguraDaImagem * k;
    const double h = alturaDaImagem * k;
    const double meioDaAba = (kAbaDe + kAbaAte) / 2.0 * k;

    // O pivo arredonda primeiro, e o canto sai dele: o pe da aba cai no pixel certo.
    NaTelaDoGorro r;
    r.w = static_cast<int>(std::lround(w));
    r.h = static_cast<int>(std::lround(h));
    r.pivoX = static_cast<int>(std::lround(meioDaAba));
    r.pivoY = r.h;
    r.x = static_cast<int>(std::lround(ax)) - r.pivoX;
    r.y = static_cast<int>(std::lround(ay)) - r.pivoY;
    r.angulo = inclinacao + desenho.angulo;
    return r;
}

// ---- A neve ----

float Neve::Floco::X() const {
    return x + balanco * std::sin(fase);
}

Neve::Neve(const float largura, const float altura, const int quantos, const std::uint32_t semente)
    : mLargura(largura), mAltura(altura), mSorteio(semente) {
    mFlocos.reserve(static_cast<size_t>(std::max(0, quantos)));
    for (int i = 0; i < quantos; ++i) mFlocos.push_back(Sortear(false));
}

Neve::Floco Neve::Sortear(const bool noAlto) {
    std::uniform_real_distribution<float> zeroUm(0.0f, 1.0f);
    Floco f;
    // Quao perto ele esta: o tamanho, a rapidez e a luz andam juntos.
    const float perto = zeroUm(mSorteio);
    f.lado = kMenorLado + perto * (kMaiorLado - kMenorLado);
    f.queda = (kQuedaDoMenor + perto * (kQuedaDoMaior - kQuedaDoMenor)) * (0.85f + 0.3f * zeroUm(mSorteio));
    f.luz = 150.0f + perto * 95.0f;
    f.balanco = 6.0f + 16.0f * zeroUm(mSorteio);
    f.fase = kVolta * zeroUm(mSorteio);
    f.x = mLargura * zeroUm(mSorteio);
    f.y = noAlto ? -f.lado - 40.0f * zeroUm(mSorteio) : mAltura * zeroUm(mSorteio);
    return f;
}

void Neve::Atualizar(const float deltaTime) {
    for (Floco& f : mFlocos) {
        f.y += f.queda * deltaTime;
        f.fase = std::fmod(f.fase + kVolta * kRitmoDoBalanco * deltaTime, kVolta);
        // Saiu por baixo: volta por cima, num lugar novo.
        if (f.y - f.lado > mAltura) f = Sortear(true);
    }
}

int FlocosPara(const float largura, const float altura) {
    return std::max(0, static_cast<int>(std::lround(largura * altura / 6000.0f)));
}

}
