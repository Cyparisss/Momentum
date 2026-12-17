#include "ParkourSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/UnrealType.h"
#include "HAL/IConsoleManager.h"
#include "ParkourHUD.h"

namespace
{
	const TCHAR* GSection = TEXT("Momentum.Parkour");

	/** Keeps our two look modifiers (scale + invert) on a mouse look mapping in sync with the settings. Returns true if something changed. */
	bool SyncMouseModifiers(UObject* Outer, FEnhancedActionKeyMapping& Mapping, float Sensitivity, bool bInvertX, bool bInvertY)
	{
		UInputModifierScalar* Scalar = nullptr;
		UInputModifierNegate* Negate = nullptr;
		for (const TObjectPtr<UInputModifier>& Mod : Mapping.Modifiers)
		{
			if (Mod && Mod->GetName().StartsWith(TEXT("ParkourMouse")))
			{
				if (UInputModifierScalar* AsScalar = Cast<UInputModifierScalar>(Mod.Get()))
				{
					Scalar = AsScalar;
				}
				else if (UInputModifierNegate* AsNegate = Cast<UInputModifierNegate>(Mod.Get()))
				{
					Negate = AsNegate;
				}
			}
		}

		bool bChanged = false;

		// sensitivity
		if (!FMath::IsNearlyEqual(Sensitivity, 1.f, 0.001f))
		{
			const FVector Wanted(Sensitivity, Sensitivity, Sensitivity);
			if (!Scalar)
			{
				Scalar = NewObject<UInputModifierScalar>(Outer, MakeUniqueObjectName(Outer, UInputModifierScalar::StaticClass(), TEXT("ParkourMouseScale")));
				Mapping.Modifiers.Add(Scalar);
				bChanged = true;
			}
			if (!Scalar->Scalar.Equals(Wanted, 0.0001))
			{
				Scalar->Scalar = Wanted;
				bChanged = true;
			}
		}
		else if (Scalar)
		{
			Mapping.Modifiers.RemoveAll([Scalar](const TObjectPtr<UInputModifier>& Mod) { return Mod.Get() == Scalar; });
			bChanged = true;
		}

		// inversion
		if (bInvertX || bInvertY)
		{
			if (!Negate)
			{
				Negate = NewObject<UInputModifierNegate>(Outer, MakeUniqueObjectName(Outer, UInputModifierNegate::StaticClass(), TEXT("ParkourMouseInvert")));
				Mapping.Modifiers.Add(Negate);
				bChanged = true;
			}
			if (Negate->bX != bInvertX || Negate->bY != bInvertY || Negate->bZ)
			{
				Negate->bX = bInvertX;
				Negate->bY = bInvertY;
				Negate->bZ = false;
				bChanged = true;
			}
		}
		else if (Negate)
		{
			Mapping.Modifiers.RemoveAll([Negate](const TObjectPtr<UInputModifier>& Mod) { return Mod.Get() == Negate; });
			bChanged = true;
		}

		return bChanged;
	}

	const TCHAR* ActionId(EParkourAction A)
	{
		switch (A)
		{
		case EParkourAction::MoveForward: return TEXT("MoveForward");
		case EParkourAction::MoveBack:    return TEXT("MoveBack");
		case EParkourAction::MoveLeft:    return TEXT("MoveLeft");
		case EParkourAction::MoveRight:   return TEXT("MoveRight");
		case EParkourAction::Jump:        return TEXT("Jump");
		case EParkourAction::Dash:        return TEXT("Dash");
		case EParkourAction::Flip:        return TEXT("Flip");
		case EParkourAction::Backflip:    return TEXT("Backflip");
		case EParkourAction::Spin:        return TEXT("Spin");
		case EParkourAction::Slide:       return TEXT("Slide");
		default: return TEXT("None");
		}
	}
}

UParkourSettings* UParkourSettings::Get(const UObject* WorldContext)
{
	if (!GEngine || !WorldContext)
	{
		return nullptr;
	}
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UParkourSettings>() : nullptr;
}

void UParkourSettings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Keys.SetNum(static_cast<int32>(EParkourAction::Count));
	for (int32 i = 0; i < Keys.Num(); ++i)
	{
		Keys[i] = GetDefaultKey(static_cast<EParkourAction>(i));
	}
	LoadCustom();
}

// ------------------------------------------------------------------ controls

FKey UParkourSettings::GetDefaultKey(EParkourAction Action) const
{
	switch (Action)
	{
	case EParkourAction::MoveForward: return EKeys::W;
	case EParkourAction::MoveBack:    return EKeys::S;
	case EParkourAction::MoveLeft:    return EKeys::A;
	case EParkourAction::MoveRight:   return EKeys::D;
	case EParkourAction::Jump:        return EKeys::SpaceBar;
	case EParkourAction::Dash:        return EKeys::LeftShift;
	case EParkourAction::Flip:        return EKeys::E;
	case EParkourAction::Backflip:    return EKeys::Q;
	case EParkourAction::Spin:        return EKeys::R;
	case EParkourAction::Slide:       return EKeys::LeftControl;
	default: return EKeys::Invalid;
	}
}

FText UParkourSettings::GetActionLabel(EParkourAction Action)
{
	switch (Action)
	{
	case EParkourAction::MoveForward: return FText::FromString(TEXT("Avancer"));
	case EParkourAction::MoveBack:    return FText::FromString(TEXT("Reculer"));
	case EParkourAction::MoveLeft:    return FText::FromString(TEXT("Aller \u00E0 gauche"));
	case EParkourAction::MoveRight:   return FText::FromString(TEXT("Aller \u00E0 droite"));
	case EParkourAction::Jump:        return FText::FromString(TEXT("Saut"));
	case EParkourAction::Dash:        return FText::FromString(TEXT("Dash"));
	case EParkourAction::Flip:        return FText::FromString(TEXT("Flip"));
	case EParkourAction::Backflip:    return FText::FromString(TEXT("Backflip"));
	case EParkourAction::Spin:        return FText::FromString(TEXT("Spin 360"));
	case EParkourAction::Slide:       return FText::FromString(TEXT("Slide (glissade)"));
	default: return FText::GetEmpty();
	}
}

FKey UParkourSettings::GetKey(EParkourAction Action) const
{
	const int32 Index = static_cast<int32>(Action);
	return Keys.IsValidIndex(Index) ? Keys[Index] : EKeys::Invalid;
}

bool UParkourSettings::IsReservedKey(const FKey& Key)
{
	return Key == EKeys::Escape || Key == EKeys::P
		|| Key == EKeys::Up || Key == EKeys::Down || Key == EKeys::Left || Key == EKeys::Right;
}

bool UParkourSettings::TrySetKey(EParkourAction Action, const FKey& Key, FText& OutError)
{
	const int32 Index = static_cast<int32>(Action);
	if (!Keys.IsValidIndex(Index) || !Key.IsValid())
	{
		OutError = FText::FromString(TEXT("Touche invalide."));
		return false;
	}
	if (Key.IsGamepadKey())
	{
		OutError = FText::FromString(TEXT("Les touches de manette ne sont pas modifiables ici."));
		return false;
	}
	if (IsReservedKey(Key))
	{
		OutError = FText::FromString(FString::Printf(TEXT("%s est r\u00E9serv\u00E9e (pause / fl\u00E8ches)."), *Key.GetDisplayName(false).ToString()));
		return false;
	}
	for (int32 i = 0; i < Keys.Num(); ++i)
	{
		if (i != Index && Keys[i] == Key)
		{
			OutError = FText::FromString(FString::Printf(TEXT("%s est d\u00E9j\u00E0 utilis\u00E9e par \"%s\"."),
				*Key.GetDisplayName(false).ToString(), *GetActionLabel(static_cast<EParkourAction>(i)).ToString()));
			return false;
		}
	}

	Keys[Index] = Key;
	SaveCustom();
	OnChanged.Broadcast();
	return true;
}

void UParkourSettings::ResetControls()
{
	for (int32 i = 0; i < Keys.Num(); ++i)
	{
		Keys[i] = GetDefaultKey(static_cast<EParkourAction>(i));
	}
	MouseSensitivity = 1.f;
	bInvertMouseX = false;
	bInvertMouseY = false;
	SaveCustom();
	OnChanged.Broadcast();
}

bool UParkourSettings::ApplyInputBindings(APlayerController* PC)
{
	ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Sub = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Sub)
	{
		return false;
	}

	bool bFound = false;
	bool bChanged = false;

	// the contexts the controller registers (properties of the template controller, read through reflection)
	TArray<UInputMappingContext*> Contexts;
	for (const TCHAR* PropName : { TEXT("DefaultMappingContexts"), TEXT("MobileExcludedMappingContexts") })
	{
		const FArrayProperty* ArrayProp = CastField<FArrayProperty>(PC->GetClass()->FindPropertyByName(PropName));
		const FObjectPropertyBase* InnerProp = ArrayProp ? CastField<FObjectPropertyBase>(ArrayProp->Inner) : nullptr;
		if (!InnerProp)
		{
			continue;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(PC));
		for (int32 i = 0; i < Helper.Num(); ++i)
		{
			if (UInputMappingContext* Ctx = Cast<UInputMappingContext>(InnerProp->GetObjectPropertyValue(Helper.GetRawPtr(i))))
			{
				if (Sub->HasMappingContext(Ctx))
				{
					Contexts.AddUnique(Ctx);
				}
			}
		}
	}

	for (UInputMappingContext* IMC : Contexts)
	{
		if (!IMC)
		{
			continue;
		}

		int32 MoveIdx = 0, JumpIdx = 0, DashIdx = 0;
		const int32 Num = IMC->GetMappings().Num();
		for (int32 i = 0; i < Num; ++i)
		{
			FEnhancedActionKeyMapping& Mapping = IMC->GetMapping(i);
			if (!Mapping.Action)
			{
				continue;
			}

			// The template IMC lists the keyboard keys first: W, S, A, D (movement), then arrows and gamepad.
			const FString Name = Mapping.Action->GetName();
			FKey Wanted;
			if (Name == TEXT("IA_Move"))
			{
				switch (MoveIdx++)
				{
				case 0: Wanted = GetKey(EParkourAction::MoveForward); break;
				case 1: Wanted = GetKey(EParkourAction::MoveBack);    break;
				case 2: Wanted = GetKey(EParkourAction::MoveLeft);    break;
				case 3: Wanted = GetKey(EParkourAction::MoveRight);   break;
				default: break;
				}
				bFound = true;
			}
			else if (Name == TEXT("IA_Jump"))
			{
				if (JumpIdx++ == 0) { Wanted = GetKey(EParkourAction::Jump); }
				bFound = true;
			}
			else if (Name == TEXT("IA_Dash"))
			{
				if (DashIdx++ == 0) { Wanted = GetKey(EParkourAction::Dash); }
				bFound = true;
			}

			// mouse look (the gamepad stick keeps its own sensitivity)
			if (Name.Contains(TEXT("Look")) && Mapping.Key == EKeys::Mouse2D)
			{
				bChanged |= SyncMouseModifiers(IMC, Mapping, MouseSensitivity, bInvertMouseX, bInvertMouseY);
			}

			if (Wanted.IsValid() && Mapping.Key != Wanted)
			{
				Mapping.Key = Wanted;
				bChanged = true;
			}
		}
	}

	if (bChanged)
	{
		Sub->RequestRebuildControlMappings();
	}
	return bFound;
}

// ------------------------------------------------------------------ camera

void UParkourSettings::SetFOV(float NewFOV)
{
	FOV = FMath::Clamp(NewFOV, 60.f, 120.f);
	OnChanged.Broadcast();
}

void UParkourSettings::ApplyFOV(APlayerController* PC) const
{
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UCameraComponent* Cam = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
	if (Cam && !FMath::IsNearlyEqual(Cam->FieldOfView, FOV, 0.01f))
	{
		Cam->SetFieldOfView(FOV);
	}
}

// ------------------------------------------------------------------ mouse

void UParkourSettings::SetMouseSensitivity(float Value)
{
	MouseSensitivity = FMath::Clamp(FMath::RoundToFloat(Value * 20.f) / 20.f, 0.1f, 3.f);
	OnChanged.Broadcast();
}

void UParkourSettings::SetMouseYInverted(bool bInvert)
{
	bInvertMouseY = bInvert;
	OnChanged.Broadcast();
}

void UParkourSettings::SetMouseXInverted(bool bInvert)
{
	bInvertMouseX = bInvert;
	OnChanged.Broadcast();
}

// ------------------------------------------------------------------ graphics

int32 UParkourSettings::GetFrameRateLimit() const
{
	const UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings();
	return GUS ? FMath::RoundToInt(GUS->GetFrameRateLimit()) : 0;
}

void UParkourSettings::SetFrameRateLimit(int32 Limit)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetFrameRateLimit(static_cast<float>(FMath::Max(0, Limit)));
	}
}

int32 UParkourSettings::GetQualityLevel() const
{
	const UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings();
	const int32 Level = GUS ? GUS->GetOverallScalabilityLevel() : 3;
	return Level < 0 ? 3 : FMath::Clamp(Level, 0, 3);
}

void UParkourSettings::SetQualityLevel(int32 Level)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetOverallScalabilityLevel(FMath::Clamp(Level, 0, 3));
	}
}

FIntPoint UParkourSettings::GetResolution() const
{
	const UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings();
	return GUS ? GUS->GetScreenResolution() : FIntPoint(1920, 1080);
}

void UParkourSettings::SetResolution(FIntPoint Resolution)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetScreenResolution(Resolution);
	}
}

EWindowMode::Type UParkourSettings::GetWindowMode() const
{
	const UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings();
	return GUS ? GUS->GetFullscreenMode() : EWindowMode::WindowedFullscreen;
}

void UParkourSettings::SetWindowMode(EWindowMode::Type Mode)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetFullscreenMode(Mode);
	}
}

bool UParkourSettings::IsVSyncEnabled() const
{
	const UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings();
	return GUS ? GUS->IsVSyncEnabled() : false;
}

void UParkourSettings::SetVSyncEnabled(bool bEnabled)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetVSyncEnabled(bEnabled);
	}
}

void UParkourSettings::GetAvailableResolutions(TArray<FIntPoint>& OutResolutions) const
{
	TArray<FIntPoint> All;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(All);
	All.Add(GetResolution());

	OutResolutions.Reset();
	for (const FIntPoint& R : All)
	{
		if (R.X >= 1024 && R.Y >= 576)
		{
			OutResolutions.AddUnique(R);
		}
	}
	if (OutResolutions.Num() == 0)
	{
		OutResolutions.Add(GetResolution());
	}
	OutResolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X > B.X : A.Y > B.Y; });
}

void UParkourSettings::ApplyAndSave()
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		if (GIsEditor)
		{
			// never resize the editor window while testing in PIE
			GUS->ApplyNonResolutionSettings();
		}
		else
		{
			GUS->ApplySettings(false);
		}
		GUS->SaveSettings();
	}
	SaveCustom();
	OnChanged.Broadcast();
}

// ------------------------------------------------------------------ persistence

void UParkourSettings::SaveCustom() const
{
	if (!GConfig)
	{
		return;
	}
	for (int32 i = 0; i < Keys.Num(); ++i)
	{
		GConfig->SetString(GSection, ActionId(static_cast<EParkourAction>(i)), *Keys[i].ToString(), GGameUserSettingsIni);
	}
	GConfig->SetFloat(GSection, TEXT("FOV"), FOV, GGameUserSettingsIni);
	GConfig->SetFloat(GSection, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
	GConfig->SetBool(GSection, TEXT("InvertMouseX"), bInvertMouseX, GGameUserSettingsIni);
	GConfig->SetBool(GSection, TEXT("InvertMouseY"), bInvertMouseY, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UParkourSettings::LoadCustom()
{
	if (!GConfig)
	{
		return;
	}

	TArray<FKey> Loaded = Keys;
	for (int32 i = 0; i < Loaded.Num(); ++i)
	{
		FString Value;
		if (GConfig->GetString(GSection, ActionId(static_cast<EParkourAction>(i)), Value, GGameUserSettingsIni))
		{
			const FKey Key{FName(*Value)};
			if (Key.IsValid())
			{
				Loaded[i] = Key;
			}
		}
	}

	// ignore a hand-edited file that binds two actions to the same key
	bool bDuplicate = false;
	for (int32 i = 0; i < Loaded.Num() && !bDuplicate; ++i)
	{
		for (int32 j = i + 1; j < Loaded.Num(); ++j)
		{
			bDuplicate |= (Loaded[i] == Loaded[j]);
		}
	}
	if (!bDuplicate)
	{
		Keys = Loaded;
	}

	float SavedFOV = 0.f;
	if (GConfig->GetFloat(GSection, TEXT("FOV"), SavedFOV, GGameUserSettingsIni))
	{
		FOV = FMath::Clamp(SavedFOV, 60.f, 120.f);
	}

	float SavedSensitivity = 0.f;
	if (GConfig->GetFloat(GSection, TEXT("MouseSensitivity"), SavedSensitivity, GGameUserSettingsIni))
	{
		MouseSensitivity = FMath::Clamp(SavedSensitivity, 0.1f, 3.f);
	}
	GConfig->GetBool(GSection, TEXT("InvertMouseX"), bInvertMouseX, GGameUserSettingsIni);
	GConfig->GetBool(GSection, TEXT("InvertMouseY"), bInvertMouseY, GGameUserSettingsIni);
}

// ------------------------------------------------------------------ debug console command

static void RunParkourSettingsCommand(const TArray<FString>& Args, UWorld* World)
{
	UParkourSettings* S = UParkourSettings::Get(World);
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!S || !PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("Parkour.Settings: no settings or player controller in this world"));
		return;
	}

	if (Args.Num() >= 1 && Args[0].Equals(TEXT("Pause"), ESearchCase::IgnoreCase))
	{
		if (AParkourHUD* HUD = Cast<AParkourHUD>(PC->GetHUD())) { HUD->OpenPauseMenu(); }
		return;
	}
	if (Args.Num() >= 1 && Args[0].Equals(TEXT("Resume"), ESearchCase::IgnoreCase))
	{
		if (AParkourHUD* HUD = Cast<AParkourHUD>(PC->GetHUD())) { HUD->ClosePauseMenu(); }
		return;
	}
	if (Args.Num() >= 2 && Args[0].Equals(TEXT("FOV"), ESearchCase::IgnoreCase))
	{
		S->SetFOV(FCString::Atof(*Args[1]));
		S->SaveCustom();
	}
	if (Args.Num() >= 1 && Args[0].Equals(TEXT("Reset"), ESearchCase::IgnoreCase))
	{
		S->ResetControls();
		S->ApplyInputBindings(PC);
	}
	if (Args.Num() >= 3 && Args[0].Equals(TEXT("Key"), ESearchCase::IgnoreCase))
	{
		for (int32 i = 0; i < static_cast<int32>(EParkourAction::Count); ++i)
		{
			if (Args[1].Equals(ActionId(static_cast<EParkourAction>(i)), ESearchCase::IgnoreCase))
			{
				FText Error;
				const bool bOk = S->TrySetKey(static_cast<EParkourAction>(i), FKey(FName(*Args[2])), Error);
				UE_LOG(LogTemp, Display, TEXT("Parkour.Settings Key %s -> %s : %s %s"), *Args[1], *Args[2], bOk ? TEXT("OK") : TEXT("REFUSED"), *Error.ToString());
				if (bOk) { S->ApplyInputBindings(PC); }
			}
		}
	}

	// dump
	FString Keys;
	for (int32 i = 0; i < static_cast<int32>(EParkourAction::Count); ++i)
	{
		Keys += FString::Printf(TEXT("%s=%s "), ActionId(static_cast<EParkourAction>(i)), *S->GetKey(static_cast<EParkourAction>(i)).ToString());
	}
	const AParkourHUD* HUDActor = Cast<AParkourHUD>(PC->GetHUD());
	UE_LOG(LogTemp, Display, TEXT("Parkour.Settings: %s| FOV=%.0f FPS=%d Quality=%d VSync=%d Res=%dx%d PauseOpen=%d"),
		*Keys, S->GetFOV(), S->GetFrameRateLimit(), S->GetQualityLevel(), S->IsVSyncEnabled() ? 1 : 0, S->GetResolution().X, S->GetResolution().Y,
		(HUDActor && HUDActor->IsPauseMenuOpen()) ? 1 : 0);

	if (const UInputMappingContext* IMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Variant_Platforming/Input/IMC_Platforming.IMC_Platforming")))
	{
		FString Eff;
		for (const FEnhancedActionKeyMapping& M : IMC->GetMappings())
		{
			const FString N = M.Action ? M.Action->GetName() : FString();
			if (N == TEXT("IA_Move") || N == TEXT("IA_Jump") || N == TEXT("IA_Dash"))
			{
				Eff += FString::Printf(TEXT("%s:%s "), *N, *M.Key.ToString());
			}
		}
		UE_LOG(LogTemp, Display, TEXT("Parkour.Settings IMC_Platforming: %s"), *Eff);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GParkourSettingsCommand(
	TEXT("Parkour.Settings"),
	TEXT("Parkour.Settings [Key <Action> <KeyName> | FOV <n> | Reset | Pause | Resume] - dump / test the parkour settings"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunParkourSettingsCommand));
