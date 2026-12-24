#include "DefectRobot.h"
#include "DefectEnergyComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectFormationTest, "DEFECT.Robot.FormationSlots",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectFormationTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectRobot* A = World->SpawnActor<ADefectRobot>(FVector(400, -300, 100), FRotator::ZeroRotator);
    ADefectRobot* B = World->SpawnActor<ADefectRobot>(FVector(400, 300, 100), FRotator::ZeroRotator);
    ADefectRobot* C = World->SpawnActor<ADefectRobot>(FVector(700, 300, 100), FRotator::ZeroRotator);
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(0, 0, 100), FRotator::ZeroRotator);
    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("C"), C) && TestNotNull(TEXT("Leader"), Leader))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        for (ADefectRobot* R : {A, B, C}) { R->ApplyWeakening(); R->ApplyWeakening(); }
        TestTrue(TEXT("First captured"), Energy->TryCapture(A));
        Energy->AdvanceTime(20);
        TestTrue(TEXT("Second captured"), Energy->TryCapture(B));
        TestNotEqual(TEXT("Allies occupy different slots"), A->GetFollowSlot(), B->GetFollowSlot());
        TestTrue(TEXT("First position behind and to left"), A->GetFollowGoal(*Leader).Equals(FVector(-200, -140, 100)));
        TestTrue(TEXT("Second position behind and to right"), B->GetFollowGoal(*Leader).Equals(FVector(-200, 140, 100)));
        Leader->SetActorRotation(FRotator(0,90,0));
        TestTrue(TEXT("Formation rotates with leader"), A->GetFollowGoal(*Leader).Equals(FVector(140, -200, 100), 0.5));
        TestTrue(TEXT("Destroy left ally"), A->Destroy());
        Energy->AdvanceTime(20);
        TestTrue(TEXT("New ally captured"), Energy->TryCapture(C));
        TestEqual(TEXT("Vacant slot reused"), C->GetFollowSlot(), 0);
        TestEqual(TEXT("Other ally retains its slot"), B->GetFollowSlot(), 1);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
