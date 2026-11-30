"""Instrument copies of pinned RT64 code; reference sources remain read-only."""
import hashlib
import json
from pathlib import Path
import shlex
import subprocess
from explicit_present import patch_explicit_present


def checked_replace(source, seam, replacement, count=1):
    if source.count(seam) != count:
        raise RuntimeError("RT64 profiling seam changed: " + seam)
    return source.replace(seam, replacement)


def instrument_framebuffer_queries(source):
    # The scratch player has one State. Allocate once at setup and reuse the
    # query pair only after the existing framebuffer queue fence completes.
    namespace = """namespace RT64 {
    namespace {
        std::unique_ptr<RenderQueryPool> prototypeFramebufferQuery;
        void prototypeFramebufferResult(const char* name) {
            prototypeFramebufferQuery->queryResults();
            const auto* stamps = prototypeFramebufferQuery->getResults();
            if (stamps[1] < stamps[0]) std::abort();
            prototype_rt64_phase(name, double(stamps[1] - stamps[0]) / 1000000.0, 0, 1);
        }
    }
"""
    source = checked_replace(source, "namespace RT64 {\n", namespace)
    source = checked_replace(source, "    State::~State() { }",
                             "    State::~State() { prototypeFramebufferQuery.reset(); }")
    seam = "        this->ext = ext;"
    return checked_replace(source, seam, seam + """
        prototypeFramebufferQuery = ext.device->createQueryPool(2);
        if (!prototypeFramebufferQuery) std::abort();""")


def instrument_profile(source):
    source = instrument_framebuffer_queries(source)
    start = source.index("    void State::fullSync() {")
    end = source.index("\n    void State::", start + 1)
    body = source[start:end]
    body = body.replace("    void State::fullSync() {", '    void State::fullSync() {\n        PrototypeRT64Timer full_timer{"full_sync"};')
    command_list = "ext.framebufferGraphicsWorker->commandList"
    begin = f"{command_list}->begin();"
    close = f"{command_list}->end();"
    for padding, name in ((16, "framebuffer_readback_device"), (12, "framebuffer_upload_device")):
        indent = "\n" + " " * padding
        body = checked_replace(body, indent + begin, indent + begin
                               + indent + f"{command_list}->resetQueryPool(prototypeFramebufferQuery.get(), 0, 2);"
                               + indent + f"{command_list}->writeTimestamp(prototypeFramebufferQuery.get(), 0);")
        body = checked_replace(body, indent + close,
                               indent + f"{command_list}->writeTimestamp(prototypeFramebufferQuery.get(), 1);"
                               + indent + close)
        wait = indent + "ext.framebufferGraphicsWorker->wait();"
        body = checked_replace(body, wait, wait + indent + f'prototypeFramebufferResult("{name}");')
    for call, count, name in [
        ("ext.textureCache->waitForGPUUploads();", 2, "texture_upload_wait"),
        ("ext.framebufferGraphicsWorker->execute();", 2, "framebuffer_execute"),
        ("ext.rasterShaderCache->shaderUber->waitForPipelineCreation();", 1, "pipeline_creation_wait"),
        ("fullSyncFramebufferPairTiles(workload, workload.fbPairs[f], loadOpCursor, rdpTileCursor);", 1, "pair_tiles"),
        ("fullSyncFramebufferPairTiles(workload, fbPair, loadOpCursor, rdpTileCursor);", 1, "pair_tiles"),
        ("ext.drawDataUploader->commandListCopyResources(ext.framebufferGraphicsWorker);", 1, "draw_copy_commands"),
        ("ext.transformsUploader->commandListCopyResources(ext.framebufferGraphicsWorker);", 1, "transform_copy_commands"),
        ("ext.framebufferGraphicsWorker->wait();", 2, "framebuffer_gpu_wait"),
        ("framebufferRenderer->waitForUploaders();", 1, "framebuffer_upload_wait"),
        ("ext.drawDataUploader->wait();", 1, "draw_upload_wait"),
        ("ext.transformsUploader->wait();", 1, "transform_upload_wait"),
    ]:
        body = checked_replace(body, call, '{ PrototypeRT64Timer timer{"' + name + '"}; ' + call + ' }', count)
    # Sequential checkpoints partition fullSync without changing scope or
    # moving dependency calls. Nested wait timers remain inclusive diagnostics.
    boundaries = [
        ("        // Validate all tile copies", "stage_prepare"),
        ("        // Ensure there's as many GPU tiles", "stage_tiles_and_calls"),
        ("        // Make sure pipelines for the ubershader", "stage_upload_setup"),
        ("        // Evict from the texture cache", "stage_framebuffer_processing"),
        ("        // Advance the workload queue", "stage_materials_and_cache"),
    ]
    for marker, name in boundaries:
        if body.count(marker) != 1:
            raise RuntimeError("RT64 fullSync stage seam changed: " + marker)
        body = body.replace(marker, '        stage_timer.checkpoint("' + name + '");\n' + marker)
    body = body.replace('PrototypeRT64Timer full_timer{"full_sync"};',
                        'PrototypeRT64Timer full_timer{"full_sync"};\n        PrototypeRT64Stages stage_timer;')
    source = source[:start] + body + source[end:]
    pair_start = source.index("    void State::fullSyncFramebufferPairTiles(")
    pair_end = source.index("\n    void State::", pair_start + 1)
    pair_body = source[pair_start:pair_end]
    for marker, replacement in [
        ("        auto loadOperation =", '        PrototypeRT64Accum loads{"tile_loads"}, uploads{"tile_uploads"};\n        auto loadOperation ='),
        ("            const auto &loadOp = workload.drawData.loadOperations[loadOpIndex];", "            PrototypeRT64AccumScope timer{loads};\n            const auto &loadOp = workload.drawData.loadOperations[loadOpIndex];"),
        ("            auto &callTile = workload.drawData.callTiles[rdpTileIndex];", "            PrototypeRT64AccumScope timer{uploads};\n            auto &callTile = workload.drawData.callTiles[rdpTileIndex];"),
    ]:
        if pair_body.count(marker) != 1:
            raise RuntimeError("RT64 tile profiling seam changed: " + marker)
        pair_body = pair_body.replace(marker, replacement)
    source = source[:pair_start] + pair_body + source[pair_end:]

    return source


def instrument_decode(source):
    seam = "        DisplayList* decodeTriangles(State* state, DisplayList* triangleData, size_t array_length) {"
    if source.count(seam) != 1:
        raise RuntimeError("RT64 raw triangle profiling seam changed")
    return source.replace(seam, seam + "\n            PrototypeRT64Operation timer{RT64Operation::DecodeTriangles};")


def instrument_texture(source):
    start = source.index("    void TextureManager::uploadEmpty")
    end = source.index("    void TextureManager::dumpTexture", start)
    body = source[start:end]
    raw_start = body.index("        XXH3_state_t xxh3;")
    raw_end = body.index("        if (hashSet.find(hash)", raw_start)
    raw = body[raw_start:raw_end].replace(
        "        const uint8_t *TMEM = reinterpret_cast<const uint8_t *>(state->rdp->TMEM);\n", ""
    ).replace("const uint64_t hash =", "return")
    body = body[:raw_start] + (
        "        const uint8_t *TMEM = reinterpret_cast<const uint8_t *>(state->rdp->TMEM);\n"
        "        const auto hash = [&] {\n"
        "            PrototypeRT64Operation timer{RT64Operation::TextureHash};\n"
        + "".join("    " + line for line in raw.splitlines(keepends=True)) + "        }();\n"
    ) + body[raw_end:]
    hash_line = "        uint64_t hash = TMEMHasher::hash(TMEM, loadTile, width, height, tlut, TMEMHasher::CurrentHashVersion);"
    if body.count(hash_line) != 1:
        raise RuntimeError("RT64 texture hash profiling seam changed")
    body = body.replace(hash_line, (
        "        const auto hash = [&] {\n"
        "            PrototypeRT64Operation timer{RT64Operation::TextureHash};\n"
        "            return TMEMHasher::hash(TMEM, loadTile, width, height, tlut, TMEMHasher::CurrentHashVersion);\n"
        "        }();"
    ))
    for key in ("replacementHash", "hash"):
        needle = f"        if (hashSet.find({key}) == hashSet.end()) {{\n"
        expected = 1 if key == "replacementHash" else 2
        if body.count(needle) != expected:
            raise RuntimeError("RT64 texture cache profiling seam changed")
        parts = body.split(needle)
        body = parts[0]
        for part in parts[1:]:
            miss, tail = part.split("        }\n", 1)
            if "textureCache->queueGPUUploadTMEM(" not in miss:
                raise RuntimeError("RT64 texture cache miss profiling seam changed")
            body += (
                "        {\n"
                "            PrototypeRT64Operation timer{RT64Operation::TextureCache};\n"
                f"            if (hashSet.find({key}) == hashSet.end()) {{\n"
                + "".join("    " + line for line in miss.splitlines(keepends=True))
                + "            } else {\n"
                "                prototype_rt64_texture_hit();\n"
                "            }\n"
                "        }\n" + tail
            )
    return source[:start] + body + source[end:]


def build_rt64_profile(reference, output, compiler, *, profile=True, explicit_present=False, profile_texture=True):
    entries = json.loads((reference / "compile_commands.json").read_text())
    here = Path(__file__).resolve().parent

    def state(source):
        if profile:
            source = instrument_profile(source)
        return patch_explicit_present(source) if explicit_present else source

    files = [("hle/rt64_state.cpp", state)]
    if profile:
        files.append(("gbi/rt64_gbi_rdp.cpp", instrument_decode))
        if profile_texture:
            files.append(("hle/rt64_rdp_tmem.cpp", instrument_texture))
    objects, provenance = [], []
    log = output / "rt64-profile-build.log"
    with log.open("w") as diagnostics:
        for file, transform in files:
            entry = next(e for e in entries if e["file"].replace("\\", "/").endswith("/" + file))
            original = Path(entry["file"]).read_bytes()
            source = transform(original.decode().replace("\r\n", "\n"))
            copied = output / ("profile_" + Path(file).name)
            copied.write_text(('#include "rt64_profile_clock.h"\n' if profile else "") + source, encoding="utf-8")
            obj = copied.with_suffix(".o")
            command = shlex.split(entry["command"])
            command[0] = compiler
            command[command.index("-o") + 1] = str(obj)
            command[command.index("-c") + 1] = str(copied)
            command.extend(["-I", str(Path(entry["file"]).parent), "-I", str(here)])
            result = subprocess.run(command, cwd=entry["directory"], stdout=diagnostics, stderr=subprocess.STDOUT)
            if result.returncode:
                raise RuntimeError(f"Copied RT64 compilation failed for {file}. See {log}")
            objects.append(str(obj))
            provenance.append({
                "source": entry["file"], "source_sha256": hashlib.sha256(original).hexdigest(),
                "copied_sha256": hashlib.sha256(copied.read_bytes()).hexdigest(), "compile_command": command,
            })
    (output / "rt64-profile-source.json").write_text(json.dumps({
        "profile": profile, "explicit_present": explicit_present,
        "clock_header_sha256": hashlib.sha256((here / "rt64_profile_clock.h").read_bytes()).hexdigest(),
        "files": provenance,
    }, indent=2))
    return objects
