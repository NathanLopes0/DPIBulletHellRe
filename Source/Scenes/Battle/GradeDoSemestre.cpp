//
// A grade do semestre no canto da luta (GradeDoSemestre.h).
//

#include "GradeDoSemestre.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawGradeDoSemestreComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/Materias.h"
#include "../../Curso/Semestre.h"
#include "../../Interface/Hud.h"
#include "../../Interface/QuadroDoSemestre.h"

using Desenho = DrawGradeDoSemestreComponent;
using QuadroDoSemestre::Estado;

namespace {
    /// "INF 420" cabe na celula neste tamanho (Saira, 42 px em 46).
    constexpr int kTamanhoDaCelula = 13;
    constexpr int kTamanhoDoAprendizado = 14;
    constexpr int kTamanhoDoAviso = 13;

    // Os textos das celulas: as cores dos cartoes da tela do semestre (TelaDoSemestre).
    const Vector3 kDourado(1.0f, 0.84f, 0.35f);
    const Vector3 kVerde(0.55f, 0.86f, 0.6f);
    const Vector3 kVermelho(1.0f, 0.45f, 0.42f);
    const Vector3 kApagado(0.55f, 0.57f, 0.62f);

    Vector3 CorDoTexto(const Estado estado) {
        switch (estado) {
            case Estado::DaVez:     return kDourado;
            case Estado::Aprovada:  return kVerde;
            case Estado::Reprovada: return kVermelho;
            case Estado::Futura:
            case Estado::Fora:      break;
        }
        return kApagado;
    }

    /// O nome do aprendizado: a cor do aluno, clareada para ler pequeno no escuro.
    Vector3 CorDoAprendizado(const std::size_t quem) {
        const Hud::Rgb c = Hud::CorDoAluno(quem);
        const auto claro = [](const unsigned char v) { return (static_cast<float>(v) / 255.0f) * 0.55f + 0.45f; };
        return Vector3(claro(c.r), claro(c.g), claro(c.b));
    }
}

GradeDoSemestre::GradeDoSemestre(Scene& cena, Font* fonte, const float direita, const Semestre::Andamento& andamento,
                                 const Materias::Lista& materias) {
    const std::vector<QuadroDoSemestre::Celula> grade = QuadroDoSemestre::Grade(andamento, materias);
    std::vector<int> porAluno;
    int linhas = 0;
    for (std::size_t quem = 0; quem < andamento.Alunos(); ++quem) {
        porAluno.push_back(static_cast<int>(andamento.Caderno(quem).Itens().size()));
        linhas += Desenho::Linhas(porAluno.back());
    }

    // Espelhada do placar da fase: antes do trilho da direita, na mesma altura.
    const float altura = Desenho::Altura(linhas);
    const Vector2 meio(direita - kMargem + 4.0f - Desenho::kLargura / 2.0f, kMargem + altura / 2.0f);
    const Vector2 canto = meio - Vector2(Desenho::kLargura / 2.0f, altura / 2.0f);

    auto painel = std::make_unique<Actor>(&cena);
    painel->SetPosition(meio);
    mDesenho = painel->AddComponent<Desenho>(kOrdem);
    mDesenho->Definir(grade, porAluno);
    cena.AddActor(std::move(painel));

    // As provas: a nota das feitas, a materia da vez e das que vem.
    const int n = static_cast<int>(grade.size());
    const int largura = static_cast<int>(Desenho::LarguraDaCelula(n)) - 4;
    for (int k = 0; k < n; ++k) {
        const QuadroDoSemestre::Celula& c = grade[static_cast<size_t>(k)];
        DrawTextComponent* t = CriarTexto(cena, fonte, c.texto, canto + Desenho::MeioDaCelula(k, n), kTamanhoDaCelula,
                                          largura, static_cast<int>(Desenho::kAlturaDaCelula) - 4, kOrdem + 1);
        // Uma linha so: o que nao couber encolhe, e nao quebra em "INF" e "420".
        t->SetLarguraDeQuebra(400);
        t->SetColor(CorDoTexto(c.estado));
    }

    int antes = 0;
    for (std::size_t quem = 0; quem < andamento.Alunos(); ++quem) {
        EscreverOCaderno(cena, fonte, canto, andamento.Caderno(quem), quem, antes);
        antes += Desenho::Linhas(porAluno[quem]);
    }
}

void GradeDoSemestre::EscreverOCaderno(Scene& cena, Font* fonte, const Vector2 canto,
                                       const Aprendizados::Caderno& caderno, const std::size_t quem, const int antes) {
    const std::vector<QuadroDoSemestre::Anotacao> anotacoes = QuadroDoSemestre::Anotacoes(caderno);
    // Os aprendizados, depois da barra da recarga; sem nenhum, o que a prova vale.
    if (anotacoes.empty()) {
        const float y = Desenho::ComecoDaAnotacao(0, 1, antes).y;
        CriarTexto(cena, fonte, QuadroDoSemestre::Caderno(caderno), canto + Vector2(Desenho::kLargura / 2.0f, y),
                   kTamanhoDoAviso, static_cast<int>(Desenho::kLargura - 2.0f * Desenho::kMargem), 20, kOrdem + 1)
            ->SetColor(kApagado);
        return;
    }
    const int quantas = static_cast<int>(anotacoes.size());
    const float fatia = Desenho::LarguraDaAnotacao(quantas);
    const float depoisDosPontos = Desenho::LarguraDaRecarga() + 6.0f;
    for (int k = 0; k < quantas; ++k) {
        const Vector2 comeco = canto + Desenho::ComecoDaAnotacao(k, quantas, antes);
        const float caixa = fatia - depoisDosPontos - 6.0f;
        DrawTextComponent* t = CriarTexto(cena, fonte, anotacoes[static_cast<size_t>(k)].nome,
                                          Vector2(comeco.x + depoisDosPontos + caixa / 2.0f, comeco.y),
                                          kTamanhoDoAprendizado, static_cast<int>(caixa), 20, kOrdem + 1);
        t->SetAEsquerda(true);
        t->SetColor(CorDoAprendizado(quem));
    }
}

void GradeDoSemestre::Recarregar(const std::size_t quem, std::vector<Aprendizados::Recarga> recargas) {
    if (mDesenho) mDesenho->Recarregar(quem, std::move(recargas));
}
