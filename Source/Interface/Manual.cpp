//
// O manual do jogo: as paginas da tela "Como Jogar".
//

#include "Manual.h"

#include "../Entrada/Painel.h"
#include "../Motor/JsonDeDados.h"

namespace Manual {

    namespace {
        /// As cadeias de 'campo', ignorando o que nao for texto (com aviso).
        std::vector<std::string> Textos(const nlohmann::json& pagina, const char* campo, const std::string& onde,
                                        std::vector<std::string>& problemas) {
            std::vector<std::string> saida;
            if (!pagina.contains(campo)) return saida;
            const auto& lista = pagina.at(campo);
            if (!lista.is_array()) {
                problemas.push_back(onde + ": \"" + campo + "\" deveria ser uma lista de frases.");
                return saida;
            }
            for (const auto& item : lista) {
                if (item.is_string()) saida.push_back(item.get<std::string>());
                else problemas.push_back(onde + ": um item de \"" + campo + "\" nao e texto, e ficou de fora.");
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
            if (item.contains("titulo") && item.at("titulo").is_string()) p.titulo = item.at("titulo").get<std::string>();
            p.linhas = Textos(item, "linhas", onde, lido.problemas);
            p.noComputador = Textos(item, "no_computador", onde, lido.problemas);
            if (item.contains("mostrar")) {
                if (item.at("mostrar") == "mencoes") p.mencoes = true;
                else if (item.at("mostrar") == "dupla") p.dupla = true;
                else lido.problemas.push_back(onde + ": \"mostrar\" so conhece \"mencoes\" e \"dupla\", e foi ignorado.");
            }

            if (p.titulo.empty() || (p.linhas.empty() && !p.mencoes)) {
                lido.problemas.push_back(onde + " nao tem titulo ou nao tem linhas, e ficou de fora.");
                continue;
            }
            if (static_cast<int>(p.linhas.size() + p.noComputador.size()) > kLinhasNoMaximo) {
                lido.problemas.push_back(onde + " tem mais de " + std::to_string(kLinhasNoMaximo)
                                         + " linhas; as que sobram nao aparecem.");
            }
            lido.paginas.push_back(std::move(p));
        }
        return lido;
    }

    std::vector<std::string> Linhas(const Pagina& p, const bool arcade) {
        return Linhas(p, arcade, arcade ? Painel::Jeito::SoOPainel : Painel::Jeito::ComATecla);
    }

    std::vector<std::string> Linhas(const Pagina& p, const bool arcade, const Painel::Jeito jeito) {
        std::vector<std::string> saida = p.linhas;
        if (!arcade) saida.insert(saida.end(), p.noComputador.begin(), p.noComputador.end());
        if (static_cast<int>(saida.size()) > kLinhasNoMaximo) saida.resize(kLinhasNoMaximo);
        for (const Marca& m : Marcas(jeito)) {
            for (std::string& linha : saida) {
                for (size_t k = linha.find(m.marca); k != std::string::npos; k = linha.find(m.marca, k + m.nome.size())) {
                    linha.replace(k, std::string(m.marca).size(), m.nome);
                }
            }
        }
        return saida;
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
