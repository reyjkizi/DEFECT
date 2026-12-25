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
#include "DefectText.h"
#include "Engine/Engine.h"

void ADefectHUD::BeginPlay()
{
    Super::BeginPlay();
    Mission = Cast<ADefectLabObjective>(UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
}

void ADefectHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    const ADEFECTPlayerController* Player = Cast<ADEFECTPlayerController>(GetOwningPlayerController());
    const bool bRussian = Player && Player->IsRussianLanguage();
    const auto T = [bRussian](const TCHAR* English) { return DefectText::Translate(English, bRussian); };
    if (const ADEFECTPlayerController* PC = Player)
    {
        if (PC->IsTransitioning())
        {
            const float Alpha = PC->GetTransitionAlpha();
            DrawRect(FLinearColor(0, 0, 0, Alpha), 0, 0, Canvas->ClipX, Canvas->ClipY);
            const FString Label = UDefectGameInstance::GetSectorNumber(this) == 1 ? T(TEXT("TRANSFER  /  POWER CIRCUIT")) : T(TEXT("TRANSFER  /  CORE CHAMBER"));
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
        const FString Language = FString::Printf(TEXT("L  %s  [RU / EN]   |   M  %s"),
            T(TEXT("LANGUAGE: ENGLISH")), Player && Player->IsSoundMuted() ? T(TEXT("SOUND: OFF")) : T(TEXT("SOUND: ON")));
        Centered(Language, Middle + 126, 1.0f, FLinearColor(0.15f, 0.95f, 0.80f));
        if (bDefeated)
        {
            Centered(T(TEXT("TRIAL FAILED")), Middle - 92, 2.0f, FLinearColor(1.0f, 0.18f, 0.2f));
            Centered(T(TEXT("VITAL SIGNS LOST")), Middle - 38, 1.2f);
            Centered(T(TEXT("R   RESTART     |     X   EXIT")), Middle + 18, 1.0f);
        }
        else if (bComplete)
        {
            const int32 Seconds = FMath::FloorToInt(Mission->GetElapsedSeconds());
            Centered(Sector == 1 ? T(TEXT("SECTOR 01 CLEAR")) : bCampaignFinal ? T(TEXT("MISSION COMPLETE")) : T(TEXT("TRIAL COMPLETE")),
                Middle - 92, 2.0f, FLinearColor(0.15f, 0.95f, 0.45f));
            Centered(FString::Printf(TEXT("%d / %d %s   |   %s %02d:%02d"),
                4 + PriorObjectives, TotalObjectives, T(TEXT("OBJECTIVES")), T(TEXT("TIME")), Seconds / 60, Seconds % 60), Middle - 38, 1.2f);
            if (Sector == 1) Centered(T(TEXT("TRANSFER UNAVAILABLE")), Middle + 18, 1.2f);
            Centered(T(TEXT("R   RESTART     |     X   EXIT")), Middle + (Sector == 1 ? 50 : 18), 1.0f);
        }
        else
        {
            Centered(TEXT("D E F E C T"), Middle - 142, 1.3f, FLinearColor(0.15f, 0.95f, 0.8f));
            Centered(T(TEXT("PAUSED")), Middle - 92, 2.0f);
            Centered(T(TEXT("ESC / P   RESUME     |     R   RESTART     |     X   EXIT")), Middle - 26, 1.0f);
            Centered(T(TEXT("WASD MOVE  |  MOUSE LOOK  |  SPACE JUMP")), Middle + 24, 1.0f);
            Centered(T(TEXT("LMB WEAKEN  |  E CAPTURE / INTERACT  |  Q RETURN")), Middle + 48, 1.0f);
            Centered(T(TEXT("F ALLY COMMAND  |  G RECALL  |  T DISMANTLE ALLY")), Middle + 72, 1.0f);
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
    const float Width = FMath::Clamp(Canvas->ClipX * 0.26f, 240.f, 340.f);
    DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 8, Width + 16, 102);
    DrawText(FString::Printf(TEXT("%s   %.0f / %.0f"), T(TEXT("IMPLANT ENERGY")), Energy->GetEnergy(), Energy->GetMaxEnergy()), FLinearColor::White, X, Y);
    DrawRect(FLinearColor(0.10f, 0.15f, 0.18f), X, Y + 24, Width, 10);
    DrawRect(Accent, X, Y + 24, Width * Ratio, 10);

    if (Health)
    {
        const float HealthX = Canvas->ClipX - Width - 24.0f;
        const float HealthRatio = FMath::Clamp(Health->GetHealth() / Health->GetMaxHealth(), 0.0f, 1.0f);
        const FLinearColor HealthColor = HealthRatio <= 0.3f ? FLinearColor(1.0f, 0.18f, 0.2f) : FLinearColor(0.25f, 0.85f, 0.4f);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), HealthX - 8, Y - 8, Width + 16, 102);
        DrawText(FString::Printf(TEXT("%s   %.0f / %.0f"), T(TEXT("HEALTH")), Health->GetHealth(), Health->GetMaxHealth()), FLinearColor::White, HealthX, Y);
        DrawRect(FLinearColor(0.10f, 0.15f, 0.18f), HealthX, Y + 24, Width, 10);
        DrawRect(HealthColor, HealthX, Y + 24, Width * HealthRatio, 10);
        DrawText(HealthRatio <= 0.3f ? T(TEXT("CRITICAL HEALTH")) : T(TEXT("VITAL SIGNS")), HealthColor, HealthX, Y + 40);
    }

    FString Status = T(TEXT("IMPLANT READY"));
    if (Energy->GetCooldownRemaining() > 0.0f)
    {
        Status = FString::Printf(TEXT("%s  %.1f %s"), T(TEXT("RECHARGING")), Energy->GetCooldownRemaining(), T(TEXT("s")));
    }
    else if (!Energy->CanCapture())
    {
        Status = T(TEXT("NOT ENOUGH ENERGY"));
    }
    DrawText(Status, Accent, X, Y + 40);
    const int32 AllyCount = Energy->GetAllyCount();
    const bool bAlliesFull = AllyCount >= Energy->GetMaxAllies();
    DrawText(FString::Printf(TEXT("%s  %d / %d"), T(TEXT("ALLIES")), AllyCount, Energy->GetMaxAllies()),
        bAlliesFull ? FLinearColor(1.0f, 0.63f, 0.18f) : FLinearColor::White, X, Y + 60);
    if (AllyCount > 0) DrawText(T(TEXT("G RECALL  |  T DISMANTLE")), FLinearColor::White, X, Y + 80);
    if (const ADefectTimedSwitch* Switch = Character->GetActiveInterference())
    {
        const FString Timer = Switch->GetRemainingTime() > 0.0f
            ? FString::Printf(TEXT("%s  %.1f %s"), T(TEXT("FIELD OFFLINE")), Switch->GetRemainingTime(), T(TEXT("s")))
            : T(TEXT("FIELD WAITING FOR CLEARANCE"));
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 42, Width + 16, 28);
        DrawText(Timer, FLinearColor(1.0f, 0.63f, 0.18f), X, Y - 36);
    }
    if (const ADefectLabObjective* Objective = Mission.Get())
    {
        const int32 Seconds = FMath::FloorToInt(Objective->GetElapsedSeconds());
        const FString Header = FString::Printf(TEXT("%s   %d / %d   %02d:%02d"),
            Sector == 1 ? T(TEXT("SECTOR 01")) : T(*Objective->GetMissionName()),
            Objective->GetCompletedCount() + PriorObjectives,
            TotalObjectives, Seconds / 60, Seconds % 60);
        const FString Hint = Objective->GetObjectiveText(bRussian);
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(Hint, TW, TH);
        const float HintScale = FMath::Min(1.f, (Canvas->ClipX - 2.f * X - 16.f) / FMath::Max(1.f, TW));
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, 72, FMath::Max(Width, TW * HintScale) + 16, 58);
        DrawRect(Accent, X - 8, 72, 3, 58);
        DrawText(Header, Accent, X, 80);
        DrawText(Hint, FLinearColor::White, X, 104, nullptr, HintScale);
    }
    DrawText(T(TEXT("ESC / P   PAUSE")), FLinearColor::White, X, 24);
    const float CenterX = Canvas->ClipX * 0.5f;
    const float CenterY = Canvas->ClipY * 0.5f;
    const EDefectFeedback Feedback = Character->GetRecentFeedback();
    const FLinearColor Reticle = Feedback == EDefectFeedback::Denied ? FLinearColor(1.0f, .32f, .18f)
        : Feedback == EDefectFeedback::Accepted || Feedback == EDefectFeedback::Hit ? FLinearColor(.15f, 1.f, .42f) : Accent;
    const float Spread = Feedback == EDefectFeedback::Pulse || Feedback == EDefectFeedback::Hit ? 7.f : 4.f;
    DrawRect(FLinearColor::Black, CenterX - 2, CenterY - 2, 4, 4);
    DrawRect(Reticle, CenterX - 1, CenterY - 1, 2, 2);
    DrawRect(Reticle, CenterX - Spread - 4, CenterY - 1, 4, 2);
    DrawRect(Reticle, CenterX + Spread, CenterY - 1, 4, 2);
    DrawRect(Reticle, CenterX - 1, CenterY - Spread - 4, 2, 4);
    DrawRect(Reticle, CenterX - 1, CenterY + Spread, 2, 4);
    if (Feedback == EDefectFeedback::Denied || Feedback == EDefectFeedback::Accepted || Feedback == EDefectFeedback::Hit)
    {
        const FString Message = Feedback == EDefectFeedback::Denied ? T(TEXT("ACTION UNAVAILABLE"))
            : Feedback == EDefectFeedback::Hit ? T(TEXT("TARGET HIT")) : T(TEXT("ACTION ACCEPTED"));
        float TW = 0.f, TH = 0.f;
        GetTextSize(Message, TW, TH);
        DrawRect(FLinearColor(.015f,.025f,.035f,.9f), CenterX - TW*.5f - 8, CenterY - 42, TW + 16, TH + 8);
        DrawText(Message, Reticle, CenterX - TW*.5f, CenterY - 38);
    }
    if (const ADefectScout* Scout = Character->GetControlledScout())
    {
        const FString RemoteStatus = T(TEXT("SCOUT CONTROL   |   E INTERACT   |   Q RETURN"));
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(RemoteStatus, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, 30, TW + 16, TH + 12);
        DrawText(RemoteStatus, Accent, CenterX - TW * 0.5f, 36);
        if (const ADefectTarget* Panel = Scout->GetAimedPanel())
        {
            const FString Prompt = Panel->IsCaptured() ? T(TEXT("SERVICE PANEL ACTIVE")) : T(TEXT("SERVICE PANEL  |  E ACTIVATE"));
            GetTextSize(Prompt, TW, TH);
            DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, CenterY + 22, TW + 16, TH + 12);
            DrawText(Prompt, Accent, CenterX - TW * 0.5f, CenterY + 28);
        }
        return;
    }
    const AActor* Aimed = Character->GetAimedActor();
    if (const ADefectAllyRelay* Relay = Cast<ADefectAllyRelay>(Aimed))
    {
        const FString Manual = Energy->CanCapture() ? T(TEXT("E OVERRIDE (40 ENERGY)")) : T(TEXT("E WAIT FOR ENERGY / COOLDOWN"));
        const FString Prompt = Relay->IsActivated() || Relay->IsLinkedDoorUnlocked() ? T(TEXT("GATE ALREADY OPEN"))
            : Relay->HasAssignment() ? FString(T(TEXT("ALLY EN ROUTE  |  G RECALL  |  "))) + Manual
            : AllyCount > 0 ? FString(T(TEXT("F SEND ALLY  |  "))) + Manual
            : Energy->CanCapture() ? T(TEXT("E / F OVERRIDE (40 ENERGY)"))
            : T(TEXT("OVERRIDE  |  WAIT FOR 40 ENERGY / COOLDOWN"));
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
                ? T(TEXT("FIELD OFFLINE"))
                : T(TEXT("FIELD SWITCH  |  E DISRUPT"));
            TargetColor = Accent;
        }
        else if (Target->IsScoutOnly())
        {
            TargetStatus = Target->IsCaptured() ? T(TEXT("SERVICE PANEL ACTIVE")) : T(TEXT("SERVICE PANEL  |  SCOUT REQUIRED"));
            TargetColor = Accent;
        }
        else if (Target->IsA<ADefectScout>())
        {
            TargetStatus = Target->IsCaptured() ? T(TEXT("SCOUT  |  E RECONNECT")) : T(TEXT("SCOUT  |  E CONTROL"));
            TargetColor = Accent;
        }
        else if (Target->IsCaptured())
        {
            if (Robot)
            {
                TargetStatus = Robot->IsHoldingPosition() ? T(TEXT("ALLY HOLDING  |  F FOLLOW"))
                    : Robot->GetAssignedRelay() ? T(TEXT("ALLY EN ROUTE  |  F HOLD"))
                    : Robot->IsEngagingEnemy() ? T(TEXT("ALLY ENGAGED  |  F HOLD"))
                    : T(TEXT("ALLY FOLLOWING  |  F HOLD"));
                TargetStatus += FString::Printf(TEXT("  |  %d%%"), Robot->GetIntegrity());
                if (Energy->OwnsAlly(Robot)) TargetStatus += T(TEXT("  |  T DISMANTLE"));
            }
            else TargetStatus = T(TEXT("CAPTURED"));
            TargetColor = FLinearColor(0.15f, 0.9f, 0.3f);
        }
        else if (!Target->CanBeCaptured())
        {
            TargetStatus = FString::Printf(TEXT("%s  %d%%  |  %s"), bHostile ? T(TEXT("HOSTILE")) : (bRobot ? T(TEXT("ROBOT")) : T(TEXT("PROTECTED"))), Target->GetIntegrity(), T(TEXT("LMB WEAKEN")));
            TargetColor = bHostile ? FLinearColor(1.0f, 0.18f, 0.2f) : FLinearColor(0.85f, 0.55f, 1.0f);
        }
        else if (bRobot && bAlliesFull)
        {
            TargetStatus = FString::Printf(TEXT("%s %d/%d  |  %d%%  |  %s %s"),
                T(TEXT("LIMIT")), AllyCount, Energy->GetMaxAllies(), Target->GetIntegrity(), T(TEXT("LMB")), Target->GetIntegrity() <= 30 ? T(TEXT("FINISH")) : T(TEXT("DAMAGE")));
            TargetColor = FLinearColor(1.0f, 0.63f, 0.18f);
        }
        else
        {
            if (bRobot)
            {
                TargetStatus = FString::Printf(TEXT("%s  %d%%  |  %s  |  %s %s"),
                    bHostile ? T(TEXT("HOSTILE")) : T(TEXT("WEAKENED")), Target->GetIntegrity(), T(TEXT("E CAPTURE")), T(TEXT("LMB")),
                    Target->GetIntegrity() <= 30 ? T(TEXT("FINISH")) : T(TEXT("DAMAGE")));
            }
            else
            {
                TargetStatus = Target->RequiresWeakening() ? T(TEXT("WEAKENED  |  E CAPTURE")) : T(TEXT("UNPROTECTED  |  E CAPTURE"));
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
