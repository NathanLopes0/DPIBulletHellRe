//
// Os cosmeticos do aluno.
//

#include "Cosmeticos.h"

#include <algorithm>
#include <sstream>

#include "../Motor/JsonDeDados.h"

namespace Cosmeticos {

namespace {
    constexpr const char* kPasta = "Player/Cosmeticos/";
    constexpr int kMaiorPreco = 999;

    std::string Texto(const nlohmann::json& j, const char* campo) {
        return j.contains(campo) && j[campo].is_string() ? j[campo].get<std::string>() : "";
    }

    /// Um numero de 'minimo' a 'maximo'; ausente, 'padrao'. Falso se esta la e nao serve.
    bool Numero(const nlohmann::json& j, const char* campo, const float minimo, const float maximo, float& valor) {
        if (!j.contains(campo)) return true;
        if (!j[campo].is_number()) return false;
        valor = j[campo].get<float>();
        return valor >= minimo && valor <= maximo;
    }

    /// Um inteiro de 'minimo' a 'maximo'; ausente, 'valor' fica como esta. Falso se esta la e nao serve.
    bool Inteiro(const nlohmann::json& j, const char* campo, const int minimo, const int maximo, int& valor) {
        if (!j.contains(campo)) return true;
        if (!j[campo].is_number_integer()) return false;
        valor = j[campo].get<int>();
        return valor >= minimo && valor <= maximo;
    }

    /// Duas cores "RRGGBB"; ausentes, 'cores' fica como esta.
    bool DuasCores(const nlohmann::json& j, const char* campo, std::array<unsigned, 2>& cores) {
        if (!j.contains(campo)) return true;
        if (!j[campo].is_array() || j[campo].size() != cores.size()) return false;
        for (std::size_t i = 0; i < cores.size(); ++i) {
            const std::string cor = j[campo][i].is_string() ? j[campo][i].get<std::string>() : "";
            if (cor.size() != 6 || cor.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
            cores[i] = static_cast<unsigned>(std::stoul(cor, nullptr, 16));
        }
        return true;
    }

    constexpr const char* kNumeroDaPiada = "{n}";

    bool LerContagem(const nlohmann::json& j, Item& item) {
        if (!j.is_object() || !j.contains("de") || !j["de"].is_number_integer() || !j.contains("em") ||
            !j["em"].is_number_integer()) {
            return false;
        }
        item.contagem = j["de"].get<int>();
        item.anoDaContagem = j["em"].get<int>();
        return item.contagem >= 1 && item.piada.find(kNumeroDaPiada) != std::string::npos;
    }

    /// Um item; vazio com o motivo em 'porque'.
    std::optional<Item> LerItem(const nlohmann::json& j, std::string& porque) {
        Item item;
        item.chave = Texto(j, "chave");
        if (!ChaveServe(item.chave)) {
            porque = "a \"chave\" e um texto de minusculas, algarismos e tracos";
            return std::nullopt;
        }
        const std::optional<Lugar> lugar = LugarPelaChave(Texto(j, "lugar"));
        if (!lugar) {
            porque = "o \"lugar\" e cabeca, mascote, duvida, rastro, fala, moldura ou barra";
            return std::nullopt;
        }
        item.lugar = *lugar;
        if (!j.contains("preco") || !j["preco"].is_number_integer() || j["preco"].get<int>() < 1 ||
            j["preco"].get<int>() > kMaiorPreco) {
            porque = "o \"preco\" e um inteiro de 1 a " + std::to_string(kMaiorPreco);
            return std::nullopt;
        }
        item.preco = j["preco"].get<int>();
        item.nome = Texto(j, "nome");
        item.piada = Texto(j, "piada");
        if (item.nome.empty() || item.piada.empty()) {
            porque = "falta o \"nome\" ou a \"piada\"";
            return std::nullopt;
        }

        item.antes = Texto(j, "antes");
        if (j.contains("antes") && !ChaveServe(item.antes)) {
            porque = "o \"antes\" e a chave de um cosmetico que saiu da lista";
            return std::nullopt;
        }
        if (j.contains("contagem") && !LerContagem(j["contagem"], item)) {
            porque = "a \"contagem\" precisa de \"de\" (1 para cima) e de \"em\" (o ano), e a piada, de um {n}";
            return std::nullopt;
        }

        if (item.lugar == Lugar::Cabeca && (!j.contains("pe") || !Numero(j, "pe", 0.0f, 64.0f, item.pe))) {
            porque = "o \"pe\" da cabeca e um numero de 0 a 64";
            return std::nullopt;
        }
        if (item.lugar == Lugar::Rastro) {
            float quadros = 1.0f;
            const bool servem = Numero(j, "passo", 1.0f, 200.0f, item.rastro.passo) &&
                                Numero(j, "aCada", 0.05f, 10.0f, item.rastro.aCada) &&
                                Numero(j, "vida", 0.1f, 5.0f, item.rastro.vida) &&
                                Numero(j, "sobe", 0.0f, 200.0f, item.rastro.sobe) && Numero(j, "quadros", 1.0f, 32.0f, quadros);
            item.rastro.bola = j.contains("bola") && j["bola"].is_boolean() && j["bola"].get<bool>();
            // Sem nenhum dos tres ele nunca mostraria nada.
            if (!servem || (!item.rastro.bola && item.rastro.passo <= 0.0f && item.rastro.aCada <= 0.0f)) {
                porque = "o rastro precisa de \"passo\", de \"aCada\" ou de \"bola\", e de numeros na faixa";
                return std::nullopt;
            }
            item.quadros = static_cast<int>(quadros);
            item.rastro.naCabeca = j.contains("naCabeca") && j["naCabeca"].is_boolean() && j["naCabeca"].get<bool>();
        }
        if (!NaPersonagem(item.lugar) && (!Inteiro(j, "quadros", 1, 8, item.quadros) ||
                                          !Numero(j, "porSegundo", 0.1f, 30.0f, item.porSegundo) ||
                                          (item.quadros > 1) != (item.porSegundo > 0.0f))) {
            porque = "os \"quadros\" (1 a 8) e o \"porSegundo\" (0.1 a 30) vao juntos";
            return std::nullopt;
        }
        if (item.lugar == Lugar::Barra) {
            if (!Inteiro(j, "ponta", 1, 40, item.barra.ponta) || !Inteiro(j, "alem", 0, 40, item.barra.alem) ||
                !DuasCores(j, "metal", item.barra.metal)) {
                porque = "a barra tem a \"ponta\" (1 a 40), o \"alem\" (0 a 40) e o \"metal\" (duas cores RRGGBB)";
                return std::nullopt;
            }
            item.barra.anda = j.contains("anda") && j["anda"].is_boolean() && j["anda"].get<bool>();
        }
        if (item.lugar == Lugar::Fala) {
            const std::string quando = Texto(j, "quando");
            if (quando != "acerto" && quando != "tempo") {
                porque = "o \"quando\" da fala e acerto ou tempo";
                return std::nullopt;
            }
            item.aoSerAcertado = quando == "acerto";
            if (j.contains("frases") && j["frases"].is_array()) {
                for (const auto& f : j["frases"]) {
                    if (f.is_string() && !f.get<std::string>().empty()) item.frases.push_back(f.get<std::string>());
                }
            }
            if (item.frases.empty()) {
                porque = "a fala precisa de uma lista de \"frases\"";
                return std::nullopt;
            }
        }
        return item;
    }
}

const char* Chave(const Lugar lugar) {
    switch (lugar) {
        case Lugar::Cabeca:  return "cabeca";
        case Lugar::Mascote: return "mascote";
        case Lugar::Duvida:  return "duvida";
        case Lugar::Rastro:  return "rastro";
        case Lugar::Fala:    return "fala";
        case Lugar::Moldura: return "moldura";
        case Lugar::Barra:   return "barra";
    }
    return "";
}

std::optional<Lugar> LugarPelaChave(const std::string& chave) {
    for (const Lugar l : kLugares) {
        if (chave == Chave(l)) return l;
    }
    return std::nullopt;
}

const char* Nome(const Lugar lugar) {
    switch (lugar) {
        case Lugar::Cabeca:  return "Cabeça";
        case Lugar::Mascote: return "Mascote";
        case Lugar::Duvida:  return "Dúvida";
        case Lugar::Rastro:  return "Rastro";
        case Lugar::Fala:    return "Fala";
        case Lugar::Moldura: return "Moldura";
        case Lugar::Barra:   return "Barra";
    }
    return "";
}

std::string PiadaEm(const Item& item, const int ano) {
    const std::size_t onde = item.contagem > 0 ? item.piada.find(kNumeroDaPiada) : std::string::npos;
    if (onde == std::string::npos) return item.piada;
    const int falta = std::clamp(item.contagem - (ano - item.anoDaContagem), 1, item.contagem);
    return std::string(item.piada).replace(onde, std::string(kNumeroDaPiada).size(), std::to_string(falta));
}

std::string Arte(const Item& item) { return kPasta + item.chave + ".png"; }
std::string Icone(const Item& item) { return kPasta + item.chave + "-icone.png"; }
std::string Emote(const std::string& nome) { return kPasta + ("emote-" + nome + ".png"); }
std::string Rodape(const Item& item) { return kPasta + item.chave + "-rodape.png"; }

const Item* Catalogo::Por(const std::string& chave) const {
    const auto e = std::find_if(itens.begin(), itens.end(), [&](const Item& i) { return i.chave == chave; });
    return e == itens.end() ? nullptr : &*e;
}

std::vector<const Item*> Catalogo::Do(const Lugar lugar) const {
    std::vector<const Item*> dele;
    for (const Item& i : itens) {
        if (i.lugar == lugar) dele.push_back(&i);
    }
    return dele;
}

Catalogo LerCatalogo(const std::string& texto) {
    Catalogo c;
    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(texto);
    } catch (const std::exception& e) {
        c.problemas.emplace_back(std::string("os cosmeticos nao sao um JSON valido: ") + e.what());
        return c;
    }
    if (!raiz.is_object() || !raiz.contains("cosmeticos") || !raiz["cosmeticos"].is_array()) {
        c.problemas.emplace_back("falta a lista \"cosmeticos\"");
        return c;
    }
    int posicao = 0;
    for (const auto& j : raiz["cosmeticos"]) {
        ++posicao;
        std::string porque = "deveria ser um objeto";
        const std::optional<Item> item = j.is_object() ? LerItem(j, porque) : std::nullopt;
        if (item && c.Por(item->chave)) porque = "a chave \"" + item->chave + "\" ja esta na lista";
        if (!item || c.Por(item->chave)) {
            c.problemas.push_back("o cosmetico " + std::to_string(posicao) + ": " + porque);
            continue;
        }
        c.itens.push_back(*item);
    }
    return c;
}

bool ChaveServe(const std::string& chave) {
    return !chave.empty() && std::all_of(chave.begin(), chave.end(), [](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

void Armario::Usar(const Lugar lugar, const std::string& chave) {
    if (chave.empty() || Tem(chave)) mUsa[static_cast<std::size_t>(lugar)] = chave;
}

void Armario::Trocar(const std::string& antiga, const std::string& nova) {
    if (mTem.erase(antiga) == 0) return;
    mTem.insert(nova);
    std::replace(mUsa.begin(), mUsa.end(), antiga, nova);
}

int Comprar(const Item& item, int& horas, Armario& armario) {
    if (armario.Tem(item.chave) || horas < item.preco) return 0;
    horas -= item.preco;
    armario.Ganhar(item.chave);
    armario.Usar(item.lugar, item.chave);
    return item.preco;
}

bool Alternar(const Item& item, Armario& armario) {
    if (!armario.Tem(item.chave)) return false;
    armario.Usar(item.lugar, armario.Usando(item.lugar) == item.chave ? "" : item.chave);
    return true;
}

std::vector<const Item*> Usando(const Catalogo& catalogo, const Armario& armario) {
    std::vector<const Item*> usa;
    for (const Lugar l : kLugares) {
        // O lugar e conferido: uma ficha mexida a mao nao poe uma coxinha na cabeca.
        const Item* item = catalogo.Por(armario.Usando(l));
        if (item && item->lugar == l) usa.push_back(item);
    }
    return usa;
}

std::array<const Item*, 2> PorLado(const Item* doPrimeiro, const Item* doSegundo) {
    return {doPrimeiro ? doPrimeiro : doSegundo, doSegundo ? doSegundo : doPrimeiro};
}

Armario ComAsChavesDeHoje(const Catalogo& catalogo, const Armario& armario) {
    Armario hoje = armario;
    for (const Item& i : catalogo.itens) {
        if (!i.antes.empty()) hoje.Trocar(i.antes, i.chave);
    }
    return hoje;
}

Armario LerChaves(const Catalogo& catalogo, const std::string& texto, std::vector<std::string>* desconhecidos) {
    Armario armario;
    std::istringstream chaves(texto);
    std::string chave;
    while (std::getline(chaves, chave, ',')) {
        if (chave.empty()) continue;
        if (chave == "todos") {
            for (const Item& i : catalogo.itens) armario.Ganhar(i.chave);
            continue;
        }
        const Item* item = catalogo.Por(chave);
        if (!item) {
            if (desconhecidos) desconhecidos->push_back(chave);
            continue;
        }
        armario.Ganhar(chave);
        armario.Usar(item->lugar, chave);
    }
    return armario;
}

}
