#include "DefectRobot.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "NavigationData.h"

ADefectRobot::ADefectRobot()
{
    PrimaryActorTick.bCanEverTick = true;
    bRequiresWeakening = true;
    GetRootComponent()->SetMobility(EComponentMobility::Movable);
    // Moving allies use collision, but should not carve holes in their own navigation mesh.
    GetRootComponent()->SetCanEverAffectNavigation(false);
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

void ADefectRobot::SetFollowSlot(int32 Slot)
{
    FollowSlot = FMath::Clamp(Slot, 0, 1);
    RepathRemaining = 0.0f;
    FollowPath.Reset();
}

FVector ADefectRobot::GetFollowGoal(const AActor& Leader) const
{
    FVector Forward = Leader.GetActorForwardVector().GetSafeNormal2D();
    if (Forward.IsNearlyZero()) Forward = FVector::ForwardVector;
    const FVector Right(-Forward.Y, Forward.X, 0.0);
    return Leader.GetActorLocation() - Forward * 200.0 + Right * (FollowSlot == 0 ? -140.0 : 140.0);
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
    FVector Goal = GetFollowGoal(*FollowTarget);
    Goal.Z = Current.Z;

    UNavigationSystemV1* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
    ANavigationData* NavData = Navigation ? Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;

    // In a level without a navmesh, keep the collision-safe prototype movement.
    if (!NavData)
    {
        SetActorLocation(FMath::VInterpConstantTo(Current, Goal, DeltaSeconds, 420.0f), true, &Hit);
        return;
    }

    // Replan at a fixed interval rather than issuing a path query every frame.
    RepathRemaining -= DeltaSeconds;
    if (RepathRemaining <= 0.0f)
    {
        RepathRemaining = 0.4f;
        FollowPath.Reset();
        NextPathPoint = 1;
        FNavLocation ProjectedStart, ProjectedGoal;
        const FVector Extent(160.0, 160.0, 250.0);
        if (Navigation->ProjectPointToNavigation(Current, ProjectedStart, Extent, NavData) &&
            Navigation->ProjectPointToNavigation(Goal, ProjectedGoal, Extent, NavData))
        {
            if (UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), ProjectedStart.Location, ProjectedGoal.Location, NavData))
            {
                if (Path->IsValid()) FollowPath = Path->PathPoints;
            }
        }
    }

    while (FollowPath.IsValidIndex(NextPathPoint) &&
        FVector::DistSquared2D(Current, FollowPath[NextPathPoint]) <= FMath::Square(10.0))
    {
        ++NextPathPoint;
    }

    if (!FollowPath.IsValidIndex(NextPathPoint)) return;
    FVector Waypoint = FollowPath[NextPathPoint];
    Waypoint.Z = Current.Z;
    SetActorLocation(FMath::VInterpConstantTo(Current, Waypoint, DeltaSeconds, 420.0f), true, &Hit);
}

