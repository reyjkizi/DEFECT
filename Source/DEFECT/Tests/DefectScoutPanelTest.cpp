#include "DefectScout.h"
#include "DefectTarget.h"
#include "DefectDoor.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectScoutPanelTest, "DEFECT.Scout.ServicePanel",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectScoutPanelTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectScout* Scout = World->SpawnActor<ADefectScout>(FVector(0, 0, 42), FRotator::ZeroRotator);
    ADefectTarget* Panel = World->SpawnActor<ADefectTarget>(FVector(400, 0, 90), FRotator::ZeroRotator);
    ADefectTarget* BodyPanel = World->SpawnActor<ADefectTarget>(FVector(400, 600, 90), FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(800, 0, 150), FRotator::ZeroRotator);
    const FBoolProperty* ScoutOnly = FindFProperty<FBoolProperty>(ADefectTarget::StaticClass(), TEXT("bScoutOnly"));
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectDoor::StaticClass(), TEXT("Terminal"));
    if (TestNotNull(TEXT("Scout"), Scout) && TestNotNull(TEXT("Panel"), Panel) && TestNotNull(TEXT("Body panel"), BodyPanel) &&
        TestNotNull(TEXT("Door"), Door) && TestNotNull(TEXT("Scout-only property"), ScoutOnly) && TestNotNull(TEXT("Door link"), Link))
    {
        ScoutOnly->SetPropertyValue_InContainer(Panel, true);
        ScoutOnly->SetPropertyValue_InContainer(BodyPanel, true);
        Link->SetObjectPropertyValue_InContainer(Door, Panel);
        Door->DispatchBeginPlay();
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Player cannot capture service panel"), Energy->TryCapture(BodyPanel));
        TestEqual(TEXT("Denied panel capture costs no energy"), Energy->GetEnergy(), 100.0f);
        Scout->SetActorLocation(FVector(200, 0, 42));
        TestFalse(TEXT("Uncaptured scout cannot activate"), Scout->TryActivatePanel());
        Scout->SetActorLocation(FVector(0, 0, 42));
        TestTrue(TEXT("Capture scout"), Energy->TryCapture(Scout));
        TestFalse(TEXT("Out of reach panel is inaccessible"), Scout->TryActivatePanel());
        Scout->MoveScout(0, 1, 200.0f / 240.0f);
        ADefectTarget* Blocker = World->SpawnActor<ADefectTarget>(FVector(0, 300, 100), FRotator::ZeroRotator);
        if (TestNotNull(TEXT("Blocker"), Blocker))
        {
            Blocker->SetActorScale3D(FVector(.15, 1, 2));
            Blocker->SetActorLocation(FVector(310, 0, 100));
            TestFalse(TEXT("Blocked panel cannot activate"), Scout->TryActivatePanel());
            Blocker->Destroy();
        }
        Scout->LookScout(90, 0);
        TestFalse(TEXT("Must aim at service panel"), Scout->TryActivatePanel());
        Scout->LookScout(-90, 0);
        TestTrue(TEXT("Scout camera sees panel"), Scout->GetAimedPanel() == Panel);
        TestTrue(TEXT("Scout activates panel"), Scout->TryActivatePanel());
        TestTrue(TEXT("Panel activated"), Panel->IsCaptured());
        TestEqual(TEXT("Panel interaction has no extra energy cost"), Energy->GetEnergy(), 60.0f);
        Door->Tick(1.0f);
        TestTrue(TEXT("Linked door opens"), Door->IsOpen());
        TestFalse(TEXT("Repeat activation does nothing"), Scout->TryActivatePanel());
    }
    World->DestroyWorld(false);
    return true;
}
#endif
