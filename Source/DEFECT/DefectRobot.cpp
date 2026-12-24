#include "DefectRobot.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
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
    bRecovering = false;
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

    // Finish a local detour before asking the navmesh for a new route.
    if (bRecovering)
    {
        if (FVector::DistSquared2D(Current, RecoveryWaypoint) > FMath::Square(8.0))
        {
            MoveToward(RecoveryWaypoint, Goal, DeltaSeconds);
            return;
        }
        bRecovering = false;
        RepathRemaining = 0.0f;
    }

    UNavigationSystemV1* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
    ANavigationData* NavData = Navigation ? Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;

    // In a level without a navmesh, keep the collision-safe prototype movement.
    if (!NavData)
    {
        MoveToward(Goal, Goal, DeltaSeconds);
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
    MoveToward(Waypoint, Goal, DeltaSeconds);
}
// Sweeping preserves collision even when a navmesh route is temporarily obstructed.
void ADefectRobot::MoveToward(const FVector& Waypoint, const FVector& Goal, float DeltaSeconds)
{
    FHitResult Hit;
    SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Waypoint, DeltaSeconds, 420.0f), true, &Hit);
    if (Hit.bBlockingHit)
    {
        bRecovering = ChooseRecoveryWaypoint(Hit, Goal);
        RepathRemaining = 0.0f;
    }
}

bool ADefectRobot::ChooseRecoveryWaypoint(const FHitResult& Hit, const FVector& Goal)
{
    UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(GetRootComponent());
    const UPrimitiveComponent* Blocker = Hit.GetComponent();
    UWorld* World = GetWorld();
    if (!Body || !Blocker || !World) return false;

    const FVector Current = GetActorLocation();
    const FVector Half = Body->Bounds.BoxExtent;
    const FBox Box = Blocker->Bounds.GetBox().ExpandBy(FVector(Half.X + 15.0, Half.Y + 15.0, 0.0));
    const FVector Corners[] = {
        FVector(Box.Min.X, Box.Min.Y, Current.Z),
        FVector(Box.Min.X, Box.Max.Y, Current.Z),
        FVector(Box.Max.X, Box.Min.Y, Current.Z),
        FVector(Box.Max.X, Box.Max.Y, Current.Z)
    };
    UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
    const ANavigationData* Data = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DefectRecovery), false, this);
    const FCollisionShape Shape = FCollisionShape::MakeBox(Half - FVector(1.0));
    double BestScore = TNumericLimits<double>::Max();
    for (FVector Candidate : Corners)
    {
        if (FVector::DistSquared2D(Current, Candidate) < FMath::Square(12.0)) continue;
        if (Data)
        {
            FNavLocation Projected;
            if (!Nav->ProjectPointToNavigation(Candidate, Projected, FVector(25, 25, 250), Data) ||
                FVector::DistSquared2D(Candidate, Projected.Location) > FMath::Square(20.0)) continue;
            Candidate.X = Projected.Location.X;
            Candidate.Y = Projected.Location.Y;
        }
        FHitResult Obstruction;
        if (World->SweepSingleByProfile(Obstruction, Current, Candidate, FQuat::Identity,
            Body->GetCollisionProfileName(), Shape, Params)) continue;
        const double Score = FVector::Dist2D(Current, Candidate) + FVector::Dist2D(Candidate, Goal);
        if (Score < BestScore)
        {
            BestScore = Score;
            RecoveryWaypoint = Candidate;
        }
    }
    return BestScore < TNumericLimits<double>::Max();
}
