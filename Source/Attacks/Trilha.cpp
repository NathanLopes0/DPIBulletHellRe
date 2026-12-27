//
// Por onde alguem passou (Trilha.h).
//

#include "Trilha.h"

#include <algorithm>

void Trilha::Pisar(const Vector2 onde, const float quando) {
    if (mPassos.empty()) {
        mPassos.push_back({onde, quando, 0.0f});
        return;
    }
    const float d = (onde - mPassos.back().onde).Length();
    if (d < 1.0f) return;
    mPassos.push_back({onde, quando, mPassos.back().andou + d});
    while (mPassos.size() > 2 && quando - mPassos[1].quando > kSegundos && mPassos.back().andou - mPassos[1].andou > kCaminho) {
        mPassos.pop_front();
    }
}

Vector2 Trilha::Em(const float quando) const {
    if (mPassos.empty()) return Vector2::Zero;
    // O ultimo passo dado ate la: entre um passo e o outro, ele estava parado.
    auto it = std::upper_bound(mPassos.begin(), mPassos.end(), quando, [](const float q, const Passo& p) { return q < p.quando; });
    return it == mPassos.begin() ? it->onde : std::prev(it)->onde;
}

std::vector<Vector2> Trilha::Atras(const int quantos, const float passo) const {
    std::vector<Vector2> pontos;
    if (mPassos.empty() || passo <= 0.0f) return pontos;
    std::size_t i = mPassos.size() - 1;
    for (int k = 1; k <= quantos; ++k) {
        const float quer = mPassos.back().andou - passo * static_cast<float>(k);
        while (i > 0 && mPassos[i - 1].andou > quer) --i;
        if (i == 0) break;
        const Passo &a = mPassos[i - 1], &b = mPassos[i];
        const float u = b.andou > a.andou ? (quer - a.andou) / (b.andou - a.andou) : 0.0f;
        pontos.push_back(a.onde + (b.onde - a.onde) * std::clamp(u, 0.0f, 1.0f));
    }
    return pontos;
}
