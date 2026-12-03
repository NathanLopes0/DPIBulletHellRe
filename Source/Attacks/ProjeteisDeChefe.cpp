//
// Os tipos de projetil de cada chefe, lidos de texto JSON.
//

#include "ProjeteisDeChefe.h"

#include <set>

#include "../Motor/JsonDeDados.h"

namespace {

    const std::vector<std::string> kDimensoes = {"largura", "altura"};

    bool Contem(const std::vector<std::string>& lista, const std::string& v) {
        for (const auto& x : lista) if (x == v) return true;
        return false;
    }

    std::string Texto(const nlohmann::json& j, const char* nome, const std::string& padrao = "") {
        return (j.contains(nome) && j[nome].is_string()) ? j[nome].get<std::string>() : padrao;
    }

    float Numero(const nlohmann::json& j, const char* nome, const float padrao) {
        return (j.contains(nome) && j[nome].is_number()) ? j[nome].get<float>() : padrao;
    }

    bool Booleano(const nlohmann::json& j, const char* nome, const bool padrao) {
        return (j.contains(nome) && j[nome].is_boolean()) ? j[nome].get<bool>() : padrao;
    }

    /// Le a lista de animacoes.
    bool LerAnimacoes(const nlohmann::json& j, const std::string& onde,
                      std::vector<std::string>& problemas,
                      std::vector<AnimacaoDeProjetil>& saida) {

        if (!j.contains("animacoes")) {
            problemas.emplace_back(onde + "falta \"animacoes\" (um objeto de nome -> lista de quadros)");
            return false;
        }
        if (!j["animacoes"].is_object()) {
            problemas.emplace_back(onde + "\"animacoes\" deveria ser um objeto de nome -> lista de quadros");
            return false;
        }

        std::set<std::string> vistos;

        for (auto it = j["animacoes"].begin(); it != j["animacoes"].end(); ++it) {

            const std::string& nome = it.key();
            const std::string ondeAnim = onde + "animacao \"" + nome + "\": ";

            if (nome.empty()) {
                problemas.emplace_back(onde + "ha uma animacao com nome vazio");
                continue;
            }
            // Nlohmann guarda um objeto num mapa ordenado, entao chave repetida no texto nem chega aqui.
            if (!vistos.insert(nome).second) {
                problemas.emplace_back(ondeAnim + "nome repetido");
                continue;
            }

            if (!it.value().is_array()) {
                problemas.emplace_back(ondeAnim + "deveria ser uma lista de indices de quadro");
                continue;
            }

            AnimacaoDeProjetil anim;
            anim.nome = nome;

            bool quadroRuim = false;
            for (const auto& q : it.value()) {
                if (!q.is_number_integer()) {
                    problemas.emplace_back(ondeAnim + "os quadros precisam ser numeros inteiros");
                    quadroRuim = true;
                    break;
                }
                const int indice = q.get<int>();
                if (indice < 0) {
                    problemas.emplace_back(ondeAnim + "quadro negativo (" + std::to_string(indice) + ")");
                    quadroRuim = true;
                    break;
                }
                anim.quadros.push_back(indice);
            }
            if (quadroRuim) continue;

            if (anim.quadros.empty()) {
                problemas.emplace_back(ondeAnim + "lista de quadros vazia");
                continue;
            }

            saida.push_back(std::move(anim));
        }

        if (saida.empty()) {
            problemas.emplace_back(onde + "nenhuma animacao utilizavel, entao este projetil"
                                          " foi descartado (sem animacao nao ha o que desenhar)");
            return false;
        }

        return true;
    }

    /// O colisor: de qual lado do quadro e o raio, e em quantas partes.
    void LerColisor(const nlohmann::json& j, const std::string& onde,
                    std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {
        saida.colisorDimensao = Texto(j, "colisorDimensao", "largura");
        if (!DimensaoDeColisorExiste(saida.colisorDimensao)) {
            problemas.emplace_back(onde + "\"colisorDimensao\" \"" + saida.colisorDimensao +
                                   "\" nao existe (use largura ou altura); usando largura");
            saida.colisorDimensao = "largura";
        }

        saida.colisorDivisor = Numero(j, "colisorDivisor", 2.0f);
        if (saida.colisorDivisor <= 0.0f) {
            problemas.emplace_back(onde + "\"colisorDivisor\" precisa ser maior que zero; usando 2");
            saida.colisorDivisor = 2.0f;
        }
    }

    /// Derrubavel, abrigo e a resistencia (a do normal e a do dificil).
    void LerResistencia(const nlohmann::json& j, const std::string& onde,
                        std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {
        // "derrubavel" so aceita true ou false.
        if (j.contains("derrubavel") && !j["derrubavel"].is_boolean()) {
            problemas.emplace_back(onde + "\"derrubavel\" precisa ser true ou false; usando false");
        }
        saida.derrubavel = Booleano(j, "derrubavel", false);

        if (j.contains("abrigo") && !j["abrigo"].is_boolean()) {
            problemas.emplace_back(onde + "\"abrigo\" precisa ser true ou false; usando false");
        }
        saida.abrigo = Booleano(j, "abrigo", false);

        // A resistencia e um inteiro de 1 para cima, e so num derrubavel.
        if (j.contains("resistencia")) {
            if (!j["resistencia"].is_number_integer() || j["resistencia"].get<int>() < 1) {
                problemas.emplace_back(onde + "\"resistencia\" precisa ser um inteiro de 1 para cima; usando 1");
            } else if (!saida.derrubavel) {
                problemas.emplace_back(onde + "\"resistencia\" so vale num projetil \"derrubavel\"; ignorada");
            } else {
                saida.resistencia = j["resistencia"].get<int>();
            }
        }

        // O bloco "dificil": so a resistencia, com as regras dela.
        if (j.contains("dificil")) {
            const auto& d = j["dificil"];
            if (!d.is_object() || d.size() != 1 || !d.contains("resistencia")) {
                problemas.emplace_back(onde + "\"dificil\" so aceita { \"resistencia\": n }; ignorado");
            } else if (!d["resistencia"].is_number_integer() || d["resistencia"].get<int>() < 1) {
                problemas.emplace_back(onde + "\"dificil.resistencia\" precisa ser um inteiro de 1 para cima; ignorada");
            } else if (!saida.derrubavel) {
                problemas.emplace_back(onde + "\"dificil.resistencia\" so vale num projetil \"derrubavel\"; ignorada");
            } else {
                saida.resistenciaNoDificil = d["resistencia"].get<int>();
            }
        }
    }

    /// O efeito de acorrentar: tudo ou nada.
    void LerAcorrenta(const nlohmann::json& j, const std::string& onde,
                      std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {
        if (j.contains("acorrenta")) {
            const auto& a = j["acorrenta"];
            if (!a.is_object()) {
                problemas.emplace_back(onde + "\"acorrenta\" deveria ser um objeto com "
                                              "\"segundos\", \"fatorDeVelocidade\" e "
                                              "\"multiplicadorDaPerda\"");
            }
            else {
                saida.acorrenta.segundos = Numero(a, "segundos", 0.0f);
                saida.acorrenta.fatorDeVelocidade = Numero(a, "fatorDeVelocidade", 1.0f);
                saida.acorrenta.multiplicadorDaPerda = Numero(a, "multiplicadorDaPerda", 1.0f);

                if (saida.acorrenta.segundos <= 0.0f) {
                    problemas.emplace_back(onde + "\"acorrenta.segundos\" precisa ser maior "
                                                  "que zero; o efeito foi ignorado");
                    saida.acorrenta = DescricaoDeProjetil::Acorrentamento{};
                }
                else if (saida.acorrenta.fatorDeVelocidade <= 0.0f
                         || saida.acorrenta.fatorDeVelocidade > 1.0f) {
                    problemas.emplace_back(onde + "\"acorrenta.fatorDeVelocidade\" precisa "
                                                  "estar entre 0 (exclusivo) e 1; o efeito foi "
                                                  "ignorado");
                    saida.acorrenta = DescricaoDeProjetil::Acorrentamento{};
                }
                else if (saida.acorrenta.multiplicadorDaPerda < 0.0f) {
                    problemas.emplace_back(onde + "\"acorrenta.multiplicadorDaPerda\" nao pode "
                                                  "ser negativo; o efeito foi ignorado");
                    saida.acorrenta = DescricaoDeProjetil::Acorrentamento{};
                }
            }
        }
    }

    /// As margens de fora da tela onde o projetil ainda vive.
    void LerMargens(const nlohmann::json& j, const std::string& onde,
                    std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {
        saida.margemEmSprites = Numero(j, "margemEmSprites", 1.0f);
        if (saida.margemEmSprites < 0.0f) {
            problemas.emplace_back(onde + "\"margemEmSprites\" nao pode ser negativa; usando 1");
            saida.margemEmSprites = 1.0f;
        }

        // Zero e valido aqui, e quer dizer "sem parcela proporcional a tela".
        saida.margemDivisorDeTela = Numero(j, "margemDivisorDeTela", 12.0f);
        if (saida.margemDivisorDeTela < 0.0f) {
            problemas.emplace_back(onde + "\"margemDivisorDeTela\" nao pode ser negativa"
                                          " (use 0 para nenhuma folga de tela); usando 12");
            saida.margemDivisorDeTela = 12.0f;
        }
    }

    /// A animacao inicial e resolvida aqui, e nao na ponte.
    void ResolverAnimacaoInicial(const nlohmann::json& j, const std::string& onde,
                                 std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {
        saida.animacaoInicial = Texto(j, "animacaoInicial");
        if (saida.animacaoInicial.empty()) {
            saida.animacaoInicial = saida.animacoes.front().nome;
        } else {
            bool existe = false;
            for (const auto& a : saida.animacoes) {
                if (a.nome == saida.animacaoInicial) { existe = true; break; }
            }
            if (!existe) {
                problemas.emplace_back(onde + "\"animacaoInicial\" \"" + saida.animacaoInicial +
                                       "\" nao esta entre as animacoes deste projetil; usando \"" +
                                       saida.animacoes.front().nome + "\"");
                saida.animacaoInicial = saida.animacoes.front().nome;
            }
        }
    }

    /// Le uma entrada de projetil. Devolve false quando ela e inaproveitavel.
    bool LerProjetil(const nlohmann::json& j, const std::string& onde,
                     std::vector<std::string>& problemas, DescricaoDeProjetil& saida) {

        if (!j.is_object()) {
            problemas.emplace_back(onde + "deveria ser um objeto");
            return false;
        }

        saida.sprite = Texto(j, "sprite");
        saida.dados  = Texto(j, "dados");

        if (saida.sprite.empty()) {
            problemas.emplace_back(onde + "falta \"sprite\" (o caminho do .png relativo a Assets)");
            return false;
        }
        if (saida.dados.empty()) {
            problemas.emplace_back(onde + "falta \"dados\" (o caminho do .json do atlas, relativo a Assets)");
            return false;
        }

        if (!LerAnimacoes(j, onde, problemas, saida.animacoes)) {
            return false;
        }

        saida.escala = Numero(j, "escala", 1.0f);
        if (saida.escala <= 0.0f) {
            problemas.emplace_back(onde + "\"escala\" precisa ser maior que zero; usando 1");
            saida.escala = 1.0f;
        }

        if (j.contains("ordemDeDesenho")) {
            if (j["ordemDeDesenho"].is_number_integer()) {
                saida.ordemDeDesenho = j["ordemDeDesenho"].get<int>();
            } else {
                problemas.emplace_back(onde + "\"ordemDeDesenho\" precisa ser um numero inteiro; usando 100");
            }
        }

        LerColisor(j, onde, problemas, saida);

        if (j.contains("preAquecidos")) {
            if (j["preAquecidos"].is_number_integer() && j["preAquecidos"].get<int>() >= 0) {
                saida.preAquecidos = j["preAquecidos"].get<int>();
            } else {
                problemas.emplace_back(onde + "\"preAquecidos\" precisa ser um inteiro de 0 para cima; usando 0");
            }
        }

        saida.posicionarNoDono = Booleano(j, "posicionarNoDono", true);
        saida.rotacionarComAVelocidade = Booleano(j, "rotacionarComAVelocidade", false);

        LerResistencia(j, onde, problemas, saida);

        LerAcorrenta(j, onde, problemas, saida);
        LerMargens(j, onde, problemas, saida);

        ResolverAnimacaoInicial(j, onde, problemas, saida);

        return true;
    }
}

bool DimensaoDeColisorExiste(const std::string& nome) {
    return Contem(kDimensoes, nome);
}

DescricaoDeProjetil NoNivel(const DescricaoDeProjetil& p, const Dificuldade::Nivel n) {
    DescricaoDeProjetil saida = p;
    if (n == Dificuldade::Nivel::Dificil && p.resistenciaNoDificil) saida.resistencia = *p.resistenciaNoDificil;
    return saida;
}

ProjeteisLidos LerProjeteis(const std::string& textoJson) {

    ProjeteisLidos lidos;

    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(textoJson);
    } catch (const std::exception& e) {
        lidos.problemas.emplace_back(std::string("o arquivo nao e JSON valido: ") + e.what());
        return lidos;
    }

    if (!raiz.is_object()) {
        lidos.problemas.emplace_back("a raiz deveria ser um objeto de nome -> projetil");
        return lidos;
    }

    for (auto it = raiz.begin(); it != raiz.end(); ++it) {

        const std::string& nome = it.key();
        const std::string onde = "projetil \"" + nome + "\": ";

        if (nome.empty()) {
            lidos.problemas.emplace_back("ha um projetil com nome vazio");
            continue;
        }

        DescricaoDeProjetil d;
        if (LerProjetil(it.value(), onde, lidos.problemas, d)) {
            lidos.projeteis[nome] = std::move(d);
        }
    }

    return lidos;
}
