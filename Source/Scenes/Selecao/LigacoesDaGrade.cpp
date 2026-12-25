//
// As linhas entre as colunas da selecao de fases, e a luz que corre por elas.
//

#include "LigacoesDaGrade.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "CameraDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../Scene.h"

LigacoesDaGrade::LigacoesDaGrade(Scene& cena, CameraDaGrade& camera, const Navegacao::Grade& grade,
                                 const std::vector<StageSelectButton*>& botoes)
    : mCena(cena), mCamera(camera), mAbre(botoes.size()) {

    const Materias::Lista& materias = Materias::Carregadas();

    for (size_t c = 0; c + 1 < grade.size(); ++c) {

        if (grade[c].empty() || grade[c + 1].empty()) continue;
        // De uma pagina para a outra, so entre as obrigatorias: a linha sai pela beira da tela e chega na
        // seguinte. Na ala das optativas o corredor muda.
        const MapaDaGrade::Coluna& esta = mCamera.Colunas()[c];
        const MapaDaGrade::Coluna& seguinte = mCamera.Colunas()[c + 1];
        if (esta.pagina != seguinte.pagina && (esta.optativa || seguinte.optativa)) continue;
        // A secreta fica separada: nenhuma linha chega nela.
        if (esta.secreta || seguinte.secreta) continue;

        // So quem pede, e quem e pedido: uma linha a mais diria que uma materia depende de outra.
        std::vector<size_t> saem, chegam;
        for (const size_t i : grade[c]) {
            for (const size_t j : grade[c + 1]) {
                if (!materias.Pede(botoes[j]->GetSubject(), botoes[i]->GetSubject())) continue;
                mAbre[i].push_back(static_cast<int>(j));
                if (saem.empty() || saem.back() != i) saem.push_back(i);
                if (std::find(chegam.begin(), chegam.end(), j) == chegam.end()) chegam.push_back(j);
            }
        }
        if (saem.empty()) continue;

        // O tronco fica no meio do vao entre as duas colunas; num zigue-zague, cada ramo sai da ponta do seu losango.
        float xEsquerda = botoes[grade[c].front()]->GetPosition().x;
        for (const size_t i : grade[c]) xEsquerda = std::max(xEsquerda, botoes[i]->GetPosition().x);
        float xDireita = botoes[grade[c + 1].front()]->GetPosition().x;
        for (const size_t i : grade[c + 1]) xDireita = std::min(xDireita, botoes[i]->GetPosition().x);
        const float xTronco = (xEsquerda + xDireita) / 2.0f;

        float topo = botoes[saem.front()]->GetPosition().y, fundo = topo;
        const auto ramo = [&](const size_t i, const float lado) {
            const Vector2 p = botoes[i]->GetPosition();
            const MapaDaGrade::Ponto ponta{p.x + lado * StageSelectButton::kMetade, p.y};
            mRamos.push_back({static_cast<int>(c), static_cast<int>(i), ponta, xTronco});
            topo = std::min(topo, p.y);
            fundo = std::max(fundo, p.y);
            Linha(ponta, {xTronco, p.y});
        };
        for (const size_t i : saem) ramo(i, 1.0f);
        for (const size_t i : chegam) ramo(i, -1.0f);
        if (fundo > topo) Linha({xTronco, topo}, {xTronco, fundo});
    }

    auto luz = std::make_unique<Actor>(&mCena);
    mLuz = luz->AddComponent<DrawLinhasComponent>(kOrdem + 1);
    mCena.AddActor(std::move(luz));
}

void LigacoesDaGrade::Linha(const MapaDaGrade::Ponto& de, const MapaDaGrade::Ponto& ate) {
    auto ator = std::make_unique<Actor>(&mCena);
    ator->SetPosition(Vector2((de.x + ate.x) / 2.0f, (de.y + ate.y) / 2.0f));
    ator->AddComponent<DrawCaixaComponent>(static_cast<int>(std::max(kGrossura, std::fabs(ate.x - de.x))),
                                           static_cast<int>(std::max(kGrossura, std::fabs(ate.y - de.y))),
                                           SDL_Color{0, 0, 0, 0}, kCor, 0, kOrdem);
    mCamera.Levar(mCena.AddActor(std::move(ator)));
}

void LigacoesDaGrade::Focar(const int anterior, const int novo) {
    // O que ainda corria da troca anterior termina sozinho.
    Luz pulso;
    pulso.caminho = CaminhoDaGrade::Rota(mRamos, anterior, novo);
    pulso.alcance = CaminhoDaGrade::Alcance(pulso.caminho);
    const float chegada = pulso.caminho.empty() ? 0.0f : CaminhoDaGrade::Ida(pulso.alcance);
    if (!pulso.caminho.empty()) mPulsos.push_back(std::move(pulso));

    for (Luz& l : mAdiante) if (l.sumindo < 0.0f) l.sumindo = 0.0f;
    if (novo < 0 || static_cast<size_t>(novo) >= mAbre.size()) return;
    Luz adiante;
    adiante.caminho = CaminhoDaGrade::Adiante(mRamos, novo, mAbre[static_cast<size_t>(novo)]);
    adiante.alcance = CaminhoDaGrade::Alcance(adiante.caminho);
    // Sai da materia quando o risco chega nela: uma luz so, que continua.
    adiante.tempo = -chegada;
    if (!adiante.caminho.empty()) mAdiante.push_back(std::move(adiante));
}

void LigacoesDaGrade::Atualizar(const float deltaTime) {
    for (Luz& l : mPulsos) l.tempo += deltaTime;
    for (Luz& l : mAdiante) {
        l.tempo += deltaTime;
        if (l.sumindo >= 0.0f) l.sumindo += deltaTime;
    }
    const auto acabaram = [](std::vector<Luz>& luzes, const auto acabou) {
        luzes.erase(std::remove_if(luzes.begin(), luzes.end(), acabou), luzes.end());
    };
    acabaram(mPulsos, [](const Luz& l) { return l.tempo >= CaminhoDaGrade::Duracao(l.alcance); });
    acabaram(mAdiante, [](const Luz& l) { return l.sumindo >= CaminhoDaGrade::kSumir; });

    mLuz->Limpar();
    for (const Luz& l : mAdiante) {
        const float resta = l.sumindo < 0.0f ? 1.0f : 1.0f - l.sumindo / CaminhoDaGrade::kSumir;
        Desenhar(l, kAdiante, [&](const float d) { return resta * CaminhoDaGrade::BrilhoAdiante(l.tempo, d, l.alcance); });
    }
    for (const Luz& l : mPulsos) {
        const CaminhoDaGrade::Pulso pulso = CaminhoDaGrade::PulsoEm(l.tempo, l.alcance);
        Desenhar(l, kPulso, [&](const float d) { return CaminhoDaGrade::Brilho(pulso, d); });
        // A cabeca, enquanto ha risco atras dela.
        for (const CaminhoDaGrade::Fio& f : l.caminho) {
            if (pulso.cabeca < f.inicio || pulso.cabeca > f.inicio + f.Comprimento()) continue;
            const MapaDaGrade::Ponto p = f.Em(pulso.cabeca);
            const float cauda = std::min(1.0f, (pulso.cabeca - pulso.cauda) / (3.0f * kRaioDaCabeca));
            if (cauda > 0.0f) mLuz->Clarear(Vector2(p.x + mCamera.Deslocamento(), p.y), kRaioDaCabeca * cauda, kCorDaCabeca);
            break;
        }
    }
}

template <typename Brilho>
void LigacoesDaGrade::Desenhar(const Luz& luz, const std::vector<Camada>& camadas, const Brilho brilho) {
    const float camera = mCamera.Deslocamento();
    for (const Camada& camada : camadas) {
        const float meia = camada.grossura / 2.0f;
        for (const CaminhoDaGrade::Fio& f : luz.caminho) {
            // O tronco cobre as quinas, e os ramos param na beira dele: a luz nao se soma onde se encontram.
            const bool emPe = f.de.x == f.ate.x;
            const float sentido = (emPe ? f.ate.y - f.de.y : f.ate.x - f.de.x) < 0.0f ? -1.0f : 1.0f;
            const float comprimento = f.Comprimento();
            const float comeca = f.quinaNoComeco ? (emPe ? -meia : meia) : 0.0f;
            const float termina = comprimento + (f.quinaNoFim ? (emPe ? meia : -meia) : 0.0f);
            for (float a = comeca; a < termina; a += kPedaco) {
                const float b = std::min(a + kPedaco, termina);
                const float quanto = brilho(f.inicio + std::clamp((a + b) / 2.0f, 0.0f, comprimento));
                if (quanto <= 0.0f) continue;
                SDL_Color cor = camada.cor;
                cor.a = static_cast<Uint8>(static_cast<float>(cor.a) * std::min(1.0f, quanto));
                const Vector2 origem(f.de.x + camera, f.de.y);
                if (emPe) mLuz->Preencher(origem + Vector2(-meia, sentido * a), origem + Vector2(meia, sentido * b), cor);
                else      mLuz->Preencher(origem + Vector2(sentido * a, -meia), origem + Vector2(sentido * b, meia), cor);
            }
        }
    }
}
