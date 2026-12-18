#include "Characters/BaseCharacter.h"

#include "Components/AttributeComponent.h"
#include "Items/Weapons/Weapon.h"
#include "SlashCollisionProfiles.h"
#include "SlashLogCategories.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	Attributes = CreateDefaultSubobject<UAttributeComponent>(TEXT("Attributes"));

	GetCharacterMovement()->SetWalkableFloorAngle(50.f);

	// Profile first - the camera response would be overwritten after the profile is applied
	GetCapsuleComponent()->SetCollisionProfileName(SlashCollisionProfile::PawnCapsuleDefault);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

float ABaseCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                 AController* EventInstigator, AActor* DamageCauser)
{
	HandleDamage(DamageAmount);

	const AActor* Attacker = IsValid(EventInstigator) ? EventInstigator->GetPawn() : DamageCauser;

	UE_LOG(LogSlash, Verbose, TEXT("ABaseCharacter: %s took %.0f damage from %s, %.0f%% health left"), *GetName(),
	       DamageAmount, *GetNameSafe(Attacker), Attributes->GetHealthPercent() * 100.f);

	return DamageAmount;
}

FGenericTeamId ABaseCharacter::GetGenericTeamId() const
{
	return FGenericTeamId(static_cast<uint8>(Team));
}

void ABaseCharacter::GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const
{
	TagContainer = GameplayTags;
}

bool ABaseCharacter::IsAlive() const
{
	return Attributes->IsAlive();
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	// A broken Blueprint should stop here rather than crash somewhere later
	checkf(IsValid(Attributes), TEXT("ABaseCharacter: %s has no Attributes component"), *GetClass()->GetName());
	checkf(IsValid(GetMesh()), TEXT("ABaseCharacter: %s has no Mesh component"), *GetClass()->GetName());
}

void ABaseCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser)
{
	// The death and hit react montages can interrupt an attack before its notify turns weapon collision off
	if (!IsAlive())
	{
		SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

		// Run the death sequence only once. Die turns off collision, but this guard shouldn't rely on that.
		if (!bHasDied)
		{
			bHasDied = true;
			Die();
		}
	}
	else if (IsValid(HitCauser) && GetWorld()->GetTimeSeconds() >= HitReactCooldownEndTime)
	{
		SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

		// Use the HitCauser location, not the impact point - the react should face where the attack came from
		DirectionalHitReact(HitCauser->GetActorLocation());
		HitReactCooldownEndTime = GetWorld()->GetTimeSeconds() + HitReactCooldown;
	}

	PlayHitSound(ImpactPoint);
	SpawnHitParticles(ImpactPoint);
}

void ABaseCharacter::Die_Implementation()
{
	UE_LOG(LogSlash, Verbose, TEXT("ABaseCharacter: %s died"), *GetName());

	PlayDeathMontage();
	DisableCapsuleCollision();
	// Ragdolling enemies will need to re-enable mesh collision as PhysicsOnly after calling this
	DisableMeshCollision();
}

bool ABaseCharacter::IsHitReactPlaying() const
{
	const UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	return IsValid(HitReactMontage) && IsValid(AnimInstance) && AnimInstance->Montage_IsPlaying(HitReactMontage);
}

void ABaseCharacter::DirectionalHitReact(const FVector& HitCauserLocation) const
{
	const FVector Forward = GetActorForwardVector();

	// Flatten so the angle ignores height differences
	const FVector ToHit = (HitCauserLocation - GetActorLocation()).GetSafeNormal2D();

	// Both are unit vectors, so the dot product is the cosine of the angle between them
	const double CosTheta = FVector::DotProduct(Forward, ToHit);
	double Theta = FMath::Acos(CosTheta);
	Theta = FMath::RadiansToDegrees(Theta);

	// Acos only gives 0 to 180 degrees. The cross product points down when the hit came from the left,
	// so make the angle negative for left and keep it positive for right.
	const FVector CrossProduct = FVector::CrossProduct(Forward, ToHit);
	if (CrossProduct.Z < 0)
	{
		Theta *= -1.f;
	}

	FName Section(TEXT("FromBack"));

	if (Theta >= -45.f && Theta < 45.f)
	{
		Section = FName(TEXT("FromFront"));
	}
	else if (Theta >= -135.f && Theta < -45.f)
	{
		Section = FName(TEXT("FromLeft"));
	}
	else if (Theta >= 45.f && Theta < 135.f)
	{
		Section = FName(TEXT("FromRight"));
	}

	PlayHitReactMontage(Section);
}

void ABaseCharacter::HandleDamage(const float DamageAmount)
{
	Attributes->ReceiveDamage(DamageAmount);
}

void ABaseCharacter::PlayHitSound(const FVector& ImpactPoint) const
{
	if (IsValid(HitSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, ImpactPoint);
	}
}

void ABaseCharacter::SpawnHitParticles(const FVector& ImpactPoint) const
{
	if (IsValid(HitParticles))
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, HitParticles, ImpactPoint);
	}
}

void ABaseCharacter::DisableCapsuleCollision()
{
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABaseCharacter::DisableMeshCollision()
{
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABaseCharacter::AttackEnd()
{
}

void ABaseCharacter::DodgeEnd()
{
}

void ABaseCharacter::SetWeaponCollisionEnabled(const ECollisionEnabled::Type CollisionEnabled)
{
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->SetWeaponBoxCollisionEnabled(CollisionEnabled);
	}
}

bool ABaseCharacter::TryPlayAttackMontage() const
{
	UAnimMontage* AttackMontage = GetAttackMontage();
	if (!IsValid(AttackMontage))
	{
		UE_LOG(LogSlash, Error, TEXT("ABaseCharacter: %s has no attack montage on the character or its weapon"),
		       *GetName());
		return false;
	}

	return TryPlayMontageAtRandomSection(GetMesh()->GetAnimInstance(), AttackMontage);
}

void ABaseCharacter::PlayHitReactMontage(const FName& SectionName) const
{
	if (!IsValid(HitReactMontage))
	{
		UE_LOG(LogSlash, Error, TEXT("ABaseCharacter: %s has no HitReactMontage set"), *GetName());
		return;
	}

	TryPlayMontageSection(HitReactMontage, SectionName);
}

void ABaseCharacter::PlayDeathMontage() const
{
	if (!IsValid(DeathMontage))
	{
		UE_LOG(LogSlash, Error, TEXT("ABaseCharacter: %s has no DeathMontage set"), *GetName());
		return;
	}

	TryPlayMontageAtRandomSection(GetMesh()->GetAnimInstance(), DeathMontage);
}

bool ABaseCharacter::TryPlayDodgeMontage()
{
	if (!IsValid(DodgeMontage))
	{
		UE_LOG(LogSlash, Error, TEXT("ABaseCharacter: %s has no DodgeMontage set"), *GetName());
		return false;
	}

	return TryPlayMontageSection(DodgeMontage, FName(TEXT("Default")),
	                             FOnMontageEnded::CreateUObject(this, &ABaseCharacter::HandleDodgeMontageEnded));
}

bool ABaseCharacter::TryPlayMontageSection(UAnimMontage* Montage, const FName& SectionName,
                                           FOnMontageEnded OnEnded) const
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	// Montage_Play returns 0 if the montage fails to play
	if (!IsValid(AnimInstance) || !IsValid(Montage) || !AnimInstance->Montage_Play(Montage))
	{
		return false;
	}

	AnimInstance->Montage_JumpToSection(SectionName, Montage);

	if (OnEnded.IsBound())
	{
		AnimInstance->Montage_SetEndDelegate(OnEnded, Montage);
	}

	return true;
}

bool ABaseCharacter::TryPlayMontageAtRandomSection(UAnimInstance* AnimInstance, UAnimMontage* MontageToPlay)
{
	if (!IsValid(AnimInstance) || !IsValid(MontageToPlay) || !AnimInstance->Montage_Play(MontageToPlay))
	{
		return false;
	}

	if (const int32 NumSections = MontageToPlay->CompositeSections.Num(); NumSections > 0)
	{
		const int32 Selection = FMath::RandRange(0, NumSections - 1);
		const FName SectionName = MontageToPlay->CompositeSections[Selection].SectionName;
		AnimInstance->Montage_JumpToSection(SectionName, MontageToPlay);
	}

	return true;
}

void ABaseCharacter::HandleDodgeMontageEnded(UAnimMontage* /*Montage*/, bool /*bInterrupted*/)
{
	const UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	// If a newer dodge interrupted this one, it owns the tag now, so leave it
	if (IsValid(AnimInstance) && AnimInstance->Montage_IsPlaying(DodgeMontage))
	{
		return;
	}

	RemoveGameplayTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Combat.State.Dodging"))));
}

UAnimMontage* ABaseCharacter::GetAttackMontage() const
{
	if (IsValid(AttackMontageOverride))
	{
		return AttackMontageOverride;
	}

	return IsValid(EquippedWeapon) ? EquippedWeapon->GetAttackMontage() : nullptr;
}

void ABaseCharacter::AddGameplayTag(const FGameplayTag Tag)
{
	GameplayTags.AddTag(Tag);
}

void ABaseCharacter::RemoveGameplayTag(const FGameplayTag Tag)
{
	GameplayTags.RemoveTag(Tag);
}

AActor* ABaseCharacter::GetCombatTarget() const
{
	return nullptr;
}
