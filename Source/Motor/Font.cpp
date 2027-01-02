#include "Font.h"
#include "Daltonizar.h"
#include "../Interface/Idioma.h"

#include <algorithm>
#include <cmath>

Font::Font()
{
}

Font::~Font()
{
	for (auto& font : mFontData)
	{
		TTF_CloseFont(font.second);
	}
}

bool Font::Load(const std::string& fileName)
{
	mArquivo = fileName;
	return NoTamanho(24) != nullptr;
}

namespace {
	/// O tamanho na tela de verdade: o texto nasce nitido, em vez de ser ampliado depois.
	int NaTela(const int pointSize, const float escala) {
		return std::max(1, static_cast<int>(std::lround(static_cast<float>(pointSize) * escala)));
	}
}

TTF_Font* Font::NoTamanho(const int pointSize)
{
	const auto iter = mFontData.find(pointSize);
	if (iter != mFontData.end()) return iter->second;

	TTF_Font* font = TTF_OpenFont(mArquivo.c_str(), pointSize);
	if (font == nullptr)
	{
		SDL_Log("Failed to load font %s in size %d: %s", mArquivo.c_str(), pointSize, TTF_GetError());
		return nullptr;
	}
	mFontData.emplace(pointSize, font);
	return font;
}

SDL_Texture* Font::RenderText(SDL_Renderer* renderer, const std::string& text, const Vector3& color,
                              const int pointSize, const unsigned wrapLength, const float escala)
{
	// Vermelho em x, verde em y, azul em z.
	SDL_Color sdlColor;
	sdlColor.r = static_cast<Uint8>(color.x * 255);
	sdlColor.g = static_cast<Uint8>(color.y * 255);
	sdlColor.b = static_cast<Uint8>(color.z * 255);
	sdlColor.a = 255;
	sdlColor = Daltonizar::NaTela(sdlColor);

	TTF_Font* font = NoTamanho(NaTela(pointSize, escala));
	if (!font) return nullptr;

	const auto quebra = static_cast<Uint32>(std::lround(static_cast<float>(wrapLength) * escala));
	SDL_Surface* surf = TTF_RenderUTF8_Blended_Wrapped(font, Idioma::NaTela(text).c_str(), sdlColor, quebra);
	if (!surf)
	{
		SDL_Log("Failed to create surface for text: %s", text.c_str());
		return nullptr;
	}

	SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surf);
	SDL_FreeSurface(surf);
	if (!texture)
	{
		SDL_Log("Failed to render surface to texture");
		return nullptr;
	}

	// Linear: a caixa que encolhe o texto (SetAjustarAoTexto) o reduz sem serrilhar.
	SDL_SetTextureScaleMode(texture, SDL_ScaleModeLinear);
	return texture;
}

int Font::LarguraDe(const std::string& text, const int pointSize) {
	TTF_Font* fonte = NoTamanho(pointSize);
	int w = 0, h = 0;
	if (!fonte || text.empty() || TTF_SizeUTF8(fonte, Idioma::NaTela(text).c_str(), &w, &h) != 0) return 0;
	return w;
}

float Font::AlturaDe(const std::string& text, const int pointSize, const unsigned wrapLength, const float escala) {
	TTF_Font* fonte = NoTamanho(NaTela(pointSize, escala));
	if (!fonte || text.empty()) return 0.0f;
	// O SDL_ttf so diz onde quebra desenhando.
	const auto quebra = static_cast<Uint32>(std::lround(static_cast<float>(wrapLength) * escala));
	SDL_Surface* surf = TTF_RenderUTF8_Blended_Wrapped(fonte, Idioma::NaTela(text).c_str(), SDL_Color{255, 255, 255, 255}, quebra);
	if (!surf) return 0.0f;
	const float altura = static_cast<float>(surf->h) / escala;
	SDL_FreeSurface(surf);
	return altura;
}
