#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DEFECTCharacter.h"
#include "DefectHealthComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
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
    UStaticMeshComponent* Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RobotAppearance"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Defect/Art/Robots/SM_Guard.SM_Guard"));
    ConfigureAppearance(Visual, Model.Object, FVector(1.0f, 1.25f, 1.0f / 1.8f));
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
    const FVector Before = GetActorLocation();
    AdvanceMovement(DeltaSeconds, Controller ? Controller->GetPawn() : nullptr);
    const FVector Movement = (GetActorLocation() - Before).GetSafeNormal2D();
    if (UStaticMeshComponent* Visual = GetAppearanceMesh(); Visual && !Movement.IsNearlyZero())
        Visual->SetWorldRotation(FMath::RInterpTo(Visual->GetComponentRotation(), Movement.Rotation(), DeltaSeconds, 10.0f));
}

bool ADefectRobot::TryCapture()
{
    if (!Super::TryCapture()) return false;
    CombatTarget.Reset();
    ResetRoute();
    return true;
}

FLinearColor ADefectRobot::GetProtectedColor() const
{
    return bHostile ? FLinearColor(0.9f, 0.015f, 0.18f) : Super::GetProtectedColor();
}

bool ADefectRobot::HasClearView(const AActor& Target) const
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DefectRobotSight), false, this);
    Params.AddIgnoredActor(&Target);
    FHitResult Hit;
    return GetWorld() && !GetWorld()->LineTraceSingleByChannel(
        Hit, GetActorLocation(), Target.GetActorLocation(), ECC_Visibility, Params);
}

void ADefectRobot::ResetRoute()
{
    RepathRemaining = 0.0f;
    FollowPath.Reset();
    RecoveryWaypoints.Reset();
    bRecovering = false;
}

ADefectAllyRelay* ADefectRobot::GetAssignedRelay() const
{
    return AssignedRelay.Get();
}

bool ADefectRobot::SetHoldingPosition(bool bHold)
{
    if (!IsCaptured()) return false;
    bHoldingPosition = bHold;
    AssignedRelay.Reset();
    CombatTarget.Reset();
    ResetRoute();
    return true;
}

bool ADefectRobot::AssignRelay(ADefectAllyRelay* Relay)
{
    if (!IsCaptured() || !IsValid(Relay)) return false;
    bHoldingPosition = false;
    AssignedRelay = Relay;
    CombatTarget.Reset();
    ResetRoute();
    return true;
}

void ADefectRobot::SetFollowSlot(int32 Slot)
{
    FollowSlot = FMath::Clamp(Slot, 0, 1);
    ResetRoute();
}

FVector ADefectRobot::GetFollowGoal(const AActor& Leader) const
{
    FVector Forward = Leader.GetActorForwardVector().GetSafeNormal2D();
    if (Forward.IsNearlyZero()) Forward = FVector::ForwardVector;
    const FVector Right(-Forward.Y, Forward.X, 0.0);
    return Leader.GetActorLocation() - Forward * 200.0 + Right * (FollowSlot == 0 ? -140.0 : 140.0);
}

bool ADefectRobot::IsEngagingEnemy() const
{
    const ADefectRobot* Enemy = Cast<ADefectRobot>(CombatTarget.Get());
    return IsCaptured() && IsValid(Enemy) && Enemy->IsHostile();
}

AActor* ADefectRobot::SelectCombatTarget(AActor* Leader) const
{
    if (!GetWorld() || (!IsHostile() && !IsCaptured())) return nullptr;
    const bool bAlly = IsCaptured();
    const FVector Current = GetActorLocation();
    if (bAlly && !bHoldingPosition &&
        (!IsValid(Leader) || FVector::DistSquared2D(Current, Leader->GetActorLocation()) > FMath::Square(AllyLeashRange)))
        return nullptr;

    auto IsOpponent = [&](AActor* Actor)
    {
        if (!IsValid(Actor) || Actor == this || Actor->IsActorBeingDestroyed()) return false;
        if (const ADefectRobot* Robot = Cast<ADefectRobot>(Actor))
            return bAlly ? Robot->IsHostile() : Robot->IsCaptured();
        const ADEFECTCharacter* Player = Cast<ADEFECTCharacter>(Actor);
        return !bAlly && Player && Actor == Leader && !Player->IsDefeated();
    };

    AActor* Best = nullptr;
    double BestDistance = TNumericLimits<double>::Max();
    // Hostiles remember their current target through cover, but can switch to closer visible opponents.
    if (!bAlly && IsOpponent(CombatTarget.Get()))
    {
        const double Distance = FVector::DistSquared2D(Current, CombatTarget->GetActorLocation());
        if (Distance <= FMath::Square(LoseRange))
        {
            Best = CombatTarget.Get();
            BestDistance = Distance;
        }
    }

    const float Range = bAlly ? (bHoldingPosition ? ContactRange : AllyEngageRange) : DetectRange;
    auto Consider = [&](AActor* Actor)
    {
        if (!IsOpponent(Actor)) return;
        const FVector Location = Actor->GetActorLocation();
        const double Distance = FVector::DistSquared2D(Current, Location);
        if (Distance >= BestDistance || Distance > FMath::Square(Range) ||
            (bAlly && !bHoldingPosition && FVector::DistSquared2D(Location, Leader->GetActorLocation()) > FMath::Square(AllyLeashRange)) ||
            !HasClearView(*Actor)) return;
        Best = Actor;
        BestDistance = Distance;
    };

    if (!bAlly) Consider(Leader);
    for (TActorIterator<ADefectRobot> It(GetWorld()); It; ++It) Consider(*It);
    return Best;
}

void ADefectRobot::SetCombatTarget(AActor* Target)
{
    if (CombatTarget.Get() == Target && !CombatTarget.IsStale()) return;
    CombatTarget = Target;
    ResetRoute();
}

bool ADefectRobot::AttackInRange(AActor* Target)
{
    if (!IsValid(Target) || Target->IsActorBeingDestroyed() ||
        FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) > FMath::Square(ContactRange) ||
        !HasClearView(*Target)) return false;

    if (AttackCooldown <= 0.0f)
    {
        if (ADefectRobot* Robot = Cast<ADefectRobot>(Target))
        {
            // Internal combat damage can affect captured robots; player pulses still cannot.
            if ((IsCaptured() && Robot->IsHostile()) || (IsHostile() && Robot->IsCaptured()))
            {
                if (Robot->ApplyIntegrityDamage(IsCaptured() ? AllyContactDamage : int32(ContactDamage)))
                    AttackCooldown = ContactInterval;
            }
        }
        else if (ADEFECTCharacter* Player = Cast<ADEFECTCharacter>(Target))
        {
            if (IsHostile() && Player->GetHealth() && Player->GetHealth()->ApplyDamage(ContactDamage))
                AttackCooldown = ContactInterval;
        }
    }
    return true;
}

void ADefectRobot::AdvanceMovement(float DeltaSeconds, AActor* FollowTarget)
{
    if (DeltaSeconds <= 0.0f || IsActorBeingDestroyed()) return;
    const FVector Current = GetActorLocation();
    FHitResult Hit;
    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaSeconds);

    const ADefectAllyRelay* Relay = IsCaptured() ? GetAssignedRelay() : nullptr;
    const bool bHadCombat = CombatTarget.IsValid() || CombatTarget.IsStale();
    AActor* Opponent = Relay ? nullptr : SelectCombatTarget(FollowTarget);
    SetCombatTarget(Opponent);
    if (IsHostile() && bHadCombat && !Opponent)
    {
        PatrolOrigin = Current;
        bTowardPatrolEnd = true;
    }

    if (Opponent && AttackInRange(Opponent)) return;
    if (IsCaptured() && bHoldingPosition) return;

    if (!IsCaptured() && !Opponent)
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

    if (!Relay && !Opponent && !IsValid(FollowTarget)) return;
    FVector Goal = Relay ? Relay->GetActorLocation() : Opponent ? Opponent->GetActorLocation() : GetFollowGoal(*FollowTarget);
    if (Relay && FVector::DistSquared2D(Current, Goal) <= FMath::Square(48.0)) return;
    Goal.Z = Current.Z;

    // Finish the local detour before replanning, otherwise the route can immediately hit the same obstacle.
    if (bRecovering)
    {
        while (!RecoveryWaypoints.IsEmpty() &&
            FVector::DistSquared2D(Current, RecoveryWaypoints[0]) <= FMath::Square(8.0))
        {
            RecoveryWaypoints.RemoveAt(0);
        }
        if (!RecoveryWaypoints.IsEmpty())
        {
            MoveToward(RecoveryWaypoints[0], Goal, DeltaSeconds);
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
    SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Waypoint, DeltaSeconds, IsCaptured() ? 420.0f : 240.0f), true, &Hit);
    if (Hit.bBlockingHit)
    {
        bRecovering = ChooseRecoveryRoute(Hit, Goal);
        RepathRemaining = 0.0f;
    }
}

bool ADefectRobot::ChooseRecoveryRoute(const FHitResult& Hit, const FVector& Goal)
{
    RecoveryWaypoints.Reset();
    UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(GetRootComponent());
    const UPrimitiveComponent* Blocker = Hit.GetComponent();
    UWorld* World = GetWorld();
    if (!Body || !Blocker || !World) return false;

    const FVector Current = GetActorLocation();
    const FVector Half = Body->Bounds.BoxExtent;
    const FBox Box = Blocker->Bounds.GetBox().ExpandBy(FVector(Half.X + 18.0, Half.Y + 18.0, 0.0));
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
    TArray<FVector> Candidates;
    for (FVector Candidate : Corners)
    {
        if (Data)
        {
            FNavLocation Projected;
            if (!Nav->ProjectPointToNavigation(Candidate, Projected, FVector(25, 25, 250), Data) ||
                FVector::DistSquared2D(Candidate, Projected.Location) > FMath::Square(20.0)) continue;
            Candidate.X = Projected.Location.X;
            Candidate.Y = Projected.Location.Y;
        }
        Candidates.Add(Candidate);
    }

    auto Sweep = [&](const FVector& From, const FVector& To, FHitResult& Result)
    {
        return World->SweepSingleByProfile(Result, From, To, FQuat::Identity,
            Body->GetCollisionProfileName(), Shape, Params);
    };
    auto LeavesBlocker = [&](const FVector& From)
    {
        FHitResult Obstruction;
        return !Sweep(From, Goal, Obstruction) || Obstruction.GetComponent() != Blocker;
    };

    double BestScore = TNumericLimits<double>::Max();
    double FallbackScore = TNumericLimits<double>::Max();
    FVector Fallback = FVector::ZeroVector;
    for (const FVector& First : Candidates)
    {
        FHitResult Obstruction;
        if (FVector::DistSquared2D(Current, First) < FMath::Square(12.0) || Sweep(Current, First, Obstruction)) continue;
        const double FirstDistance = FVector::Dist2D(Current, First);
        const double SingleScore = FirstDistance + FVector::Dist2D(First, Goal);
        if (SingleScore < FallbackScore)
        {
            FallbackScore = SingleScore;
            Fallback = First;
        }
        if (LeavesBlocker(First) && SingleScore < BestScore)
        {
            BestScore = SingleScore;
            RecoveryWaypoints = {First};
        }

        // A single near corner can send the next nav query straight back into a moving blocker.
        // Finish a second clear corner if the first one doesn't actually get us around it.
        for (const FVector& Second : Candidates)
        {
            if (FVector::DistSquared2D(First, Second) < FMath::Square(12.0) ||
                Sweep(First, Second, Obstruction) || !LeavesBlocker(Second)) continue;
            const double Score = FirstDistance + FVector::Dist2D(First, Second) + FVector::Dist2D(Second, Goal);
            if (Score < BestScore)
            {
                BestScore = Score;
                RecoveryWaypoints = {First, Second};
            }
        }
    }
    if (RecoveryWaypoints.IsEmpty() && FallbackScore < TNumericLimits<double>::Max())
    {
        RecoveryWaypoints = {Fallback};
    }
    return !RecoveryWaypoints.IsEmpty();
}
