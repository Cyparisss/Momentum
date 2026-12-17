#include "ParkourGate.h"
#include "ParkourScoreSubsystem.h"
#include "ParkourAudio.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AParkourGate::AParkourGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Barrier = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Barrier"));
	Barrier->SetupAttachment(Root);
	Barrier->SetCollisionProfileName(TEXT("BlockAll"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Barrier->SetStaticMesh(CubeMesh.Object);
	}

	LabelFront = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelFront"));
	LabelBack = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelBack"));
	for (UTextRenderComponent* Label : { LabelFront.Get(), LabelBack.Get() })
	{
		Label->SetupAttachment(Root);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetWorldSize(70.f);
	}
}

void AParkourGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!bOpening && !bUnlocked)
	{
		ApplyHeight(BarrierSize.Z);
	}
	UpdateLabels();
}

void AParkourGate::ApplyHeight(float Height)
{
	Height = FMath::Max(Height, 1.f);
	Barrier->SetRelativeScale3D(FVector(BarrierSize.X / 100.f, BarrierSize.Y / 100.f, Height / 100.f));
	Barrier->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));

	const float Y = BarrierSize.Y * 0.5f + 3.f;
	const float Z = Height * 0.55f;
	LabelFront->SetRelativeLocationAndRotation(FVector(0.f, -Y, Z), FRotator(0.f, -90.f, 0.f));
	LabelBack->SetRelativeLocationAndRotation(FVector(0.f, Y, Z), FRotator(0.f, 90.f, 0.f));
	const float TextSize = FMath::Clamp(BarrierSize.Z * 0.12f, 30.f, 120.f);
	LabelFront->SetWorldSize(TextSize);
	LabelBack->SetWorldSize(TextSize);
}

void AParkourGate::UpdateLabels()
{
	const FString Pts = FText::AsNumber(RequiredScore).ToString();
	const FString Txt = bUnlocked
		? FString::Printf(TEXT("%s\nOPEN"), *GateName)
		: FString::Printf(TEXT("LOCKED\n%s\n%s PTS"), *GateName, *Pts);
	const FColor Col = bUnlocked ? FColor(80, 255, 120) : FColor(255, 110, 60);
	for (UTextRenderComponent* Label : { LabelFront.Get(), LabelBack.Get() })
	{
		Label->SetText(FText::FromString(Txt));
		Label->SetTextRenderColor(Col);
	}
}

void AParkourGate::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (UParkourScoreSubsystem* Sub = World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr)
	{
		Sub->RegisterGate(this);
		Sub->OnScoreChanged.AddDynamic(this, &AParkourGate::HandleScoreChanged);
		if (Sub->GetBankedScore() >= RequiredScore)
		{
			Unlock(true);
		}
	}
}

void AParkourGate::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UWorld* World = GetWorld();
	if (UParkourScoreSubsystem* Sub = World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr)
	{
		Sub->OnScoreChanged.RemoveDynamic(this, &AParkourGate::HandleScoreChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AParkourGate::HandleScoreChanged(int32 NewScore)
{
	if (!bUnlocked && NewScore >= RequiredScore)
	{
		Unlock(false);
	}
}

void AParkourGate::Unlock(bool bInstant)
{
	bUnlocked = true;
	UpdateLabels();

	if (bInstant)
	{
		ApplyHeight(1.f);
		Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Barrier->SetVisibility(false);
		LabelFront->SetVisibility(false);
		LabelBack->SetVisibility(false);
		return;
	}

	bOpening = true;
	OpenAlpha = 0.f;
	SetActorTickEnabled(true);

	UWorld* World = GetWorld();
	if (UParkourScoreSubsystem* Sub = World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr)
	{
		Sub->ShowBanner(FString::Printf(TEXT("ZONE UNLOCKED: %s"), *GateName), 3.5f, FLinearColor(0.3f, 1.f, 0.45f, 1.f));
		ParkourAudio::Play2D(World, TEXT("SFX_Unlock"), 0.9f);
	}
}

void AParkourGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bOpening)
	{
		return;
	}

	OpenAlpha = FMath::Min(1.f, OpenAlpha + DeltaTime / FMath::Max(OpenDuration, 0.01f));
	const float S = FMath::InterpEaseInOut(0.f, 1.f, OpenAlpha, 2.f);
	ApplyHeight(BarrierSize.Z * (1.f - S)); // the wall sinks into the ground

	if (OpenAlpha >= 1.f)
	{
		bOpening = false;
		Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Barrier->SetVisibility(false);
		LabelFront->SetVisibility(false);
		LabelBack->SetVisibility(false);
		SetActorTickEnabled(false);
	}
}
