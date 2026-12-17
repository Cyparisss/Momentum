#include "ParkourHUD.h"
#include "ParkourHUDWidget.h"
#include "ParkourMenuWidget.h"
#include "ParkourSettings.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"
#include "HAL/IConsoleManager.h"
#include "ParkourAudio.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"

namespace { float GFOVTimer = 0.f; } // throttles the FOV re-apply (the HUD is a per-player singleton)

AParkourHUD::AParkourHUD()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AParkourHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetOwningPlayerController();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (PC && PC->IsLocalController() && Viewport)
	{
		// coming from the main menu (UI-only input): give the game back the keyboard and mouse
		GFOVTimer = 0.f;
		ParkourAudio::StartMusic(this, TEXT("MUS_Game"), 0.45f);
		PC->SetPause(false);
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;

		// restore the player's FPS limit (the main menu caps it at 60)
		if (IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			const UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			MaxFPS->Set(GUS ? GUS->GetFrameRateLimit() : 0.f, ECVF_SetByGameSetting);
		}

		HUDWidget = SNew(SParkourHUD).PlayerController(TWeakObjectPtr<APlayerController>(PC));
		HUDWidget->SetVisibility(EVisibility::HitTestInvisible);
		Viewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), 0);
	}
}

void AParkourHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Viewport)
	{
		if (HUDWidget.IsValid())
		{
			Viewport->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
		}
		if (PauseWidget.IsValid())
		{
			Viewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
		}
	}
	HUDWidget.Reset();
	PauseWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void AParkourHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	// settings that need the pawn / the input system
	if (UParkourSettings* Settings = UParkourSettings::Get(this))
	{
		if (!bBindingsApplied)
		{
			bBindingsApplied = Settings->ApplyInputBindings(PC);
		}
		GFOVTimer -= DeltaSeconds;
		if (GFOVTimer <= 0.f)
		{
			GFOVTimer = 0.25f;
			Settings->ApplyFOV(PC);
		}
	}

	// pause: Escape (packaged build), P (also works in the editor where Escape stops PIE), gamepad Start
	if (!PauseWidget.IsValid()
		&& (PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::P) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)))
	{
		OpenPauseMenu();
	}
}

void AParkourHUD::OpenPauseMenu()
{
	APlayerController* PC = GetOwningPlayerController();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!PC || !Viewport || PauseWidget.IsValid())
	{
		return;
	}

	PauseWidget = SNew(SParkourMenu)
		.Mode(EParkourMenuMode::Pause)
		.PlayerController(TWeakObjectPtr<APlayerController>(PC))
		.OnClose(FSimpleDelegate::CreateUObject(this, &AParkourHUD::ClosePauseMenu));
	Viewport->AddViewportWidgetContent(PauseWidget.ToSharedRef(), 100);

	UGameplayStatics::SetGamePaused(this, true);
	ParkourAudio::Play2D(this, TEXT("SFX_UI_Open"), 0.7f);
	ParkourAudio::SetMusicLevel(0.35f, 0.4f); // music keeps playing, quieter
	PC->SetShowMouseCursor(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PauseWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
}

void AParkourHUD::ClosePauseMenu()
{
	APlayerController* PC = GetOwningPlayerController();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && PauseWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
	}
	PauseWidget.Reset();

	UGameplayStatics::SetGamePaused(this, false);
	ParkourAudio::Play2D(this, TEXT("SFX_UI_Back"), 0.6f);
	ParkourAudio::SetMusicLevel(1.f, 0.5f);
	if (PC)
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
}
