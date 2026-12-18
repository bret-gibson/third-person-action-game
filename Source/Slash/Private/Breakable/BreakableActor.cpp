#include "Breakable/BreakableActor.h"

#include "Items/Pickups/Treasure.h"
#include "SlashCollisionProfiles.h"

#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ABreakableActor::ABreakableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	GeometryCollection = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("GeometryCollection"));
	SetRootComponent(GeometryCollection);
	GeometryCollection->SetGenerateOverlapEvents(true);

	GeometryCollection->SetCollisionProfileName(SlashCollisionProfile::DestructibleBase);
}

void ABreakableActor::GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser)
{
	if (bIsBroken)
	{
		return;
	}

	bIsBroken = true;

	if (IsValid(BreakSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, BreakSound, ImpactPoint);
	}

	if (!TreasureClasses.IsEmpty())
	{
		const int32 Selection = FMath::RandRange(0, TreasureClasses.Num() - 1);

		GetWorld()->SpawnActor<ATreasure>(TreasureClasses[Selection], GetActorLocation(), GetActorRotation());
	}
}
