#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

namespace
{
    void MakeHostile(ADefectRobot* Robot)
    {
        if (const FBoolProperty* Prop = FindFProperty<FBoolProperty>(ADefectRobot::StaticClass(), TEXT("bHostile")))
            Prop->SetPropertyValue_InContainer(Robot, true);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAllyCombatTest, "DEFECT.Robot.AllyCombat",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectAllyCombatTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectRobot* Ally = World->SpawnActor<ADefectRobot>(FVector(0,0,100),FRotator::ZeroRotator);
    ADefectRobot* Enemy = World->SpawnActor<ADefectRobot>(FVector(120,0,100),FRotator::ZeroRotator);
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(0,-300,100),FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Ally"),Ally) && TestNotNull(TEXT("Enemy"),Enemy) && TestNotNull(TEXT("Leader"),Leader))
    {
        MakeHostile(Enemy);
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestTrue(TEXT("Weaken once"),Ally->ApplyWeakening());
        TestTrue(TEXT("Weaken twice"),Ally->ApplyWeakening());
        TestTrue(TEXT("Capture"),Energy->TryCapture(Ally));
        TestEqual(TEXT("Capture does not repair damage"),Ally->GetIntegrity(),40);
        Ally->AdvanceMovement(0.1f,Leader);
        TestEqual(TEXT("Friendly robot damages hostile"),Enemy->GetIntegrity(),70);
        Enemy->AdvanceMovement(0.1f,Leader);
        TestEqual(TEXT("Enemy retaliates against ally"),Ally->GetIntegrity(),25);
        Ally->AdvanceMovement(0.1f,Leader);
        Enemy->AdvanceMovement(0.1f,Leader);
        TestEqual(TEXT("Ally attack cooldown"),Enemy->GetIntegrity(),70);
        TestEqual(TEXT("Enemy attack cooldown"),Ally->GetIntegrity(),25);
        Ally->AdvanceMovement(1.25f,Leader);
        Enemy->AdvanceMovement(1.25f,Leader);
        TestEqual(TEXT("Second allied attack"),Enemy->GetIntegrity(),40);
        TestEqual(TEXT("Second enemy attack"),Ally->GetIntegrity(),10);
        TestFalse(TEXT("Player cannot pulse its own ally"),Ally->ApplyWeakening());
        Enemy->AdvanceMovement(1.25f,Leader);
        TestTrue(TEXT("Ally killed"),!IsValid(Ally) || Ally->IsActorBeingDestroyed());
        TestEqual(TEXT("Destruction frees slot"),Energy->GetAllyCount(),0);
    }
    World->DestroyWorld(false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAllyCombatOrdersTest, "DEFECT.Robot.CombatOrders",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectAllyCombatOrdersTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"),World)) return false;
    ADefectRobot* Ally = World->SpawnActor<ADefectRobot>(FVector(0,0,100),FRotator::ZeroRotator);
    ADefectRobot* Enemy = World->SpawnActor<ADefectRobot>(FVector(0,120,100),FRotator::ZeroRotator);
    ADefectRobot* Neutral = World->SpawnActor<ADefectRobot>(FVector(0,-120,100),FRotator::ZeroRotator);
    ATargetPoint* Leader = World->SpawnActor<ATargetPoint>(FVector(-300,0,100),FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(900,0,150),FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(650,0,6),FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(), TEXT("Door"));
    if (TestNotNull(TEXT("Ally"),Ally) && TestNotNull(TEXT("Enemy"),Enemy) && TestNotNull(TEXT("Neutral"),Neutral)
        && TestNotNull(TEXT("Leader"),Leader) && TestNotNull(TEXT("Door"),Door) && TestNotNull(TEXT("Relay"),Relay)
        && TestNotNull(TEXT("Link"),Link))
    {
        MakeHostile(Enemy);
        Link->SetObjectPropertyValue_InContainer(Relay,Door);
        Door->DispatchBeginPlay();
        Relay->DispatchBeginPlay();
        Ally->ApplyWeakening(); Ally->ApplyWeakening(); Ally->TryCapture();
        TestTrue(TEXT("Relay assignment"),Relay->AssignRobot(Ally));
        const FVector Before = Ally->GetActorLocation();
        Ally->AdvanceMovement(0.1f,Leader);
        TestEqual(TEXT("Relay order overrides combat"),Enemy->GetIntegrity(),100);
        TestTrue(TEXT("Ally moves towards relay"),Ally->GetActorLocation().X > Before.X);
        Ally->SetHoldingPosition(true);
        Ally->SetActorLocation(Before,false);
        const FVector Held = Ally->GetActorLocation();
        Ally->AdvanceMovement(1.25f,Leader);
        TestEqual(TEXT("Holding ally attacks only in reach"),Enemy->GetIntegrity(),70);
        TestTrue(TEXT("Holding ally never moves"),Ally->GetActorLocation().Equals(Held));
        TestEqual(TEXT("Neutral is never damaged"),Neutral->GetIntegrity(),100);
        Ally->SetHoldingPosition(false);
        Leader->SetActorLocation(FVector(-1800,0,100),false);
        Ally->AdvanceMovement(1.25f,Leader);
        TestEqual(TEXT("Ally does not chase away from leader"),Enemy->GetIntegrity(),70);
        TestTrue(TEXT("Ally follows distant leader"),Ally->GetActorLocation().X < Held.X);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
