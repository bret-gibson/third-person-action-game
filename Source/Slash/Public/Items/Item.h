#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemStates.h"
#include "Engine/HitResult.h"
#include "Item.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;
class USphereComponent;
class USoundBase;

/**
 * Base for anything the player can pick up. Hovers with a bob until equipped or picked up and has a sphere
 * for pickup overlaps.
 */
UCLASS()
class SLASH_API AItem : public AActor
{
	GENERATED_BODY()

public:
	AItem();

	//~ AActor overrides
	virtual void Tick(float DeltaTime) override;

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	/** The bob's current height offset from the resting point, in cm */
	UFUNCTION(BlueprintPure, Category = "Hover")
	float TransformedSin() const;

	/**
	 * Tells an IPickupInterface actor it's overlapping this item so the pickup button can grab it. Pickups collected
	 * on overlap override this without calling Super.
	 */
	UFUNCTION()
	virtual void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                                      bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void HandleSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void SpawnPickupSystem() const;

	void SpawnPickupSound() const;

	/** Moves the item GroundClearance above StartLocation */
	void ApplyInitialSpawnZOffset(const FVector& StartLocation);

	/** How high above the ground the item rests, in cm */
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	float GroundClearance = 25.f;

	/** Bob height above and below the resting point, in cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hover", meta = (ClampMin = "0"))
	float Amplitude = 3.f;

	/** Bob speed. One full cycle takes 2 * pi / TimeConstant seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hover", meta = (ClampMin = "0"))
	float TimeConstant = 5.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Hover")
	float RunningTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ItemMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Sphere;

	EItemState ItemState = EItemState::Hovering;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> ItemEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> PickupEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Sounds")
	TObjectPtr<USoundBase> PickupSound;

public:
	FORCEINLINE UStaticMeshComponent* GetItemMesh() const { return ItemMesh; }
};
