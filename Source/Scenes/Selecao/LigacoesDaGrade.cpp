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
        // De uma pagina para a outra, so entre as obrigatorias: a linha sai pela beira da tela e chega na
        // seguinte. Na ala das optativas o corredor muda.
        const MapaDaGrade::Coluna& esta = mCamera.Colunas()[c];
        const MapaDaGrade::Coluna& seguinte = mCamera.Colunas()[c + 1];
        if (esta.pagina != seguinte.pagina && (esta.optativa || seguinte.optativa)) continue;

        // So quem pede, e quem e pedido: uma linha a mais diria que uma materia depende de outra.
        const auto pede = [&](const size_t quem, const size_t qual) {
            return materias.Pede(botoes[quem]->GetSubject(), botoes[qual]->GetSubject());
        };
        std::vector<size_t> saem, chegam;
        for (const size_t i : grade[c]) {
            if (std::any_of(grade[c + 1].begin(), grade[c + 1].end(), [&](const size_t j) { return pede(j, i); })) saem.push_back(i);
        }
        for (const size_t j : grade[c + 1]) {
            if (std::any_of(grade[c].begin(), grade[c].end(), [&](const size_t i) { return pede(j, i); })) chegam.push_back(j);
        }
        if (saem.empty()) continue;

        // O tronco fica no meio do vao entre as duas colunas; num zigue-zague, cada ramo sai da ponta do seu losango.
        float xEsquerda = botoes[grade[c].front()]->GetPosition().x;
        for (const size_t i : grade[c]) xEsquerda = std::max(xEsquerda, botoes[i]->GetPosition().x);
        float xDireita = botoes[grade[c + 1].front()]->GetPosition().x;
        for (const size_t i : grade[c + 1]) xDireita = std::min(xDireita, botoes[i]->GetPosition().x);
        const float xTronco = (xEsquerda + xDireita) / 2.0f;

        // O tronco, em pedacos de uma altura de botao a outra: a luz acende so os do caminho.
        std::vector<float> alturas;
        for (const auto* lado : {&saem, &chegam}) {
            for (const size_t i : *lado) alturas.push_back(botoes[i]->GetPosition().y);
        }
        std::sort(alturas.begin(), alturas.end());
        alturas.erase(std::unique(alturas.begin(), alturas.end()), alturas.end());
        for (size_t k = 0; k + 1 < alturas.size(); ++k) {
            Linha(xTronco, (alturas[k] + alturas[k + 1]) / 2.0f, kGrossura, alturas[k + 1] - alturas[k],
                  {static_cast<int>(c), -1, alturas[k], alturas[k + 1]});
        }

        const auto ramo = [&](const size_t i, const float de, const float ate) {
            const float y = botoes[i]->GetPosition().y;
            Linha((de + ate) / 2.0f, y, ate - de, kGrossura, {static_cast<int>(c), static_cast<int>(i), y, y});
        };
        for (const size_t i : saem) ramo(i, botoes[i]->GetPosition().x + StageSelectButton::kMetade, xTronco);
        for (const size_t i : chegam) ramo(i, xTronco, botoes[i]->GetPosition().x - StageSelectButton::kMetade);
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
