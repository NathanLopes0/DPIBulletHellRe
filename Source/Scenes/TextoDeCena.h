//
// O texto e a caixa de tela que as cenas compartilham.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "../Entrada/Painel.h"
#include "../Motor/Math.h"

class Actor;
class DrawCaixaComponent;
class DrawRodapeComponent;
class DrawTextComponent;
class Font;
class Scene;

/// Um texto de tela: centrado no ponto, no tamanho natural, quebrando linha na largura e encolhendo
/// (sem deformar) se nao couber na caixa.
DrawTextComponent* CriarTexto(Scene& cena, Font* fonte, const std::string& texto, const Vector2& onde,
                              int tamanho, int largura, int altura, int ordem = 255);

/// O rodape da tela, na faixa reservada dele, encostada embaixo (Rodape::kAltura): a imagem de cada botao
/// e o que ele faz. Nada mais da tela entra na faixa.
DrawRodapeComponent* CriarRodape(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, int ordem = 255);

/// Em dupla, um rodape para cada um: a metade da faixa do lado de 'quem', com o "J1" na cor dele.
DrawRodapeComponent* CriarRodapeDoAluno(Scene& cena, Font* fonte, std::size_t quem, std::vector<Painel::Acao> acoes,
                                        int ordem = 255);

/// O rodape no pe de uma placa de 'largura' px: 'pe' e o meio da beira de baixo dela, e a faixa fica por
/// dentro da moldura, de 'moldura' px.
DrawRodapeComponent* CriarRodapeDaPlaca(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const Vector2& pe, int largura,
                                        int moldura, int ordem);

/// So os botoes e o que fazem, centrados em 'onde' e sem faixa: a dica no meio de uma tela.
DrawRodapeComponent* CriarDica(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const Vector2& onde, int letra,
                               int largura, int ordem = 255);

/// A cor do aluno 'quem' da dupla (Hud::CorDoAluno), para um texto que e so dele.
Vector3 CorDoTextoDoAluno(std::size_t quem);

/// Troca o texto e a cor do texto de 'ator'. Vazio vira um espaco: texto vazio nao gera textura.
void EscreverTexto(Actor* ator, const std::string& texto, const Vector3& cor);

/// Uma caixa de tela, centrada no ponto.
DrawCaixaComponent* CriarCaixa(Scene& cena, const Vector2& onde, float largura, float altura, const SDL_Color& moldura,
                               const SDL_Color& fundo, int espessura, int ordem);

/// Mostra ou esconde, juntos, os atores de um cartao.
void MostrarAtores(const std::vector<Actor*>& atores, bool mostrar);
