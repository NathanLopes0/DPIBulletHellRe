//
// O texto de tela que as cenas compartilham.
//

#pragma once

#include <cstddef>
#include <string>

#include "../Motor/Math.h"

class DrawTextComponent;
class Font;
class Scene;

/// Um texto de tela: centrado no ponto, no tamanho natural, quebrando linha na largura e encolhendo
/// (sem deformar) se nao couber na caixa.
DrawTextComponent* CriarTexto(Scene& cena, Font* fonte, const std::string& texto, const Vector2& onde,
                              int tamanho, int largura, int altura, int ordem = 255);

/// A cor do aluno 'quem' da dupla (Hud::CorDoAluno), para um texto que e so dele.
Vector3 CorDoTextoDoAluno(std::size_t quem);
