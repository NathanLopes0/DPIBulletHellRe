//
// A conta da nota de uma batalha: quanto ela vale agora, os acertos que ela levou e as fases que
// passaram limpas.
//

#pragma once

#include <cstddef>

#include "Nota.h"

namespace Nota {

    /// A nota de uma batalha enquanto ela dura. As contas sao as de Nota.h; isto guarda o estado
    /// delas - a nota, os acertos sofridos (que baixam o teto) e os da fase em curso - e e por aqui
    /// que a batalha paga e cobra. Nao conhece batalha, SDL nem disco.
    class Conta {
    public:
        /// 'jogadores': quantos alunos dividem o que cada um causa (Nota::PorJogador).
        explicit Conta(float nota, std::size_t jogadores = 1);

        [[nodiscard]] float Valor() const { return mNota; }
        /// A nota extra, escondida depois do 100: o que o aluno ganharia acima da nota cheia, menos o
        /// que perdeu quando foi atingido. Nao muda a nota; so desempata os 100 no ranking.
        [[nodiscard]] float Extra() const { return mExtra; }
        /// Todos, inclusive os perdoados.
        [[nodiscard]] int AcertosSofridos() const { return mAcertosSofridos; }
        /// Os que contam para perder a nota cheia (Nota::PerdeuACheia): os sofridos, menos os perdoados.
        [[nodiscard]] int AcertosQueContam() const { return mAcertosSofridos - mPerdoados; }
        /// Quantas fases pagaram o bonus de fase limpa.
        [[nodiscard]] int FasesLimpas() const { return mFasesLimpas; }

        /// Quanto vale, nesta batalha, algo que um jogador causou.
        [[nodiscard]] float PorJogador(float bruto) const;

        /// Soma um ganho bruto, inteiro: o que e de um jogador passa antes por PorJogador. O teto cai
        /// com os acertos sofridos (Nota::Somar). O que passa da nota cheia vai para a extra. Vale vezes o
        /// fator de DefinirGanho.
        void Subir(float bruto);

        /// O professor que so da nota no que ele entrega (Boss::SoPagaNoQueEntrega): dai em diante, o que Subir
        /// e PagarAcertos pagariam nao sobe a nota, e fica guardado com ele, bruto, ate Resgatar.
        void GuardarOsGanhos() { mGuarda = true; }
        /// Tira do que esta guardado 'quanto' de bruto, e devolve true; sem tanto, nao tira nada.
        bool Resgatar(float quanto);
        [[nodiscard]] float Guardado() const { return mGuardado; }
        /// Sobe a nota como Subir, mesmo com os ganhos guardados: o que o professor entregou.
        void Entregar(float bruto);

        /// Cobra um acerto sofrido: a perda dividida e aliviada (Nota::PerdaPorJogador), vezes
        /// 'multiplicador'. Devolve quanto a nota caiu - perto do zero, menos que a perda. A extra
        /// perde o mesmo, sem passar de zero.
        float Descer(float multiplicador = 1.0f);
        /// Um acerto sofrido que o Atestado perdoa (MelhoriasEmCampo): nao tira nota nem baixa o teto.
        /// Continua sendo um acerto sofrido, e a fase dele nao sai limpa.
        void Perdoar();

        /// Um aluno gastou o Ponto Extra: a sobrecarga vale os acertos que ele daria nela
        /// (PontoExtra::NotaDepois), repartidos como os de um jogador.
        void GastarPontoExtra();
        /// A nota sobe como com mais 'quantos' acertos no professor, um a um pela curva.
        void PagarAcertos(int quantos);

        /// A fase em curso acabou. Sem acerto sofrido nela, paga o bonus de fase limpa vezes 'fator'
        /// (Boss::FatorDaFaseLimpa: 1, a nao ser num chefe de mais fases) e devolve true. Com 'fator'
        /// zero, a fase nao paga nem conta como limpa. A primeira chamada e a entrada na primeira
        /// fase: nao fecha nada.
        bool FecharFase(float fator = 1.0f);

        /// O ponto de volta de uma transacao (o poder do Thiago, Poder.h): a nota e os acertos de
        /// agora.
        struct Marca {
            float nota = 0.0f;
            int acertosSofridos = 0;
            float extra = 0.0f;
            int perdoados = 0;
        };
        [[nodiscard]] Marca Marcar() const { return {mNota, mAcertosSofridos, mExtra, mPerdoados}; }

        /// O fim da transacao. Se a nota caiu desde a marca, e ROLLBACK: ela volta, e os acertos
        /// sofridos desde entao deixam de contar - o teto e a fase limpa voltam junto. Se nao caiu, e
        /// COMMIT: fica tudo como esta. Devolve se desfez.
        bool Desfazer(const Marca& marca);

        /// A nota em 'nota', sem conta nenhuma. So a simulacao faz isto (--fim-nota).
        void Definir(const float nota) { mNota = nota; }

        /// O ajuste automatico de dificuldade e o aperto do semestre (Ajuste.h): cada acerto sofrido tira
        /// 'fatorDaPerda' do que tiraria. 1 e a prova de sempre.
        void DefinirAlivio(const float fatorDaPerda) { mFatorDaPerda = fatorDaPerda; }
        /// O aperto da dupla no semestre (Ajuste::ComADupla): tudo o que sobe a nota vale 'fatorDoGanho' do
        /// que valeria. 1 e a prova de sempre.
        void DefinirGanho(const float fatorDoGanho) { mFatorDoGanho = fatorDoGanho; }

    private:
        float mNota;
        float mExtra = 0.0f;
        float mFatorDaPerda = 1.0f;
        float mFatorDoGanho = 1.0f;
        std::size_t mJogadores;
        int mAcertosSofridos = 0;
        int mPerdoados = 0;
        int mAcertosNaFase = 0;
        bool mPrimeiraFase = true;
        int mFasesLimpas = 0;
        bool mGuarda = false;
        float mGuardado = 0.0f;
    };
}
