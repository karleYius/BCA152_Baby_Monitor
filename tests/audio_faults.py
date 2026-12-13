import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    # The desktop test translation unit supplies the simulated IDF functions.
    for name in ("driver/i2s_std.h","esp_heap_caps.h","esp_timer.h","esp_log.h","nvs.h",
                 "freertos/FreeRTOS.h","freertos/queue.h","freertos/task.h"):
        file = Path(tmp)/name
        file.parent.mkdir(exist_ok=True)
        file.touch()
    exe = str(Path(tmp)/"faults.exe")
    subprocess.run(["g++","-std=c++20","-I"+tmp,"tests/audio_faults.cpp","-o",exe],
                   check=True,cwd=root)
    for failure in range(11):
        subprocess.run([exe,str(failure)], check=True,timeout=10)
    print("PASS 10 initialization failures, allocation cleanup, partial read and full PCM windows with start/stop callbacks")
