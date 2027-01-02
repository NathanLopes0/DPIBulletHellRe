//
// O titulo "DPI Bullet Hell" das telas de menu, em pecas.
//

#include "TituloDeCena.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

#include "Scene.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"
#include "../Actors/Actor.h"
#include "../Components/Component.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawSpriteComponent.h"
#include "../Interface/Festejo.h"
#include "../Interface/Titulo.h"
#include "../Regras/NatalArquivo.h"

namespace {

    /// De uma interrogacao a outra, no 1o de abril, em pixels da imagem: o vao medio entre o D, o P e o I.
    constexpr float kEntreInterrogacoes = 270.0f;

    /// Leva a peca, a cada quadro, para onde Titulo.h manda: a letra balancando em volta do lugar
    /// dela, a bala cruzando a tela na altura dela.
    class PecaQueAnda : public Component {
    public:
        /// 'letra' e a ordem da letra no DPI; sem ela ('faixa' nao nula), a peca e a bala 'bala'
        /// da faixa.
        PecaQueAnda(Actor* dono, const Vector2& lugar, const int letra, const Titulo::Faixa* faixa, const int bala,
                    const float larguraDaTela, const float larguraDaPeca)
            : Component(dono), mLugar(lugar), mLetra(letra), mFaixa(faixa), mBala(bala),
              mLarguraDaTela(larguraDaTela), mLarguraDaPeca(larguraDaPeca) {
            if (mFaixa) {
                mLugar.y += mFaixa->descida;
                // A bala aponta para a direita; voltando, ela vai virada.
                if (!mFaixa->paraDireita) mOwner->SetRotation(Math::Pi);
            }
            Mover();
        }

        /// No 1o de abril o DPI e o "???" se revezam (Festejo::SemNome): esta peca e de qual dos dois?
        enum class Vez { Sempre, DoNome, DaInterrogacao };
        void Revezar(const Vez vez) {
            mVez = vez;
            Mover();
        }

        void Update(const float deltaTime) override {
            mTempo += deltaTime;
            Mover();
        }

    private:
        void Mover() {
            Vector2 p = mLugar;
            if (mFaixa) {
                p.x = static_cast<float>(Titulo::XDaBala(static_cast<float>(mTempo), *mFaixa, mBala, mLarguraDaTela, mLarguraDaPeca)) +
                      mLarguraDaPeca / 2.0f;
            } else {
                p.y += static_cast<float>(Titulo::Balanco(static_cast<float>(mTempo), static_cast<size_t>(mLetra)));
                if (mVez != Vez::Sempre) {
                    // Quem nao e da vez espera fora da tela: a visibilidade e de quem pediu o titulo (a Atracao).
                    if (Festejo::SemNome(mTempo) != (mVez == Vez::DaInterrogacao)) p.x = kForaDaTela;
                    // Durante o defeito, cada letra treme para um lado.
                    else if (Festejo::Bugado(mTempo)) {
                        p.x += std::round(24.0f * (Festejo::Sorte(static_cast<int>(mTempo * 10.0) * 3 + mLetra, 45) - 0.5f));
                    }
                }
            }
            mOwner->SetPosition(p);
        }

        static constexpr float kForaDaTela = -4000.0f;

        Vector2 mLugar;
        int mLetra;
        const Titulo::Faixa* mFaixa;
        int mBala;
        float mLarguraDaTela;
        float mLarguraDaPeca;
        double mTempo = 0.0;   ///< em double: as letras trocam junto com os blocos do defeito (FestasNaCena)
        Vez mVez = Vez::Sempre;
    };
}

std::vector<DrawComponent*> CriarTitulo(Scene& cena, const Vector2& centro, const int ordem,
                                        const bool balasAtrasDoMenu) {
    Game* game = cena.GetGame();
    const std::string imagem = Caminhos::Asset("DPIBHTitleMainMenu.png");
    const std::string folha = Caminhos::Asset("DPIBHTitleMainMenu.json");

    std::vector<DrawComponent*> desenhos;
    const std::vector<SDL_Rect>& quadros = game->QuadrosDaFolha(folha);
    int largura = 0, altura = 0;
    if (SDL_Texture* textura = game->LoadTexture(imagem)) SDL_QueryTexture(textura, nullptr, nullptr, &largura, &altura);

    // Sem os quadros, a imagem inteira, num ator so.
    if (quadros.empty() || largura <= 0 || altura <= 0) {
        auto ator = std::make_unique<Actor>(&cena);
        ator->SetPosition(centro);
        desenhos.push_back(ator->AddComponent<DrawSpriteComponent>(imagem, ordem));
        cena.AddActor(std::move(ator));
        return desenhos;
    }

    std::vector<Titulo::Retangulo> retangulos;
    for (const SDL_Rect& q : quadros) {
        retangulos.push_back({static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.w),
                              static_cast<float>(q.h)});
    }
    const Natal::Chapeu* chapeu = game->ChapeuDaFesta();
    const std::vector<Titulo::Colocada> lugares =
        Titulo::Montar(retangulos, static_cast<float>(largura), static_cast<float>(altura), chapeu != nullptr);
    const size_t primeira = Titulo::PrimeiraLetra(retangulos, static_cast<float>(altura));

    // O canto da imagem inteira cai no mesmo pixel em que o desenho dela caia (o DrawSpriteComponent
    // trunca): num dia comum, cada peca fica exatamente onde estava.
    const Vector2 meio(static_cast<float>(static_cast<int>(centro.x - static_cast<float>(largura) / 2.0f)) +
                           static_cast<float>(largura) / 2.0f,
                       static_cast<float>(static_cast<int>(centro.y - static_cast<float>(altura) / 2.0f)) +
                           static_cast<float>(altura) / 2.0f);

    const auto larguraDaTela = static_cast<float>(game->GetWindowWidth());
    const std::vector<DatasDoAno::Festa>& festas = game->Festas();
    const bool semNome = quadros.size() >= 3 && !festas.empty() && festas.front() == DatasDoAno::Festa::PrimeiroDeAbril;
    int letra = 0;
    for (size_t i = 0; i < quadros.size(); ++i) {
        const Vector2 lugar = meio + Vector2(lugares[i].x, lugares[i].y);
        const bool bala = i >= Titulo::kPecasFixas;
        // As letras do DPI (a linha de cima) balancam; o "Bullet Hell" fica.
        const bool balanca = !bala && retangulos[i].y < static_cast<float>(altura) / 2.0f;

        // A bala e um quadro so, repetido em cada faixa (a de tras do menu, so no menu).
        std::vector<std::pair<const Titulo::Faixa*, int>> copias{{nullptr, 0}};
        if (bala) {
            copias.clear();
            for (const Titulo::Faixa& f : Titulo::kFaixas) {
                if (f.atrasDoMenu && !balasAtrasDoMenu) continue;
                for (int b = 0; b < f.balas; ++b) copias.emplace_back(&f, b);
            }
        }
        for (const auto& [faixa, b] : copias) {
            auto ator = std::make_unique<Actor>(&cena);
            ator->SetPosition(lugar);
            ator->SetScale(lugares[i].escala);
            auto* desenho = ator->AddComponent<DrawAnimatedComponent>(imagem, folha, ordem);
            desenho->AddAnimation("peca", {static_cast<int>(i)});
            desenho->SetAnimation("peca");

            // O chapeu do D (DatasDoAno.h), em pixels do quadro. Se a letra passar da borda de cima da
            // tela, ele desce ate caber; com a linha do DPI mais baixa, ele fica em cima dela. Ele
            // anda com a letra, que balanca.
            if (chapeu && i == primeira) {
                const SDL_Rect& q = quadros[i];
                const float topoNaTela = lugar.y - static_cast<float>(q.h) * lugares[i].escala / 2.0f;
                const float topoVisivel = -topoNaTela / lugares[i].escala;   // negativo: sobra tela acima
                if (const auto gorro = NatalArquivo::NaLetra(imagem, q.x, q.y, q.w, q.h, topoVisivel, *chapeu)) {
                    desenho->DefinirGorro(*gorro, *chapeu);
                }
            }
            if (bala || balanca) {
                auto* anda = ator->AddComponent<PecaQueAnda>(lugar, balanca ? letra : -1, faixa, b, larguraDaTela,
                                                             static_cast<float>(quadros[i].w) * lugares[i].escala);
                if (semNome && balanca) anda->Revezar(PecaQueAnda::Vez::DoNome);
            }
            desenhos.push_back(desenho);
            cena.AddActor(std::move(ator));
        }
        if (balanca) ++letra;
    }
    if (semNome) {
        // O "???", centrado no P. A arte tem os mesmos blocos das letras, entao a escala e a delas.
        const std::string interrogacao = Caminhos::Asset("Festas/Interrogacao.png");
        for (int k = 0; k < 3; ++k) {
            const float escala = lugares[1].escala;
            const Vector2 lugar = meio + Vector2(lugares[1].x + static_cast<float>(k - 1) * kEntreInterrogacoes * escala, lugares[1].y);
            auto ator = std::make_unique<Actor>(&cena);
            ator->SetPosition(lugar);
            ator->SetScale(escala);
            auto* desenho = ator->AddComponent<DrawSpriteComponent>(interrogacao, ordem);
            if (chapeu && k == 0) {
                const float topoNaTela = lugar.y - static_cast<float>(desenho->GetSpriteHeight()) * escala / 2.0f;
                if (const auto gorro = NatalArquivo::NaLetra(interrogacao, 0, 0, desenho->GetSpriteWidth(),
                                                            desenho->GetSpriteHeight(), -topoNaTela / escala, *chapeu)) {
                    desenho->DefinirGorro(*gorro, *chapeu);
                }
            }
            auto* anda = ator->AddComponent<PecaQueAnda>(lugar, k, nullptr, 0, larguraDaTela, 0.0f);
            anda->Revezar(PecaQueAnda::Vez::DaInterrogacao);
            desenhos.push_back(desenho);
            cena.AddActor(std::move(ator));
        }
    }
    return desenhos;
}
