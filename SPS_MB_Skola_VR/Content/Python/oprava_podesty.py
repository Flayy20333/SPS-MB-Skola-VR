"""Jednorázová úprava označených míst v mapě Skola_VR."""
from pathlib import Path
import unreal as u


def opravit():
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    if project.name != "SPS_MB_Skola_VR" or world.get_path_name() != "/Game/SPS/Skola_VR.Skola_VR":
        raise RuntimeError("Otevři mapu Skola_VR v projektu SPS_MB_Skola_VR.")
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    current = list(actors.get_all_level_actors())

    def one(name):
        matches = [a for a in current if a.get_actor_label() == "Chodba C | " + name]
        if len(matches) != 1:
            raise RuntimeError("Očekáván jeden objekt: " + name)
        return matches[0]

    if any(a.get_actor_label() == "Chodba C | Vstupní stupeň 1" for a in current):
        return
    ceiling = one("Souvislý strop nad podestou")
    extension = one("Strop nad prodloužením")
    wall = one("Pravá stěna dlouhé podesty")
    coating = one("Spodní pás prodloužení")
    one("Podlaha k čelním dveřím")
    obsolete = ("Pilíř boční chodby", "Parapet boční chodby", "Překlad boční chodby",
                "Dvojité okenní pole", "Rám okna do výklenku", "Meziokenní pás")
    remove = [a for a in current if 670 < a.get_actor_location().x < 695
              and 1890 < a.get_actor_location().y < 2310
              and any(key in a.get_actor_label() for key in obsolete)]
    if not remove:
        raise RuntimeError("Označené okenní pole se nepodařilo najít.")
    cube = u.load_asset("/Engine/BasicShapes/Cube")
    finish = one("Horní stupeň").static_mesh_component.get_material(0)
    if not cube or not finish:
        raise RuntimeError("Chybí geometrie nebo materiál stupně.")

    def span(actor, start, end):
        pos, scale = actor.get_actor_location(), actor.get_actor_scale3d()
        actor.modify()
        actor.set_actor_location(u.Vector(pos.x, (start + end) / 2, pos.z), False, False)
        actor.set_actor_scale3d(u.Vector(scale.x, (end - start) / 100, scale.z))

    def tread(label, x0, x1, y0, y1, bottom, top):
        pos = u.Vector((x0+x1)/2, (y0+y1)/2, (top+bottom)/2)
        a = actors.spawn_actor_from_class(u.StaticMeshActor, pos)
        a.static_mesh_component.set_static_mesh(cube)
        a.static_mesh_component.set_material(0, finish)
        a.set_actor_scale3d(u.Vector((x1-x0)/100, (y1-y0)/100, (top-bottom)/100))
        a.set_actor_label("Chodba C | " + label)
        a.set_folder_path("Chodba C")

    with u.ScopedEditorTransaction("Oprava pravé stěny, stropu a nástupu"):
        for a in remove + [extension]:
            actors.destroy_actor(a)
        span(ceiling, 1823, 2546)
        # Existing WC corner wall ends at y=2045.5.
        span(wall, 2045.5, 2546)
        span(coating, 2045.5, 2546)
        tread("Vstupní stupeň 1", 675, 802, 1765, 1795, -50, -33)
        tread("Vstupní stupeň 2", 675, 802, 1795, 1825, -50, -16.5)
        # Close the two deeper ends of the transverse stair at the far landing.
        tread("Doběh spodního stupně", 802, 832, 2022, 2052, -26.67, -13.33)
        tread("Doběh u podesty", 832, 848, 1992, 2022, -40, -26.67)
        tread("Napojení na podestu", 832, 848, 2022, 2052, -40, -13.33)
    if not u.EditorLoadingAndSavingUtils.save_map(world, "/Game/SPS/Skola_VR"):
        raise RuntimeError("Uložení mapy selhalo.")
    u.log("Oprava podesty uložena.")


opravit()
