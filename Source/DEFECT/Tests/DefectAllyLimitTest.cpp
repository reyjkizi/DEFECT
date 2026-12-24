#include "DefectEnergyComponent.h"
#include "DefectTarget.h"
#include "DefectRobot.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAllyLimitTest, "DEFECT.Robot.AllyLimit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectAllyLimitTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectRobot* A = World->SpawnActor<ADefectRobot>(FVector(0, 0, 100), FRotator::ZeroRotator);
    ADefectRobot* B = World->SpawnActor<ADefectRobot>(FVector(300, 0, 100), FRotator::ZeroRotator);
    ADefectRobot* C = World->SpawnActor<ADefectRobot>(FVector(600, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* Terminal = World->SpawnActor<ADefectTarget>(FVector(900, 0, 100), FRotator::ZeroRotator);
    UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();

    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("C"), C) && TestNotNull(TEXT("Terminal"), Terminal))
    {
        TestEqual(TEXT("Start without allies"), Energy->GetAllyCount(), 0);
        TestEqual(TEXT("Maximum allies"), Energy->GetMaxAllies(), 2);
        TestFalse(TEXT("Intact robot rejected"), Energy->TryCapture(A));
        TestEqual(TEXT("Rejected robot uses no slot"), Energy->GetAllyCount(), 0);
        for (ADefectRobot* Robot : {A, B, C})
        {
            Robot->ApplyWeakening();
            Robot->ApplyWeakening();
        }
        TestTrue(TEXT("First ally captured"), Energy->TryCapture(A));
        TestEqual(TEXT("One ally"), Energy->GetAllyCount(), 1);
        Energy->AdvanceTime(20.0f);
        TestFalse(TEXT("Duplicate capture rejected"), Energy->TryCapture(A));
        TestEqual(TEXT("Duplicate does not occupy a slot"), Energy->GetAllyCount(), 1);
        TestTrue(TEXT("Second ally captured"), Energy->TryCapture(B));
        TestEqual(TEXT("Two allies"), Energy->GetAllyCount(), 2);
        Energy->AdvanceTime(20.0f);
        TestTrue(TEXT("Energy and cooldown ready"), Energy->CanCapture());
        TestFalse(TEXT("Third robot blocked despite full energy"), Energy->TryCapture(C));
        TestFalse(TEXT("Third remains uncaptured"), C->IsCaptured());
        TestEqual(TEXT("Third costs nothing"), Energy->GetEnergy(), 100.0f);
        TestEqual(TEXT("Third starts no cooldown"), Energy->GetCooldownRemaining(), 0.0f);
        TestTrue(TEXT("Terminal still captures with two allies"), Energy->TryCapture(Terminal));
        TestEqual(TEXT("Terminal consumes no ally slot"), Energy->GetAllyCount(), 2);
        TestTrue(TEXT("Destroy first ally"), A->Destroy());
        TestEqual(TEXT("Destroyed ally frees a slot"), Energy->GetAllyCount(), 1);
        Energy->AdvanceTime(20.0f);
        TestTrue(TEXT("Third robot now allowed"), Energy->TryCapture(C));
        TestEqual(TEXT("Two active allies again"), Energy->GetAllyCount(), 2);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
