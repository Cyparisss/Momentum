// Named area of the level (shown on the HUD). Axis/rotation aware box.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ParkourZoneVolume.generated.h"

class UBoxComponent;

UCLASS()
class SANDWALKER_API AParkourZoneVolume : public AActor
{
	GENERATED_BODY()

public:

	AParkourZoneVolume();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Parkour")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	FString ZoneName = TEXT("Zone");

	/** When zones overlap, the highest priority wins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	int32 Priority = 0;

	bool ContainsPoint(const FVector& WorldPoint) const;
	const FString& GetZoneName() const { return ZoneName; }
	int32 GetPriority() const { return Priority; }
};
