// From Game Programming in C++ by Sanjay Madhav Copyright (C) 2017 Sanjay Madhav. All rights
// reserved.

#pragma once
#include <algorithm>
#include <cmath>

namespace Math
{
	inline constexpr float Pi = 3.1415926535f;
	inline constexpr float TwoPi = Pi * 2.0f;

	inline float ToRadians(float degrees)
	{
		return degrees * Pi / 180.0f;
	}

	inline float ToDegrees(float radians)
	{
		return radians * 180.0f / Pi;
	}

	/// De 0 a 1 com 'u' de 0 a 1 (fora disso, para nas pontas), devagar no comeco e no fim: o passo que o
	/// olho acompanha.
	inline float Suave(const float u)
	{
		const float v = std::clamp(u, 0.0f, 1.0f);
		return v * v * (3.0f - 2.0f * v);
	}

	/// Um numero de 0 a 1 que so depende de 'k' e de 'semente': o mesmo instante desenha sempre igual.
	inline float RuidoFixo(const int k, const int semente)
	{
		const float x = std::sin(static_cast<float>(k) * 12.9898f + static_cast<float>(semente) * 78.233f) * 43758.5453f;
		return x - std::floor(x);
	}

	inline bool NearZero(float val, float epsilon = 0.001f)
	{
		if (fabs(val) <= epsilon)
		{
			return true;
		}
		else
		{
			return false;
		}
	}

	template <typename T>
	T Max(const T& a, const T& b)
	{
		return (a < b ? b : a);
	}

	template <typename T>
	T Min(const T& a, const T& b)
	{
		return (a < b ? a : b);
	}

	template <typename T>
	T Clamp(const T& value, const T& lower, const T& upper)
	{
		return Min(upper, Max(lower, value));
	}

	inline float Abs(float value)
	{
		return fabs(value);
	}

	inline float Cos(float angle)
	{
		return cosf(angle);
	}

	inline float Sin(float angle)
	{
		return sinf(angle);
	}

	inline float Atan2(float y, float x)
	{
		return atan2f(y, x);
	}

	inline float Sqrt(float value)
	{
		return sqrtf(value);
	}
}

// 2D Vector.
class Vector2
{
public:
	float x;
	float y;

	Vector2()
		:x(0.0f)
		,y(0.0f)
	{}

	explicit Vector2(float inX, float inY)
		:x(inX)
		,y(inY)
	{}

	// Set both components in one line.
	void Set(float inX, float inY)
	{
		x = inX;
		y = inY;
	}

	// Vector addition (a + b)
	friend Vector2 operator+(const Vector2& a, const Vector2& b)
	{
		return Vector2(a.x + b.x, a.y + b.y);
	}

	// Vector subtraction (a - b)
	friend Vector2 operator-(const Vector2& a, const Vector2& b)
	{
		return Vector2(a.x - b.x, a.y - b.y);
	}

	// Scalar multiplication.
	friend Vector2 operator*(const Vector2& vec, float scalar)
	{
		return Vector2(vec.x * scalar, vec.y * scalar);
	}

	// Scalar multiplication.
	friend Vector2 operator*(float scalar, const Vector2& vec)
	{
		return Vector2(vec.x * scalar, vec.y * scalar);
	}

	// Scalar *=.
	Vector2& operator*=(float scalar)
	{
		x *= scalar;
		y *= scalar;
		return *this;
	}

	// Vector +=.
	Vector2& operator+=(const Vector2& right)
	{
		x += right.x;
		y += right.y;
		return *this;
	}

	// Vector -=.
	Vector2& operator-=(const Vector2& right)
	{
		x -= right.x;
		y -= right.y;
		return *this;
	}

	// Length squared of vector.
	float LengthSq() const
	{
		return (x*x + y*y);
	}

	// Length of vector.
	float Length() const
	{
		return (Math::Sqrt(LengthSq()));
	}

	// Normalize this vector.
	void Normalize()
	{
		float length = Length();

		// Guarda de vetor nulo.
		if (Math::NearZero(length))
		{
			x = 0.0f;
			y = 0.0f;
			return;
		}

		x /= length;
		y /= length;
	}

	// Normalize the provided vector.
	static Vector2 Normalize(const Vector2& vec)
	{
		Vector2 temp = vec;
		temp.Normalize();
		return temp;
	}

	// Dot product between two vectors (a dot b)
	static float Dot(const Vector2& a, const Vector2& b)
	{
		return (a.x * b.x + a.y * b.y);
	}

	// Lerp from A to B by f.
	static Vector2 Lerp(const Vector2& a, const Vector2& b, float f)
	{
		return Vector2(a + f * (b - a));
	}
	
	static const Vector2 Zero;
};

namespace Math
{
	/// O rumo 'agora' (em radianos) virado na direcao de 'falta', no maximo 'giro' radianos, pelo
	/// lado mais curto: o passo de um projetil teleguiado em um quadro.
	inline float VirarPara(const float agora, const Vector2& falta, const float giro)
	{
		float quer = Atan2(falta.y, falta.x) - agora;
		while (quer > Pi) quer -= TwoPi;
		while (quer < -Pi) quer += TwoPi;
		if (quer > giro) quer = giro;
		if (quer < -giro) quer = -giro;
		return agora + quer;
	}
}

// Uma cor, de 0 a 1 em cada canal: e so para isso que o jogo usa um vetor de tres componentes
// (DrawTextComponent::SetColor, Font::RenderText, Color::).
class Vector3
{
public:
	float x;
	float y;
	float z;

	Vector3()
		:x(0.0f)
		,y(0.0f)
		,z(0.0f)
	{}

	explicit Vector3(float inX, float inY, float inZ)
		:x(inX)
		,y(inY)
		,z(inZ)
	{}
};

namespace Color
{
	static const Vector3 White(1.0f, 1.0f, 1.0f);
	static const Vector3 Red(1.0f, 0.0f, 0.0f);
	static const Vector3 Green(0.0f, 1.0f, 0.0f);
	static const Vector3 Blue(0.0f, 0.0f, 1.0f);
	static const Vector3 Yellow(1.0f, 1.0f, 0.0f);
	/// A nota cheia. Puxado para o ambar, e nao o amarelo puro, para nao se
	/// confundir com o amarelo da barra de tempo que fica na tela ao mesmo tempo.
	static const Vector3 Gold(1.0f, 0.84f, 0.0f);
	static const Vector3 LightYellow(1.0f, 1.0f, 0.88f);
	static const Vector3 LightBlue(0.68f, 0.85f, 0.9f);
	static const Vector3 LightPink(1.0f, 0.71f, 0.76f);
	static const Vector3 LightGreen(0.56f, 0.93f, 0.56f);
}
