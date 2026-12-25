#include "DefectGameInstance.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectHealthComponent.h"
#include "DefectTarget.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectCampaignTest, "DEFECT.Campaign.TravelState",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDefectCampaignTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    UClass* CharacterClass = LoadClass<ADEFECTCharacter>(nullptr,
        TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
    ADEFECTCharacter* From = CharacterClass ? World->SpawnActor<ADEFECTCharacter>(CharacterClass,FVector(0,0,100),FRotator::ZeroRotator) : nullptr;
    ADEFECTCharacter* To = CharacterClass ? World->SpawnActor<ADEFECTCharacter>(CharacterClass,FVector(600,0,100),FRotator::ZeroRotator) : nullptr;
    ADefectTarget* Target = World->SpawnActor<ADefectTarget>(FVector(300,300,100),FRotator::ZeroRotator);
    UDefectGameInstance* Session = NewObject<UDefectGameInstance>();
    if (TestNotNull(TEXT("From"),From) && TestNotNull(TEXT("To"),To) && TestNotNull(TEXT("Target"),Target))
    {
        TestFalse(TEXT("No pending progress"), Session->RestorePlayer(To));
        From->GetHealth()->ApplyDamage(25);
        TestTrue(TEXT("Capture spends energy"), From->GetImplantEnergy()->TryCapture(Target));
        From->GetImplantEnergy()->AdvanceTime(1.0f);
        TestTrue(TEXT("Snapshot successful"), Session->SavePlayer(From,42.0f));
        TestTrue(TEXT("Sector completed"), Session->HasPreviousSector());
        TestEqual(TEXT("Elapsed"), Session->GetPreviousSeconds(),42.0f);
        TestTrue(TEXT("Apply snapshot"), Session->RestorePlayer(To));
        TestEqual(TEXT("Health carried"),To->GetHealth()->GetHealth(),75.0f);
        TestEqual(TEXT("Energy carried"),To->GetImplantEnergy()->GetEnergy(),60.0f);
        TestEqual(TEXT("Cooldown carried"),To->GetImplantEnergy()->GetCooldownRemaining(),1.0f);
        TestEqual(TEXT("Regen delay carried"),To->GetImplantEnergy()->GetRegenDelayRemaining(),2.0f);
        To->GetImplantEnergy()->AdvanceTime(1.0f);
        TestEqual(TEXT("No regeneration early"),To->GetImplantEnergy()->GetEnergy(),60.0f);
        TestFalse(TEXT("Snapshot cannot be reapplied"),Session->RestorePlayer(To));
        To->GetImplantEnergy()->AdvanceTime(2.0f);
        TestEqual(TEXT("Normal regeneration resumes"),To->GetImplantEnergy()->GetEnergy(),70.0f);
        TestTrue(TEXT("Second sector saves another snapshot"),Session->SavePlayer(To,71.0f));
        TestFalse(TEXT("Pending snapshot cannot be overwritten"),Session->SavePlayer(From,72.0f));
        TestEqual(TEXT("Cumulative seconds"),Session->GetPreviousSeconds(),71.0f);
        TestTrue(TEXT("Second snapshot restores"),Session->RestorePlayer(From));
        TestEqual(TEXT("Second snapshot health"),From->GetHealth()->GetHealth(),75.0f);
        TestEqual(TEXT("Second snapshot energy"),From->GetImplantEnergy()->GetEnergy(),70.0f);
        Session->ResetCampaign();
        TestFalse(TEXT("Restart clears previous sector"),Session->HasPreviousSector());
        TestEqual(TEXT("Restart clears elapsed"),Session->GetPreviousSeconds(),0.0f);
        TestFalse(TEXT("No stale snapshot"),Session->RestorePlayer(To));
        TestFalse(TEXT("Negative duration rejected"),Session->SavePlayer(From,-1.0f));
    }
    World->DestroyWorld(false);
    return true;
}
#endif