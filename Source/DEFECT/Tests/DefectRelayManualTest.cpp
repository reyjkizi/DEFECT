#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectRobot.h"
#include "DefectEnergyComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectRelayManualTest, "DEFECT.Relay.ManualAndSharedDoor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectRelayManualTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"),World)) return false;
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(600,0,150),FRotator::ZeroRotator);
    ADefectDoor* OtherDoor = World->SpawnActor<ADefectDoor>(FVector(1200,0,150),FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(0,0,6),FRotator::ZeroRotator);
    ADefectAllyRelay* Other = World->SpawnActor<ADefectAllyRelay>(FVector(900,0,6),FRotator::ZeroRotator);
    ADefectRobot* Ally = World->SpawnActor<ADefectRobot>(FVector(-300,0,100),FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(),TEXT("Door"));
    if (TestNotNull(TEXT("Door"),Door) && TestNotNull(TEXT("OtherDoor"),OtherDoor) &&
        TestNotNull(TEXT("Relay"),Relay) && TestNotNull(TEXT("Other"),Other) &&
        TestNotNull(TEXT("Ally"),Ally) && TestNotNull(TEXT("Link"),Link))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        Link->SetObjectPropertyValue_InContainer(Relay,Door);
        Link->SetObjectPropertyValue_InContainer(Other,OtherDoor);
        Door->DispatchBeginPlay(); OtherDoor->DispatchBeginPlay();
        Relay->DispatchBeginPlay(); Other->DispatchBeginPlay();
        OtherDoor->Open();
        UStaticMeshComponent* Collision = Cast<UStaticMeshComponent>(Other->GetRootComponent());
        TestTrue(TEXT("Original relay still blocks visibility traces"), Collision &&
            Collision->GetCollisionEnabled() == ECollisionEnabled::QueryOnly &&
            Collision->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block);
        TestTrue(TEXT("Original collision mesh is hidden"), Collision && !Collision->IsVisible());
        TArray<UStaticMeshComponent*> Meshes;
        Other->GetComponents<UStaticMeshComponent>(Meshes);
        UStaticMeshComponent* Visual = nullptr;
        for (UStaticMeshComponent* Mesh : Meshes)
        {
            if (Mesh != Collision && Mesh->GetMaterialIndex(TEXT("M_DefectIndicator")) != INDEX_NONE)
                Visual = Mesh;
        }
        TestTrue(TEXT("Relay visual is visible and noncolliding"), Visual && Visual->IsVisible() &&
            Visual->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
        UMaterialInstanceDynamic* MI = Visual ? Cast<UMaterialInstanceDynamic>(
            Visual->GetMaterial(Visual->GetMaterialIndex(TEXT("M_DefectIndicator")))) : nullptr;
        FLinearColor Color;
        if (TestNotNull(TEXT("Relay material"),MI))
        {
            TestTrue(TEXT("Color parameter"),MI->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),Color));
            TestTrue(TEXT("Green when common door was opened externally"),Color.G > 0.75f && Color.B < 0.3f);
        }
        TestFalse(TEXT("External opening is not relay activation"),Other->IsActivated());
        TestFalse(TEXT("External door cannot charge"),Other->TryManualOverride(Energy));
        TestEqual(TEXT("No cost for open door"),Energy->GetEnergy(),100.0f);

        Ally->ApplyWeakening(); Ally->ApplyWeakening();
        TestTrue(TEXT("Capture ally"),Energy->TryCapture(Ally));
        TestTrue(TEXT("Assign living ally"),Relay->AssignRobot(Ally));
        TestFalse(TEXT("Manual cooldown denied"),Relay->TryManualOverride(Energy));
        TestTrue(TEXT("Assignment preserved on rejection"),Relay->HasAssignment());
        Energy->AdvanceTime(2.1f);
        const float Before = Energy->GetEnergy();
        TestFalse(TEXT("F emergency unavailable with living ally"),Relay->TryEmergencyOverride(Energy));
        TestTrue(TEXT("E manual works despite assignment"),Relay->TryManualOverride(Energy));
        TestTrue(TEXT("Door open"),Door->IsUnlocked());
        TestEqual(TEXT("Manual cost"),Energy->GetEnergy(),Before-40.0f);
        TestFalse(TEXT("Assignment cancelled"),Relay->HasAssignment());
        TestTrue(TEXT("Living ally retained"),Energy->OwnsAlly(Ally));
        TestTrue(TEXT("Ally returns to following"),!Ally->GetAssignedRelay() && !Ally->IsHoldingPosition());
        Energy->AdvanceTime(10.0f);
        TestFalse(TEXT("No paid repeat"),Relay->TryManualOverride(Energy));
        TestEqual(TEXT("No repeat cost"),Energy->GetEnergy(),90.0f);
    }
    World->DestroyWorld(false);
    return true;
}
#endif