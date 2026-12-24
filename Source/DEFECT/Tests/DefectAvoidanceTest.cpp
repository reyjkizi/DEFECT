#include "DefectRobot.h"
#include "DefectEnergyComponent.h"
#include "DefectScout.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAvoidanceTest, "DEFECT.Robot.ObstacleRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectAvoidanceTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(600, 140, 100), FRotator::ZeroRotator);
    ADefectRobot* Robot = World->SpawnActor<ADefectRobot>(FVector(-400, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* Blocker = World->SpawnActor<ADefectTarget>(FVector(0, 0, 100), FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Leader"), Leader) && TestNotNull(TEXT("Robot"), Robot) && TestNotNull(TEXT("Blocker"), Blocker))
    {
        Robot->DispatchBeginPlay();
        Robot->ApplyWeakening();
        Robot->ApplyWeakening();
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestTrue(TEXT("Capture robot"), Energy->TryCapture(Robot));
        const FVector Goal = Robot->GetFollowGoal(*Leader);
        bool bWentAround = false;
        bool bEnteredObstacle = false;
        for (int32 i = 0; i < 180; ++i)
        {
            Robot->AdvanceMovement(0.05f, Leader);
            const FVector Pos = Robot->GetActorLocation();
            bWentAround |= FMath::Abs(Pos.Y) > 76.0;
            bEnteredObstacle |= FMath::Abs(Pos.X) < 98.0 && FMath::Abs(Pos.Y) < 78.0;
        }
        AddInfo(FString::Printf(TEXT("After block: %s; goal: %s"), *Robot->GetActorLocation().ToString(), *Goal.ToString()));
        TestTrue(TEXT("Robot detours around a stationary blocker"), bWentAround);
        TestFalse(TEXT("Robot never enters solid obstacle"), bEnteredObstacle);
        TestTrue(TEXT("Robot reaches flank without leader moving"), Robot->GetActorLocation().Equals(Goal, 12.0));

        // A mobile scout is deliberately absent from navmesh geometry.
        Blocker->Destroy();
        Robot->SetActorLocation(FVector(-400, 0, 100), false);
        ADefectScout* Scout = World->SpawnActor<ADefectScout>(FVector(0, 0, 42), FRotator::ZeroRotator);
        if (TestNotNull(TEXT("Mobile scout blocker"), Scout))
        {
            for (int32 i = 0; i < 180; ++i) Robot->AdvanceMovement(0.05f, Leader);
            TestTrue(TEXT("Robot recovers around mobile blocker"), Robot->GetActorLocation().Equals(Goal, 12.0));
        }
    }
    World->DestroyWorld(false);
    return true;
}
#endif
