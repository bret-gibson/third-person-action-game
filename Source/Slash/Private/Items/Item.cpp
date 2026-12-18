#include "Items/Item.h"

#include "Interfaces/PickupInterface.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

AItem::AItem()
{
	PrimaryActorTick.bCanEverTick = true;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMeshComponent"));
	ItemMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(ItemMesh);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(GetRootComponent());

	ItemEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ItemEffect"));
	ItemEffect->SetupAttachment(GetRootComponent());
}

void AItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float PreviousSin = TransformedSin();
	RunningTime += DeltaTime;

	if (ItemState == EItemState::Hovering)
	{
		// Move by how much the wave changed this frame so the bob height doesn't depend on frame rate.
		// Using an offset so subclass movement isn't overwritten.
		AddActorWorldOffset(FVector(0.f, 0.f, TransformedSin() - PreviousSin));
	}
}

void AItem::BeginPlay()
{
	Super::BeginPlay();

	if (ItemState != EItemState::Equipped)
	{
		ApplyInitialSpawnZOffset(GetActorLocation());
	}

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &AItem::HandleSphereBeginOverlap);
	Sphere->OnComponentEndOverlap.AddDynamic(this, &AItem::HandleSphereEndOverlap);
}

float AItem::TransformedSin() const
{
	return Amplitude * FMath::Sin(RunningTime * TimeConstant);
}

void AItem::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                     UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                     const FHitResult& SweepResult)
{
	if (IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor))
	{
		PickupInterface->SetOverlappingItem(this);
	}
}

void AItem::HandleSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor))
	{
		PickupInterface->ClearOverlappingItem(this);
	}
}

void AItem::SpawnPickupSystem() const
{
	if (IsValid(PickupEffect))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, PickupEffect, GetActorLocation());
	}
}

void AItem::SpawnPickupSound() const
{
	if (IsValid(PickupSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}
}

void AItem::ApplyInitialSpawnZOffset(const FVector& StartLocation)
{
	SetActorLocation(StartLocation + FVector(0.f, 0.f, GroundClearance));
}
