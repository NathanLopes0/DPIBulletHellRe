
#pragma once

#include <string>
#include <unordered_map>
#include <SDL_ttf.h>
#include <SDL_render.h>
#include "Math.h"

/// Uma fonte TTF, aberta em cada tamanho na primeira vez que ele e pedido. Todo texto do jogo passa por ela,
/// e e aqui que ele troca de idioma (Idioma::NaTela): tanto o desenho quanto a medida sao os da traducao.
class Font
{
public:
	Font();
	~Font();
	Font(const Font&) = delete;
	Font& operator=(const Font&) = delete;

	/// Guarda o arquivo e confere que ele abre. Os tamanhos abrem sob demanda; o destrutor os fecha.
	bool Load(const std::string& fileName);

	/// Desenha o texto numa textura. 'escala' sao os pixels da tela por pixel do jogo (EscalaDaTela): a
	/// textura sai 'escala' vezes maior, e quem desenha a divide por ela para voltar ao tamanho do jogo.
	class SDL_Texture* RenderText(SDL_Renderer* renderer, const std::string& text, const Vector3& color = Color::White,
	                              int pointSize = 30, unsigned wrapLength = 900, float escala = 1.0f);

	/// A largura do texto, em pixels do jogo, numa linha so. 0 se a fonte nao abre.
	int LarguraDe(const std::string& text, int pointSize);
	/// A altura do texto, em pixels do jogo, como o RenderText o desenha: a quebra em 'wrapLength' e a mesma,
	/// na 'escala' da tela (EscalaDaTela). 0 se a fonte nao abre.
	float AlturaDe(const std::string& text, int pointSize, unsigned wrapLength, float escala = 1.0f);

private:
	/// A fonte no tamanho pedido, aberta agora se ainda nao estava.
	TTF_Font* NoTamanho(int pointSize);

	std::string mArquivo;
	std::unordered_map<int, TTF_Font*> mFontData;
};
