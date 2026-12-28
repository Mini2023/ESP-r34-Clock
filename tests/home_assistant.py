"""Parse the shipped YAML and render every template against a device fixture."""
from pathlib import Path
from jinja2 import Environment, StrictUndefined
import yaml

class Loader(yaml.SafeLoader):
    pass

Loader.add_constructor("!secret", lambda loader, node: ("secret", loader.construct_scalar(node)))
package = yaml.load(Path("web/cyd.yaml").read_text(), Loader=Loader)
status, = package["rest"]
api = "http://cyd-display.local/api/"
assert status["resource"] == api + "status"
headers = {"X-CYD": "1", "X-CYD-Automation": ("secret", "cyd_dashboard_token")}
assert status["headers"] == headers
env = Environment(undefined=StrictUndefined)
data = dict(mode=3, power=1, brightness=65, timer=dict(ms=1001),
            usb=dict(online=1, cpu=12, gpu=31, ram=53))
sensors = status["binary_sensor"] + status["sensor"]
assert len({s["unique_id"] for s in sensors}) == len(sensors)
assert [env.from_string(s["value_template"]).render(value_json=data) for s in sensors] == [
    "True", "Uhr", "65", "2", "12", "31", "53"]
for online, gpu, expected in [(0, -1, [False]*3), (1, -1, [True, False, True]), (1, 0, [True]*3)]:
    data["usb"].update(online=online, gpu=gpu)
    assert [env.from_string(s["availability"]).render(value_json=data) == "True"
            for s in sensors if "availability" in s] == expected
controls = package["rest_command"]
for name, path, body in [("display", "settings", "power=1"), ("brightness", "settings", "brightness=30"),
                         ("mode", "mode", "mode=3"), ("timer", "mode", "timer=start")]:
    command = controls["cyd_" + name]
    assert command["method"] == "post" and command["url"] == api + path
    assert command["headers"] == headers and command["content_type"] == "text/plain"
    key, value = body.split("=")
    assert env.from_string(command["payload"]).render({key: value}) == body
print("PASS Home Assistant package, 7 sensors and 4 actions")
