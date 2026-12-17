// Main menu level: game mode, player controller and the slowly orbiting background camera.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "ParkourMenu.generated.h"

class SWidget;

/** Camera that slowly orbits a point: place one in the menu level */
UCLASS()
class SANDWALKER_API AParkourMenuCamera : public ACameraActor
{
	GENERATED_BODY()

public:

	AParkourMenuCamera();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	FVector OrbitCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	float Radius = 2200.f;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	float Height = 450.f;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	float LookAtHeight = 250.f;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	float DegreesPerSecond = 5.f;

	UPROPERTY(EditAnywhere, Category = "Menu Camera")
	float StartAngle = 200.f;

private:

	float Angle = 0.f;
	void UpdateTransform();
};

UCLASS()
class SANDWALKER_API AParkourMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	TSharedPtr<SWidget> MenuWidget;
};

UCLASS()
class SANDWALKER_API AParkourMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	AParkourMenuGameMode();
};
