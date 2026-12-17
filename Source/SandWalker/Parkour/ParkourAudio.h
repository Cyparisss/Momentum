// Audio helpers (header-only): UI/gameplay one-shots and the looping music. Assets live in /Game/Parkour/Audio.
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SlateSound.h"
#include "UObject/UObjectGlobals.h"

namespace ParkourAudio
{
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

	/** A 2D one-shot that keeps playing while the game is paused. */
	inline void Play2D(const UObject* WorldContext, const TCHAR* Name, float Volume = 1.f, float Pitch = 1.f)
	{
		if (USoundBase* S = Load(Name))
		{
			UGameplayStatics::PlaySound2D(WorldContext, S, Volume, Pitch, 0.f, nullptr, nullptr, true);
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
		if (UAudioComponent* C = UGameplayStatics::CreateSound2D(WorldContext, S, Volume, 1.f, 0.f, nullptr, false, false))
		{
			C->bIsUISound = true;
			C->bAllowSpatialization = false;
			C->Play();
			MusicRef() = C;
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
