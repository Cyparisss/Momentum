#include "ParkourMenu.h"
#include "ParkourMenuWidget.h"
#include "ParkourSettings.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Camera/CameraComponent.h"
#include "Widgets/SWidget.h"
#include "HAL/IConsoleManager.h"
#include "ParkourAudio.h"

// ---------------------------------------------------------------- camera

AParkourMenuCamera::AParkourMenuCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	if (UCameraComponent* Cam = GetCameraComponent())
	{
		Cam->bConstrainAspectRatio = false;
		Cam->FieldOfView = 60.f;
	}
}

void AParkourMenuCamera::UpdateTransform()
{
	const float Rad = FMath::DegreesToRadians(Angle);
	const FVector Pos = OrbitCenter + FVector(FMath::Cos(Rad) * Radius, FMath::Sin(Rad) * Radius, Height);
	const FVector Target = OrbitCenter + FVector(0.f, 0.f, LookAtHeight);
	SetActorLocationAndRotation(Pos, (Target - Pos).Rotation());
}

void AParkourMenuCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Angle == 0.f)
	{
		Angle = StartAngle;
	}
	Angle = FMath::Fmod(Angle + DegreesPerSecond * DeltaSeconds, 360.f);
	UpdateTransform();
}

// ---------------------------------------------------------------- player controller

void AParkourMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!IsLocalController() || !Viewport)
	{
		return;
	}

	for (TActorIterator<AParkourMenuCamera> It(GetWorld()); It; ++It)
	{
		SetViewTarget(*It);
		break;
	}

	MenuWidget = SNew(SParkourMenu)
		.Mode(EParkourMenuMode::MainMenu)
		.PlayerController(TWeakObjectPtr<APlayerController>(this));
	Viewport->AddViewportWidgetContent(MenuWidget.ToSharedRef(), 10);

	SetShowMouseCursor(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MenuWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	ParkourAudio::StartMusic(this, TEXT("MUS_Menu"), 0.5f);

	// the menu is a static scene: no need to burn CPU/GPU above 60 FPS here (the game restores the player's limit)
	if (IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFPS->Set(60.f, ECVF_SetByGameSetting);
	}
}

void AParkourMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && MenuWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	MenuWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- game mode

AParkourMenuGameMode::AParkourMenuGameMode()
{
	PlayerControllerClass = AParkourMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}
