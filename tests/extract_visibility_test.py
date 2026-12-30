"""Extract ROM car, track and scenery visibility decisions for bounded fixtures."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"vec3_from_fixed_point", "vec3_subtract", "vec3_dot",
         "vec3_distance_squared",
         "scene_memory_allocate", "scene_empty_depth_buckets", "polygon_sort_into_buckets",
         "heap_allocate"}
natives = {
    # Recovered in src/game_car_draw.cpp, src/game_scene_objects.cpp, src/game_track_list.cpp,
    # src/game_track_section.cpp and src/game_arena.cpp.
    "track_list_visible_sections", "track_section_draw", "scene_draw_cars", "course_object_draw", "frame_arena_allocate", "car_queue_draw",
    "frame_callback_is_set", "scene_append_draw", "triangle_blend_colors", "vec3_add_scaled_in_place",
    "vec3_subtract_in_place", "vec3_subtract", "rotation_scale", "matrix_copy",
    "car_sound_release", "car_sound_update_events", "model_transform_rigid_points", "reflection_make_texture_coordinates",
    "rsp_end_job_with_signal", "scene_memory_copy_matrix", "scene_memory_placed_models", "scene_memory_model_reference",
    "scene_memory_reflecting_model_reference", "scene_memory_node", "car_shadow_place_and_shape",
    "vec3_copy", "model_transform_articulated_points", "scene_memory_articulated_model_reference", "polygon_clip_and_add", "sdk_rmonPrintf_empty",
    "matrix_level", "course_sound_request", "view_volume_prepare", "view_volume_test_box",
    "sdk_guScaleF", "rsp_matrix_move", "scene_memory_matrices",
}
# src/game_polygon_draw.cpp has the port's own body; the ROM's is compared with it.
renamed = {"polygon_sort_into_buckets": "rom_polygon_sort_into_buckets"}
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        if match[1] in roots:
            functions[match[1]] = match[0]
if roots - functions.keys():
    raise SystemExit(f"Missing translated bodies: {roots - functions.keys()}")
calls = set()
for name, body in functions.items():
    calls.update(re.findall(r"\b(\w+)\(rdram, ctx\);", body))
    # The translated distance helper includes an alternate entry after the
    # squared-distance return. The test aborts if any indirect call is reached.
    if "LOOKUP_FUNC" in body and name != "vec3_distance_squared":
        raise SystemExit("Unexpected indirect visibility-test call")
if calls - natives - roots:
    raise SystemExit(f"Unexpected visibility-test boundary: {calls - natives - roots}")
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {n}(uint8_t*, recomp_context*);" for n in sorted(natives | roots)) +
    "\n".join(f"\nvoid {n}(uint8_t*, recomp_context*);" for n in renamed.values()) +
    "\n" + "\n".join(functions[n].replace(f" {n}(", f" {renamed.get(n, n)}(", 1) for n in sorted(roots)), encoding="utf-8")
