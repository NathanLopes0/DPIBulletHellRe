//
// O limite e as variacoes dos efeitos sonoros.
//

#include "LimiteDeSom.h"

namespace LimiteDeSom {
    bool Controle::PodeTocar(const std::string& grupo, const std::uint32_t agoraMs, const int tocando,
                             const Regra& regra) {
        if (tocando >= regra.simultaneos) return false;
        if (const auto it = mUltimoComeco.find(grupo); it != mUltimoComeco.end()) {
            // Sem conta negativa: um relogio que volta (outra batalha, outro jogo) nao trava o grupo.
            if (agoraMs >= it->second && agoraMs - it->second < regra.intervaloMs) return false;
        }
        mUltimoComeco[grupo] = agoraMs;
        return true;
    }

    std::string Rodizio::Proximo(const std::string& nome, const int quantas) {
        Vez& vez = mVezes[nome];
        // Um sorteio so daqui: o Random e o da luta, e gasta-lo num som mudaria a batalha.
        vez.sorteio = vez.sorteio * 1664525u + 1013904223u;
        if (quantas > 1) {
            const auto anda = 1 + static_cast<int>((vez.sorteio >> 16) % static_cast<std::uint32_t>(quantas - 1));
            vez.ultima = (vez.ultima + anda) % quantas;
        }
        return nome + std::to_string(vez.ultima + 1) + ".wav";
    }
}
