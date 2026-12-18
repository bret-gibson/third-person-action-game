#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TargetingComponent.generated.h"

struct FOverlapResult;

/**
 * Picks the best enemy for the owning player to lock onto, refreshed on a timer.
 * Scoring favors targets near the center of the camera view and close to the owner.
 * Anim notifies read the result through GetCurrentTarget().
 */
UCLASS(ClassGroup = (Slash), meta = (BlueprintSpawnableComponent))
class SLASH_API UTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTargetingComponent();

	//~ UActorComponent overrides
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	void StopTargeting();

protected:
	//~ UActorComponent overrides
	virtual void BeginPlay() override;

private:
	TArray<FOverlapResult> TraceForTargets() const;
	bool HasLineOfSight(const AActor* Target) const;
	AActor* FindBestTarget(const TArray<FOverlapResult>& OverlapResults) const;
	bool IsValidTarget(AActor* Target) const;
	void SetCurrentTarget(AActor* NewTarget);
	void RefreshTarget();
	void DrawTargetingDebug() const;

	UPROPERTY(VisibleInstanceOnly, Category = "Targeting")
	TWeakObjectPtr<AActor> CurrentTarget;

	FTimerHandle TargetingTimerHandle;

	/** Seconds between target refreshes */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0.01"))
	float TargetingInterval = 0.15f;

	/** How far from the player targets are found, in cm */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float TargetingSphereRadius = 500.f;

	UPROPERTY(EditAnywhere, Category = "Targeting|Debug")
	bool bShowTargetingDebug = false;

	/**
	 * Distance is divided by this when scoring - it's a scale, not a range limit (TargetingSphereRadius decides
	 * how far away targets are found). Kept larger than the sphere radius on purpose so distance only nudges
	 * the score and camera aim dominates.
	 */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "1"))
	float DistanceScoreScale = 1500.f;

	/** How much aiming the camera at a target counts toward its score */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float LockAngleWeight = 2.f;

	/** How much being close counts toward a target's score */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float LockDistanceWeight = 1.f;

	/** Targets further than this from the camera's forward direction are never picked, in degrees */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0", ClampMax = "180"))
	float LockHalfAngle = 50.f;

	/**
	 * Bonus score for the current target, so the lock doesn't ping-pong between enemies. Higher is stickier.
	 * It's in score units, so scale it with the weights: roughly
	 * (closeness margin / DistanceScoreScale) * LockDistanceWeight, or (aim margin as a dot product) * LockAngleWeight.
	 */
	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float LockBias = 0.4f;

public:
	FORCEINLINE AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }
};
