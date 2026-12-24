#include "DefectRobot.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

ADefectRobot::ADefectRobot()
{
    PrimaryActorTick.bCanEverTick = true;
    bRequiresWeakening = true;
    GetRootComponent()->SetMobility(EComponentMobility::Movable);
}

void ADefectRobot::BeginPlay()
{
    Super::BeginPlay();
    PatrolOrigin = GetActorLocation();
}

void ADefectRobot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    AdvanceMovement(DeltaSeconds, Controller ? Controller->GetPawn() : nullptr);
}

void ADefectRobot::AdvanceMovement(float DeltaSeconds, const AActor* FollowTarget)
{
    if (DeltaSeconds <= 0.0f) return;
    const FVector Current = GetActorLocation();
    FHitResult Hit;

    if (!IsCaptured())
    {
        const FVector Goal = PatrolOrigin + FVector(bTowardPatrolEnd ? 120.0 : 0.0, 0.0, 0.0);
        const FVector Next = FMath::VInterpConstantTo(Current, Goal, DeltaSeconds, 60.0f);
        SetActorLocation(Next, true, &Hit);
        if (Hit.bBlockingHit || GetActorLocation().Equals(Goal, 1.0f))
        {
            bTowardPatrolEnd = !bTowardPatrolEnd;
        }
        return;
    }

    if (!IsValid(FollowTarget)) return;
    FVector Offset = FollowTarget->GetActorLocation() - Current;
    Offset.Z = 0.0;
    const double Distance = Offset.Size();
    constexpr double StopDistance = 180.0;
    if (Distance <= StopDistance) return;

    // shortcut: straight-line following with swept collision; use navmesh routing for complex levels.
    const double Step = FMath::Min(Distance - StopDistance, 420.0 * DeltaSeconds);
    SetActorLocation(Current + Offset / Distance * Step, true, &Hit);
}

