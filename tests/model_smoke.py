from pathlib import Path
import subprocess as sp
import os
from concurrent.futures import ThreadPoolExecutor

os.chdir(Path(__file__).resolve().parents[1])
sdk = Path("models/ei/edge-impulse-sdk")
out = Path(".pio/native")
out.mkdir(exist_ok=True, parents=True)
sources = list(Path("tests/native").rglob("*.cpp")) + [Path("main/AppML.cpp")]
sources += list(Path("models/ei/tflite-model").glob("*.cpp"))
sources += list((sdk/"dsp").rglob("*.cpp"))
names = set("""common error_reporter kernel_util_lite portable_tensor_utils quantization_util
reference_portable_tensor_utils tensor_utils memory_helpers micro_context micro_log micro_utils
flatbuffer_conversions micro_allocator micro_allocation_info greedy_memory_planner
non_persistent_arena_buffer_allocator persistent_arena_buffer_allocator single_arena_buffer_allocator
flatbuffer_utils flatbuffer_conversions_bridge schema_utils op_resolver op_resolver_bridge
micro_error_reporter conv conv_common pooling pooling_common reshape fully_connected
fully_connected_common softmax softmax_common kernel_util_micro micro_tensor_utils""".split())
sources += [p for p in (sdk/"tensorflow/lite").rglob("*.cc") if p.stem in names]
sources.append(sdk/"tensorflow/lite/c/common.c")
def compile_file(p):
    obj = out / ("_".join(p.parts) + ".o")
    if not obj.exists() or obj.stat().st_mtime < p.stat().st_mtime:
        cpp = p.suffix != ".c"
        sp.run(["g++" if cpp else "gcc", "-std=gnu++17" if cpp else "-std=gnu11",
                "-Itests/native", "-Imain", "-Imodels/ei", "-I"+str(sdk),
                "-O1", "-ffunction-sections", "-fdata-sections", "-c", str(p), "-o", str(obj)], check=True)
    return str(obj)
with ThreadPoolExecutor(2) as pool:
    objects = list(pool.map(compile_file, sources))
exe = str(out/"model.exe")
sp.run(["g++", "-Wl,--gc-sections", *objects, "-o", exe], check=True)
sp.run([exe], check=True)
