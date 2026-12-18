#include "Items/Pickups/Soul.h"

#include "Enemy/Enemy.h"
#include "Interfaces/PickupInterface.h"

#include "Kismet/KismetSystemLibrary.h"

void ASoul::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bHasLanded)
	{
		return;
	}

	if (const FVector CurrentLocation = GetActorLocation(); CurrentLocation.Z > DesiredZ)
	{
		// Clamp so the last step doesn't go below DesiredZ
		const double NewDesiredZ = FMath::Max(CurrentLocation.Z - DriftSpeed * DeltaTime, DesiredZ);
		const FVector DeltaLocation = FVector(0.f, 0.f, NewDesiredZ - CurrentLocation.Z);
		AddActorWorldOffset(DeltaLocation);
	}
	else
	{
		// Landed, so turn the hover bob back on
		bHasLanded = true;
		Amplitude = SavedAmplitude;
	}
}

void ASoul::BeginPlay()
{
	Super::BeginPlay();

	// No hover bob while falling. Amplitude is saved so Tick can turn it back on after landing.
	SavedAmplitude = Amplitude;
	Amplitude = 0.f;

	const FVector StartLocation = GetActorLocation();
	const FVector EndLocation = StartLocation - FVector(0.f, 0.f, GroundTraceDistance);

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	// ConvertToObjectType does a lookup, but it's clearer than the raw ObjectTypeQuery1 (WorldStatic with the
	// default object channels)
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(GetOwner());

	FHitResult HitResult;

	const bool bHit = UKismetSystemLibrary::LineTraceSingleForObjects(
		this,
		StartLocation,
		EndLocation,
		ObjectTypes,
		false,
		ActorsToIgnore,
		bShowGroundTraceDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None,
		HitResult,
		true
	);

	if (bHit)
	{
		// Rest at the same height above the ground as other items
		DesiredZ = HitResult.ImpactPoint.Z + GroundClearance;
	}
	else
	{
		// Still fall when the trace misses so the soul can be picked up. Fall by the height the enemy spawned it
		// at, or by MissedTraceDropDistance if there's no enemy owner.
		float DropDistance = MissedTraceDropDistance;
		if (const AEnemy* Enemy = Cast<AEnemy>(GetOwner()); IsValid(Enemy))
		{
			DropDistance = Enemy->GetSoulSpawnZOffset();
		}

		DesiredZ = StartLocation.Z - DropDistance;
	}
}

void ASoul::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                     UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                     const FHitResult& SweepResult)
{
	if (IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor))
	{
		PickupInterface->AddSouls(Souls);
		SpawnPickupSystem();
		SpawnPickupSound();

		Destroy();
	}
}
