//
// O que esta escrito embaixo de cada losango da selecao de fases.
//

#include "RotulosDaGrade.h"

#include "CameraDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Aluno/Mencoes.h"
#include "../../Aluno/Progresso.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

namespace {
    Vector3 CorDaNota(const float nota) {
        const std::optional<Mencoes::Mencao> mencao = Mencoes::DaNota(nota);
        if (!mencao) return Color::LightPink;
        const Mencoes::Cor c = Mencoes::CorDa(*mencao);
        return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f, static_cast<float>(c.b) / 255.0f);
    }
}

RotulosDaGrade::RotulosDaGrade(Scene& cena, Font* fonte, CameraDaGrade& camera, const std::vector<StageSelectButton*>& botoes) {
    Game& jogo = *cena.GetGame();
    const Materias::Lista& materias = Materias::Carregadas();
    std::vector<const Progresso*> alunos;
    for (const Sessao::Dados& s : jogo.Sessoes()) alunos.push_back(&s.progresso);

    for (const StageSelectButton* botao : botoes) {
        const int materia = botao->GetSubject();
        if (!Tem(jogo, materia)) continue;
        const bool aberta = jogo.IsStageUnlocked(materia);
        const float nota = jogo.GetMelhorNotaNoNivel(materia);
        // So a parte inteira: quem quer as casas olha o cartao. Ela nunca arredonda para cima, ou um 59,9
        // pareceria aprovacao.
        const std::string escrito = aberta ? std::to_string(static_cast<int>(nota)) : materias.Por(materia)->nome;
        auto* texto = CriarTexto(cena, fonte, escrito, botao->GetPosition() + Vector2(0.0f, kAbaixo), kTamanho, kLargura, kTamanho + 8);
        texto->SetColor(aberta ? CorDaNota(nota) : kFechada);
        camera.Levar(texto->GetOwner());
        if (aberta) continue;

        // O que falta numa optativa e uma lista, e esta no painel dela; e "0 de 1" nao diz nada.
        const Materias::Andamento falta = materias.AndamentoDe(materia, alunos);
        const bool conta = falta.precisa > 1 && !materias.Por(materia)->optativa;
        mFechadas.push_back({materia, escrito,
                             conta ? escrito + "  " + std::to_string(falta.tem) + " de " + std::to_string(falta.precisa) : escrito,
                             texto});
    }
}

bool RotulosDaGrade::Tem(Game& jogo, const int materia) {
    return !jogo.IsStageUnlocked(materia) || jogo.GetMelhorNotaNoNivel(materia) > 0.0f;
}

void RotulosDaGrade::Focar(const int materia) {
    const Materias::Lista& materias = Materias::Carregadas();
    for (const Fechada& f : mFechadas) {
        const bool emFoco = f.materia == materia;
        const bool aFrente = !materias.Por(f.materia)->optativa && materias.Pede(f.materia, materia);
        f.texto->SetText(emFoco || aFrente ? f.comQuantoFalta : f.nome);
        f.texto->SetColor(emFoco ? kEmFoco : aFrente ? kAFrente : kFechada);
    }
}
