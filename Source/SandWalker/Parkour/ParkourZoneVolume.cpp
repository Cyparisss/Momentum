#include "ParkourZoneVolume.h"
#include "ParkourScoreSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AParkourZoneVolume::AParkourZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(500.f, 500.f, 300.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision); // pure data, queried by the subsystem
	Box->SetHiddenInGame(true);
	Box->ShapeColor = FColor(80, 200, 255);
}

void AParkourZoneVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		if (UParkourScoreSubsystem* Sub = World->GetSubsystem<UParkourScoreSubsystem>())
		{
			Sub->RegisterZone(this);
		}
	}
}

bool AParkourZoneVolume::ContainsPoint(const FVector& WorldPoint) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(WorldPoint);
	const FVector E = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= E.X && FMath::Abs(Local.Y) <= E.Y && FMath::Abs(Local.Z) <= E.Z;
}
