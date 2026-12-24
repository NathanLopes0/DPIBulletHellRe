//
// As linhas entre as colunas da selecao de fases, e a luz que corre por elas.
//

#include "LigacoesDaGrade.h"

#include <algorithm>
#include <memory>

#include "CameraDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../Scene.h"

LigacoesDaGrade::LigacoesDaGrade(Scene& cena, CameraDaGrade& camera, const Navegacao::Grade& grade,
                                 const std::vector<StageSelectButton*>& botoes)
    : mCena(cena), mCamera(camera) {

    const Materias::Lista& materias = Materias::Carregadas();

    for (size_t c = 0; c + 1 < grade.size(); ++c) {

        if (grade[c].empty() || grade[c + 1].empty()) continue;
        if (!materias.ColunaDependeDaAnterior(static_cast<int>(c) + 1)) continue;
        // De uma pagina para a outra nao ha linha: o corredor muda de ala.
        if (mCamera.Colunas()[c].pagina != mCamera.Colunas()[c + 1].pagina) continue;

        const float xEsquerda = botoes[grade[c].front()]->GetPosition().x
                              + StageSelectButton::kMetade;
        const float xDireita = botoes[grade[c + 1].front()]->GetPosition().x
                             - StageSelectButton::kMetade;
        const float xTronco = (xEsquerda + xDireita) / 2.0f;

        // O tronco, em pedacos de uma altura de botao a outra: a luz acende so os do caminho.
        std::vector<float> alturas;
        for (const size_t lado : {c, c + 1}) {
            for (const size_t i : grade[lado]) alturas.push_back(botoes[i]->GetPosition().y);
        }
        std::sort(alturas.begin(), alturas.end());
        alturas.erase(std::unique(alturas.begin(), alturas.end()), alturas.end());
        for (size_t k = 0; k + 1 < alturas.size(); ++k) {
            Linha(xTronco, (alturas[k] + alturas[k + 1]) / 2.0f, kGrossura, alturas[k + 1] - alturas[k],
                  {static_cast<int>(c), -1, alturas[k], alturas[k + 1]});
        }

        for (const size_t i : grade[c]) {
            const float y = botoes[i]->GetPosition().y;
            Linha((xEsquerda + xTronco) / 2.0f, y, xTronco - xEsquerda, kGrossura,
                  {static_cast<int>(c), static_cast<int>(i), y, y});
        }
        for (const size_t i : grade[c + 1]) {
            const float y = botoes[i]->GetPosition().y;
            Linha((xTronco + xDireita) / 2.0f, y, xDireita - xTronco, kGrossura,
                  {static_cast<int>(c), static_cast<int>(i), y, y});
        }
    }
}

void LigacoesDaGrade::Linha(const float x, const float y, const float largura, const float altura,
                            const MapaDaGrade::Trecho trecho) {

    // Uma caixa preenchida sem moldura, e por baixo dela o brilho, mais grosso e apagado ate acender.
    auto ator = std::make_unique<Actor>(&mCena);
    ator->SetPosition(Vector2(x, y));
    const bool deitada = largura > altura;
    auto camada = [&](const float grossura, const int ordem) {
        // A camada passa um pouco das pontas, para a luz cobrir a quina onde o ramo encontra o tronco.
        const float w = deitada ? largura + grossura / 2.0f : grossura;
        const float h = deitada ? grossura : altura + grossura / 2.0f;
        return ator->AddComponent<DrawCaixaComponent>(static_cast<int>(w), static_cast<int>(h),
                                                      SDL_Color{0, 0, 0, 0}, SDL_Color{0, 0, 0, 0}, 0, ordem);
    };
    Ligacao l;
    l.halo = camada(kGrossuraDoHalo, kOrdem - 2);
    l.brilho = camada(kGrossuraDoBrilho, kOrdem - 1);
    l.linha = ator->AddComponent<DrawCaixaComponent>(
        static_cast<int>(largura), static_cast<int>(altura),
        SDL_Color{0, 0, 0, 0}, kCor, 0, kOrdem);
    mLigacoes.push_back(l);
    mTrechos.push_back(trecho);
    mCamera.Levar(mCena.AddActor(std::move(ator)));
}

void LigacoesDaGrade::Acender(const int anterior, const int novo) {
    // So o caminho novo; o que ainda brilhava da troca anterior termina de sumir sozinho.
    for (const MapaDaGrade::Aceso& a : MapaDaGrade::Caminho(mTrechos, anterior, novo, MapaDaGrade::kPassoDaLuz)) {
        mLigacoes[a.trecho].relogio = -a.atraso;
    }
}

void LigacoesDaGrade::Atualizar(const float deltaTime) {
    for (Ligacao& l : mLigacoes) {
        if (l.relogio >= kApagada) continue;
        l.relogio += deltaTime;
        const float luz = MapaDaGrade::Luz(l.relogio);
        if (luz <= 0.0f && l.relogio > 0.0f) l.relogio = kApagada;   // acabou: volta a ser cenario
        auto mistura = [luz](const Uint8 a, const Uint8 b) {
            return static_cast<Uint8>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * luz);
        };
        l.linha->SetFundo(SDL_Color{mistura(kCor.r, kNucleoAceso.r), mistura(kCor.g, kNucleoAceso.g),
                                    mistura(kCor.b, kNucleoAceso.b), mistura(kCor.a, kNucleoAceso.a)});
        l.brilho->SetFundo(SDL_Color{kCorAcesa.r, kCorAcesa.g, kCorAcesa.b,
                                     static_cast<Uint8>(static_cast<float>(kAlfaDoBrilho) * luz)});
        l.halo->SetFundo(SDL_Color{kCorAcesa.r, kCorAcesa.g, kCorAcesa.b,
                                   static_cast<Uint8>(static_cast<float>(kAlfaDoHalo) * luz)});
    }
}
