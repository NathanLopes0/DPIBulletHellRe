//
// O movimento dos cosmeticos do aluno: o mascote que o segue, o rastro que fica e a fala que aparece.
//

#pragma once

#include <string>
#include <vector>

#include "../Aluno/Cosmeticos.h"
#include "../Motor/Math.h"

/// Puro: quem desenha e o EnfeitesDoAluno. Nada aqui usa o sorteio do jogo, para um chapeu nao mudar a prova.
namespace Enfeites {

    /// O mascote: anda atras do aluno, para perto dele e olha para onde anda.
    class Mascote {
    public:
        /// De uma vez para perto de 'pe', o pe do aluno.
        void Por(Vector2 pe);
        void Andar(float deltaTime, Vector2 pe);

        [[nodiscard]] Vector2 Onde() const { return mOnde; }
        [[nodiscard]] bool ParaADireita() const { return mParaADireita; }
        /// O quadro do andar, 0 ou 1; parado, o 0.
        [[nodiscard]] int Quadro() const;

        /// Ate onde ele chega do pe do aluno (px).
        static constexpr float kPerto = 46.0f;

    private:
        Vector2 mOnde = Vector2::Zero;
        bool mParaADireita = true;
        bool mAndando = false;
        float mPassos = 0.0f;
    };

    /// A bola no pe do aluno: rola a frente dele enquanto ele anda, e parado ele faz embaixadinha.
    class Bola {
    public:
        void Andar(float deltaTime, Vector2 pe);

        /// O meio da bola.
        [[nodiscard]] Vector2 Onde() const { return mPe + Vector2(mDesvio, -kRaio - mAlto); }
        /// O quadro do giro, de 0 a 'quantos' - 1, com a arte dando um gomo (1/5 de volta) em 'quantos'.
        [[nodiscard]] int Quadro(int quantos) const;

        /// O raio dela, quanto ela vai a frente do pe, e ate onde sobe (px).
        static constexpr float kRaio = 11.0f;
        static constexpr float kAFrente = 26.0f;
        static constexpr float kAltura = 30.0f;

    private:
        Vector2 mPe = Vector2::Zero;
        bool mComecou = false;
        float mLado = 1.0f;
        float mDesvio = kAFrente;
        float mGiro = 0.0f;       ///< em gomos
        float mNoAr = 0.0f;       ///< a parte da embaixadinha, de 0 a 1; zero, no chao
        float mAlto = 0.0f;
    };

    /// O rastro: os pedacos que o aluno deixa.
    class Rastro {
    public:
        struct Pedaco {
            Vector2 onde;
            int quadro = 0;
            float idade = 0.0f;
        };

        /// 'quadros': quantos desenhos a arte tem; os pedacos os usam em roda.
        Rastro(const Cosmeticos::Rastro& como, int quadros);

        void Andar(float deltaTime, Vector2 deOnde);
        [[nodiscard]] const std::vector<Pedaco>& Pedacos() const { return mPedacos; }
        /// Quanto do pedaco ainda se ve, de 1 a 0: some no fim da vida.
        [[nodiscard]] float Luz(const Pedaco& p) const;

    private:
        void Soltar(Vector2 onde);

        Cosmeticos::Rastro mComo;
        int mQuadros;
        std::vector<Pedaco> mPedacos;
        Vector2 mUltimo = Vector2::Zero;   ///< o ultimo pedaco solto
        Vector2 mAntes = Vector2::Zero;    ///< onde ele estava no quadro anterior
        bool mComecou = false;
        float mEspera = 0.0f;
        int mProximo = 0;
    };

    /// Quanto o meio do balao da fala fica acima do meio do aluno (px): em cima do cabelo, ou do chapeu, por
    /// mais alto que ele seja. 'topoDoChapeu' tambem se mede do meio do aluno para cima; zero, sem chapeu.
    float AlturaDaFala(float topoDoChapeu, float alturaDoBalao);

    /// Se um tiro ali fica atras do chapeu, que nao pode esconde-lo. 'onde' e medido do meio do aluno, no giro
    /// dele; o chapeu vai do 'pe' ao 'topo', tambem do meio dele para cima (px), com a folga de um tiro pequeno.
    bool AtrasDoChapeu(Vector2 onde, float pe, float topo);

    /// Uma frase da fala e o emote no fim dela: "Saiu nota {caveira}" e o texto "Saiu nota" e o emote "caveira".
    struct FraseComEmote {
        std::string texto;
        std::string emote;   ///< vazio, sem emote
    };
    FraseComEmote SepararOEmote(const std::string& frase);

    /// Quem escolhe a frase, e por quanto tempo ela fica.
    class Fala {
    public:
        /// 'quantas': as frases. 'comeco': por qual comecar, para cada prova abrir com uma diferente.
        Fala(int quantas, bool aoSerAcertado, unsigned comeco);

        void FoiAcertado();
        /// A proxima frase, agora.
        void Falar();
        void Andar(float deltaTime);
        /// A frase na tela, de 0 a quantas - 1; -1, nenhuma.
        [[nodiscard]] int Frase() const { return mResta > 0.0f ? mFrase : -1; }

        static constexpr float kDura = 2.0f;           ///< quanto a frase fica (s)
        static constexpr float kPrimeira = 2.5f;       ///< a de tempos em tempos, a primeira
        static constexpr float kEntreFrases = 9.0f;    ///< e do comeco de uma ao da outra

    private:
        int mQuantas;
        bool mAoSerAcertado;
        int mFrase;
        /// De quantas em quantas ele anda na lista: passa por todas antes de repetir, fora de ordem.
        int mSalto;
        float mResta = 0.0f;
        float mEspera = kPrimeira;
    };
}
