#include "Items/Weapons/Weapon.h"

#include "Interfaces/HitInterface.h"
#include "SlashCollisionChannels.h"
#include "SlashCollisionProfiles.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/DamageType.h"
#include "GameplayTagAssetInterface.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraComponent.h"
#include "Sound/SoundBase.h"

AWeapon::AWeapon()
{
	WeaponBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Weapon Box"));
	WeaponBox->SetupAttachment(GetRootComponent());
	WeaponBox->SetCollisionProfileName(SlashCollisionProfile::WeaponBoxTrace);

	BoxTraceStart = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace Start"));
	BoxTraceStart->SetupAttachment(GetRootComponent());

	BoxTraceEnd = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace End"));
	BoxTraceEnd->SetupAttachment(GetRootComponent());
}

void AWeapon::Equip(USceneComponent* InParent, const FName& InSocketName, AActor* NewOwner, APawn* NewInstigator,
                    const bool bPlayEquipSound)
{
	ItemState = EItemState::Equipped;
	SetOwner(NewOwner);
	SetInstigator(NewInstigator);
	AttachMeshToSocket(InParent, InSocketName, AttachmentLocationOffset, AttachmentRotationOffset);

	// An equipped weapon shouldn't trigger pickup overlaps
	DisableSphereCollision();

	if (bPlayEquipSound)
	{
		PlayEquipSound();
	}

	DeactivateEmbers();

	SetActorTickEnabled(false);
}

void AWeapon::Drop(const FVector& DropLocation, const FRotator& DropRotation)
{
	const FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
	ItemMesh->DetachFromComponent(DetachRules);

	SetOwner(nullptr);
	SetInstigator(nullptr);

	ItemState = EItemState::Hovering;

	SetActorRotation(DropRotation);
	ApplyInitialSpawnZOffset(DropLocation);

	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);

	ItemEffect->Activate();

	SetActorTickEnabled(true);
}

void AWeapon::AttachMeshToSocket(USceneComponent* InParent, const FName& InSocketName, const FVector& LocationOffset,
                                 const FRotator& RotationOffset)
{
	const FAttachmentTransformRules TransformRules(EAttachmentRule::SnapToTarget, true);
	ItemMesh->AttachToComponent(InParent, TransformRules, InSocketName);

	if (!LocationOffset.IsZero())
	{
		SetActorRelativeLocation(LocationOffset);
	}

	if (!RotationOffset.IsZero())
	{
		SetActorRelativeRotation(RotationOffset);
	}
}

void AWeapon::SetWeaponBoxCollisionEnabled(const ECollisionEnabled::Type CollisionEnabled)
{
	// Clear before changing the collision - turning the box on checks for overlaps straight away. An actor hit
	// during SetCollisionEnabled needs to stay in IgnoreActors.
	IgnoreActors.Empty();
	WeaponBox->SetCollisionEnabled(CollisionEnabled);
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();

	WeaponBox->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::HandleBoxBeginOverlap);
}

void AWeapon::PlayEquipSound() const
{
	if (IsValid(EquipSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, EquipSound, GetActorLocation());
	}
}

void AWeapon::DisableSphereCollision() const
{
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWeapon::DeactivateEmbers() const
{
	ItemEffect->Deactivate();
}

void AWeapon::BoxTrace(FHitResult& BoxHit)
{
	const FVector Start = BoxTraceStart->GetComponentLocation();
	const FVector End = BoxTraceEnd->GetComponentLocation();

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	ActorsToIgnore.Add(GetOwner());

	for (AActor* Actor : IgnoreActors)
	{
		ActorsToIgnore.AddUnique(Actor);
	}

	UKismetSystemLibrary::BoxTraceSingle(
		this,
		Start,
		End,
		BoxTraceExtent,
		WeaponBox->GetComponentRotation(),
		UEngineTypes::ConvertToTraceType(SlashCollisionChannel::WeaponHit),
		false,
		ActorsToIgnore,
		bShowBoxTraceDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None,
		BoxHit,
		true
	);

	if (IsValid(BoxHit.GetActor()))
	{
		IgnoreActors.AddUnique(BoxHit.GetActor());
	}
}

bool AWeapon::IsFriendlyHit(const AActor* OtherActor) const
{
	if (!IsValid(GetOwner()) || !IsValid(OtherActor))
	{
		return true;
	}

	const ETeamAttitude::Type Attitude = FGenericTeamId::GetAttitude(GetOwner(), OtherActor);

	return Attitude == ETeamAttitude::Friendly;
}

bool AWeapon::IsHitActorDodging(const AActor* Actor) const
{
	const IGameplayTagAssetInterface* TagOwner = Cast<IGameplayTagAssetInterface>(Actor);
	return TagOwner && TagOwner->HasMatchingGameplayTag(
		FGameplayTag::RequestGameplayTag(FName(TEXT("Combat.State.Dodging"))));
}

bool AWeapon::CanHit(const AActor* Actor) const
{
	return IsValid(Actor) && Actor->Implements<UHitInterface>() && !IsFriendlyHit(Actor) && !IsHitActorDodging(Actor);
}

void AWeapon::HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                    const FHitResult& SweepResult)
{
	if (!CanHit(OtherActor))
	{
		return;
	}

	FHitResult BoxHit;
	BoxTrace(BoxHit);

	// The trace can hit a different actor than the one that started the overlap (the floor, or a dodging or friendly
	// actor in the way) - check the actual hit too
	AActor* BoxHitActor = BoxHit.GetActor();
	if (!IsValid(BoxHitActor) || !CanHit(BoxHitActor))
	{
		return;
	}

	UGameplayStatics::ApplyDamage(
		BoxHitActor,
		Damage,
		GetInstigatorController(),
		this,
		UDamageType::StaticClass());

	IHitInterface::Execute_GetHit(BoxHitActor, BoxHit.ImpactPoint, GetOwner());

	CreateFields(BoxHit.ImpactPoint);
}
