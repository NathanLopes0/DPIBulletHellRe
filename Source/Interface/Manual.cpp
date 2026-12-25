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

        /// O nome de cada botao nas duas maquinas: a marca no arquivo, no gabinete e no computador.
        struct Marca {
            const char* marca;
            std::string noGabinete;
            std::string noComputador;
        };
        std::vector<Marca> Marcas() {
            using namespace Painel;
            constexpr Jogador um = Jogador::Um;
            const auto botao = [](const char* marca, const Botao b) {
                return Marca{marca, NoTexto(um, b, Jeito::SoOPainel), NoTexto(um, b, Jeito::ComATecla)};
            };
            return {{"{manche}", "Manche", NomeDoManche(um)},
                    botao("{botao 1}", Botao::Um),
                    botao("{botao 2}", Botao::Dois),
                    botao("{botao 3}", Botao::Tres),
                    {"{botao 4}", "Botão 4", NomeDaTeclaDoFoco(um)},
                    {"{start}", "Start", NomeDaTecla(um, Sistema::Start)},
                    {"{select}", "Select", NomeDaTecla(um, Sistema::Select)}};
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
        std::vector<std::string> saida = p.linhas;
        if (!arcade) saida.insert(saida.end(), p.noComputador.begin(), p.noComputador.end());
        if (static_cast<int>(saida.size()) > kLinhasNoMaximo) saida.resize(kLinhasNoMaximo);
        for (const Marca& m : Marcas()) {
            const std::string& nome = arcade ? m.noGabinete : m.noComputador;
            for (std::string& linha : saida) {
                for (size_t k = linha.find(m.marca); k != std::string::npos; k = linha.find(m.marca, k + nome.size())) {
                    linha.replace(k, std::string(m.marca).size(), nome);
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
