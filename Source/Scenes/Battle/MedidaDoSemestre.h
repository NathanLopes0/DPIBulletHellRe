//
// A medida da luta do semestre: de onde vem a forca de uma build, para alem da nota.
//

#pragma once

#include <map>
#include <string>

#include "OuvinteDaBatalha.h"

/// So existe na simulacao com relatorio (--relatorio) e no semestre: conta e nao muda nada da luta. No
/// fim, escreve uma linha na saida padrao, que as linhas de base nao leem (elas so olham ETAPA, q... e
/// FIM):
///
///     MEDIDA seg=100 pressao=0.76 vivos=124.0 raspoes=31 serviu=ecc:7,lista:4 apagou=ecc:2,lista:16 desfez=ecc:5 ...
///
/// 'pressao' e a parte do tempo com dois ou mais perigos a menos de kPerto px do aluno; 'raspoes', os tiros
/// que passaram rente (Raspao.h); 'serviu', quantas vezes cada poder e cada conexao agiu (Poder::Uteis);
/// 'apagou', os tiros soltos que cada um tirou do campo; 'desfez', os acertos que cada um desfez; 'duvidas',
/// as Duvidas que cada um pos no campo;
/// 'causas', os acertos sofridos pela causa; 'estrelas', as do Ponto Extra que os acertos fecharam, as pegas,
/// as que nao couberam no bolso e as gastas.
class MedidaDoSemestre : public OuvinteDaBatalha {
public:
    static constexpr float kPerto = 140.0f;

    void AoAntesDasColisoes(Battle& b) override;
    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoPerderNota(Battle& b, const Player& aluno, const std::string& causa, float perda) override;
    void AoRaspar(Battle&, const Player&, const BossProjectile&) override { ++mRaspoes; }
    void AoPegarPontoExtra(Battle& b, const Player& aluno, bool coube) override;
    void AoUsarPontoExtra(Battle& b, const Player& aluno) override;
    void AoDecidir(Battle& b, bool aprovado) override;

    /// O que ha no campo num instante: a diferenca entre antes e depois de um poder agir e o que ele fez.
    struct Contagem {
        int tiros = 0;
        int duvidas = 0;
    };
    static Contagem Contar(const Battle& b);
    void Agiu(const Battle& b, const std::string& quem, Contagem antes);
    void Desfez(const std::string& quem) { ++mDesfez[quem]; }
    void Serviu(const std::string& quem, const int vezes) { mServiu[quem] += vezes; }
    void Estrela(const std::string& oQue) { ++mEstrelas[oQue]; }

private:
    int mQuadros = 0;
    int mSobPressao = 0;
    long mVivos = 0;
    int mRaspoes = 0;
    float mSegundos = 0.0f;
    std::map<std::string, int> mServiu;
    std::map<std::string, int> mApagou;
    std::map<std::string, int> mDesfez;
    std::map<std::string, int> mDuvidas;
    std::map<std::string, int> mCausas;
    std::map<std::string, int> mEstrelas;
};
