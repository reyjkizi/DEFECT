#include "DefectPowerGrid.h"
#include "DefectEnergyCell.h"
#include "DefectTarget.h"
#include "DefectDoor.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectPowerGridTest, "DEFECT.Power.BothNodesRequired",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectPowerGridTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectTarget* A = World->SpawnActor<ADefectTarget>(FVector(0,0,100), FRotator::ZeroRotator);
    ADefectTarget* B = World->SpawnActor<ADefectTarget>(FVector(300,0,100), FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(600,0,150), FRotator::ZeroRotator);
    ADefectPowerGrid* Grid = World->SpawnActor<ADefectPowerGrid>();
    if (TestNotNull(TEXT("A"),A) && TestNotNull(TEXT("B"),B) && TestNotNull(TEXT("Door"),Door) && TestNotNull(TEXT("Grid"),Grid))
    {
        auto Link = [Grid](const TCHAR* Name, UObject* Value)
        {
            if (const FObjectProperty* Prop = FindFProperty<FObjectProperty>(ADefectPowerGrid::StaticClass(), Name))
                Prop->SetObjectPropertyValue_InContainer(Grid, Value);
        };
        Link(TEXT("NodeA"), A); Link(TEXT("NodeB"), A); Link(TEXT("Door"), Door);
        TestEqual(TEXT("Duplicate node does not count twice"), Grid->GetPoweredCount(), 0);
        Link(TEXT("NodeB"), B);
        Door->DispatchBeginPlay();
        Grid->DispatchBeginPlay();
        TestTrue(TEXT("B first"), B->TryCapture());
        TestEqual(TEXT("Exactly one"), Grid->GetPoweredCount(), 1);
        TestFalse(TEXT("One node can't open gate"), Door->IsUnlocked());
        TestTrue(TEXT("A second"), A->TryCapture());
        TestEqual(TEXT("Two nodes"), Grid->GetPoweredCount(), 2);
        TestTrue(TEXT("Both unlock gate"), Door->IsUnlocked());
    }
    World->DestroyWorld(false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectEnergyCellTest, "DEFECT.Energy.CellRestore",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectEnergyCellTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    UClass* CharacterClass = LoadClass<ADEFECTCharacter>(nullptr,
        TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
    ADEFECTCharacter* Player = CharacterClass ? World->SpawnActor<ADEFECTCharacter>(CharacterClass,FVector(0,0,100),FRotator::ZeroRotator) : nullptr;
    ADefectEnergyCell* Cell = World->SpawnActor<ADefectEnergyCell>(FVector(0,0,30),FRotator::ZeroRotator);
    ADefectTarget* Target = World->SpawnActor<ADefectTarget>(FVector(500,0,100),FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Player"),Player) && TestNotNull(TEXT("Cell"),Cell) && TestNotNull(TEXT("Target"),Target))
    {
        UDefectEnergyComponent* Energy = Player->GetImplantEnergy();
        TestFalse(TEXT("Full energy leaves cell"), Cell->TryCollect(Player));
        TestFalse(TEXT("Not collected"), Cell->IsCollected());
        TestEqual(TEXT("Negative energy rejected"), Energy->RestoreEnergy(-20.0f), 0.0f);
        TestTrue(TEXT("Initial capture"), Energy->TryCapture(Target));
        TestEqual(TEXT("Capture cost"), Energy->GetEnergy(), 60.0f);
        TestEqual(TEXT("Partial restore"), Energy->RestoreEnergy(25.0f), 25.0f);
        const float Cooldown = Energy->GetCooldownRemaining();
        TestTrue(TEXT("Collect cell at 85"), Cell->TryCollect(Player));
        TestEqual(TEXT("Clamped to 100"), Energy->GetEnergy(), 100.0f);
        TestEqual(TEXT("Cooldown unchanged"), Energy->GetCooldownRemaining(), Cooldown);
        TestTrue(TEXT("Consumed"), Cell->IsCollected());
        TestFalse(TEXT("Not reusable"), Cell->TryCollect(Player));
    }
    World->DestroyWorld(false);
    return true;
}
#endif
