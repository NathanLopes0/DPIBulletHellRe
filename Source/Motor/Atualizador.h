//
// A atualizacao ao abrir o jogo: a rede, o download e a troca dos arquivos.
//

#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Atualizacao.h"

/// So age na pasta de um pacote que traz o versao.txt e o Atualizador/: o de teste do Windows, que segue
/// a feat/modo-semestre, e o do Linux, que segue a master. Fora dela - no gabinete, na pasta de quem
/// desenvolve - Comecar devolve nulo, e o jogo abre como sempre.
///
/// O jogo procura a versao nova enquanto carrega. Se ha uma, a TelaDeAtualizacao manda Baixar: o
/// script baixa e prepara tudo numa pasta de trabalho, sem tocar no jogo. So depois disso o jogo se
/// fecha, e o script troca os arquivos e o abre de novo (Trocar). Qualquer falha antes da troca
/// deixa a pasta como estava, e uma falha nela devolve os arquivos de antes.
class Atualizador {
public:
    enum class Estado { Baixando, Pronta, Falhou };

    /// Comeca a procurar, numa thread propria. Nulo quando esta abertura nao se atualiza.
    static std::unique_ptr<Atualizador> Comecar(const std::vector<std::string>& argumentos);

    /// Uma troca foi interrompida no meio (a luz que caiu): chama o script, que devolve os arquivos de
    /// antes e abre o jogo. Se devolve true, este processo tem de sair ja.
    static bool ConsertarTrocaInterrompida(const std::vector<std::string>& argumentos);

    ~Atualizador();
    Atualizador(const Atualizador&) = delete;
    Atualizador& operator=(const Atualizador&) = delete;

    /// Espera a resposta, ate o limite contado desde Comecar. Se ha uma versao nova, true. Sem rede a
    /// resposta vem na hora; com uma rede lenta demais, o jogo abre na versao que tem.
    bool HaVersaoNova();

    [[nodiscard]] const Atualizacao::Versao& DaPasta() const { return mDaPasta; }
    [[nodiscard]] const Atualizacao::Versao& Publicada() const { return mPublicada; }

    /// Comeca o download. False se o script nem abriu.
    bool Baixar();
    [[nodiscard]] Estado ComoEsta() const;
    [[nodiscard]] long long Baixados() const;
    /// Para o download, se ele ainda anda. A pasta de trabalho fica: ela pode ser a de outro jogo aberto
    /// que tambem se atualiza, e so o script, um por vez, mexe nela. O proximo download a limpa.
    void Desistir();

    /// Com o download pronto: o script espera este processo sair, troca os arquivos e abre o jogo. Se
    /// devolve true, o jogo tem de se fechar.
    bool Trocar();

private:
    struct Dentro;
    explicit Atualizador(std::unique_ptr<Dentro> dentro);

    std::unique_ptr<Dentro> mDentro;
    Atualizacao::Versao mDaPasta;
    Atualizacao::Versao mPublicada;
};
