#include "DefectRobot.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectRobotTest, "DEFECT.Robot.PatrolAndFollow",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectRobotTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    const FVector Start(400, 0, 100);
    ADefectRobot* Robot = World->SpawnActor<ADefectRobot>(Start, FRotator::ZeroRotator);
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(0, 0, 100), FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Robot"), Robot) && TestNotNull(TEXT("Leader"), Leader))
    {
        Robot->DispatchBeginPlay();
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestTrue(TEXT("Robot defaults to protected"), Robot->RequiresWeakening());
        TestFalse(TEXT("Intact robot rejects capture"), Energy->TryCapture(Robot));
        Robot->AdvanceMovement(1.0f, Leader);
        TestTrue(TEXT("Uncaptured robot patrols away from leader"), Robot->GetActorLocation().X > Start.X);
        Robot->AdvanceMovement(3.0f, Leader);
        const FVector End = Robot->GetActorLocation();
        TestTrue(TEXT("Patrol stays bounded"), End.X <= Start.X + 120.1);
        Robot->AdvanceMovement(1.0f, Leader);
        TestTrue(TEXT("Patrol turns back"), Robot->GetActorLocation().X < End.X);
        TestTrue(TEXT("First weakening pulse"), Robot->ApplyWeakening());
        TestTrue(TEXT("Second weakening pulse"), Robot->ApplyWeakening());
        TestTrue(TEXT("Weakened robot can be captured"), Energy->TryCapture(Robot));
        TestEqual(TEXT("Capture costs energy"), Energy->GetEnergy(), 60.0f);
        const double Before = FVector::Dist2D(Robot->GetActorLocation(), Leader->GetActorLocation());
        Robot->AdvanceMovement(0.5f, Leader);
        TestTrue(TEXT("Captured robot approaches leader"), FVector::Dist2D(Robot->GetActorLocation(), Leader->GetActorLocation()) < Before);
        Robot->AdvanceMovement(10.0f, Leader);
        const FVector Stopped = Robot->GetActorLocation();
        TestTrue(TEXT("Robot stops at safe follow distance"), FMath::IsNearlyEqual(FVector::Dist2D(Stopped, Leader->GetActorLocation()), 180.0, 0.5));
        Robot->AdvanceMovement(1.0f, Leader);
        TestTrue(TEXT("Robot does not crowd leader"), Robot->GetActorLocation().Equals(Stopped));
        Robot->AdvanceMovement(1.0f, nullptr);
        TestTrue(TEXT("No leader means no movement"), Robot->GetActorLocation().Equals(Stopped));
        Leader->SetActorLocation(FVector(-600, 0, 100));
        ADefectTarget* Blocker = World->SpawnActor<ADefectTarget>(FVector(-100, 0, 100), FRotator::ZeroRotator);
        if (TestNotNull(TEXT("Obstacle"), Blocker))
        {
            Robot->AdvanceMovement(10.0f, Leader);
            TestTrue(TEXT("Robot cannot pass through solid obstacle"), Robot->GetActorLocation().X > -100.0);
            TestTrue(TEXT("Robot still advances toward leader"), Robot->GetActorLocation().X < Stopped.X);
        }
    }
    World->DestroyWorld(false);
    return true;
}
#endif
