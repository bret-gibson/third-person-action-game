#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Interfaces/TargetableInterface.h"
#include "Enemy.generated.h"

class USlashEnemyPerceptionProfile;
class ASoul;
class UStateTree;
class AEnemyAIController;
class UWidgetComponent;
class UHealthBarComponent;
class AWeapon;

/** Enemy character, driven by its AI controller's StateTree and targetable by the player's lock on */
UCLASS()
class SLASH_API AEnemy : public ABaseCharacter, public ITargetableInterface
{
	GENERATED_BODY()

public:
	AEnemy();

	//~ AActor overrides
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	                         AActor* DamageCauser) override;
	virtual void Destroyed() override;

	//~ APawn overrides
	virtual void PossessedBy(AController* NewController) override;

	//~ ABaseCharacter overrides
	virtual AActor* GetCombatTarget() const override;

	//~ ITargetableInterface overrides
	virtual void OnTargeted_Implementation() override;
	virtual void OnUntargeted_Implementation() override;
	virtual bool CanBeTargeted_Implementation() const override;

	/** Returns the next attack montage section for the Perform Attack task's Sequential mode and advances */
	int32 PickSequentialAttackSection(const int32 NumSections);

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	//~ ABaseCharacter overrides
	virtual void Die_Implementation() override;

	//~ IHitInterface overrides
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser) override;

	void SpawnSoul();

	/** StateTree the AI controller runs once it possesses this enemy */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|State Tree")
	TObjectPtr<UStateTree> StateTree;

private:
	void InitializeEnemy();
	void SpawnDefaultWeapon();
	void SetHealthBarVisibility(const bool bShouldShow);
	void HideHealthBar();
	void StartStateTree();
	void StopStateTree();
	void SetReticleVisibility(const bool bShouldShow);

	UPROPERTY(VisibleAnywhere, Category = "Widgets")
	TObjectPtr<UHealthBarComponent> HealthBarWidget;

	UPROPERTY(VisibleAnywhere, Category = "Widgets")
	TObjectPtr<UWidgetComponent> ReticleWidget;

	/** Seconds the health bar stays on screen after the last hit */
	UPROPERTY(EditAnywhere, Category = "Widgets", meta = (ClampMin = "0"))
	float HealthBarDisplayTime = 5.f;

	FTimerHandle HealthBarTimerHandle;

	bool bIsShowingHealthBar = false;

	bool bIsShowingReticle = false;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<AWeapon> WeaponClass;

	UPROPERTY()
	TObjectPtr<AEnemyAIController> EnemyController;

	/** Kept on the enemy because StateTree task instance data is reset every time its state is entered */
	int32 NextAttackSection = 0;

	/** Seconds the body stays after death before it's destroyed */
	UPROPERTY(EditAnywhere, Category = "AI|Death", meta = (ClampMin = "0"))
	float DeathLifespan = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Loot")
	TSubclassOf<ASoul> SoulClass;

	/** How many souls the dropped soul is worth */
	UPROPERTY(EditAnywhere, Category = "AI|Loot", meta = (ClampMin = "0"))
	int32 SoulsDropped = 5;

	/** Height above the enemy's location to spawn the soul, in cm */
	UPROPERTY(EditAnywhere, Category = "AI|Loot")
	float SoulSpawnZOffset = 125.f;

	/** Sight and memory settings the AI controller applies on possess. Without one, the class defaults apply. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Perception",
		meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USlashEnemyPerceptionProfile> PerceptionProfile;

	// Tuning values below are read by StateTree task bindings in ST_Enemy_Default - no C++ reads them directly.
	// AllowPrivateAccess for the StateTree binding picker.
	/** How close the player must be for the enemy to attack, in cm */
	UPROPERTY(EditAnywhere, Category = "AI|Combat", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float AttackRange = 150.f;

	/** How close a move has to get to count as arrived, in cm */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float MoveToAcceptanceRadius = 50.f;

	/** Seconds to wait between patrol moves */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float PatrolWaitDuration = 5.f;

	/** Random seconds added to or taken off PatrolWaitDuration */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float PatrolWaitDurationDeviation = 1.5f;

	/** How far from where it's standing the enemy picks its next patrol point, in cm */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float PatrolRadius = 1000.f;

	/** Seconds to wait between attacks */
	UPROPERTY(EditAnywhere, Category = "AI|Combat", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float AttackWaitDuration = 0.25f;

	/** Random seconds added to or taken off AttackWaitDuration */
	UPROPERTY(EditAnywhere, Category = "AI|Combat", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float AttackWaitDurationDeviation = 0.f;

	// Tuning values below are read by StateTree task bindings in ST_Enemy_Default (and C++).
	// AllowPrivateAccess for the StateTree binding picker.
	/** Walk speed while patrolling, in cm/s */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float BaseMaxWalkSpeed = 125.f;

	/** Walk speed while chasing, in cm/s */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (ClampMin = "0", AllowPrivateAccess = "true"))
	float ChasingMaxWalkSpeed = 300.f;

	/** Stands still until it first notices a target, then fights and patrols like any other enemy */
	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (AllowPrivateAccess = "true"))
	bool bStartsIdle = false;

public:
	FORCEINLINE float GetSoulSpawnZOffset() const { return SoulSpawnZOffset; }

	FORCEINLINE const USlashEnemyPerceptionProfile* GetPerceptionProfile() const { return PerceptionProfile; }
};
