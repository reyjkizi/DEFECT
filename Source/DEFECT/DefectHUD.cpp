#include "DefectHUD.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectHealthComponent.h"
#include "DefectTarget.h"
#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectScout.h"
#include "DefectTimedSwitch.h"
#include "Engine/Canvas.h"
#include "DefectLabObjective.h"
#include "DefectGameInstance.h"
#include "DEFECTPlayerController.h"
#include "Kismet/GameplayStatics.h"

void ADefectHUD::BeginPlay()
{
    Super::BeginPlay();
    Mission = Cast<ADefectLabObjective>(UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
}

void ADefectHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    if (const ADEFECTPlayerController* PC = Cast<ADEFECTPlayerController>(GetOwningPlayerController()))
    {
        if (PC->IsTransitioning())
        {
            const float Alpha = PC->GetTransitionAlpha();
            DrawRect(FLinearColor(0, 0, 0, Alpha), 0, 0, Canvas->ClipX, Canvas->ClipY);
            const FString Label = UDefectGameInstance::GetSectorNumber(this) == 1 ? TEXT("TRANSFER  /  POWER CIRCUIT") : TEXT("TRANSFER  /  CORE CHAMBER");
            float TW = 0.0f, TH = 0.0f;
            GetTextSize(Label, TW, TH, nullptr, 1.3f);
            DrawText(Label, FLinearColor(0.15f, 0.95f, 0.8f, Alpha), (Canvas->ClipX - TW)*0.5f,
                Canvas->ClipY*0.5f, nullptr, 1.3f);
            return;
        }
        if (const float Alpha = PC->GetArrivalFadeAlpha(); Alpha > 0.0f)
        {
            DrawRect(FLinearColor(0, 0, 0, Alpha), 0, 0, Canvas->ClipX, Canvas->ClipY);
            return;
        }
    }
    const ADEFECTCharacter* Character = Cast<ADEFECTCharacter>(GetOwningPawn());
    if (!Character || !Character->GetImplantEnergy())
    {
        return;
    }

    const UDefectHealthComponent* Health = Character->GetHealth();
    const bool bDefeated = Character->IsDefeated();
    const bool bComplete = Mission.IsValid() && Mission->IsComplete();
    const int32 Sector = UDefectGameInstance::GetSectorNumber(this);
    const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    const int32 PriorObjectives = Session ? 4 * Session->GetPreviousSectorCount() : 0;
    const bool bCampaign = Sector == 1 || PriorObjectives > 0;
    const bool bCampaignFinal = Sector == 3 && bCampaign;
    const int32 TotalObjectives = bCampaign ? 12 : 4;
    if (bDefeated || bComplete || UGameplayStatics::IsGamePaused(this))
    {
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.85f), 0, 0, Canvas->ClipX, Canvas->ClipY);
        auto Centered = [this](const FString& Label, float Y, float Scale, FLinearColor Color = FLinearColor::White)
        {
            float TW = 0.0f, TH = 0.0f;
            GetTextSize(Label, TW, TH, nullptr, Scale);
            DrawText(Label, Color, (Canvas->ClipX - TW)*0.5f, Y, nullptr, Scale);
        };
        const float Middle = Canvas->ClipY * 0.5f;
        if (bDefeated)
        {
            Centered(TEXT("TRIAL FAILED"), Middle - 92, 2.0f, FLinearColor(1.0f, 0.18f, 0.2f));
            Centered(TEXT("VITAL SIGNS LOST"), Middle - 38, 1.2f);
            Centered(TEXT("R   RESTART     |     X   EXIT"), Middle + 18, 1.0f);
        }
        else if (bComplete)
        {
            const int32 Seconds = FMath::FloorToInt(Mission->GetElapsedSeconds());
            Centered(Sector == 1 ? TEXT("SECTOR 01 CLEAR") : bCampaignFinal ? TEXT("MISSION COMPLETE") : TEXT("TRIAL COMPLETE"),
                Middle - 92, 2.0f, FLinearColor(0.15f, 0.95f, 0.45f));
            Centered(FString::Printf(TEXT("%d / %d OBJECTIVES   |   TIME %02d:%02d"),
                4 + PriorObjectives, TotalObjectives, Seconds / 60, Seconds % 60), Middle - 38, 1.2f);
            if (Sector == 1) Centered(TEXT("TRANSFER UNAVAILABLE"), Middle + 18, 1.2f);
            Centered(TEXT("R   RESTART     |     X   EXIT"), Middle + (Sector == 1 ? 50 : 18), 1.0f);
        }
        else
        {
            Centered(TEXT("PAUSED"), Middle - 92, 2.0f);
            Centered(TEXT("ESC / P   RESUME     |     R   RESTART     |     X   EXIT"), Middle - 26, 1.0f);
            Centered(TEXT("WASD MOVE  |  MOUSE LOOK  |  SPACE JUMP"), Middle + 24, 1.0f);
            Centered(TEXT("LMB WEAKEN  |  E CAPTURE / INTERACT  |  Q RETURN"), Middle + 48, 1.0f);
            Centered(TEXT("F ALLY COMMAND  |  G RECALL  |  T DISMANTLE ALLY"), Middle + 72, 1.0f);
        }
        return;
    }

    if (Health && Health->WasRecentlyDamaged())
    {
        const FLinearColor HitColor(0.9f, 0.05f, 0.05f, 0.7f);
        DrawRect(HitColor, 0, 0, Canvas->ClipX, 8);
        DrawRect(HitColor, 0, Canvas->ClipY - 8, Canvas->ClipX, 8);
        DrawRect(HitColor, 0, 0, 8, Canvas->ClipY);
        DrawRect(HitColor, Canvas->ClipX - 8, 0, 8, Canvas->ClipY);
    }

    const UDefectEnergyComponent* Energy = Character->GetImplantEnergy();
    const float Ratio = FMath::Clamp(Energy->GetEnergy() / Energy->GetMaxEnergy(), 0.0f, 1.0f);
    const FLinearColor Accent = Energy->CanCapture() ? FLinearColor(0.15f, 0.95f, 0.80f) : FLinearColor(1.0f, 0.63f, 0.18f);
    constexpr float X = 24.0f;
    const float Y = Canvas->ClipY - 118.0f;
    constexpr float Width = 240.0f;
    DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 8, Width + 16, 102);
    DrawText(FString::Printf(TEXT("IMPLANT ENERGY   %.0f / %.0f"), Energy->GetEnergy(), Energy->GetMaxEnergy()), FLinearColor::White, X, Y);
    DrawRect(FLinearColor(0.10f, 0.15f, 0.18f), X, Y + 24, Width, 10);
    DrawRect(Accent, X, Y + 24, Width * Ratio, 10);

    if (Health)
    {
        const float HealthX = Canvas->ClipX - Width - 24.0f;
        const float HealthRatio = FMath::Clamp(Health->GetHealth() / Health->GetMaxHealth(), 0.0f, 1.0f);
        const FLinearColor HealthColor = HealthRatio <= 0.3f ? FLinearColor(1.0f, 0.18f, 0.2f) : FLinearColor(0.25f, 0.85f, 0.4f);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), HealthX - 8, Y - 8, Width + 16, 102);
        DrawText(FString::Printf(TEXT("HEALTH   %.0f / %.0f"), Health->GetHealth(), Health->GetMaxHealth()), FLinearColor::White, HealthX, Y);
        DrawRect(FLinearColor(0.10f, 0.15f, 0.18f), HealthX, Y + 24, Width, 10);
        DrawRect(HealthColor, HealthX, Y + 24, Width * HealthRatio, 10);
        DrawText(HealthRatio <= 0.3f ? TEXT("CRITICAL HEALTH") : TEXT("VITAL SIGNS"), HealthColor, HealthX, Y + 40);
    }

    FString Status = TEXT("IMPLANT READY");
    if (Energy->GetCooldownRemaining() > 0.0f)
    {
        Status = FString::Printf(TEXT("RECHARGING  %.1f s"), Energy->GetCooldownRemaining());
    }
    else if (!Energy->CanCapture())
    {
        Status = TEXT("NOT ENOUGH ENERGY");
    }
    DrawText(Status, Accent, X, Y + 40);
    const int32 AllyCount = Energy->GetAllyCount();
    const bool bAlliesFull = AllyCount >= Energy->GetMaxAllies();
    DrawText(FString::Printf(TEXT("ALLIES  %d / %d"), AllyCount, Energy->GetMaxAllies()),
        bAlliesFull ? FLinearColor(1.0f, 0.63f, 0.18f) : FLinearColor::White, X, Y + 60);
    if (AllyCount > 0) DrawText(TEXT("G RECALL  |  T DISMANTLE"), FLinearColor::White, X, Y + 80);
    if (const ADefectTimedSwitch* Switch = Character->GetActiveInterference())
    {
        const FString Timer = Switch->GetRemainingTime() > 0.0f
            ? FString::Printf(TEXT("FIELD OFFLINE  %.1f s"), Switch->GetRemainingTime())
            : TEXT("FIELD WAITING FOR CLEARANCE");
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 42, Width + 16, 28);
        DrawText(Timer, FLinearColor(1.0f, 0.63f, 0.18f), X, Y - 36);
    }
    if (const ADefectLabObjective* Objective = Mission.Get())
    {
        const int32 Seconds = FMath::FloorToInt(Objective->GetElapsedSeconds());
        const FString Header = FString::Printf(TEXT("%s   %d / %d   %02d:%02d"),
            Sector == 1 ? TEXT("SECTOR 01") : *Objective->GetMissionName(),
            Objective->GetCompletedCount() + PriorObjectives,
            TotalObjectives, Seconds / 60, Seconds % 60);
        const FString Hint = Objective->GetObjectiveText();
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(Hint, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, 72, FMath::Max(240.0f, TW) + 16, 58);
        DrawText(Header, Accent, X, 80);
        DrawText(Hint, FLinearColor::White, X, 104);
    }
    DrawText(TEXT("ESC / P   PAUSE"), FLinearColor::White, X, 24);
    const float CenterX = Canvas->ClipX * 0.5f;
    const float CenterY = Canvas->ClipY * 0.5f;
    DrawRect(FLinearColor::Black, CenterX - 3, CenterY - 3, 6, 6);
    DrawRect(Accent, CenterX - 1, CenterY - 1, 2, 2);
    if (const ADefectScout* Scout = Character->GetControlledScout())
    {
        const FString RemoteStatus = TEXT("SCOUT CONTROL   |   E INTERACT   |   Q RETURN");
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(RemoteStatus, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, 30, TW + 16, TH + 12);
        DrawText(RemoteStatus, Accent, CenterX - TW * 0.5f, 36);
        if (const ADefectTarget* Panel = Scout->GetAimedPanel())
        {
            const FString Prompt = Panel->IsCaptured() ? TEXT("SERVICE PANEL ACTIVE") : TEXT("SERVICE PANEL  |  E ACTIVATE");
            GetTextSize(Prompt, TW, TH);
            DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, CenterY + 22, TW + 16, TH + 12);
            DrawText(Prompt, Accent, CenterX - TW * 0.5f, CenterY + 28);
        }
        return;
    }
    const AActor* Aimed = Character->GetAimedActor();
    if (const ADefectAllyRelay* Relay = Cast<ADefectAllyRelay>(Aimed))
    {
        const FString Manual = Energy->CanCapture() ? TEXT("E OVERRIDE (40 ENERGY)") : TEXT("E WAIT FOR ENERGY / COOLDOWN");
        const FString Prompt = Relay->IsActivated() || Relay->IsLinkedDoorUnlocked() ? TEXT("GATE ALREADY OPEN")
            : Relay->HasAssignment() ? FString(TEXT("ALLY EN ROUTE  |  G RECALL  |  ")) + Manual
            : AllyCount > 0 ? FString(TEXT("F SEND ALLY  |  ")) + Manual
            : Energy->CanCapture() ? TEXT("E / F OVERRIDE (40 ENERGY)")
            : TEXT("OVERRIDE  |  WAIT FOR 40 ENERGY / COOLDOWN");
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(Prompt, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, CenterY + 22, TW + 16, TH + 12);
        DrawText(Prompt, Accent, CenterX - TW * 0.5f, CenterY + 28);
        return;
    }
    const ADefectTarget* Target = Cast<ADefectTarget>(Aimed);
    if (Target)
    {
        const ADefectRobot* Robot = Cast<ADefectRobot>(Target);
        const bool bRobot = Robot != nullptr;
        const bool bHostile = Robot && Robot->IsHostile();
        FString TargetStatus;
        FLinearColor TargetColor = FLinearColor::White;
        if (const ADefectTimedSwitch* Switch = Cast<ADefectTimedSwitch>(Target))
        {
            TargetStatus = Switch->IsInterferenceActive()
                ? TEXT("FIELD OFFLINE")
                : TEXT("FIELD SWITCH  |  E DISRUPT");
            TargetColor = Accent;
        }
        else if (Target->IsScoutOnly())
        {
            TargetStatus = Target->IsCaptured() ? TEXT("SERVICE PANEL ACTIVE") : TEXT("SERVICE PANEL  |  SCOUT REQUIRED");
            TargetColor = Accent;
        }
        else if (Target->IsA<ADefectScout>())
        {
            TargetStatus = Target->IsCaptured() ? TEXT("SCOUT  |  E RECONNECT") : TEXT("SCOUT  |  E CONTROL");
            TargetColor = Accent;
        }
        else if (Target->IsCaptured())
        {
            if (Robot)
            {
                TargetStatus = Robot->IsHoldingPosition() ? TEXT("ALLY HOLDING  |  F FOLLOW")
                    : Robot->GetAssignedRelay() ? TEXT("ALLY EN ROUTE  |  F HOLD")
                    : Robot->IsEngagingEnemy() ? TEXT("ALLY ENGAGED  |  F HOLD")
                    : TEXT("ALLY FOLLOWING  |  F HOLD");
                TargetStatus += FString::Printf(TEXT("  |  %d%%"), Robot->GetIntegrity());
                if (Energy->OwnsAlly(Robot)) TargetStatus += TEXT("  |  T DISMANTLE");
            }
            else TargetStatus = TEXT("CAPTURED");
            TargetColor = FLinearColor(0.15f, 0.9f, 0.3f);
        }
        else if (!Target->CanBeCaptured())
        {
            TargetStatus = FString::Printf(TEXT("%s  %d%%  |  LMB WEAKEN"), bHostile ? TEXT("HOSTILE") : (bRobot ? TEXT("ROBOT") : TEXT("PROTECTED")), Target->GetIntegrity());
            TargetColor = bHostile ? FLinearColor(1.0f, 0.18f, 0.2f) : FLinearColor(0.85f, 0.55f, 1.0f);
        }
        else if (bRobot && bAlliesFull)
        {
            TargetStatus = FString::Printf(TEXT("LIMIT %d/%d  |  %d%%  |  LMB %s"),
                AllyCount, Energy->GetMaxAllies(), Target->GetIntegrity(), Target->GetIntegrity() <= 30 ? TEXT("FINISH") : TEXT("DAMAGE"));
            TargetColor = FLinearColor(1.0f, 0.63f, 0.18f);
        }
        else
        {
            if (bRobot)
            {
                TargetStatus = FString::Printf(TEXT("%s  %d%%  |  E CAPTURE  |  LMB %s"),
                    bHostile ? TEXT("HOSTILE") : TEXT("WEAKENED"), Target->GetIntegrity(),
                    Target->GetIntegrity() <= 30 ? TEXT("FINISH") : TEXT("DAMAGE"));
            }
            else
            {
                TargetStatus = Target->RequiresWeakening() ? TEXT("WEAKENED  |  E CAPTURE") : TEXT("UNPROTECTED  |  E CAPTURE");
            }
            TargetColor = Accent;
        }
        float TextWidth = 0.0f, TextHeight = 0.0f;
        GetTextSize(TargetStatus, TextWidth, TextHeight);
        const float TextX = CenterX - TextWidth * 0.5f;
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), TextX - 8, CenterY + 22, TextWidth + 16, TextHeight + 12);
        DrawText(TargetStatus, TargetColor, TextX, CenterY + 28);
    }
}

