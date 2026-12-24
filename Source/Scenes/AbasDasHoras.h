//
// O alto das duas telas em que se gastam as horas complementares.
//

#pragma once

#include <string>

class Font;
class Scene;

/// O titulo, com uma aba de cada lado - as melhorias e os cosmeticos -, a da tela aberta acesa, e a 'frase'
/// embaixo (vazia, nenhuma). Quem troca de aba e o Botao 3, em cada tela.
void CriarAbasDasHoras(Scene& cena, Font* fonte, bool nosCosmeticos, const std::string& frase, int ordem);
