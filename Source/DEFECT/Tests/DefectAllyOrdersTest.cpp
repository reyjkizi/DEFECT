#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAllyOrdersTest, "DEFECT.Robot.OrdersAndRelay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectAllyOrdersTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectRobot* A = World->SpawnActor<ADefectRobot>(FVector(-300,0,100), FRotator::ZeroRotator);
    ADefectRobot* B = World->SpawnActor<ADefectRobot>(FVector(-500,200,100), FRotator::ZeroRotator);
    ADefectRobot* Other = World->SpawnActor<ADefectRobot>(FVector(800,300,100), FRotator::ZeroRotator);
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(-600,0,100), FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(800,0,150), FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(0,0,6), FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(), TEXT("Door"));
    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("Other"), Other) &&
        TestNotNull(TEXT("Leader"), Leader) && TestNotNull(TEXT("Door"), Door) && TestNotNull(TEXT("Relay"), Relay) &&
        TestNotNull(TEXT("Door link"), Link))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Uncaptured order denied"), A->SetHoldingPosition(true));
        TestFalse(TEXT("Unowned target"), Energy->OwnsAlly(Other));
        A->ApplyWeakening(); A->ApplyWeakening();
        B->ApplyWeakening(); B->ApplyWeakening();
        TestTrue(TEXT("Capture A"), Energy->TryCapture(A));
        Energy->AdvanceTime(5.0f);
        TestTrue(TEXT("Capture B"), Energy->TryCapture(B));
        TestTrue(TEXT("Two owned allies"), Energy->OwnsAlly(A) && Energy->OwnsAlly(B));
        TestTrue(TEXT("Nearest actual captured ally"), Energy->FindNearestAlly(Relay->GetActorLocation()) == A);
        TestFalse(TEXT("Unlinked relay cannot command"), Relay->AssignRobot(A));
        Link->SetObjectPropertyValue_InContainer(Relay, Door);
        Door->DispatchBeginPlay();
        Relay->DispatchBeginPlay();
        TestFalse(TEXT("Uncaptured assignment denied"), Relay->AssignRobot(Other));
        const int32 SlotA = A->GetFollowSlot(), SlotB = B->GetFollowSlot();
        const float InitialEnergy = Energy->GetEnergy();
        A->SetHoldingPosition(true); B->SetHoldingPosition(true);
        const FVector Before = A->GetActorLocation();
        A->AdvanceMovement(1.0f, Leader);
        TestTrue(TEXT("Hold ignores moving leader"), A->GetActorLocation().Equals(Before));
        TestTrue(TEXT("Assign held ally"), Relay->AssignRobot(A));
        TestFalse(TEXT("Relay holds only one assignment"), Relay->AssignRobot(B));
        Relay->Tick(0.1f);
        TestFalse(TEXT("No activation before arrival"), Door->IsUnlocked());
        Energy->RecallAllies();
        Relay->Tick(0.1f);
        TestFalse(TEXT("Cancelled assignment released"), Relay->HasAssignment());
        TestFalse(TEXT("A resumed follow"), A->IsHoldingPosition());
        TestFalse(TEXT("B resumed follow"), B->IsHoldingPosition());
        TestEqual(TEXT("A slot preserved"), A->GetFollowSlot(), SlotA);
        TestEqual(TEXT("B slot preserved"), B->GetFollowSlot(), SlotB);
        TestTrue(TEXT("Reassign"), Relay->AssignRobot(A));
        for (int32 i = 0; i < 20 && !Relay->IsActivated(); ++i)
        {
            A->AdvanceMovement(0.1f, Leader);
            Relay->Tick(0.1f);
        }
        TestTrue(TEXT("Actual ally reaches relay"), Relay->IsActivated());
        TestTrue(TEXT("Door opened by relay"), Door->IsUnlocked());
        TestTrue(TEXT("Ally holds at station"), A->IsHoldingPosition());
        TestEqual(TEXT("Orders never consume energy"), Energy->GetEnergy(), InitialEnergy);
        Energy->RecallAllies();
        TestFalse(TEXT("Ally can leave completed relay"), A->IsHoldingPosition());
        TestTrue(TEXT("Door stays unlocked"), Door->IsUnlocked());
    }
    World->DestroyWorld(false);
    return true;
}
#endif
