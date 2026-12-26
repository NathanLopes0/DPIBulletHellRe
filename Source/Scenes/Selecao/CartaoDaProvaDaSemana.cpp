//
// O cartao da prova da semana, na selecao de fases.
//

#include "CartaoDaProvaDaSemana.h"

#include <algorithm>
#include <string>

#include "CameraDaGrade.h"
#include "RotulosDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Aluno/Matricula.h"
#include "../../Aluno/ProvaDaSemanaArquivo.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Motor/Game.h"
#include "../../Motor/Relogio.h"
#include "../../Regras/Nota.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

CartaoDaProvaDaSemana::CartaoDaProvaDaSemana(Scene& cena, Font* fonte, CameraDaGrade& camera,
                                             const std::vector<StageSelectButton*>& botoes)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte) {

    const Materias::Lista& materias = Materias::Carregadas();
    const ProvaDaSemana::Semana semana = ProvaDaSemana::Da(Relogio::Agora());
    const int materia = ProvaDaSemana::MateriaDa(semana, materias);
    const Materias::Materia* m = materias.Por(materia);
    if (!m) return;
    mMateria = materia;

    // Um cartao pequeno, no canto: uma aba dourada com o titulo, a materia e o prazo, o podio com as
    // medalhas e o lugar de quem joga. So aparece com o cursor na materia da semana.
    const float topo = kY - kAltura / 2.0f;
    const auto caixa = [&](const Vector2& onde, const float w, const float h, const SDL_Color& moldura,
                           const SDL_Color& fundo, const int espessura, const int ordem) {
        auto* c = CriarCaixa(mCena, onde, w, h, moldura, fundo, espessura, ordem);
        mAtores.push_back(c->GetOwner());
    };
    const auto texto = [&](const std::string& t, const Vector2& onde, const int tamanho, const int largura,
                           const Vector3& cor, const bool aEsquerda = false) {
        auto* dc = CriarTexto(mCena, mFonte, t.empty() ? " " : t, onde, tamanho, largura, tamanho + 8,
                              kOrdem + 2);
        dc->SetColor(cor);
        dc->SetAEsquerda(aEsquerda);
        mAtores.push_back(dc->GetOwner());
    };

    const SDL_Color ouro{255, 214, 72, 235};
    caixa(Vector2(kX, kY), kLargura, kAltura, ouro, SDL_Color{24, 20, 10, 235}, 2, kOrdem);
    caixa(Vector2(kX, topo + 13.0f), kLargura, 26.0f, ouro, ouro, 0, kOrdem + 1);
    texto("PROVA DA SEMANA", Vector2(kX, topo + 13.0f), 15, static_cast<int>(kLargura) - 20,
          Vector3(0.12f, 0.09f, 0.02f));
    const std::string prazo = semana.faltam <= 1 ? std::string("último dia")
                                                 : "faltam " + std::to_string(semana.faltam) + " dias";
    texto(m->nome + "  ·  " + prazo, Vector2(kX, topo + 42.0f), 15, static_cast<int>(kLargura) - 20,
          Color::LightYellow);

    // O podio do modo e da dificuldade desta partida: medalha, quem e a nota.
    const bool dupla = mGame->QuantosJogadores() > 1;
    const bool dificil = mGame->NivelDeDificuldade() == Dificuldade::Nivel::Dificil;
    const auto ranking = ProvaDaSemana::Ranking(ProvaDaSemana::Carregar(), semana, dupla, dificil);
    const SDL_Color medalhas[] = {{255, 206, 60, 255}, {200, 208, 222, 255}, {205, 127, 70, 255}};
    for (int i = 0; i < ProvaDaSemana::kPodio; ++i) {
        const float y = topo + 68.0f + 22.0f * static_cast<float>(i);
        caixa(Vector2(kX - 112.0f, y), 12.0f, 12.0f, medalhas[i], medalhas[i], 0, kOrdem + 1);
        if (static_cast<size_t>(i) < ranking.size()) {
            const ProvaDaSemana::Colocado& c = ranking[static_cast<size_t>(i)];
            texto(c.quem, Vector2(kX - 6.0f, y), 15, 172, i == 0 ? Color::White : Color::LightBlue, true);
            texto(Nota::ComDuasCasas(c.nota), Vector2(kX + 100.0f, y), 15, 60, i == 0 ? Color::White : Color::LightBlue);
        } else {
            texto("ninguém ainda", Vector2(kX - 6.0f, y), 14, 172, Vector3(0.5f, 0.52f, 0.62f), true);
        }
    }

    // O lugar de quem esta jogando, e as regras numa linha.
    ProvaDaSemana::Entrada eu;
    eu.dupla = dupla;
    eu.matricula = mGame->MatriculaDe(0);
    if (dupla) eu.parceiro = Sessao::ParceiroDe(mGame->Sessoes(), 0);
    const bool visitante = !mGame->ProgressoEGravado(0);
    const int lugar = visitante ? 0 : ProvaDaSemana::PosicaoDe(ranking, ProvaDaSemana::Quem(eu));
    std::string meu;
    if (visitante) meu = "visitante não entra no ranking";
    else if (Matricula::ForaDoRanking(eu.matricula) || Matricula::ForaDoRanking(eu.parceiro)) meu = "fora do ranking";
    else if (lugar > 0) meu = (dupla ? "a dupla: " : "você: ") + std::to_string(lugar) + "º de " + std::to_string(ranking.size());
    else meu = dupla ? "a dupla ainda não fez" : "você ainda não fez";
    texto(meu, Vector2(kX, topo + 138.0f), 14, static_cast<int>(kLargura) - 20,
          lugar > 0 ? Color::LightGreen : Color::LightYellow);
    texto(std::string(dificil ? "Difícil" : "Normal") + (dupla ? " · dupla" : " · solo") +
              " · a mesma prova para a turma",
          Vector2(kX, topo + 159.0f), 12, static_cast<int>(kLargura) - 16, Color::LightBlue);

    // A marca em cima do botao da materia da semana: e ela que chama o cursor.
    for (const StageSelectButton* botao : botoes) {
        if (!botao || botao->GetSubject() != materia) continue;
        // Numa coluna cheia, o que esta escrito embaixo da materia de cima ocupa esse lugar: a marca encolhe e vai para o lado.
        const Vector2 onde = botao->GetPosition();
        const bool ocupado = std::any_of(botoes.begin(), botoes.end(), [&](const StageSelectButton* outro) {
            const Vector2 p = outro->GetPosition();
            return p.x == onde.x && p.y < onde.y && onde.y - p.y < kFolgaDaMarca && RotulosDaGrade::Tem(*mGame, outro->GetSubject());
        });
        auto* marca = CriarTexto(mCena, mFonte, ocupado ? "SEMANA" : "PROVA DA SEMANA",
                                 onde + Vector2(ocupado ? 58.0f : 0.0f, -44.0f), 13, 160, 20);
        marca->SetColor(Color::Gold);
        camera.Levar(marca->GetOwner());
    }
}

void CartaoDaProvaDaSemana::Mostrar(const int materia) {
    MostrarAtores(mAtores, materia == mMateria);
}

void CartaoDaProvaDaSemana::Esconder() {
    MostrarAtores(mAtores, false);
}
