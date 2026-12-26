//
// As zonas da arena. Ver Zonas.h.
//

#include "Zonas.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace Agravantes {

    namespace {
        /// A caixa ('coluna', 'linha') do campo dividido em 'colunas' por 'linhas'.
        Caixa Pedaco(const int coluna, const int colunas, const int linha = 0, const int linhas = 1) {
            const float largura = 1.0f / static_cast<float>(colunas);
            const float altura = 1.0f / static_cast<float>(linhas);
            return {largura * static_cast<float>(coluna), altura * static_cast<float>(linha),
                    largura * static_cast<float>(coluna + 1), altura * static_cast<float>(linha + 1)};
        }

        /// Avisa por 'aviso' s a partir de 'avisa', e machuca por 'dura'.
        Zona Fechar(std::vector<Caixa> caixas, const float avisa, const float aviso, const float dura) {
            Zona z;
            z.caixas = std::move(caixas);
            z.avisa = avisa;
            z.vale = avisa + aviso;
            z.some = z.vale + dura;
            return z;
        }

        /// O valor do nivel.
        float DoNivel(const int nivel, const float um, const float dois, const float tres) {
            return Nivel(nivel) == 1 ? um : Nivel(nivel) == 2 ? dois : tres;
        }

        int Positiva(const int vez) { return std::max(0, vez); }
    }

    bool Zona::Contem(const Vector2 p) const {
        return std::any_of(caixas.begin(), caixas.end(), [&](const Caixa& c) { return c.Contem(p); });
    }

    float Zonas::Periodo(const Id id) {
        switch (id) {
            case Id::Paginacao:    return 7.0f;
            case Id::Vazamento:    return 7.5f;
            case Id::LacoInfinito: return 7.0f;
            case Id::Deadlock:     return 9.0f;
            case Id::MapaDeCalor:  return 7.0f;
            case Id::Overfitting:  return 11.0f;
            case Id::ScopeCreep:   return 10.0f;
            case Id::Convolucao:   return 11.0f;
            case Id::Mutacao:      return 10.0f;
            default:               return 0.0f;
        }
    }

    std::string Zonas::Nome(const Id id) {
        switch (id) {
            case Id::Paginacao:    return "page fault";
            case Id::Vazamento:    return "free()";
            case Id::LacoInfinito: return "m[i][j]";
            case Id::Deadlock:     return "mutex";
            case Id::MapaDeCalor:  return "mapa de calor";
            case Id::Overfitting:  return "dobra de teste";
            case Id::ScopeCreep:   return "scope creep";
            case Id::Convolucao:   return "convolução";
            case Id::Mutacao:      return "fora do nicho";
            default:               return "";
        }
    }

    std::vector<Zona> Zonas::DaVez(const Id id, const int nivel, const int vez) {
        switch (id) {
            case Id::Paginacao:    return Paginacao::PaginasFora(nivel, vez);
            case Id::Vazamento:    return Vazamento::Coleta(nivel, vez);
            case Id::LacoInfinito: return LacoInfinito::Elemento(nivel, vez);
            case Id::Deadlock:     return Deadlock::Regioes(nivel, vez);
            case Id::MapaDeCalor:  return MapaDeCalor::OndeFica(nivel, MapaDeCalor::Exemplo(vez));
            case Id::Overfitting:  return Overfitting::Dobras(nivel, vez);
            case Id::ScopeCreep:   return ScopeCreep::Escopo(nivel, vez);
            case Id::Convolucao:   return Convolucao::Varredura(nivel, vez);
            case Id::Mutacao:      return Mutacao::Selecao(nivel, vez);
            default:               return {};
        }
    }

    // ---- A paginacao ----

    std::vector<Zona> Paginacao::PaginasFora(const int nivel, const int vez) {
        constexpr float kAvisoDaPagina = 1.6f;
        const float fora = Nivel(nivel) == 3 ? 1.8f : 1.2f;
        const int paginas = Nivel(nivel) == 1 ? 1 : 2;
        // As duas voltam juntas: a primeira fica fora enquanto a segunda avisa e enquanto ela vale.
        const float volta = kAvisoDaPagina * static_cast<float>(paginas) + fora;
        std::vector<Zona> zonas;
        for (int k = 0; k < paginas; ++k) {
            // A segunda nunca e vizinha da primeira: entre elas sobra sempre uma pagina inteira.
            Zona z = Fechar({Pedaco(Fora(vez + 2 * k), kPaginas)}, kAvisoDaPagina * static_cast<float>(k), kAvisoDaPagina, 0.0f);
            z.some = volta;
            zonas.push_back(std::move(z));
        }
        return zonas;
    }

    // ---- O vazamento ----

    std::vector<Zona> Vazamento::Coleta(const int nivel, const int qual) {
        // Os blocos de cada coleta (coluna, andar), na ordem em que o nivel os acrescenta. Num andar, nunca dois
        // vizinhos: de um bloco do canto se sai pelo lado em 236 px.
        using Bloco = std::pair<int, int>;
        static constexpr std::array<std::array<Bloco, 4>, kColetas> kBlocosDaColeta{{
            {{{0, 1}, {2, 1}, {1, 0}, {3, 0}}},
            {{{1, 1}, {3, 1}, {2, 0}, {0, 0}}},
            {{{3, 1}, {0, 1}, {2, 0}, {0, 0}}},
            {{{2, 1}, {0, 1}, {3, 0}, {1, 0}}},
            {{{1, 1}, {3, 1}, {0, 0}, {3, 0}}},
        }};
        const auto& blocos = kBlocosDaColeta[static_cast<std::size_t>(Positiva(qual) % kColetas)];
        std::vector<Caixa> caixas;
        for (int k = 0; k <= Nivel(nivel); ++k) {
            const auto [coluna, andar] = blocos[static_cast<std::size_t>(k)];
            caixas.push_back(Pedaco(coluna, kBlocos, andar, kAndares));
        }
        return {Fechar(std::move(caixas), 0.0f, 1.7f, DoNivel(nivel, 1.0f, 1.2f, 1.4f))};
    }

    int Vazamento::MaisLixo(const int nivel, const std::vector<Vector2>& vazados, const int vez) {
        int melhor = 0;
        long maior = -1;
        for (int k = 0; k < kColetas; ++k) {
            const int qual = (Positiva(vez) + k) % kColetas;
            const Zona z = Coleta(nivel, qual).front();
            const long lixo = std::count_if(vazados.begin(), vazados.end(), [&](const Vector2 p) { return z.Contem(p); });
            if (lixo > maior) {
                maior = lixo;
                melhor = qual;
            }
        }
        return melhor;
    }

    // ---- O laco infinito ----

    // Quatro e cinco sao primos entre si: em vinte vezes, os dois passam por todos os elementos.
    int LacoInfinito::LinhaDaVez(const int vez) { return (Positiva(vez) + 1) % kLinhas; }
    int LacoInfinito::ColunaDaVez(const int vez) { return (2 * Positiva(vez) + 2) % kColunas; }

    std::vector<Zona> LacoInfinito::Elemento(const int nivel, const int vez) {
        const int i = LinhaDaVez(vez);
        const int j = ColunaDaVez(vez);
        Zona z = Fechar({Pedaco(0, 1, i, kLinhas), Pedaco(j, kColunas)}, 0.0f, 1.9f, DoNivel(nivel, 0.8f, 1.0f, 1.2f));
        z.rotulo = "m[" + std::to_string(i) + "][" + std::to_string(j) + "]";
        return {z};
    }

    // ---- O deadlock ----

    std::vector<Zona> Deadlock::Regioes(const int nivel, const int vez) {
        constexpr float kAvisoDaRegiao = 1.6f;
        const float dentro = DoNivel(nivel, 1.0f, 1.1f, 1.3f);
        std::vector<Zona> zonas;
        for (int k = 0; k < (Nivel(nivel) == 1 ? 1 : 2); ++k) {
            // A thread que entra primeiro alterna: senao, seria sempre a mesma.
            const int thread = (Positiva(vez) + k) % 2;
            std::vector<Caixa> caixas;
            for (int r = thread; r < kRegioes; r += 2) caixas.push_back(Pedaco(r, kRegioes));
            // A segunda avisa quando a primeira entra, e so entra kTroca depois de ela sair.
            const float avisa = kAvisoDaRegiao * static_cast<float>(k);
            const float aviso = k == 0 ? kAvisoDaRegiao : dentro + kTroca;
            zonas.push_back(Fechar(std::move(caixas), avisa, aviso, dentro));
        }
        return zonas;
    }

    // ---- O mapa de calor ----

    std::vector<Zona> MapaDeCalor::OndeFica(const int nivel, const Mapa& mapa) {
        std::vector<Caixa> caixas;
        for (const auto& [coluna, linha] : mapa.MaisQuentes(Celulas(nivel), kMorna)) {
            caixas.push_back(Pedaco(coluna, kColunas, linha, kLinhas));
        }
        if (caixas.empty()) return {};
        return {Fechar(std::move(caixas), 0.0f, 1.6f, DoNivel(nivel, 1.0f, 1.2f, 1.4f))};
    }

    MapaDeCalor::Mapa MapaDeCalor::Exemplo(const int vez) {
        // Um bloco de tres por dois embaixo, a cada vez mais para o lado: o pior caso de quem nao sai do lugar.
        Mapa mapa;
        const int coluna = (3 * Positiva(vez)) % (kColunas - 2);
        for (int k = 0; k < 6; ++k) mapa.Aquecer(coluna + k % 3, kLinhas - 1 - k / 3, 1.0f);
        return mapa;
    }

    // ---- O overfitting ----

    int Overfitting::DobraDeTeste(const int vez, const int rodada) {
        // De duas em duas, em volta: passa pelas cinco, e nunca pela vizinha da anterior.
        return (3 * Positiva(vez) + 2 * Positiva(rodada)) % kDobras;
    }

    std::vector<Zona> Overfitting::Dobras(const int nivel, const int vez) {
        constexpr float kAvisoDaDobra = 1.4f;
        const float dura = DoNivel(nivel, 0.8f, 0.9f, 1.0f);
        const int rodadas = 2 + Nivel(nivel);
        std::vector<Zona> zonas;
        for (int k = 0; k < rodadas; ++k) {
            // A seguinte avisa quando a anterior comeca a valer: ha uma so valendo de cada vez.
            Zona z = Fechar({Pedaco(DobraDeTeste(vez, k), kDobras)}, kAvisoDaDobra * static_cast<float>(k), kAvisoDaDobra, dura);
            z.rotulo = "teste " + std::to_string(k + 1) + "/" + std::to_string(rodadas);
            zonas.push_back(std::move(z));
        }
        return zonas;
    }

    // ---- O scope creep ----

    std::vector<Zona> ScopeCreep::Escopo(const int nivel, const int vez) {
        constexpr float kAvisoDoPasso = 1.7f;
        const int passos = Nivel(nivel) == 1 ? 2 : 3;
        const float prazo = kAvisoDoPasso * static_cast<float>(passos) + DoNivel(nivel, 1.0f, 1.2f, 1.5f);
        // Dos dois lados, um decimo da largura de cada; de um lado so, dois.
        const int lado = Positiva(vez) % 3;
        const float passo = lado == 0 ? 0.1f : 0.2f;
        std::vector<Zona> zonas;
        for (int k = 0; k < passos; ++k) {
            const float de = passo * static_cast<float>(k);
            const float ate = passo * static_cast<float>(k + 1);
            std::vector<Caixa> caixas;
            if (lado != 2) caixas.push_back({de, 0.0f, ate, 1.0f});
            if (lado != 1) caixas.push_back({1.0f - ate, 0.0f, 1.0f - de, 1.0f});
            Zona z = Fechar(std::move(caixas), kAvisoDoPasso * static_cast<float>(k), kAvisoDoPasso, 0.0f);
            z.some = prazo;
            z.rotulo = k == 0 ? "escopo" : "+ escopo";
            zonas.push_back(std::move(z));
        }
        return zonas;
    }

    // ---- A convolucao ----

    std::vector<Zona> Convolucao::Varredura(const int nivel, const int vez) {
        // Do canto de baixo ate a outra linha sao 309 px.
        constexpr float kAvisoDaJanela = 2.0f;
        const float passo = DoNivel(nivel, 1.0f, 0.9f, 0.8f);
        const int linhas = Nivel(nivel) == 1 ? 1 : 2;
        const int v = Positiva(vez);
        const bool daEsquerda = v % 2 == 0;
        const int primeira = (v / 2) % 2 == 0 ? 1 : 0;
        std::vector<Zona> zonas;
        for (int k = 0; k < linhas * kJanelas; ++k) {
            const int coluna = daEsquerda ? k % kJanelas : kJanelas - 1 - k % kJanelas;
            const int linha = k / kJanelas == 0 ? primeira : 1 - primeira;
            // Cada janela sai um pouco antes de a seguinte entrar: por ali se passa por tras do kernel.
            zonas.push_back(Fechar({Pedaco(coluna, kJanelas, linha, 2)}, passo * static_cast<float>(k), kAvisoDaJanela,
                                   passo - 0.2f));
        }
        return zonas;
    }

    // ---- A mutacao ----

    float Mutacao::MeioDoNicho(const int vez, const int geracao, const int nicho) {
        // Numa vez eles andam para a direita; na outra, para a esquerda.
        const float daEsquerda = 0.14f + 0.06f * static_cast<float>(geracao) + 0.3f * static_cast<float>(nicho);
        return Positiva(vez) % 2 == 0 ? daEsquerda : 1.0f - daEsquerda;
    }

    float Mutacao::LarguraDoNicho(const int geracao) { return 0.24f - 0.04f * static_cast<float>(geracao); }

    std::vector<Zona> Mutacao::Selecao(const int nivel, const int vez) {
        constexpr float kAvisoDaGeracao = 1.4f;
        const float pulso = DoNivel(nivel, 0.5f, 0.6f, 0.7f);
        std::vector<Zona> zonas;
        for (int g = 0; g < kGeracoes; ++g) {
            std::vector<std::pair<float, float>> nichos;
            for (int n = 0; n < kNichos; ++n) {
                const float meio = MeioDoNicho(vez, g, n);
                nichos.emplace_back(meio - LarguraDoNicho(g) / 2.0f, meio + LarguraDoNicho(g) / 2.0f);
            }
            std::sort(nichos.begin(), nichos.end());
            // Fecha o que sobra entre eles.
            std::vector<Caixa> caixas;
            float de = 0.0f;
            for (const auto& [comeca, acaba] : nichos) {
                caixas.push_back({de, 0.0f, comeca, 1.0f});
                de = acaba;
            }
            caixas.push_back({de, 0.0f, 1.0f, 1.0f});
            Zona z = Fechar(std::move(caixas), (kAvisoDaGeracao + pulso) * static_cast<float>(g), kAvisoDaGeracao, pulso);
            z.rotulo = "seleção " + std::to_string(g + 1) + "/" + std::to_string(kGeracoes);
            zonas.push_back(std::move(z));
        }
        return zonas;
    }
}
