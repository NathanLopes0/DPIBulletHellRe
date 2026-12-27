//
// Created by User on 24/11/2023.
//

#include "AudioSystem.h"
#include "SDL.h"
#include "SDL_mixer.h"
#include <filesystem>

#include "CaminhosArquivo.h"

SoundHandle SoundHandle::Invalid;

namespace {
    /// O efeito do canal da musica (Mix_RegisterEffect), na thread do som: troca o pedaco que o SDL_mixer separou
    /// pelo que o leitor escolhe. O volume do canal vem depois.
    void LerAMusica(int /*canal*/, void* saida, const int bytes, void* leitor) {
        auto* l = static_cast<LeitorDaMusica*>(leitor);
        l->Ler(static_cast<Sint16*>(saida), bytes / (static_cast<int>(sizeof(Sint16)) * l->Lados()));
    }
}

// Create the AudioSystem with specified number of channels
// (Defaults to 8 channels)
AudioSystem::AudioSystem(int numChannels)
{
    Mix_Init(MIX_INIT_OGG | MIX_INIT_MP3);
    // 1024 amostras: o som sai uns 23 ms depois do que o causou. Com 2048 eram 46, e o tiro se ouvia
    // atrasado.
    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024);
    Mix_AllocateChannels(numChannels);
    mChannels.resize(numChannels);
}

// Destroy the AudioSystem.
AudioSystem::~AudioSystem()
{
    Mix_CloseAudio();
    Mix_Quit();
}

// Updates the status of all the active sounds every frame.
void AudioSystem::Update()
{
    for(int i = 0; i < mChannels.size(); i++)
    {
        if(mChannels[i].IsValid())
        {
            if(!Mix_Playing(i)) {
                mHandleMap.erase(mChannels[i]);
                mChannels[i].Reset();
            }
        }
    }
}

int AudioSystem::TocandoNoGrupo(const std::string& grupo) const
{
    int n = 0;
    for (const auto& [handle, hi] : mHandleMap) {
        if (!hi.mIsLooping && hi.mGrupo == grupo && Mix_Playing(hi.mChannel)) ++n;
    }
    return n;
}

SoundHandle AudioSystem::PlaySound(const std::string& soundName, bool looping, const std::string& grupo,
                                   const LimiteDeSom::Regra& regra)
{
    // Get the sound with the given name.
    Mix_Chunk *sound = GetSound(soundName);

    if (sound == nullptr) {
        SDL_Log("[AudioSystem] PlaySound couldn't find sound for %s", soundName.c_str());
        return SoundHandle::Invalid;
    }

    // O limite do grupo: o som que passa dele nao toca, para nao cobrir a musica.
    const std::string doGrupo = grupo.empty() ? soundName : grupo;
    if (!looping && !mLimite.PodeTocar(doGrupo, SDL_GetTicks(), TocandoNoGrupo(doGrupo), regra)) {
        return SoundHandle::Invalid;
    }

    // 1.
    int availableChannel = -1;
    for(int i = 0; i < mChannels.size(); i++) {
        if(!mChannels[i].IsValid()) {
            availableChannel = i;
            break;
        }
    }

    // 2.
    if(availableChannel == -1) {

        SoundHandle oldestHandle = mLastHandle; // Começa assumindo o mais novo
        bool foundCandidate = false;

        for(auto &pair : mHandleMap) {
            HandleInfo& info = pair.second;
            SoundHandle handle = pair.first;

            // Proteção: Não pare sons em Loop (Música)
            if (info.mIsLooping) continue;

            if (handle < oldestHandle) {
                oldestHandle = handle;
                foundCandidate = true;
            }
        }

        // Se achamos alguém pra sacrificar.
        if (foundCandidate) {
            availableChannel = mHandleMap[oldestHandle].mChannel;

            Mix_HaltChannel(availableChannel);

            // Remove do mapa de controle.
            mHandleMap.erase(oldestHandle);

        }
    }

    // 3.
    if (availableChannel == -1) {
        SDL_Log("ERRO CRITICO: AudioSystem lotado (so musicas tocando?). Ignorando %s", soundName.c_str());
        return SoundHandle::Invalid;
    }

    // Update sound handle.
    mLastHandle++;

    // Create handle info.
    HandleInfo hi = {soundName, availableChannel, looping};
    hi.mGrupo = doGrupo;
    if (looping) hi.mLeitor = AbrirLeitor(availableChannel, *sound);

    // Play sound on selected channel, ja no volume da opcao.
    Mix_Volume(availableChannel, VolumeAplicado(hi.mVolume, looping));
    mHandleMap.emplace(mLastHandle, std::move(hi));
    mChannels[availableChannel] = mLastHandle;
    Mix_PlayChannel(availableChannel, sound, looping ? -1 : 0);

    return mLastHandle;
}

std::unique_ptr<LeitorDaMusica> AudioSystem::AbrirLeitor(const int canal, const Mix_Chunk& som)
{
    int lados = 0;
    Uint16 formato = 0;
    if (!Mix_QuerySpec(&mTaxa, &formato, &lados) || formato != AUDIO_S16SYS || lados < 1) return nullptr;
    const auto quadros = static_cast<std::int64_t>(som.alen / (sizeof(Sint16) * static_cast<size_t>(lados)));
    if (quadros == 0) return nullptr;
    auto leitor = std::make_unique<LeitorDaMusica>(reinterpret_cast<const Sint16*>(som.abuf), quadros, lados);
    // O canal esta livre: o efeito fica nele ate o som acabar, e sai antes de o leitor morrer.
    if (!Mix_RegisterEffect(canal, &LerAMusica, nullptr, leitor.get())) return nullptr;
    return leitor;
}

LeitorDaMusica* AudioSystem::LeitorDe(const SoundHandle musica) const
{
    const auto achado = mHandleMap.find(musica);
    return achado != mHandleMap.end() ? achado->second.mLeitor.get() : nullptr;
}

std::optional<double> AudioSystem::Onde(const SoundHandle musica) const
{
    const LeitorDaMusica* leitor = LeitorDe(musica);
    if (!leitor) return std::nullopt;
    return static_cast<double>(leitor->Onde()) / mTaxa;
}

void AudioSystem::LevarA(const SoundHandle musica, const double segundo)
{
    if (LeitorDaMusica* leitor = LeitorDe(musica)) leitor->IrPara(static_cast<std::int64_t>(segundo * mTaxa));
}

void AudioSystem::Ritmo(const SoundHandle musica, const double ritmo)
{
    if (LeitorDaMusica* leitor = LeitorDe(musica)) leitor->Ritmo(ritmo);
}

void AudioSystem::TocarVariacao(const std::string& nome, const LimiteDeSom::Regra& regra, const int volume)
{
    SetSoundVolume(PlaySound(mRodizio.Proximo(nome, LimiteDeSom::kVariacoes), false, nome, regra), volume);
}

// Pauses the sound if it is currently playing.
void AudioSystem::PauseSound(SoundHandle sound)
{
    if(mHandleMap.find(sound) == mHandleMap.end())
    {
        SDL_Log("[AudioSystem] PauseSound couldn't find handle %s", sound.GetDebugStr());
        return;
    }

    if(!mHandleMap[sound].mIsPaused)
    {
        Mix_Pause(mHandleMap[sound].mChannel);
        mHandleMap[sound].mIsPaused = true;
    }
}

// Resumes the sound if it is currently paused.
void AudioSystem::ResumeSound(SoundHandle sound)
{
    if(mHandleMap.find(sound) == mHandleMap.end())
    {
        SDL_Log("[AudioSystem] ResumeSound couldn't find handle %s", sound.GetDebugStr());
        return;
    }

    if(mHandleMap[sound].mIsPaused)
    {
        Mix_Resume(mHandleMap[sound].mChannel);
        mHandleMap[sound].mIsPaused = false;
    }
}

// Stops all sounds on all channels.
void AudioSystem::StopAllSounds(const SoundHandle menos)
{
    for (int i = 0; i < static_cast<int>(mChannels.size()); i++)
    {
        if (menos.IsValid() && mChannels[i] == menos) continue;
        Mix_HaltChannel(i);
        mHandleMap.erase(mChannels[i]);
        mChannels[i].Reset();
    }
}

void AudioSystem::StopSound(const SoundHandle sound)
{
    const auto it = mHandleMap.find(sound);
    if (it == mHandleMap.end()) return;
    const int canal = it->second.mChannel;
    Mix_HaltChannel(canal);
    mHandleMap.erase(it);
    mChannels[canal].Reset();
}

// Cache all sounds under Assets/Sounds.
void AudioSystem::CacheAllSounds()
{
#ifndef __clang_analyzer__
    // O caminho vinha escrito "Assets/Sounds", sem o "../" que o CacheSound logo abaixo usava.
    const std::string pastaDeSons = Caminhos::Asset("Sounds");

    std::error_code ec{};
    for (const auto& rootDirEntry : std::filesystem::directory_iterator{pastaDeSons, ec})
    {
        std::string extension = rootDirEntry.path().extension().string();
        if (extension == ".ogg" || extension == ".wav" )
        {
            std::string fileName = rootDirEntry.path().stem().string();
            fileName += extension;
            CacheSound(fileName);
        }
    }
    if (ec) {
        SDL_Log("AUDIO: nao consegui listar %s (%s). Os sons ainda carregam quando "
                "pedidos, mas com engasgo na primeira vez de cada um.",
                pastaDeSons.c_str(), ec.message().c_str());
    }
#endif
}

// Used to preload the sound data of a sound note.
void AudioSystem::CacheSound(const std::string& soundName)
{
    GetSound(soundName);
}

// If the sound is already loaded, returns Mix_Chunk from the map. Otherwise, will attempt to load
// the file and save it in the map.
Mix_Chunk* AudioSystem::GetSound(const std::string& soundName)
{
    std::string fileName = Caminhos::Asset("Sounds/");
    fileName += soundName;

    if(const auto iter = mSounds.find(fileName); iter != mSounds.end()) {
        return iter->second.get();
    }

    if (Mix_Chunk* chunk = Mix_LoadWAV(fileName.c_str()); !chunk) {
        SDL_Log("[AudioSystem] Failed to load sound file %s", fileName.c_str());
        return nullptr;
    }
    else {
        mSounds.emplace(fileName, SoundPtr(chunk));
        return chunk;
    }
}

void AudioSystem::SetSoundVolume(const SoundHandle soundHandler, int volume)
{
    // Verifica se o som existe e está tocando.
    if(mHandleMap.find(soundHandler) == mHandleMap.end())
    {
        return;
    }

    // Trava o volume entre 0 e 128 para evitar erros.
    if (volume < 0) volume = 0;
    if (volume > 128) volume = 128;

    HandleInfo& hi = mHandleMap[soundHandler];
    hi.mVolume = volume;

    // Mix_Volume define o volume do canal específico, escalado pela opcao.
    Mix_Volume(hi.mChannel, VolumeAplicado(volume, hi.mIsLooping));
}

int AudioSystem::VolumeAplicado(const int pedido, const bool musica) const {
    const float fator = musica ? mFatorDaMusica : mFatorDosEfeitos;
    const int v = static_cast<int>(static_cast<float>(pedido) * fator + 0.5f);
    return v < 0 ? 0 : (v > 128 ? 128 : v);
}

void AudioSystem::DefinirVolumes(const float musica, const float efeitos) {
    mFatorDaMusica = musica < 0.0f ? 0.0f : (musica > 1.0f ? 1.0f : musica);
    mFatorDosEfeitos = efeitos < 0.0f ? 0.0f : (efeitos > 1.0f ? 1.0f : efeitos);
    for (const auto& [handle, hi] : mHandleMap) {
        Mix_Volume(hi.mChannel, VolumeAplicado(hi.mVolume, hi.mIsLooping));
    }
}

