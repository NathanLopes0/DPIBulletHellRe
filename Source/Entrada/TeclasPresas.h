//
// As teclas que uma tela ja usou, e que a de baixo nao pode ver.
//

#pragma once

#include <cstdint>
#include <vector>

/// O botao que fechou as opcoes continua apertado por alguns quadros, e na tela de baixo, que estava parada, ele
/// contaria como uma batida nova: o Botao 2, que so queria voltar das opcoes, apagaria um digito da matricula ou
/// sairia da tela. Cada tecla presa fica escondida ate ser solta; as outras valem na hora.
class TeclasPresas {
public:
    /// Prende o que esta apertado agora.
    void Prender(const std::uint8_t* teclado, const int quantas) { mPresas.assign(teclado, teclado + quantas); }

    /// O teclado sem as presas; a que foi solta deixa de estar presa. Sem nenhuma, o proprio 'teclado'.
    const std::uint8_t* Filtrar(const std::uint8_t* teclado, const int quantas) {
        if (mPresas.size() != static_cast<std::size_t>(quantas)) mPresas.clear();
        if (mPresas.empty()) return teclado;
        bool alguma = false;
        mFiltrado.assign(teclado, teclado + quantas);
        for (std::size_t i = 0; i < mPresas.size(); ++i) {
            mPresas[i] = mPresas[i] && teclado[i];
            if (!mPresas[i]) continue;
            alguma = true;
            mFiltrado[i] = 0;
        }
        if (!alguma) mPresas.clear();
        return alguma ? mFiltrado.data() : teclado;
    }

private:
    std::vector<std::uint8_t> mPresas;
    std::vector<std::uint8_t> mFiltrado;
};
