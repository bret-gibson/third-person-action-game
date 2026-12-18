#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class USlashEnemyPerceptionProfile;
class USlashStateTreeAIComponent;
class AEnemy;
struct FAIStimulus;
class ASlashCharacter;

// Perception events the controller broadcasts to the StateTree's perception evaluator
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStimulusDetectedSignature, AActor*, Actor, const FAIStimulus&,
                                             Stimulus);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStimulusForgottenSignature, AActor*, Actor);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAcquiredTargetChangedSignature);

/** Enemy AI controller that runs the enemy's StateTree and perception, and owns the target the StateTree reacts to */
UCLASS(meta = (DisplayName = "Enemy AI Controller"))
class SLASH_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	//~ IGenericTeamAgentInterface overrides
	/** Hostile to the player team and friendly to enemies, which is what limits perception to the player */
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;

	/** Sets the target this enemy is engaged with, and broadcasts OnAcquiredTargetChanged if it changed */
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	void SetAcquiredTarget(AActor* NewTarget);

	/**
	 * Reports damage to the perception system so the enemy senses who hit it
	 * @param InstigatorActor Who caused the damage. If null, the event is placed at the damaged actor.
	 */
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	void ReportDamageEvent(AActor* DamagedActor, AActor* InstigatorActor, const float DamageAmount) const;

	UPROPERTY(BlueprintAssignable, Category = "AI|Events")
	FOnStimulusDetectedSignature OnDamageStimulusDetected;

	UPROPERTY(BlueprintAssignable, Category = "AI|Events")
	FOnStimulusDetectedSignature OnSightStimulusDetected;

	/** Fires when the enemy gives up on a target it lost (see StartLoseTargetTimer) */
	UPROPERTY(BlueprintAssignable, Category = "AI|Events")
	FOnStimulusForgottenSignature OnStimulusForgotten;

	UPROPERTY(BlueprintAssignable, Category = "AI|Events")
	FOnAcquiredTargetChangedSignature OnAcquiredTargetChanged;

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	//~ AController overrides
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	FTimerHandle LoseTargetTimerHandle;

	/** Removes the actor from this enemy's perception memory */
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	void ForgetPerceptionActor(AActor* ActorToForget);

	/**
	 * Returns the actors this enemy can currently see. No filter here, the sight config's DetectionByAffiliation
	 * already decides who can be seen (set by the perception profile - hostiles only by default).
	 */
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	TArray<AActor*> GetAllSeenActors() const;

	// AllowPrivateAccess for the StateTree binding picker
	/** The actor this enemy is engaged with. Only changed through SetAcquiredTarget, so every change is broadcast */
	UPROPERTY(VisibleInstanceOnly, Category = "AI|Perception", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AActor> AcquiredTarget;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USlashStateTreeAIComponent> StateTreeAIComponent;

	/** The possessed pawn as an AEnemy, cached in OnPossess */
	UPROPERTY()
	TObjectPtr<AEnemy> OwningCharacter;

	// Handlers bound to the perception component's events
	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UFUNCTION()
	void HandleTargetPerceptionForgotten(AActor* Actor);

	// Bound to the acquired target's OnDied while it's the target
	UFUNCTION()
	void HandleTargetDied(ASlashCharacter* DeadCharacter);

	/** Copies the profile onto the sense configs, fixing invalid combinations with a warning */
	void ApplyPerceptionProfile(const USlashEnemyPerceptionProfile* Profile);

	/** Gives up the target after GiveUpTime seconds, or FallbackGiveUpTime if GiveUpTime isn't above 0 */
	void StartLoseTargetTimer(AActor* Target, const float GiveUpTime, const float FallbackGiveUpTime);

public:
	UFUNCTION(BlueprintPure, Category = "AI|State Tree", meta = (DisplayName = "Get State Tree AI Component"))
	FORCEINLINE USlashStateTreeAIComponent* GetStateTreeAIComponent() const { return StateTreeAIComponent; }

	UFUNCTION(BlueprintPure, Category = "AI|Perception")
	FORCEINLINE AActor* GetAcquiredTarget() const { return AcquiredTarget; }
};
