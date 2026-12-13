//
// O caderno do aluno: o que ele aprendeu no semestre, e o caderno escrito como na linha de comando.
//

#pragma once

#include <string>
#include <vector>

#include "Catalogo.h"

namespace Aprendizados {

    /// O caderno do aluno: o que ele aprendeu no semestre, na ordem. Cada um uma vez so (D9).
    class Caderno {
    public:
        [[nodiscard]] bool Tem(Id id) const;
        /// Aprende 'id'. Quem ja o tem nao muda. Devolve se aprendeu agora.
        bool Aprender(Id id);
        [[nodiscard]] const std::vector<Id>& Itens() const { return mItens; }
        [[nodiscard]] bool Vazio() const { return mItens.empty(); }

    private:
        std::vector<Id> mItens;
    };

    /// O caderno escrito como na linha de comando (--aprendizados): a chave de cada um, na ordem em
    /// que foi aprendido ("arvore,overclock"); vazio sem nenhum.
    std::string Chaves(const Caderno& caderno);
    /// O contrario de Chaves. As chaves repetidas contam uma vez; as que nao existem ficam de fora, e
    /// vao para 'desconhecidas' quando ele vem.
    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas = nullptr);
}
