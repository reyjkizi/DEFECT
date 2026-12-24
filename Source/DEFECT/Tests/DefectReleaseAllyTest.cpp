#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectReleaseAllyTest, "DEFECT.Robot.FinishAndFreeSlot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectReleaseAllyTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectRobot* A = World->SpawnActor<ADefectRobot>(FVector(0,0,100), FRotator::ZeroRotator);
    ADefectRobot* B = World->SpawnActor<ADefectRobot>(FVector(250,0,100), FRotator::ZeroRotator);
    ADefectRobot* Enemy = World->SpawnActor<ADefectRobot>(FVector(500,0,100), FRotator::ZeroRotator);
    ADefectRobot* Replacement = World->SpawnActor<ADefectRobot>(FVector(750,0,100), FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(1000,0,6), FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(1300,0,150), FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(), TEXT("Door"));
    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("Enemy"), Enemy) &&
        TestNotNull(TEXT("Replacement"), Replacement) && TestNotNull(TEXT("Relay"), Relay) &&
        TestNotNull(TEXT("Door"), Door) && TestNotNull(TEXT("Door link"), Link))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        for (ADefectRobot* Robot : {A, B, Enemy, Replacement})
        {
            TestTrue(TEXT("First pulse"), Robot->ApplyWeakening());
            TestTrue(TEXT("Second pulse"), Robot->ApplyWeakening());
        }
        TestTrue(TEXT("Capture A"), Energy->TryCapture(A));
        Energy->AdvanceTime(10.0f);
        TestTrue(TEXT("Capture B"), Energy->TryCapture(B));
        Energy->AdvanceTime(10.0f);
        const float Before = Energy->GetEnergy();
        TestFalse(TEXT("Full slots reject third"), Energy->TryCapture(Enemy));
        TestEqual(TEXT("Rejected capture costs nothing"), Energy->GetEnergy(), Before);
        TestTrue(TEXT("Third pulse possible at 40"), Enemy->ApplyWeakening());
        TestEqual(TEXT("Integrity ten"), Enemy->GetIntegrity(), 10);
        TestTrue(TEXT("Fourth pulse destroys"), Enemy->ApplyWeakening());
        TestTrue(TEXT("Destroyed enemy no longer valid"), Enemy->IsActorBeingDestroyed() || !IsValid(Enemy));
        TestEqual(TEXT("Enemy doesn't use a slot"), Energy->GetAllyCount(), 2);
        TestFalse(TEXT("Own ally protected from LMB"), A->ApplyWeakening());
        TestFalse(TEXT("Unowned robot cannot be released"), Energy->ReleaseAlly(Replacement));
        Link->SetObjectPropertyValue_InContainer(Relay, Door);
        Relay->DispatchBeginPlay();
        Door->DispatchBeginPlay();
        TestTrue(TEXT("Assign ally to relay"), Relay->AssignRobot(A));
        int32 Slot = A->GetFollowSlot();
        TestTrue(TEXT("Release owned ally"), Energy->ReleaseAlly(A));
        TestFalse(TEXT("Released assignment invalid"), Relay->HasAssignment());
        TestEqual(TEXT("One slot freed immediately"), Energy->GetAllyCount(), 1);
        TestEqual(TEXT("Release does not refund energy"), Energy->GetEnergy(), Before);
        TestFalse(TEXT("Repeated release refused"), Energy->ReleaseAlly(A));
        TestTrue(TEXT("Capture replacement"), Energy->TryCapture(Replacement));
        TestEqual(TEXT("Replacement uses free slot"), Replacement->GetFollowSlot(), Slot);
        TestEqual(TEXT("Two active allies again"), Energy->GetAllyCount(), 2);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
