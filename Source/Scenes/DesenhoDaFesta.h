//
// O desenho da festa de uma materia que abre ou de uma melhoria comprada.
//

#pragma once

#include "../Motor/Math.h"

class DrawLinhasComponent;

/// A festa (Curso/FestaDaMatricula.h) no instante 't', acrescentada a 'linhas': 'fichas' moedas saltam
/// de 'de' ate 'base' e, quando a ultima chega, o anel em losango se abre em volta dela, a partir de 'raio',
/// com as faiscas. Com 'raio' zero nao ha anel, so as faiscas: ele e do losango da materia, no mapa.
/// Devolve quanto o que se festeja sobe agora (px), nos dois pulinhos.
float DesenharAFesta(DrawLinhasComponent& linhas, const Vector2& base, const Vector2& de, int fichas, float t, float raio);
