//
// O manual do jogo: as paginas da tela "Como Jogar".
//

#include "Manual.h"

#include <utility>

#include "../Entrada/Painel.h"
#include "../Motor/JsonDeDados.h"

namespace Manual {

    namespace {
        /// O texto de 'campo', ou vazio.
        std::string TextoDe(const nlohmann::json& objeto, const char* campo) {
            return objeto.contains(campo) && objeto.at(campo).is_string() ? objeto.at(campo).get<std::string>()
                                                                          : std::string();
        }

        /// O botao pelo nome do arquivo; Nenhum se o nome nao existe.
        Comando ComandoDe(const std::string& nome) {
            if (nome == "manche") return Comando::Manche;
            if (nome == "botao 1") return Comando::Um;
            if (nome == "botao 2") return Comando::Dois;
            if (nome == "botao 3") return Comando::Tres;
            if (nome == "botao 4") return Comando::Foco;
            if (nome == "start") return Comando::Start;
            if (nome == "select") return Comando::Select;
            return Comando::Nenhum;
        }

        /// Os topicos que servem, com um problema para cada um que nao serve.
        std::vector<Topico> Topicos(const nlohmann::json& pagina, const std::string& onde,
                                    std::vector<std::string>& problemas) {
            std::vector<Topico> saida;
            if (!pagina.contains("topicos")) return saida;
            const auto& lista = pagina.at("topicos");
            if (!lista.is_array()) {
                problemas.push_back(onde + ": \"topicos\" deveria ser uma lista.");
                return saida;
            }
            int n = 0;
            for (const auto& item : lista) {
                const std::string qual = onde + ", topico " + std::to_string(++n);
                if (!item.is_object()) {
                    problemas.push_back(qual + " nao e um objeto, e ficou de fora.");
                    continue;
                }
                Topico t;
                t.imagem = TextoDe(item, "imagem");
                t.botao = ComandoDe(TextoDe(item, "botao"));
                t.titulo = TextoDe(item, "titulo");
                t.texto = TextoDe(item, "texto");
                const bool deBotao = t.botao != Comando::Nenhum;
                if (t.titulo.empty() || t.texto.empty()) {
                    problemas.push_back(qual + " nao tem titulo ou nao tem texto, e ficou de fora.");
                } else if (deBotao == !t.imagem.empty()) {
                    problemas.push_back(qual + " precisa de uma \"imagem\" ou de um \"botao\" que exista, e ficou de fora.");
                } else if (!saida.empty() && deBotao != (saida.front().botao != Comando::Nenhum)) {
                    problemas.push_back(qual + " mistura imagem e botao na mesma pagina, e ficou de fora.");
                } else if (static_cast<int>(saida.size()) >= (deBotao ? kBotoesNoMaximo : kImagensNoMaximo)) {
                    problemas.push_back(qual + " nao cabe na pagina, e ficou de fora.");
                } else {
                    saida.push_back(std::move(t));
                }
            }
            return saida;
        }

        /// A marca de cada botao no arquivo, e o nome dele no que o jogador 1 tem na mao.
        struct Marca {
            const char* marca;
            std::string nome;
        };
        std::vector<Marca> Marcas(const Painel::Jeito jeito) {
            using namespace Painel;
            constexpr Jogador um = Jogador::Um;
            return {{"{manche}", MancheNoTexto(um, jeito)},
                    {"{botao 1}", NoTexto(um, Botao::Um, jeito)},
                    {"{botao 2}", NoTexto(um, Botao::Dois, jeito)},
                    {"{botao 3}", NoTexto(um, Botao::Tres, jeito)},
                    {"{botao 4}", FocoNoTexto(um, jeito)},
                    {"{start}", NoTexto(um, Sistema::Start, jeito)},
                    {"{select}", NoTexto(um, Sistema::Select, jeito)}};
        }
    }

    Lido LerManual(const std::string& textoJson) {
        Lido lido;
        nlohmann::json raiz;
        try {
            raiz = LerJsonDeDados(textoJson);
        } catch (const std::exception& e) {
            lido.problemas.push_back(std::string("como-jogar.json nao e JSON valido: ") + e.what());
            return lido;
        }
        if (!raiz.is_object() || !raiz.contains("paginas") || !raiz.at("paginas").is_array()) {
            lido.problemas.push_back("como-jogar.json precisa de uma lista \"paginas\".");
            return lido;
        }

        int n = 0;
        for (const auto& item : raiz.at("paginas")) {
            ++n;
            const std::string onde = "pagina " + std::to_string(n);
            if (!item.is_object()) {
                lido.problemas.push_back(onde + " nao e um objeto, e ficou de fora.");
                continue;
            }
            Pagina p;
            p.titulo = TextoDe(item, "titulo");
            p.topicos = Topicos(item, onde, lido.problemas);
            if (item.contains("mostrar")) {
                if (item.at("mostrar") == "mencoes") p.mencoes = true;
                else if (item.at("mostrar") == "dupla") p.dupla = true;
                else lido.problemas.push_back(onde + ": \"mostrar\" so conhece \"mencoes\" e \"dupla\", e foi ignorado.");
            }

            if (p.titulo.empty() || (p.topicos.empty() && !p.mencoes)) {
                lido.problemas.push_back(onde + " nao tem titulo ou nao tem topicos, e ficou de fora.");
                continue;
            }
            lido.paginas.push_back(std::move(p));
        }
        return lido;
    }

    std::string Texto(const std::string& texto, const Painel::Jeito jeito) {
        std::string saida = texto;
        for (const Marca& m : Marcas(jeito)) {
            for (size_t k = saida.find(m.marca); k != std::string::npos; k = saida.find(m.marca, k + m.nome.size())) {
                saida.replace(k, std::string(m.marca).size(), m.nome);
            }
        }
        return saida;
    }

    Painel::Acao AcaoDe(const Comando comando, const Painel::Jogador quem, std::string oQueFaz) {
        using namespace Painel;
        switch (comando) {
            case Comando::Um:     return {quem, Botao::Um, std::move(oQueFaz)};
            case Comando::Dois:   return {quem, Botao::Dois, std::move(oQueFaz)};
            case Comando::Tres:   return {quem, Botao::Tres, std::move(oQueFaz)};
            case Comando::Foco:   return BotaoQuatro(quem, std::move(oQueFaz));
            case Comando::Start:  return BotaoDeSistema(quem, Sistema::Start, std::move(oQueFaz));
            case Comando::Select: return BotaoDeSistema(quem, Sistema::Select, std::move(oQueFaz));
            case Comando::Nenhum:
            case Comando::Manche: break;
        }
        return Painel::Manche(quem, std::move(oQueFaz));
    }

    int PaginaDasMencoes(const std::vector<Pagina>& paginas) {
        for (size_t k = 0; k < paginas.size(); ++k) {
            if (paginas[k].mencoes) return static_cast<int>(k);
        }
        return -1;
    }

    int PaginaDaDupla(const std::vector<Pagina>& paginas) {
        for (size_t k = 0; k < paginas.size(); ++k) {
            if (paginas[k].dupla) return static_cast<int>(k);
        }
        return -1;
    }

    int UltimaDaDupla(const std::vector<Pagina>& paginas, const int primeira) {
        int ultima = primeira;
        while (ultima + 1 < static_cast<int>(paginas.size()) && paginas[static_cast<size_t>(ultima + 1)].dupla) ++ultima;
        return ultima;
    }

    int Virar(const int atual, const int passo, const int quantas) {
        if (quantas <= 0) return 0;
        const int alvo = atual + passo;
        if (alvo < 0) return 0;
        if (alvo >= quantas) return quantas - 1;
        return alvo;
    }

    std::string Indicador(const int atual, const int quantas) {
        return std::to_string(atual + 1) + " de " + std::to_string(quantas);
    }
}
