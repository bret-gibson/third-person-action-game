#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/HitInterface.h"
#include "SlashTeams.h"
#include "GameplayTagAssetInterface.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "BaseCharacter.generated.h"

class UAttributeComponent;
class AWeapon;
class UAnimInstance;
class UAnimMontage;
class USoundBase;
class UParticleSystem;

/** Shared base for characters: attributes, getting hit and dying, montages, team and gameplay tags */
UCLASS()
class SLASH_API ABaseCharacter : public ACharacter, public IHitInterface, public IGenericTeamAgentInterface,
                                 public IGameplayTagAssetInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter();

	//~ AActor overrides
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	                         AActor* DamageCauser) override;

	//~ IGenericTeamAgentInterface overrides
	virtual FGenericTeamId GetGenericTeamId() const override;

	//~ IGameplayTagAssetInterface overrides
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override;

	bool IsAlive() const;
	bool IsHitReactPlaying() const;

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	//~ IHitInterface overrides
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser) override;

	/** Plays the death montage and turns off collision. Overrides should call the parent version. */
	UFUNCTION(BlueprintNativeEvent, Category = "Combat")
	void Die();

	void DirectionalHitReact(const FVector& HitCauserLocation) const;
	virtual void HandleDamage(const float DamageAmount);
	void PlayHitSound(const FVector& ImpactPoint) const;
	void SpawnHitParticles(const FVector& ImpactPoint) const;
	void DisableCapsuleCollision();
	void DisableMeshCollision();

	/** Called from Anim Blueprints when an attack montage finishes. Empty by default - override where needed */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual void AttackEnd();

	/** Called from Anim Blueprints when a dodge montage finishes. Empty by default - override where needed */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual void DodgeEnd();

	/** Turns the weapon's hit box on or off, and clears its hit list so the next swing can hit the same actors */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetWeaponCollisionEnabled(const ECollisionEnabled::Type CollisionEnabled);

	bool TryPlayAttackMontage() const;
	void PlayHitReactMontage(const FName& SectionName) const;
	void PlayDeathMontage() const;
	bool TryPlayDodgeMontage();

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<AWeapon> EquippedWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAttributeComponent> Attributes;

	/** Hand socket on the mesh that the equipped weapon attaches to */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FName MainWeaponSocketName = TEXT("MainWeaponSocket");

	/** How far from the target an attack's motion warping stops, in cm */
	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float WarpTargetDistance = 75.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tags")
	FGameplayTagContainer GameplayTags;

	/** Reported to AI perception through GetGenericTeamId, which decides who enemies treat as hostile */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team")
	ESlashTeam Team = ESlashTeam::Neutral;

	/** Set when GetHit calls Die to prevent a later hit from running the death sequence again */
	bool bHasDied = false;

	/** Seconds after a hit react before another hit can play one (hits still do damage). 0 = every hit reacts */
	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float HitReactCooldown = 0.f;

	/** World time when HitReactCooldown runs out */
	double HitReactCooldownEndTime = 0.0;

private:
	bool TryPlayMontageSection(UAnimMontage* Montage, const FName& SectionName,
	                           FOnMontageEnded OnEnded = FOnMontageEnded()) const;
	static bool TryPlayMontageAtRandomSection(UAnimInstance* AnimInstance, UAnimMontage* MontageToPlay);

	/**
	 * Backup for the dodge notify state - removes the Dodging tag if the montage ends without the notify
	 * removing it
	 */
	void HandleDodgeMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> DodgeMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> AttackMontageOverride;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<USoundBase> HitSound;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UParticleSystem> HitParticles;

public:
	FORCEINLINE UAttributeComponent* GetAttributes() const { return Attributes; }

	UAnimMontage* GetAttackMontage() const;

	FORCEINLINE float GetWarpTargetDistance() const { return WarpTargetDistance; }

	UFUNCTION(BlueprintCallable, Category = "Tags")
	void AddGameplayTag(const FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Tags")
	void RemoveGameplayTag(const FGameplayTag Tag);

	/**
	 * The actor this character's attacks warp and turn toward, or nullptr. Characters capable of combat should
	 * override.
	 */
	virtual AActor* GetCombatTarget() const;
};
