#include "DefectDoor.h"
#include "DefectTarget.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectDoorTest, "DEFECT.Target.TerminalOpensDoor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectDoorTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectTarget* Terminal = World->SpawnActor<ADefectTarget>(FVector(0, 300, 100), FRotator::ZeroRotator);
    ADefectTarget* Other = World->SpawnActor<ADefectTarget>(FVector(0, -300, 100), FRotator::ZeroRotator);
    const FVector Closed(400, 0, 150);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(Closed, FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectDoor::StaticClass(), TEXT("Terminal"));
    if (TestNotNull(TEXT("Terminal"), Terminal) && TestNotNull(TEXT("Other target"), Other) && TestNotNull(TEXT("Door"), Door) && TestNotNull(TEXT("Terminal link"), Link))
    {
        Link->SetObjectPropertyValue_InContainer(Door, Terminal);
        Door->DispatchBeginPlay();
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Door starts closed"), Door->IsOpen());
        FHitResult Hit;
        const FVector From(200, 0, 100), To(600, 0, 100);
        TestTrue(TEXT("Closed door blocks the passage"), World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility));
        TestTrue(TEXT("An unrelated target can be captured"), Energy->TryCapture(Other));
        Door->Tick(1.0f);
        TestFalse(TEXT("Unrelated target does not open door"), Door->IsOpen());
        TestTrue(TEXT("Door remains stationary"), Door->GetActorLocation().Equals(Closed));
        TestFalse(TEXT("Cooldown blocks terminal capture"), Energy->TryCapture(Terminal));
        Door->Tick(1.0f);
        TestFalse(TEXT("Failed capture leaves door closed"), Door->IsOpen());
        Energy->AdvanceTime(2.0f);
        TestTrue(TEXT("Successful terminal capture starts opening"), Energy->TryCapture(Terminal));
        Door->Tick(0.5f);
        TestFalse(TEXT("Halfway not yet open"), Door->IsOpen());
        TestTrue(TEXT("Door rises gradually"), Door->GetActorLocation().Z > Closed.Z && Door->GetActorLocation().Z < Closed.Z + 310.0f);
        Door->Tick(0.5f);
        TestTrue(TEXT("Door fully opens"), Door->IsOpen());
        TestTrue(TEXT("Door stops at open position"), Door->GetActorLocation().Equals(Closed + FVector(0, 0, 310)));
        TestFalse(TEXT("Open doorway no longer blocks path"), World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility));
        TestFalse(TEXT("Repeat capture is rejected"), Terminal->TryCapture());
        Door->Tick(5.0f);
        TestTrue(TEXT("No repeated motion"), Door->GetActorLocation().Equals(Closed + FVector(0, 0, 310)));
    }
    World->DestroyWorld(false);
    return true;
}
#endif
