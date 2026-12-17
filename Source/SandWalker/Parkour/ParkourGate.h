// A barrier that retracts once the banked score reaches RequiredScore.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ParkourGate.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Place it where a zone must be locked. Actor origin = bottom centre of the wall.
 * The wall's thin axis is Y (labels are on the +Y / -Y faces): rotate the actor in yaw to orient it.
 * Several gates can share the same RequiredScore (they open together).
 */
UCLASS()
class SANDWALKER_API AParkourGate : public AActor
{
	GENERATED_BODY()

public:

	AParkourGate();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Parkour")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Parkour")
	TObjectPtr<UStaticMeshComponent> Barrier;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Parkour")
	TObjectPtr<UTextRenderComponent> LabelFront;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Parkour")
	TObjectPtr<UTextRenderComponent> LabelBack;

	/** Banked points needed to open the gate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	int32 RequiredScore = 1000;

	/** Shown on the sign and the HUD ("Next: <GateName>"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	FString GateName = TEXT("Next Zone");

	/** Width (X), thickness (Y), height (Z) in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	FVector BarrierSize = FVector(800.f, 40.f, 600.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour")
	float OpenDuration = 2.0f;

	UFUNCTION(BlueprintPure, Category="Parkour")
	bool IsUnlocked() const { return bUnlocked; }

	int32 GetRequiredScore() const { return RequiredScore; }
	const FString& GetGateName() const { return GateName; }

private:

	UFUNCTION()
	void HandleScoreChanged(int32 NewScore);

	void Unlock(bool bInstant);
	void ApplyHeight(float Height);
	void UpdateLabels();

	bool bUnlocked = false;
	bool bOpening = false;
	float OpenAlpha = 0.f;
};
