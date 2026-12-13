import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    for name in ("esp_http_server.h","esp_netif.h","mdns.h","esp_log.h","esp_event.h",
                 "esp_rmaker_core.h","freertos/FreeRTOS.h","freertos/task.h",
                 "esp_rmaker_common_events.h","esp_wifi.h","esp_random.h","esp_check.h",
                 "network_provisioning/manager.h","network_provisioning/scheme_softap.h"):
        header=Path(tmp)/name
        header.parent.mkdir(exist_ok=True)
        header.touch()
    for test in ("network","web_host","rainmaker_host"):
        exe=str(Path(tmp)/(test+".exe"))
        subprocess.run(["g++","-std=c++17","-Wall","-Wextra","-Werror","-I"+tmp,
                        "tests/"+test+".cpp","-o",exe],cwd=root,check=True)
        subprocess.run([exe],check=True,timeout=15)
