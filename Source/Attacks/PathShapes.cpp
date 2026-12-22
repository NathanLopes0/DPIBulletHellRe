//
// Formas de caminho prontas para o PathBehavior.
//

#include "PathShapes.h"

#include <map>
#include "../Motor/JsonDeDados.h"
#include "Difusao.h"
#include <string>

namespace {

    /// Le o bloco "desenho" (Difusao.h) para dentro de 'saida'. Devolve a frase do problema, ou vazio.
    std::string LerDesenho(const nlohmann::json& j, Difusao::Desenho& saida) {
        if (!j.is_object() || !j.contains("linhas") || !j["linhas"].is_array() || j["linhas"].empty()) {
            return "\"desenho\" precisa de \"linhas\", uma lista nao vazia de textos";
        }
        for (const auto& linha : j["linhas"]) {
            if (!linha.is_string()) return "cada linha do \"desenho\" deveria ser um texto";
            saida.linhas.push_back(linha.get<std::string>());
        }
        saida.espacamento = j.value("espacamento", saida.espacamento);
        saida.altura      = j.value("altura", saida.altura);
        saida.percurso    = j.value("percurso", saida.percurso);
        saida.queda       = j.value("queda", saida.queda);
        saida.semente     = j.value("semente", saida.semente);
        if (saida.espacamento <= 0.0f || saida.altura < 0.0f || saida.queda <= 0.0f) {
            return "\"espacamento\" e \"queda\" precisam ser maiores que zero, e \"altura\", zero ou mais";
        }
        if (Difusao::Pixels(saida).empty()) return "o \"desenho\" nao tem nenhum pixel (\"#\")";
        return {};
    }

    /// Le uma lista de pares [x, y] para dentro de 'saidaPontos'.
    bool LerListaDePontos(const nlohmann::json& lista, const std::string& onde,
                          std::vector<Vector2>& saidaPontos,
                          std::vector<std::string>& problemas) {

        if (!lista.is_array() || lista.empty()) {
            problemas.emplace_back(onde + ": deveria ser uma lista nao vazia de pontos");
            return false;
        }

        for (const auto& par : lista) {
            if (!par.is_array() || par.size() != 2 || !par[0].is_number() || !par[1].is_number()) {
                problemas.emplace_back(onde + ": cada ponto deveria ser um par [x, y] de numeros");
                return false;
            }
            saidaPontos.emplace_back(par[0].get<float>(), par[1].get<float>());
        }
        return true;
    }

    // Chave do cache de formas. Duas chamadas com os mesmos parametros
    // descrevem a mesma geometria, entao devolvem o mesmo objeto.
    struct ChaveForma {
        int forma;   // 0 = Arc, 1 = Loop, 2 = Zigzag
        float a;
        float b;
        int n;

        bool operator<(const ChaveForma& o) const {
            if (forma != o.forma) return forma < o.forma;
            if (a != o.a)         return a < o.a;
            if (b != o.b)         return b < o.b;
            return n < o.n;
        }
    };

    // As formas vivem pela duracao do processo.
    std::map<ChaveForma, PathShapes::Path> gCacheDeFormas;

}

namespace PathShapes {

Path Reta(const float distance) {

    const ChaveForma chave{3, distance, 0.f, 1};
    if (const auto it = gCacheDeFormas.find(chave); it != gCacheDeFormas.end()) {
        return it->second;
    }

    auto forma = std::make_shared<const std::vector<Vector2>>(
                     std::vector<Vector2>{ Vector2(distance, 0.f) });
    gCacheDeFormas.emplace(chave, forma);
    return forma;
}

Path Arc(const float forward, const float lateral, int segments) {

    if (segments < 2) segments = 2;

    const ChaveForma chave{0, forward, lateral, segments};
    if (const auto it = gCacheDeFormas.find(chave); it != gCacheDeFormas.end()) {
        return it->second;
    }

    std::vector<Vector2> pontos;
    pontos.reserve(segments);

    // A barriga e um meio-seno: vale 0 nas duas pontas e 'lateral' no meio.
    for (int i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        pontos.emplace_back(forward * t, lateral * Math::Sin(Math::Pi * t));
    }

    auto forma = std::make_shared<const std::vector<Vector2>>(std::move(pontos));
    gCacheDeFormas.emplace(chave, forma);
    return forma;
}

Path Loop(const float radius, const float exitDistance, int segments) {

    if (segments < 4) segments = 4;

    const ChaveForma chave{1, radius, exitDistance, segments};
    if (const auto it = gCacheDeFormas.find(chave); it != gCacheDeFormas.end()) {
        return it->second;
    }

    std::vector<Vector2> pontos;
    pontos.reserve(segments + 1);

    // Circulo de raio 'radius' centrado em (0, radius).
    for (int i = 1; i <= segments; ++i) {
        const float angulo = 2.0f * Math::Pi * static_cast<float>(i) / static_cast<float>(segments);
        pontos.emplace_back(radius * Math::Sin(angulo), radius * (1.0f - Math::Cos(angulo)));
    }

    // Ponto de fuga: depois de fechar a volta, segue em frente.
    if (exitDistance > 0.0f) {
        pontos.emplace_back(exitDistance, 0.0f);
    }

    auto forma = std::make_shared<const std::vector<Vector2>>(std::move(pontos));
    gCacheDeFormas.emplace(chave, forma);
    return forma;
}

Path Zigzag(const float step, const float amplitude, int legs) {

    if (legs < 1) legs = 1;

    const ChaveForma chave{2, step, amplitude, legs};
    if (const auto it = gCacheDeFormas.find(chave); it != gCacheDeFormas.end()) {
        return it->second;
    }

    std::vector<Vector2> pontos;
    pontos.reserve(legs);

    for (int i = 1; i <= legs; ++i) {
        const float lado = (i % 2 == 0) ? -amplitude : amplitude;
        pontos.emplace_back(step * static_cast<float>(i), lado);
    }

    auto forma = std::make_shared<const std::vector<Vector2>>(std::move(pontos));
    gCacheDeFormas.emplace(chave, forma);
    return forma;
}

}

// Formas vindas de arquivo.

namespace {

    /// Monta uma forma a partir de um gerador em C++. Devolve vazio se o tipo
    /// nao existir, para que o chamador possa relatar o problema.
    std::vector<Vector2> DoGerador(const std::string& tipo, float a, float b, int n) {
        if (tipo == "Reta")   return *PathShapes::Reta(a);
        if (tipo == "Arc")    return *PathShapes::Arc(a, b, n);
        if (tipo == "Loop")   return *PathShapes::Loop(a, b, n);
        if (tipo == "Zigzag") return *PathShapes::Zigzag(a, b, n);
        return {};
    }

}

namespace PathShapes {

int FolhasDeArvore(const int divisoes) {
    if (divisoes < 0) return 0;
    if (divisoes > 10) return 0;   // 2^10 ja e mil projeteis: e erro, nao intencao
    return 1 << divisoes;
}

std::vector<Vector2> ArvoreBinaria(const int divisoes, const int folha,
                                   const float tronco, const float passo,
                                   const float espacamento, const float saida) {

    const int folhas = FolhasDeArvore(divisoes);
    if (folhas == 0 || folha < 0 || folha >= folhas) {
        return {};   // vazio, e nao um caminho errado em silencio
    }

    // Y do no numero j do nivel d, contando a raiz como nivel 0.
    auto yDoNo = [&](const int d, const int j) {
        const int nosNoNivel = 1 << d;
        const float meio = static_cast<float>(nosNoNivel - 1) / 2.0f;
        const float largura = espacamento * static_cast<float>(1 << (divisoes - d));
        return (static_cast<float>(j) - meio) * largura;
    };

    std::vector<Vector2> pontos;
    pontos.reserve(static_cast<size_t>(divisoes) + 2);

    // O fim do tronco: a raiz.
    pontos.emplace_back(tronco, 0.0f);

    for (int d = 1; d <= divisoes; ++d) {
        // O ancestral desta folha no nivel d.
        const int ancestral = folha >> (divisoes - d);
        pontos.emplace_back(tronco + passo * static_cast<float>(d), yDoNo(d, ancestral));
    }

    // A perna longa, na mesma altura da folha: o projetil segue reto para fora.
    pontos.emplace_back(tronco + passo * static_cast<float>(divisoes) + saida,
                        yDoNo(divisoes, folha));

    return pontos;
}

FormasLidas LerFormas(const std::string& textoJson) {

    FormasLidas saida;

    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(textoJson);
    }
    catch (const std::exception& e) {
        saida.problemas.emplace_back(std::string("o arquivo nao e um JSON valido: ") + e.what());
        return saida;
    }

    if (!raiz.is_object()) {
        saida.problemas.emplace_back("o arquivo deveria ser um objeto com um nome de forma por chave");
        return saida;
    }

    for (auto it = raiz.begin(); it != raiz.end(); ++it) {

        const std::string& nome = it.key();
        const auto& corpo = it.value();

        if (!corpo.is_object()) {
            saida.problemas.emplace_back("forma \"" + nome + "\": deveria ser um objeto com \"pontos\" ou \"gerador\"");
            continue;
        }

        std::vector<Vector2> pontos;

        if (corpo.contains("pontos")) {
            if (!LerListaDePontos(corpo["pontos"], "forma \"" + nome + "\"",
                                  pontos, saida.problemas)) {
                continue;
            }
        }
        else if (corpo.contains("gerador")) {
            const auto& g = corpo["gerador"];
            if (!g.is_object() || !g.contains("tipo") || !g["tipo"].is_string()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": \"gerador\" precisa de um campo \"tipo\"");
                continue;
            }
            const std::string tipo = g["tipo"].get<std::string>();
            const float a = g.value("a", 0.0f);
            const float b = g.value("b", 0.0f);
            const int   n = g.value("n", 10);
            pontos = DoGerador(tipo, a, b, n);
            if (pontos.empty()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": gerador \"" + tipo +
                                             "\" nao existe (use Reta, Arc, Loop ou Zigzag)");
                continue;
            }
        }
        else if (corpo.contains("arvore")) {

            // Uma familia: uma entrada no arquivo que vira varias formas, uma por folha.
            const auto& a = corpo["arvore"];
            if (!a.is_object()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": \"arvore\" deveria ser um objeto");
                continue;
            }

            const int divisoes = a.value("divisoes", -1);
            const int folhas = FolhasDeArvore(divisoes);
            if (folhas == 0) {
                saida.problemas.emplace_back("forma \"" + nome + "\": \"divisoes\" precisa ser um"
                                             " numero de 0 a 10 (3 da 8 folhas)");
                continue;
            }

            const float tronco      = a.value("tronco", 120.0f);
            const float passo       = a.value("passo", 90.0f);
            const float espacamento = a.value("espacamento", 60.0f);
            const float saidaReta   = a.value("saida", 560.0f);

            if (tronco <= 0.0f || passo <= 0.0f || espacamento <= 0.0f) {
                saida.problemas.emplace_back("forma \"" + nome + "\": \"tronco\", \"passo\" e"
                                             " \"espacamento\" precisam ser maiores que zero");
                continue;
            }

            std::vector<std::vector<Vector2>> familia;
            familia.reserve(static_cast<size_t>(folhas));
            for (int f = 0; f < folhas; ++f) {
                familia.push_back(ArvoreBinaria(divisoes, f, tronco, passo, espacamento, saidaReta));
            }

            saida.familias.emplace(nome, std::move(familia));
            continue;   // familia nao entra no mapa de formas simples
        }
        else if (corpo.contains("caminhos")) {

            // Por que ela precisou existir.
            const auto& lista = corpo["caminhos"];
            if (!lista.is_array() || lista.empty()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": \"caminhos\" deveria ser"
                                             " uma lista nao vazia de caminhos");
                continue;
            }

            std::vector<std::vector<Vector2>> familia;
            familia.reserve(lista.size());

            bool ok = true;
            for (size_t i = 0; i < lista.size(); ++i) {
                std::vector<Vector2> caminho;
                const std::string onde = "forma \"" + nome + "\", caminho " + std::to_string(i);
                if (!LerListaDePontos(lista[i], onde, caminho, saida.problemas)) {
                    ok = false;
                    break;
                }
                familia.push_back(std::move(caminho));
            }
            if (!ok) continue;

            saida.familias.emplace(nome, std::move(familia));
            continue;   // familia nao entra no mapa de formas simples
        }
        else if (corpo.contains("desenho")) {

            // Uma familia desenhada: um caminho por pixel, do ruido ate a imagem.
            Difusao::Desenho desenho;
            if (const std::string problema = LerDesenho(corpo["desenho"], desenho); !problema.empty()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": " + problema);
                continue;
            }

            auto familia = Difusao::Caminhos(desenho);
            if (familia.empty()) {
                saida.problemas.emplace_back("forma \"" + nome + "\": o \"percurso\" e curto demais"
                                             " para o pixel mais longe");
                continue;
            }

            saida.familias.emplace(nome, std::move(familia));
            continue;   // familia nao entra no mapa de formas simples
        }
        else {
            saida.problemas.emplace_back("forma \"" + nome + "\": precisa de \"pontos\","
                                         " \"gerador\", \"arvore\", \"caminhos\" ou \"desenho\"");
            continue;
        }

        saida.formas.emplace(nome, std::move(pontos));
    }

    return saida;
}

}
