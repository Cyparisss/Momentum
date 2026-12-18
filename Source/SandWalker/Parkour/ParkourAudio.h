// Audio helpers (header-only): UI/gameplay one-shots, looping music and the player's volume levels.
// Assets live in /Game/Parkour/Audio. Levels (master / music / effects / interface) are saved in GameUserSettings.ini.
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SlateSound.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/ConfigCacheIni.h"

namespace ParkourAudio
{
	enum class ECat : uint8 { Music, Sfx, Ui };

	struct FLevels
	{
		float Master = 1.f;
		float Music = 0.8f;
		float Sfx = 1.f;
		float Ui = 1.f;
		bool bLoaded = false;
	};

	/** The player's volume levels (0..1), loaded from the ini on first use. */
	inline FLevels& Levels()
	{
		static FLevels L;
		if (!L.bLoaded)
		{
			L.bLoaded = true;
			if (GConfig)
			{
				GConfig->GetFloat(TEXT("Momentum.Audio"), TEXT("Master"), L.Master, GGameUserSettingsIni);
				GConfig->GetFloat(TEXT("Momentum.Audio"), TEXT("Music"), L.Music, GGameUserSettingsIni);
				GConfig->GetFloat(TEXT("Momentum.Audio"), TEXT("Sfx"), L.Sfx, GGameUserSettingsIni);
				GConfig->GetFloat(TEXT("Momentum.Audio"), TEXT("Ui"), L.Ui, GGameUserSettingsIni);
			}
		}
		return L;
	}

	inline void SaveLevels()
	{
		if (GConfig)
		{
			const FLevels& L = Levels();
			GConfig->SetFloat(TEXT("Momentum.Audio"), TEXT("Master"), L.Master, GGameUserSettingsIni);
			GConfig->SetFloat(TEXT("Momentum.Audio"), TEXT("Music"), L.Music, GGameUserSettingsIni);
			GConfig->SetFloat(TEXT("Momentum.Audio"), TEXT("Sfx"), L.Sfx, GGameUserSettingsIni);
			GConfig->SetFloat(TEXT("Momentum.Audio"), TEXT("Ui"), L.Ui, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	inline void ResetLevels()
	{
		FLevels& L = Levels();
		L.Master = 1.f;
		L.Music = 0.8f;
		L.Sfx = 1.f;
		L.Ui = 1.f;
		SaveLevels();
	}

	inline float Gain(ECat Cat)
	{
		const FLevels& L = Levels();
		switch (Cat)
		{
		case ECat::Music: return L.Master * L.Music;
		case ECat::Ui:    return L.Master * L.Ui;
		default:          return L.Master * L.Sfx;
		}
	}

	/** Loads (and keeps alive) one of the project's sounds, e.g. "SFX_UI_Click". Null when missing. */
	inline USoundBase* Load(const TCHAR* Name)
	{
		static TMap<FName, TObjectPtr<USoundBase>> Cache;
		if (TObjectPtr<USoundBase>* Found = Cache.Find(Name))
		{
			return Found->Get();
		}
		USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Parkour/Audio/%s.%s"), Name, Name));
		if (S)
		{
			S->AddToRoot();
		}
		Cache.Add(Name, S);
		return S;
	}

	/** A 2D one-shot that keeps playing while the game is paused. Names starting with SFX_UI use the interface volume, others the effects volume. */
	inline void Play2D(const UObject* WorldContext, const TCHAR* Name, float Volume = 1.f, float Pitch = 1.f)
	{
		if (USoundBase* S = Load(Name))
		{
			const ECat Cat = FCString::Strnicmp(Name, TEXT("SFX_UI"), 6) == 0 ? ECat::Ui : ECat::Sfx;
			UGameplayStatics::PlaySound2D(WorldContext, S, Volume * Gain(Cat), Pitch, 0.f, nullptr, nullptr, true);
		}
	}

	inline FSlateSound Slate(const TCHAR* Name)
	{
		FSlateSound Out;
		if (USoundBase* S = Load(Name))
		{
			Out.SetResourceObject(S);
		}
		return Out;
	}

	inline TWeakObjectPtr<UAudioComponent>& MusicRef()
	{
		static TWeakObjectPtr<UAudioComponent> Music;
		return Music;
	}

	inline float& MusicBase()
	{
		static float Base = 0.5f;
		return Base;
	}

	/** Starts (or restarts) the looping music track; it is a UI sound so pausing the game does not stop it. */
	inline void StartMusic(const UObject* WorldContext, const TCHAR* Name, float Volume = 0.5f)
	{
		if (UAudioComponent* Old = MusicRef().Get())
		{
			Old->Stop();
			MusicRef().Reset();
		}
		USoundBase* S = Load(Name);
		if (!S)
		{
			return;
		}
		S->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; // volume 0 must mute the loop, not stop it
		MusicBase() = Volume;
		if (UAudioComponent* C = UGameplayStatics::CreateSound2D(WorldContext, S, Volume * Gain(ECat::Music), 1.f, 0.f, nullptr, false, false))
		{
			C->bIsUISound = true;
			C->bAllowSpatialization = false;
			C->Play();
			MusicRef() = C;
		}
	}

	/** Re-applies the music volume (call after the player moves a volume slider). */
	inline void RefreshMusic()
	{
		if (UAudioComponent* C = MusicRef().Get())
		{
			C->SetVolumeMultiplier(MusicBase() * Gain(ECat::Music));
		}
	}

	/** Fades the music to a fraction of its base volume (e.g. 0.35 while paused, 1.0 when playing). */
	inline void SetMusicLevel(float Multiplier, float FadeSeconds = 0.4f)
	{
		if (UAudioComponent* C = MusicRef().Get())
		{
			C->AdjustVolume(FadeSeconds, Multiplier);
		}
	}
}
