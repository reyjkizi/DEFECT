# Core Finale Implementation Plan

> For agentic workers: use superpowers:executing-plans. Steps use checkbox syntax.
**Goal:** соединить три сектора и закончить коротким боем за эвакуацию.
**Architecture:** GameInstance хранит число пройденных секторов и один незавершённый снимок; PlayerController выбирает следующую карту. LabObjective получает CoreTerminal и подсчитывает живых враждебных роботов, открывает единственный FinalGate после отключения ядра.
**Tech Stack:** UE 5.7 C++, Python Editor.
**Spec:** docs/superpowers/specs/2026-12-25-core-finale-design.md

## Global Constraints
- Не изменять предыдущие карты и боевой баланс.
- Сохранить отдельный запуск Sector02; весь прогресс и 12/12 в кампании.
- Один терминал открывает отсеки, выход только после нейтрализации всех охранников.

## Review Focus
- Два последовательных переноса состояния, блокировка дублирования незавершённого снимка.
- Низкая энергия на входе, ноль союзников и полный лимит союзников не блокируют финал.
- До ядра и при живом противнике шлюз закрыт.
- Рестарт кампании с финала возвращает в 01, отдельный запуск остаётся отдельным.
- Вход и выход из отсека доступны после открытия, navmesh динамически обновляется.

## Task 1: Travel and final arena
- [x] Расширить DefectCampaignTest: второй снимок (HP 75, энергия 70, время 71), отклонение дубликата до восстановления, проверку времени и ресурсов.
- [x] RED: собрать DEFECTEditor и запустить DEFECT.Campaign.TravelState.
- [x] Изменить GameInstance, Character, Controller, Objective, HUD; добавить CoreTerminal, счёт охраны, шлюз; создать Lvl_Sector03_Core через Tools/create_sector03_core.py; включить карту в упаковку.
- [x] GREEN: native suite, PIE кампании через три сектора и отдельный финал; проверка физической двери и открытия отсеков.
- [x] Коммит после проверки.
