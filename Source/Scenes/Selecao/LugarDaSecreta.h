//
// O lugar separado da materia secreta, na ala das optativas.
//

#pragma once

class CameraDaGrade;
class Font;
class Scene;

namespace LugarDaSecreta {
    /// A moldura em volta da secreta, com o titulo dela, que anda com a camera. So existe com a secreta a vista:
    /// enquanto ela esta fechada, nada na tela diz que ha uma. Depois de CameraDaGrade::DefinirColunas.
    void Criar(Scene& cena, Font* fonte, CameraDaGrade& camera);
}
