//
// O catalogo de pecas da personagem, e a aparencia escolhida por um aluno.
//

#include "Personagens.h"

#include <algorithm>
#include <random>
#include <set>

#include "../Motor/JsonDeDados.h"

namespace {

    using LeituraDeJson::Inteiro;
    using LeituraDeJson::Texto;

    int ValorDoDigito(const char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }
}

namespace Personagens {

bool IdServe(const std::string& id) {
    if (id.empty()) return false;
    for (const char c : id) {
        const bool letra  = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        const bool numero = (c >= '0' && c <= '9');
        if (!letra && !numero && c != '-' && c != '_') return false;
    }
    return true;
}

bool LerCorHex(const std::string& hex, unsigned char& r, unsigned char& g, unsigned char& b) {

    // Aceita com e sem o "#" na frente.
    const std::string h = (!hex.empty() && hex[0] == '#') ? hex.substr(1) : hex;
    if (h.size() != 6) return false;

    int v[6];
    for (int i = 0; i < 6; ++i) {
        v[i] = ValorDoDigito(h[static_cast<size_t>(i)]);
        if (v[i] < 0) return false;
    }

    r = static_cast<unsigned char>(v[0] * 16 + v[1]);
    g = static_cast<unsigned char>(v[2] * 16 + v[3]);
    b = static_cast<unsigned char>(v[4] * 16 + v[5]);
    return true;
}

unsigned char Multiplicar(const unsigned char valor, const unsigned char cor) {
    return static_cast<unsigned char>((static_cast<int>(valor) * static_cast<int>(cor)) / 255);
}

Rgb Camada::CorEm(const int x, const int y) const {
    if (faixas.empty()) return {r, g, b};
    const int diagonal = x % kLadoDoQuadro + y % kLadoDoQuadro;
    return faixas[static_cast<size_t>(diagonal / kLarguraDaFaixa) % faixas.size()];
}

std::string ChaveDaAparencia(const Aparencia& aparencia, const bool formado) {

    // O mapa percorre em ordem de chave, entao a mesma aparencia sempre produz o mesmo texto.
    std::string chave = "<personagem>";
    for (const auto& par : aparencia.escolhas) {
        chave += par.first + "=" + par.second.peca + ":" + par.second.cor + "|";
    }
    // A mesma personagem com o capelo e outra textura.
    if (formado) chave += "+formatura";
    return chave;
}

const Peca* Categoria::PecaPor(const std::string& id) const {
    for (const auto& p : pecas) if (p.id == id) return &p;
    return nullptr;
}

const Cor* Categoria::CorPor(const std::string& id) const {
    for (const auto& c : cores) if (c.id == id) return &c;
    return nullptr;
}

const std::string& Categoria::PecaPadrao() const {
    return PecaPor(pecaPadrao) ? pecaPadrao : pecas.front().id;
}

const std::string& Categoria::CorPadrao() const {
    return CorPor(corPadrao) ? corPadrao : cores.front().id;
}

const Escolha* Aparencia::Por(const std::string& categoria) const {
    const auto it = escolhas.find(categoria);
    return it == escolhas.end() ? nullptr : &it->second;
}

void Aparencia::Definir(const std::string& categoria, const Escolha& escolha) {
    escolhas[categoria] = escolha;
}

const Categoria* Catalogo::Por(const std::string& id) const {
    for (const auto& c : categorias) if (c.id == id) return &c;
    return nullptr;
}

Aparencia Catalogo::Aleatoria(const std::uint32_t semente) const {
    std::mt19937 gerador(semente);
    const auto um = [&gerador](const std::size_t n) {
        return static_cast<std::size_t>(std::uniform_int_distribution<std::size_t>(0, n - 1)(gerador));
    };
    Aparencia a;
    for (const Categoria& c : categorias) {
        Escolha e;
        if (!c.pecas.empty()) e.peca = c.pecas[um(c.pecas.size())].id;
        if (!c.cores.empty()) e.cor = c.cores[um(c.cores.size())].id;
        a.Definir(c.id, e);
    }
    // O Resolver poe o padrao onde o sorteio nao tinha o que escolher.
    return Resolver(a);
}

Aparencia Catalogo::Resolver(const Aparencia& pedida, std::vector<std::string>* trocas) const {

    Aparencia saida;

    for (const auto& c : categorias) {

        const Escolha* pedido = pedida.Por(c.id);

        // Cai no padrao sem reclamar, porque nao ha nada de errado nisso.
        if (pedido == nullptr) {
            saida.Definir(c.id, Escolha{c.PecaPadrao(), c.CorPadrao()});
            continue;
        }

        // Cada metade cai sozinha.
        Escolha e = *pedido;

        if (c.PecaPor(e.peca) == nullptr) {
            if (trocas) {
                trocas->emplace_back("a peca \"" + e.peca + "\" nao existe mais em \"" + c.id +
                                     "\"; usando \"" + c.PecaPadrao() + "\"");
            }
            e.peca = c.PecaPadrao();
        }

        if (c.CorPor(e.cor) == nullptr) {
            if (trocas) {
                trocas->emplace_back("a cor \"" + e.cor + "\" nao existe mais em \"" + c.id +
                                     "\"; usando \"" + c.CorPadrao() + "\"");
            }
            e.cor = c.CorPadrao();
        }

        saida.Definir(c.id, e);
    }

    // Escolhas de categorias que nao existem mais somem junto com elas.
    for (const auto& par : pedida.escolhas) {
        if (Por(par.first) == nullptr && trocas) {
            trocas->emplace_back("a categoria \"" + par.first + "\" nao existe mais;"
                                 " a escolha dela foi descartada");
        }
    }

    return saida;
}

std::vector<Camada> Catalogo::Camadas(const Aparencia& aparencia, const bool formado) const {

    const Aparencia valida = Resolver(aparencia);

    std::vector<Camada> camadas;

    for (const auto& c : categorias) {
        const Escolha* e = valida.Por(c.id);
        if (e == nullptr) continue;

        const Peca* p = c.PecaPor(e->peca);
        const Cor* cor = c.CorPor(e->cor);
        if (p == nullptr || cor == nullptr) continue;   // Resolver ja garantiu

        Camada camada;
        camada.arte = p->arte;
        camada.ordem = c.ordem;
        camada.tingida = true;
        camada.r = cor->r;
        camada.g = cor->g;
        camada.b = cor->b;
        camada.faixas = cor->faixas;
        camadas.push_back(camada);
    }

    for (const auto& f : fixas) {
        Camada camada;
        camada.arte = f.arte;
        camada.ordem = f.ordem;
        camada.tingida = false;
        camadas.push_back(camada);
    }

    // O capelo de quem se formou: em cor final, como as fixas.
    if (formado && formatura.Existe()) {
        Camada camada;
        camada.arte = formatura.arte;
        camada.ordem = formatura.ordem;
        camada.tingida = false;
        camadas.push_back(camada);
    }

    // O arquivo nao devia ter ordens repetidas - LerCatalogo reclama quando tem.
    std::stable_sort(camadas.begin(), camadas.end(),
                     [](const Camada& a, const Camada& b) { return a.ordem < b.ordem; });

    return camadas;
}

namespace {

    /// As "faixas" de uma cor, opcionais. Uma invalida e dita e descartada; as outras ficam.
    void LerFaixas(const nlohmann::json& jc, Cor& cor, const std::string& onde,
                   std::vector<std::string>& problemas) {
        if (!jc.contains("faixas")) return;
        if (!jc["faixas"].is_array()) {
            problemas.emplace_back(onde + "as \"faixas\" da cor \"" + cor.id + "\" nao sao uma lista;"
                                   " ignoradas");
            return;
        }
        for (const auto& jf : jc["faixas"]) {
            Rgb faixa{};
            if (!jf.is_string() || !LerCorHex(jf.get<std::string>(), faixa[0], faixa[1], faixa[2])) {
                problemas.emplace_back(onde + "a cor \"" + cor.id + "\" tem uma faixa invalida"
                                       " (esperado rrggbb); descartada");
                continue;
            }
            cor.faixas.push_back(faixa);
        }
    }

    /// Le as cores de uma categoria. Devolve quantas foram descartadas.
    void LerCores(const nlohmann::json& j, Categoria& cat, const std::string& onde,
                  std::vector<std::string>& problemas) {

        if (!j.contains("cores") || !j["cores"].is_array()) {
            problemas.emplace_back(onde + "falta \"cores\"");
            return;
        }

        std::set<std::string> vistos;
        for (const auto& jc : j["cores"]) {

            if (!jc.is_object()) {
                problemas.emplace_back(onde + "ha uma cor que nao e um objeto; descartada");
                continue;
            }

            Cor cor;
            cor.id = Texto(jc, "id");
            cor.nome = Texto(jc, "nome", cor.id);

            if (!IdServe(cor.id)) {
                problemas.emplace_back(onde + "cor com \"id\" invalido (\"" + cor.id +
                                       "\"); descartada");
                continue;
            }
            if (!vistos.insert(cor.id).second) {
                problemas.emplace_back(onde + "a cor \"" + cor.id + "\" aparece duas vezes;"
                                       " a segunda foi descartada");
                continue;
            }
            if (!LerCorHex(Texto(jc, "rgb"), cor.r, cor.g, cor.b)) {
                problemas.emplace_back(onde + "a cor \"" + cor.id + "\" tem \"rgb\" invalido"
                                       " (esperado rrggbb); descartada");
                continue;
            }

            LerFaixas(jc, cor, onde, problemas);

            cat.cores.push_back(cor);
        }
    }

    void LerPecas(const nlohmann::json& j, Categoria& cat, const std::string& onde,
                  std::vector<std::string>& problemas) {

        if (!j.contains("pecas") || !j["pecas"].is_array()) {
            problemas.emplace_back(onde + "falta \"pecas\"");
            return;
        }

        std::set<std::string> vistos;
        for (const auto& jp : j["pecas"]) {

            if (!jp.is_object()) {
                problemas.emplace_back(onde + "ha uma peca que nao e um objeto; descartada");
                continue;
            }

            Peca p;
            p.id = Texto(jp, "id");
            p.nome = Texto(jp, "nome", p.id);
            p.arte = Texto(jp, "arte");

            if (!IdServe(p.id)) {
                problemas.emplace_back(onde + "peca com \"id\" invalido (\"" + p.id +
                                       "\"); descartada");
                continue;
            }
            if (!vistos.insert(p.id).second) {
                problemas.emplace_back(onde + "a peca \"" + p.id + "\" aparece duas vezes;"
                                       " a segunda foi descartada");
                continue;
            }
            if (p.arte.empty()) {
                problemas.emplace_back(onde + "a peca \"" + p.id + "\" nao diz \"arte\";"
                                       " descartada");
                continue;
            }

            cat.pecas.push_back(p);
        }
    }
}

namespace {

    /// O "padrao" da categoria: { "peca": ..., "cor": ... }, cada metade opcional. A que nao existe
    /// na categoria e dita e cai na primeira da lista, como sem o campo.
    void LerPadrao(const nlohmann::json& j, Categoria& cat, const std::string& onde,
                   std::vector<std::string>& problemas) {
        if (!j.contains("padrao")) return;
        const auto& jp = j["padrao"];
        if (!jp.is_object()) {
            problemas.emplace_back(onde + "\"padrao\" nao e um objeto; ignorado");
            return;
        }
        const std::string peca = Texto(jp, "peca");
        const std::string cor = Texto(jp, "cor");
        if (!peca.empty()) {
            if (cat.PecaPor(peca)) cat.pecaPadrao = peca;
            else problemas.emplace_back(onde + "a peca padrao \"" + peca + "\" nao existe; vale a primeira");
        }
        if (!cor.empty()) {
            if (cat.CorPor(cor)) cat.corPadrao = cor;
            else problemas.emplace_back(onde + "a cor padrao \"" + cor + "\" nao existe; vale a primeira");
        }
    }

    /// As categorias: cada uma com as pecas e as cores dela.
    void LerCategorias(const nlohmann::json& raiz, Catalogo& cat) {
        std::set<std::string> idsVistos;
        for (const auto& jc : raiz["categorias"]) {

            if (!jc.is_object()) {
                cat.problemas.emplace_back("ha uma categoria que nao e um objeto; descartada");
                continue;
            }

            Categoria c;
            c.id = Texto(jc, "id");
            c.nome = Texto(jc, "nome", c.id);
            c.ordem = Inteiro(jc, "ordem", 0);

            if (!IdServe(c.id)) {
                cat.problemas.emplace_back("categoria com \"id\" invalido (\"" + c.id +
                                           "\"); descartada");
                continue;
            }
            if (!idsVistos.insert(c.id).second) {
                cat.problemas.emplace_back("a categoria \"" + c.id + "\" aparece duas vezes;"
                                           " a segunda foi descartada");
                continue;
            }

            const std::string onde = "categoria " + c.id + ": ";
            LerPecas(jc, c, onde, cat.problemas);
            LerCores(jc, c, onde, cat.problemas);

            if (c.pecas.empty() || c.cores.empty()) {
                cat.problemas.emplace_back(onde + "ficou sem peca ou sem cor; a categoria inteira"
                                           " foi descartada");
                continue;
            }
            LerPadrao(jc, c, onde, cat.problemas);

            cat.categorias.push_back(c);
        }
    }

    /// As camadas fixas: o que todo personagem desenha.
    void LerFixas(const nlohmann::json& raiz, Catalogo& cat) {
        if (raiz.contains("fixas") && raiz["fixas"].is_array()) {
            for (const auto& jf : raiz["fixas"]) {
                if (!jf.is_object()) continue;
                CamadaFixa f;
                f.arte = Texto(jf, "arte");
                f.ordem = Inteiro(jf, "ordem", 0);
                if (f.arte.empty()) {
                    cat.problemas.emplace_back("ha uma camada fixa sem \"arte\"; descartada");
                    continue;
                }
                cat.fixas.push_back(f);
            }
        }
    }

    /// A formatura: a camada de quem passou na materia dela.
    void LerFormatura(const nlohmann::json& raiz, Catalogo& cat) {
        if (raiz.contains("formatura")) {
            const auto& jf = raiz["formatura"];
            Formatura f;
            if (jf.is_object()) {
                f.materia = Texto(jf, "materia");
                f.arte = Texto(jf, "arte");
                f.ordem = Inteiro(jf, "ordem", 0);
            }
            if (f.Existe()) cat.formatura = f;
            else cat.problemas.emplace_back("a \"formatura\" precisa de \"materia\" e de \"arte\"; ignorada");
        }
    }

    /// Duas camadas na mesma ordem de desenho: uma tamparia a outra ao acaso.
    void ConferirAsOrdens(Catalogo& cat) {
        std::map<int, std::string> porOrdem;
        for (const auto& c : cat.categorias) {
            const auto achado = porOrdem.find(c.ordem);
            if (achado != porOrdem.end()) {
                cat.problemas.emplace_back("\"" + c.id + "\" e \"" + achado->second +
                                           "\" tem a mesma ordem de desenho (" +
                                           std::to_string(c.ordem) + ")");
            }
            else porOrdem[c.ordem] = c.id;
        }
        std::vector<CamadaFixa> soltas = cat.fixas;
        if (cat.formatura.Existe()) soltas.push_back(CamadaFixa{cat.formatura.arte, cat.formatura.ordem});
        for (const auto& f : soltas) {
            const auto achado = porOrdem.find(f.ordem);
            if (achado != porOrdem.end()) {
                cat.problemas.emplace_back("\"" + f.arte + "\" e \"" + achado->second +
                                           "\" tem a mesma ordem de desenho (" +
                                           std::to_string(f.ordem) + ")");
            }
            else porOrdem[f.ordem] = f.arte;
        }
    }

    /// As combinacoes prontas, consertadas como um save seria.
    void LerPredefinidas(const nlohmann::json& raiz, Catalogo& cat) {
        if (raiz.contains("predefinidas") && raiz["predefinidas"].is_array()) {

            std::set<std::string> vistos;
            for (const auto& jp : raiz["predefinidas"]) {

                if (!jp.is_object()) continue;

                Predefinida p;
                p.id = Texto(jp, "id");
                p.nome = Texto(jp, "nome", p.id);

                if (!IdServe(p.id)) {
                    cat.problemas.emplace_back("combinacao com \"id\" invalido (\"" + p.id +
                                               "\"); descartada");
                    continue;
                }
                if (!vistos.insert(p.id).second) {
                    cat.problemas.emplace_back("a combinacao \"" + p.id + "\" aparece duas vezes;"
                                               " a segunda foi descartada");
                    continue;
                }

                if (jp.contains("escolhas") && jp["escolhas"].is_object()) {
                    for (auto it = jp["escolhas"].begin(); it != jp["escolhas"].end(); ++it) {
                        if (!it.value().is_object()) continue;
                        p.aparencia.Definir(it.key(), Escolha{Texto(it.value(), "peca"),
                                                              Texto(it.value(), "cor")});
                    }
                }

                // Passa pelo mesmo conserto que um save sofreria.
                std::vector<std::string> trocas;
                p.aparencia = cat.Resolver(p.aparencia, &trocas);
                for (const auto& t : trocas) {
                    cat.problemas.emplace_back("combinacao " + p.id + ": " + t);
                }

                cat.predefinidas.push_back(p);
            }
        }
    }
}

Catalogo LerCatalogo(const std::string& textoJson) {

    Catalogo cat;

    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(textoJson);
    }
    catch (const std::exception& e) {
        cat.problemas.emplace_back(std::string("personagens.json nao e um JSON valido: ") + e.what());
        return cat;
    }

    if (!raiz.is_object()) {
        cat.problemas.emplace_back("personagens.json deveria ser um objeto");
        return cat;
    }

    if (!raiz.contains("categorias") || !raiz["categorias"].is_array()) {
        cat.problemas.emplace_back("falta \"categorias\": sem elas nao ha o que escolher");
        return cat;
    }

    LerCategorias(raiz, cat);
    LerFixas(raiz, cat);
    LerFormatura(raiz, cat);
    ConferirAsOrdens(cat);
    LerPredefinidas(raiz, cat);
    return cat;
}

}
