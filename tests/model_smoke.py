from pathlib import Path
import subprocess as sp
import os
import argparse
import wave
import tempfile
from concurrent.futures import ThreadPoolExecutor

parser = argparse.ArgumentParser()
parser.add_argument("recordings", nargs="*", type=Path)
args = parser.parse_args()
recordings = [p.resolve() for p in args.recordings]
os.chdir(Path(__file__).resolve().parents[1])
model = Path("models/ei")
sdk = model/"edge-impulse-sdk"
out = Path(".pio/native/ei_1191901_v2")
out.mkdir(exist_ok=True, parents=True)
sources = list(Path("tests/native").rglob("*.cpp")) + [Path("main/AppML.cpp")]
sources.append(model/"tflite-model/tflite_learn_1191901_5_compiled.cpp")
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
headers = (p for folder in (model, Path("main"), Path("tests/native"))
           for p in folder.rglob("*") if p.suffix in (".h", ".hpp"))
header_time = max(p.stat().st_mtime_ns for p in headers)
def compile_file(p):
    obj = out / ("_".join(p.parts) + ".o")
    if not obj.exists() or obj.stat().st_mtime_ns < max(header_time, p.stat().st_mtime_ns):
        cpp = p.suffix != ".c"
        sp.run(["g++" if cpp else "gcc", "-std=gnu++17" if cpp else "-std=gnu11",
                "-Itests/native", "-Imain", "-I"+str(model), "-I"+str(sdk),
                "-DEIDSP_USE_ESP_DSP=0", "-DEI_CLASSIFIER_TFLITE_ENABLE_ESP_NN=0",
                "-O1", "-ffunction-sections", "-fdata-sections", "-c", str(p), "-o", str(obj)], check=True)
    return str(obj)
with ThreadPoolExecutor(2) as pool:
    objects = list(pool.map(compile_file, sources))
exe = str(out/"model.exe")
sp.run(["g++", "-Wl,--gc-sections", *objects, "-o", exe], check=True)
sp.run([exe], check=True)
for path in recordings:
    with wave.open(str(path), "rb") as wav, tempfile.TemporaryDirectory() as tmp:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (16000, 1, 2):
            raise ValueError(f"{path.name} requires 16 kHz mono PCM16")
        frames = wav.getnframes()
        if frames < 16000:
            raise ValueError(f"{path.name} has no complete 1 s window")
        pcm = Path(tmp)/"samples.pcm"
        pcm.write_bytes(wav.readframes(frames))
        print(path.name, "trailing samples omitted:", frames % 16000, flush=True)
        sp.run([exe, str(pcm)], check=True)
