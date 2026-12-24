"""Verify actual game-world navigation and following across the lab; no map changes saved."""
import time
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
robot_class = unreal.load_class(None, "/Script/DEFECT.DefectRobot")
target_class = unreal.load_class(None, "/Script/DEFECT.DefectTarget")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
stage = 0
deadline = time.monotonic() + 30
last = "Waiting for PIE"
robot = None
player = None
terminal = None

def path(world, start, end):
    return unreal.NavigationSystemV1.find_path_to_location_synchronously(world, unreal.Vector(*start), unreal.Vector(*end))

def complete(p):
    return p and p.is_valid() and not p.is_partial()

def move_player(controller, pawn, x, y):
    rotation = unreal.Rotator(0, 0, 0)
    controller.set_control_rotation(rotation)
    pawn.set_actor_location(unreal.Vector(x, y, 105), False, True)
    pawn.set_actor_rotation(rotation, True)

def finish(ok, message):
    global stage
    if ok:
        unreal.log("DEFECT_NAV_CLEARANCE_VERIFIED: " + message)
    else:
        unreal.log_error("DEFECT_NAV_CLEARANCE_FAILED: " + message)
    levels.editor_request_end_play()
    stage = 3

def tick(dt):
    global stage, deadline, last, robot, player, terminal
    try:
        if stage == 3:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        world = editor.get_game_world()
        if world:
            controller = unreal.GameplayStatics.get_player_controller(world, 0)
            if controller:
                if stage == 0:
                    player = unreal.GameplayStatics.get_player_pawn(world, 0)
                    route = path(world, (-350, 0, 40), (50, 0, 40))
                    closed = path(world, (450, 0, 40), (1000, 0, 40))
                    if player and complete(route) and len(route.path_points) >= 3 and not complete(closed):
                        robots = unreal.GameplayStatics.get_all_actors_of_class(world, robot_class)
                        targets = unreal.GameplayStatics.get_all_actors_of_class(world, target_class)
                        robot = next(a for a in robots if a.get_actor_label() == "CaptureTarget_A")
                        terminal = next(a for a in targets if a.get_actor_label() == "CaptureTarget_B")
                        robot.set_actor_location(unreal.Vector(-350, 0, 100), False, True)
                        move_player(controller, player, 250, 140)
                        robot.set_editor_property("requires_weakening", False)
                        if not robot.try_capture():
                            raise RuntimeError("Test capture refused")
                        unreal.log("DEFECT_NAV_PIE_ROUTE: " + str([(round(p.x,1),round(p.y,1)) for p in route.path_points]))
                        stage = 1
                        deadline = time.monotonic() + 15
                    else:
                        last = f"waiting for usable runtime navmesh, route={complete(route)} closed={complete(closed)} pawn={bool(player)}"
                elif stage == 1:
                    pos = robot.get_actor_location()
                    last = "pillar follow position " + str(pos)
                    if abs(pos.x-50) <= 30 and abs(pos.y) <= 30:
                        if not terminal.try_capture():
                            raise RuntimeError("Could not open terminal")
                        move_player(controller, player, 1180, 140)
                        unreal.log("DEFECT_NAV_PIE_PILLAR: completed actual follow around pillar")
                        stage = 2
                        deadline = time.monotonic() + 20
                elif stage == 2:
                    pos = robot.get_actor_location()
                    opened = path(world, (450, 0, 40), (1000, 0, 40))
                    last = "exit follow position " + str(pos) + f" gate route={complete(opened)}"
                    if complete(opened) and abs(pos.x-980) <= 40 and abs(pos.y) <= 40:
                        finish(True, "actual ally followed around pillar and through opened door; closed door blocked")
                        return
    except Exception as exc:
        finish(False, repr(exc))
        return
    if time.monotonic() >= deadline:
        finish(False, last)

handle = unreal.register_slate_post_tick_callback(tick)
