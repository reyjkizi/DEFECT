#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DefectHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnDefectDepleted);

UCLASS(ClassGroup=(Defect), meta=(BlueprintSpawnableComponent))
class DEFECT_API UDefectHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    FOnDefectDepleted OnDepleted;

    UFUNCTION(BlueprintCallable, Category="Health")
    bool ApplyDamage(float Amount);

    UFUNCTION(BlueprintPure, Category="Health")
    float GetHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category="Health")
    float GetMaxHealth() const { return MaxHealth; }

    void RestoreTravelHealth(float Amount);
    bool IsDepleted() const { return CurrentHealth <= 0.0f; }
    bool WasRecentlyDamaged() const;

private:
    static constexpr float MaxHealth = 100.0f;
    float CurrentHealth = MaxHealth;
    float LastDamageTime = -1000.0f;
};
