//
// Regras de configuracao de projetil, lidas de texto JSON.
//

#include "RegrasDeAtaque.h"

#include "../Motor/JsonDeDados.h"
#include "Amarra.h"

namespace {

    const std::vector<std::string> kMotions   = {"Path", "Tracking", "Wobble", "MiraPeriodica",
                                                 "Amarrar", "Ancorar"};
    const std::vector<std::string> kModifiers = {"Accelerate", "SlowDown", "Activate",
                                                 "Deactivate", "PulsoDeVelocidade",
                                                 "Promessa"};

    const std::vector<std::string> kPostos = {"quadro", "observadores", "agentes", "nuvens",
                                              "palavra", "portas", "registradores", "estagios", "pipeline",
                                              "placas", "acesas", "fita", "estados", "pilha",
                                              "baldes", "chaves", "arvore", "vetor",
                                              "tabela", "aviso", "cronograma", "objetivo"};

    bool Contem(const std::vector<std::string>& lista, const std::string& v) {
        for (const auto& x : lista) if (x == v) return true;
        return false;
    }

    float Campo(const nlohmann::json& j, const char* nome, float padrao) {
        return (j.contains(nome) && j[nome].is_number()) ? j[nome].get<float>() : padrao;
    }

    RitmoDeCiclos LerRitmo(const nlohmann::json& j) {
        RitmoDeCiclos r;
        if (!j.is_object()) return r;
        r.atraso           = Campo(j, "atraso", 0.0f);
        r.duracaoInvestida = Campo(j, "investida", 0.2f);
        r.duracaoPausa     = Campo(j, "pausa", 1.0f);
        r.repeticoes       = (j.contains("repeticoes") && j["repeticoes"].is_number_integer())
                             ? j["repeticoes"].get<int>() : 1;
        return r;
    }

    /// Le uma descricao de behavior. 'erro' fica vazio quando deu certo.
    DescricaoDeBehavior LerDescricao(const nlohmann::json& j, std::string& erro) {
        DescricaoDeBehavior d;
        if (!j.is_object() || !j.contains("tipo") || !j["tipo"].is_string()) {
            erro = "precisa ser um objeto com um campo \"tipo\"";
            return d;
        }
        d.tipo = j["tipo"].get<std::string>();
        if (!Contem(kMotions, d.tipo) && !Contem(kModifiers, d.tipo)) {
            erro = "tipo \"" + d.tipo + "\" nao existe";
            return d;
        }

        d.forma           = (j.contains("forma") && j["forma"].is_string()) ? j["forma"].get<std::string>() : "";
        d.formaPorIndice  = (j.contains("formaPorIndice") && j["formaPorIndice"].is_string())
                                ? j["formaPorIndice"].get<std::string>() : "";
        d.mira            = (j.contains("mira")  && j["mira"].is_string())  ? j["mira"].get<std::string>()  : "";
        d.parametroDaMira = Campo(j, "antecipacao", 0.0f);
        d.velocidade      = Campo(j, "velocidade", 0.0f);
        d.atraso          = Campo(j, "atraso", 0.0f);
        d.pararPor        = Campo(j, "pararPor", 0.0f);

        if (j.contains("pararNoPonto") && j["pararNoPonto"].is_number_integer()) {
            d.pararNoPonto = j["pararNoPonto"].get<int>();
        }
        d.forca           = Campo(j, "forca", 0.0f);
        d.duracao         = Campo(j, "duracao", 0.0f);
        d.amplitude       = Campo(j, "amplitude", 0.0f);
        d.frequencia      = Campo(j, "frequencia", 0.0f);
        d.fator           = Campo(j, "fator", 1.0f);
        d.moduloInvestida = Campo(j, "investida", 0.0f);
        d.moduloPausa     = Campo(j, "pausa", 0.0f);

        if (j.contains("velocidadeInicial") && j["velocidadeInicial"].is_array()
            && j["velocidadeInicial"].size() == 2) {
            d.velocidadeInicial = Vector2(j["velocidadeInicial"][0].get<float>(),
                                          j["velocidadeInicial"][1].get<float>());
        }
        if (j.contains("ritmo")) d.ritmo = LerRitmo(j["ritmo"]);

        d.escreve = (j.contains("escreve") && j["escreve"].is_string())
                        ? j["escreve"].get<std::string>() : "";

        d.resolve = Campo(j, "resolve", 0.5f);

        d.dx = Campo(j, "dx", 0.0f);
        d.dy = Campo(j, "dy", 0.0f);

        // A janela que nao ficaria e recusada.
        if (d.tipo == "Ancorar") {
            if (d.duracao <= 0.0f)
                erro = "\"Ancorar\" precisa de \"duracao\" maior que zero: e quanto tempo a "
                       "janela fica presa ao chefe";
            else if (d.velocidade <= 0.0f)
                erro = "\"Ancorar\" precisa de \"velocidade\" maior que zero: e a da queda, "
                       "quando a janela solta";
            return d;
        }

        d.comprimento = Campo(j, "comprimento", 0.0f);
        if (j.contains("sentido") && j["sentido"].is_string()) d.sentido = j["sentido"].get<std::string>();

        // A corda que nao amarraria nada e recusada.
        if (d.tipo == "Amarrar") {
            Amarra::Sentido s;
            if (d.comprimento <= 0.0f)
                erro = "\"Amarrar\" precisa de \"comprimento\" maior que zero: e a distancia "
                       "em que a corda estica";
            else if (d.duracao <= 0.0f)
                erro = "\"Amarrar\" precisa de \"duracao\" maior que zero: e quanto tempo a "
                       "letra fica amarrada";
            else if (!Amarra::SentidoPeloNome(d.sentido, s))
                erro = "\"sentido\" do \"Amarrar\" e \"horario\" ou \"antihorario\", e nao \""
                       + d.sentido + "\"";
            return d;
        }

        // A promessa parada, ou com uma fracao que nao e fracao, e recusada.
        if (d.tipo == "Promessa") {
            if (d.velocidade <= 0.0f)
                erro = "\"Promessa\" precisa de \"velocidade\" maior que zero: e com ela que "
                       "a promessa resolvida sai";
            else if (d.resolve < 0.0f || d.resolve > 1.0f)
                erro = "\"resolve\" da \"Promessa\" precisa estar entre 0 e 1: e a parte das "
                       "promessas que resolvem";
            return d;
        }

        return d;
    }

    /// A condicao: chance, indices ou "quando".
    bool LerCondicaoDaRegra(const nlohmann::json& j, const std::string& onde,
                            std::vector<std::string>& problemas, Regra& r) {
        if (j.contains("chance") && j["chance"].is_number()) {
            r.condicao = Regra::Chance;
            r.chance = j["chance"].get<float>();
        }
        else if (j.contains("indices") && j["indices"].is_array()) {
            r.condicao = Regra::Indices;
            for (const auto& i : j["indices"]) {
                if (i.is_number_integer()) r.indices.push_back(i.get<int>());
            }
            if (r.indices.empty()) {
                problemas.emplace_back(onde + "\"indices\" esta vazio ou nao tem inteiros");
                return false;
            }
        }
        else if (j.contains("quando") && j["quando"].is_string()) {
            const std::string q = j["quando"].get<std::string>();
            if (q == "pares")        r.condicao = Regra::Pares;
            else if (q == "impares") r.condicao = Regra::Impares;
            else if (q == "sempre")  r.condicao = Regra::Sempre;
            else if (q == "alvoAcorrentado") r.condicao = Regra::AlvoAcorrentado;
            else {
                problemas.emplace_back(onde + "\"quando\" so aceita sempre, pares, impares "
                                              "ou alvoAcorrentado");
                return false;
            }
        }
        return true;
    }

    /// A motion da regra, conferida contra os campos que so valem em "Path".
    bool LerMotionDaRegra(const nlohmann::json& j, const std::string& onde,
                          std::vector<std::string>& problemas, Regra& r) {
        if (j.contains("motion")) {
            std::string erro;
            const DescricaoDeBehavior d = LerDescricao(j["motion"], erro);
            if (!erro.empty()) {
                problemas.emplace_back(onde + "motion " + erro);
                return false;
            }
            else if (!EhMotion(d.tipo)) {
                // O equivalente em tempo de leitura do static_assert da fase 1.
                problemas.emplace_back(onde + "\"" + d.tipo + "\" e um Modifier, nao pode ir em \"motion\"");
                return false;
            }
            else {
                // A parada so existe em caminho, e os dois campos so fazem sentido juntos.
                if (!d.forma.empty() && !d.formaPorIndice.empty()) {
                    problemas.emplace_back(onde + "\"forma\" e \"formaPorIndice\" juntas: a motion"
                                                  " usa uma forma so, ou uma familia, nunca as duas");
                    return false;
                }
                else if (!d.formaPorIndice.empty() && d.tipo != "Path") {
                    problemas.emplace_back(onde + "\"formaPorIndice\" so existe em \"Path\", e esta"
                                                  " motion e \"" + d.tipo + "\"");
                    return false;
                }
                else if (d.pararPor > 0.0f && d.pararNoPonto < 0) {
                    problemas.emplace_back(onde + "\"pararPor\" sem \"pararNoPonto\": falta dizer"
                                                  " em qual ponto do caminho parar");
                    return false;
                }
                else if (d.pararNoPonto >= 0 && d.pararPor <= 0.0f) {
                    problemas.emplace_back(onde + "\"pararNoPonto\" sem \"pararPor\" maior que zero:"
                                                  " falta dizer por quanto tempo parar");
                    return false;
                }
                else if (d.pararPor > 0.0f && d.tipo != "Path") {
                    problemas.emplace_back(onde + "parada so existe em \"Path\", e esta motion e \"" +
                                           d.tipo + "\"");
                    return false;
                }
                else {
                    r.temMotion = true;
                    r.motion = d;
                }
            }
        }
        return true;
    }

    /// Os modifiers da regra.
    bool LerModifiersDaRegra(const nlohmann::json& j, const std::string& onde,
                             std::vector<std::string>& problemas, Regra& r) {
        if (j.contains("modifiers")) {
            if (!j["modifiers"].is_array()) {
                problemas.emplace_back(onde + "\"modifiers\" deveria ser uma lista");
                return false;
            }
            else {
                for (const auto& m : j["modifiers"]) {
                    std::string erro;
                    const DescricaoDeBehavior d = LerDescricao(m, erro);
                    if (!erro.empty()) {
                        problemas.emplace_back(onde + "modifier " + erro);
                        return false;
                    }
                    if (!EhModifier(d.tipo)) {
                        problemas.emplace_back(onde + "\"" + d.tipo + "\" e uma Motion, nao pode ir em \"modifiers\"");
                        return false;
                    }
                    r.modifiers.push_back(d);
                }
            }
        }
        return true;
    }

    /// A "investidaRepetida": vira uma MiraPeriodica e um PulsoDeVelocidade com o mesmo ritmo.
    bool LerInvestidaRepetida(const nlohmann::json& j, const std::string& onde,
                              std::vector<std::string>& problemas, Regra& r) {
        if (j.contains("investidaRepetida")) {
            const auto& inv = j["investidaRepetida"];
            if (!inv.is_object()) {
                problemas.emplace_back(onde + "\"investidaRepetida\" deveria ser um objeto");
                return false;
            }
            if (r.temMotion) {
                problemas.emplace_back(onde + "\"investidaRepetida\" JA define a motion do "
                                              "projetil, entao nao pode vir junto de \"motion\"");
                return false;
            }
            if (!inv.contains("ritmo")) {
                problemas.emplace_back(onde + "\"investidaRepetida\" precisa de \"ritmo\"");
                return false;
            }

            const RitmoDeCiclos ritmo = LerRitmo(inv["ritmo"]);
            if (ritmo.repeticoes < 1) {
                problemas.emplace_back(onde + "\"repeticoes\" do ritmo precisa ser 1 ou mais");
                return false;
            }

            const float naPausa = Campo(inv, "velocidadeNaPausa", 15.0f);
            if (naPausa <= 0.0f) {
                // A direcao mora dentro do vetor velocidade.
                problemas.emplace_back(onde + "\"velocidadeNaPausa\" nao pode ser zero: a "
                                              "direcao mora no vetor velocidade, e com modulo "
                                              "zero a mirada seguinte nao tem o que girar");
                return false;
            }

            DescricaoDeBehavior mira;
            mira.tipo = "MiraPeriodica";
            mira.ritmo = ritmo;
            r.temMotion = true;
            r.motion = mira;

            DescricaoDeBehavior pulso;
            pulso.tipo = "PulsoDeVelocidade";
            pulso.ritmo = ritmo;   // O mesmo ritmo, por construcao.
            pulso.moduloInvestida = Campo(inv, "velocidadeNaInvestida", 0.0f);
            pulso.moduloPausa = naPausa;
            r.modifiers.push_back(pulso);
        }
        return true;
    }

    /// A animacao, a escala, a rotacao, o posto e a classe.
    bool LerAparenciaDaRegra(const nlohmann::json& j, const std::string& onde,
                             std::vector<std::string>& problemas, Regra& r) {
        if (j.contains("animacao") && j["animacao"].is_string()) {
            r.animacao = j["animacao"].get<std::string>();
        }

        if (j.contains("escala")) {
            if (!j["escala"].is_number() || j["escala"].get<float>() <= 0.0f) {
                problemas.emplace_back(onde + "\"escala\" precisa ser um numero maior que zero");
                return false;
            }
            r.escala = j["escala"].get<float>();
        }

        if (j.contains("rotacionar")) {
            if (!j["rotacionar"].is_boolean()) {
                problemas.emplace_back(onde + "\"rotacionar\" precisa ser true ou false");
                return false;
            }
            r.rotacionar = j["rotacionar"].get<bool>();
        }

        if (j.contains("posto")) {
            // Um posto que ninguem le e um projetil que ninguem usa como ponto de tiro, calado.
            if (!j["posto"].is_string() || !PostoExiste(j["posto"].get<std::string>())) {
                problemas.emplace_back(onde + "\"posto\" precisa ser o nome de um posto que existe");
                return false;
            }
            r.posto = j["posto"].get<std::string>();
        }

        if (j.contains("classe")) {
            if (!j["classe"].is_number_integer() || j["classe"].get<int>() < 0) {
                problemas.emplace_back(onde + "\"classe\" precisa ser um inteiro de zero para cima");
                return false;
            }
            r.classe = j["classe"].get<int>();
        }
        return true;
    }

    /// O laco por-regra, um lugar so: LerRegras roda isto por conjunto, e LerListaDeRegras para uma
    /// lista em linha.
    std::vector<Regra> LerLista(const nlohmann::json& lista, const std::string& prefixo,
                               std::vector<std::string>& problemas) {

        std::vector<Regra> regras;

        for (size_t k = 0; k < lista.size(); ++k) {

            const auto& j = lista[k];
            const std::string onde = prefixo + "regra " + std::to_string(k + 1) + ": ";

            if (!j.is_object()) {
                problemas.emplace_back(onde + "deveria ser um objeto");
                continue;
            }

            Regra r;
            if (!LerCondicaoDaRegra(j, onde, problemas, r) || !LerMotionDaRegra(j, onde, problemas, r)
                || !LerModifiersDaRegra(j, onde, problemas, r) || !LerInvestidaRepetida(j, onde, problemas, r)
                || !LerAparenciaDaRegra(j, onde, problemas, r)) {
                continue;
            }

            if (!r.temMotion && r.modifiers.empty() && r.animacao.empty()
                && !r.escala && !r.rotacionar && r.posto.empty() && !r.classe) {
                problemas.emplace_back(onde + "nao faz nada: precisa de motion, modifiers, "
                                              "animacao, escala, rotacionar, posto, classe ou investidaRepetida");
                continue;
            }

            regras.push_back(std::move(r));
        }

        return regras;
    }

}

bool EhMotion(const std::string& tipo)   { return Contem(kMotions, tipo); }
bool EhModifier(const std::string& tipo) { return Contem(kModifiers, tipo); }
bool PostoExiste(const std::string& nome) { return Contem(kPostos, nome); }
const std::vector<std::string>& NomesDosPostos() { return kPostos; }

bool RegraSeAplica(const Regra& regra, const int indice, const float sorteio,
                   const bool alvoAcorrentado) {
    switch (regra.condicao) {
        case Regra::Sempre:  return true;
        case Regra::AlvoAcorrentado: return alvoAcorrentado;
        case Regra::Chance:  return sorteio < regra.chance;
        case Regra::Pares:   return indice % 2 == 0;
        case Regra::Impares: return indice % 2 != 0;
        case Regra::Indices:
            for (const int i : regra.indices) if (i == indice) return true;
            return false;
    }
    return false;
}

RegrasLidas LerRegras(const std::string& textoJson) {

    RegrasLidas saida;

    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(textoJson);
    }
    catch (const std::exception& e) {
        saida.problemas.emplace_back(std::string("o arquivo nao e um JSON valido: ") + e.what());
        return saida;
    }
    if (!raiz.is_object()) {
        saida.problemas.emplace_back("o arquivo deveria ser um objeto com um conjunto de regras por chave");
        return saida;
    }

    for (auto it = raiz.begin(); it != raiz.end(); ++it) {

        const std::string& nomeConjunto = it.key();
        const auto& lista = it.value();

        if (!lista.is_array()) {
            saida.problemas.emplace_back("conjunto \"" + nomeConjunto + "\": deveria ser uma lista de regras");
            continue;
        }

        saida.conjuntos.emplace(nomeConjunto,
            LerLista(lista, "conjunto \"" + nomeConjunto + "\", ", saida.problemas));
    }

    return saida;
}

std::vector<Regra> LerListaDeRegras(const std::string& textoDaLista, const std::string& onde,
                                   std::vector<std::string>& problemas) {

    nlohmann::json lista;
    try {
        lista = LerJsonDeDados(textoDaLista);
    }
    catch (const std::exception& e) {
        problemas.emplace_back(onde + "as regras nao sao um JSON valido: " + e.what());
        return {};
    }
    if (!lista.is_array()) {
        problemas.emplace_back(onde + "\"regras\" deveria ser uma lista");
        return {};
    }
    return LerLista(lista, onde, problemas);
}