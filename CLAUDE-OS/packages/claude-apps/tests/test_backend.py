"""Unit tests for the claude-apps backend (no Qt, no root, no hardware needed).

    python3 -m unittest discover -s packages/claude-apps/tests
"""
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from claudeos import ai, display, drivers, gaming, profiles, sysinfo  # noqa: E402

KSCREEN = {
    "outputs": [
        {"id": 1, "name": "DP-1", "connected": True, "enabled": True, "priority": 1, "scale": 1.5,
         "currentModeId": "3", "vrrPolicy": 2,
         "modes": [{"id": "1", "name": "1920x1080@60", "refreshRate": 60.0, "size": {"width": 1920, "height": 1080}},
                   {"id": "2", "name": "3840x2160@60", "refreshRate": 59.997, "size": {"width": 3840, "height": 2160}},
                   {"id": "3", "name": "3840x2160@144", "refreshRate": 143.856, "size": {"width": 3840, "height": 2160}}]},
        {"id": 2, "name": "HDMI-A-1", "connected": True, "enabled": True, "priority": 2, "scale": 1.0,
         "currentModeId": "7",
         "modes": [{"id": "7", "name": "1920x1080@60", "refreshRate": 60.0, "size": {"width": 1920, "height": 1080}}]},
        {"id": 3, "name": "DP-2", "connected": False, "modes": []},
    ]
}

UBUNTU_DRIVERS = """\
== /sys/devices/pci0000:00/0000:00:01.0/0000:01:00.0 ==
modalias : pci:v000010DEd00002786sv00001043sd000088F2bc03sc00i00
vendor   : NVIDIA Corporation
model    : AD104 [GeForce RTX 4070]
driver   : nvidia-driver-580-open - distro non-free recommended
driver   : nvidia-driver-580 - distro non-free
driver   : nvidia-driver-570-server - distro non-free
driver   : xserver-xorg-video-nouveau - distro free builtin
"""

VULKANINFO = """\
Devices:
========
GPU0:
	apiVersion         = 1.4.312
	driverVersion      = 580.95.5.0
	vendorID           = 0x10de
	deviceType         = PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
	deviceName         = NVIDIA GeForce RTX 4070
	driverName         = NVIDIA
	driverInfo         = 580.95.05
GPU1:
	apiVersion         = 1.4.318
	deviceType         = PHYSICAL_DEVICE_TYPE_CPU
	deviceName         = llvmpipe (LLVM 20.1.8, 256 bits)
	driverName         = llvmpipe
	driverInfo         = Mesa 25.2.3
"""

CPUINFO = """\
processor	: 0
model name	: AMD Ryzen 7 7800X3D 8-Core Processor
physical id	: 0
core id		: 0
flags		: fpu cx16 lahf_lm popcnt sse4_1 sse4_2 ssse3 avx avx2 bmi1 bmi2 f16c fma movbe xsave svm

processor	: 1
model name	: AMD Ryzen 7 7800X3D 8-Core Processor
physical id	: 0
core id		: 0
flags		: fpu cx16 lahf_lm popcnt sse4_1 sse4_2 ssse3 avx avx2 bmi1 bmi2 f16c fma movbe xsave svm

processor	: 2
model name	: AMD Ryzen 7 7800X3D 8-Core Processor
physical id	: 0
core id		: 1
flags		: fpu cx16 lahf_lm popcnt sse4_1 sse4_2 ssse3 avx avx2 bmi1 bmi2 f16c fma movbe xsave svm
"""


class DisplayTest(unittest.TestCase):
    def test_outputs(self):
        outs = display.outputs(json.dumps(KSCREEN))
        self.assertEqual([o["name"] for o in outs], ["DP-1", "HDMI-A-1"])  # disconnected DP-2 left out
        dp = outs[0]
        self.assertEqual(dp["current"]["refresh"], 143.86)
        self.assertEqual(dp["max_refresh"], 143.86)
        self.assertEqual(dp["vrr_policy"], "automatic")
        self.assertTrue(dp["vrr_capable"])
        self.assertTrue(dp["primary"])
        self.assertEqual(dp["modes"][0]["id"], "3")  # largest and fastest first
        self.assertFalse(outs[1]["vrr_capable"])  # no vrrPolicy key = no VRR support
        self.assertIsNone(outs[1]["vrr_policy"])

    def test_input_validation(self):
        with self.assertRaises(ValueError):
            display.set_vrr("DP-1", "sometimes")
        with self.assertRaises(ValueError):
            display.set_mode("DP-1; rm -rf /", "1")
        with self.assertRaises(ValueError):
            display.set_mode("DP-1", "1.mode.2")
        with self.assertRaises(ValueError):
            display.set_scale("DP-1", 9)


class DriversTest(unittest.TestCase):
    def test_parse_ubuntu_drivers(self):
        d = drivers.parse_ubuntu_drivers(UBUNTU_DRIVERS)
        self.assertEqual(len(d), 4)
        rec = [x for x in d if x["recommended"]]
        self.assertEqual([x["package"] for x in rec], ["nvidia-driver-580-open"])
        self.assertTrue(rec[0]["open"])
        self.assertFalse(rec[0]["free"])
        self.assertTrue(d[2]["server"])
        self.assertTrue(d[3]["builtin"])

    def test_state_without_nvidia(self):
        with mock.patch.object(drivers, "gpus", return_value=[{"vendor_id": "0x1af4", "vendor": "virtio"}]), \
             mock.patch.object(drivers, "installed_nvidia", return_value=[]), \
             mock.patch.object(drivers, "secure_boot", return_value="enabled"):
            st = drivers.status()
        self.assertEqual(st["state"], "no-nvidia")
        self.assertEqual(st["drivers"], [])

    def test_state_reboot_needed(self):
        with mock.patch.object(drivers, "gpus", return_value=[{"vendor_id": "0x10de", "vendor": "NVIDIA"}]), \
             mock.patch.object(drivers, "installed_nvidia", return_value=["nvidia-driver-580-open"]), \
             mock.patch.object(drivers, "nvidia_loaded", return_value=False), \
             mock.patch.object(drivers, "nvidia_smi", return_value=None), \
             mock.patch.object(drivers, "secure_boot", return_value="enabled"):
            st = drivers.status(check_available=False)
        self.assertEqual(st["state"], "reboot-needed")


class GamingTest(unittest.TestCase):
    def test_parse_vulkaninfo(self):
        devs = gaming.parse_vulkaninfo(VULKANINFO)
        self.assertEqual([d["name"] for d in devs], ["NVIDIA GeForce RTX 4070", "llvmpipe (LLVM 20.1.8, 256 bits)"])
        self.assertEqual(devs[0]["api"], "1.4.312")
        self.assertEqual(devs[0]["type"], "PHYSICAL_DEVICE_TYPE_DISCRETE_GPU")
        self.assertEqual(devs[1]["driver_info"], "Mesa 25.2.3")

    def test_mangohud_toggle(self):
        with tempfile.TemporaryDirectory() as d:
            f = Path(d) / "environment.d/90-claude-mangohud.conf"
            with mock.patch.object(gaming, "MANGOHUD_ENV", f):
                self.assertTrue(gaming.set_mangohud_global(True)["mangohud_global"])
                self.assertIn("MANGOHUD=1", f.read_text())
                self.assertFalse(gaming.set_mangohud_global(False)["mangohud_global"])
                self.assertFalse(f.exists())


class ProfilesTest(unittest.TestCase):
    def test_parse_ppd_list(self):
        text = "  performance:\n    CpuDriver:\tamd_pstate\n\n* balanced:\n    CpuDriver:\tamd_pstate\n\n  power-saver:\n"
        self.assertEqual(profiles.parse_ppd_list(text), ["performance", "balanced", "power-saver"])

    def test_four_profiles(self):
        self.assertEqual(list(profiles.PROFILES), ["balanced", "performance", "gaming", "power-saving"])
        self.assertTrue(profiles.PROFILES["gaming"]["gamemode"])

    def test_apply_falls_back_without_performance(self):
        with tempfile.TemporaryDirectory() as d, \
             mock.patch.object(profiles, "STATE_FILE", Path(d) / "profile"), \
             mock.patch.object(profiles, "ppd_profiles", return_value=["balanced", "power-saver"]), \
             mock.patch.object(profiles, "run") as run, \
             mock.patch.object(profiles, "_set_gamemode"), mock.patch.object(profiles, "_set_indexing"), \
             mock.patch.object(profiles, "ppd_current", return_value="balanced"), \
             mock.patch.object(profiles, "gamemode_status", return_value="inactive"), \
             mock.patch.object(profiles, "gamemode_held", return_value=False):
            res = profiles.apply("performance")
            run.assert_called_once_with(["powerprofilesctl", "set", "balanced"], timeout=30)
            self.assertTrue(res["degraded"])
            self.assertEqual(res["profile"], "performance")
            with self.assertRaises(ValueError):
                profiles.apply("turbo")


    def test_refused_power_profile_still_applies_gamemode(self):
        # polkit refuses powerprofilesctl outside the active session
        with tempfile.TemporaryDirectory() as d, \
             mock.patch.object(profiles, "STATE_FILE", Path(d) / "profile"), \
             mock.patch.object(profiles, "ppd_profiles", return_value=["balanced", "power-saver"]), \
             mock.patch.object(profiles, "run", side_effect=RuntimeError("Not authorized")), \
             mock.patch.object(profiles, "_set_gamemode") as gm, \
             mock.patch.object(profiles, "_set_indexing") as idx, \
             mock.patch.object(profiles, "ppd_current", return_value="balanced"), \
             mock.patch.object(profiles, "gamemode_status", return_value="active"), \
             mock.patch.object(profiles, "gamemode_held", return_value=True):
            res = profiles.apply("gaming")
            gm.assert_called_once_with(True)
            idx.assert_called_once_with(False)
            self.assertTrue(res["degraded"])
            self.assertTrue(any("could not set the power profile" in n for n in res["notes"]))
            self.assertEqual((Path(d) / "profile").read_text(), "gaming\n")

class SysinfoTest(unittest.TestCase):
    def test_cpu_info(self):
        c = sysinfo.cpu_info(CPUINFO)
        self.assertEqual(c["model"], "AMD Ryzen 7 7800X3D 8-Core Processor")
        self.assertEqual((c["threads"], c["cores"]), (3, 2))
        self.assertEqual(c["x86_64_level"], "x86-64-v3")
        self.assertTrue(c["virtualization"])


class AiClientTest(unittest.TestCase):
    def test_not_installed(self):
        with mock.patch.object(ai, "ADMIN", "/nonexistent/claude-ai-admin"):
            self.assertEqual(ai.status(), {"installed": False, "state": "absent"})
            with self.assertRaises(RuntimeError):
                ai.admin("enable")

    def test_ask_requires_enabled_and_consent(self):
        with mock.patch.object(ai, "status", return_value={"state": "blocked", "consent": True}):
            with self.assertRaises(RuntimeError):
                ai.ask("hello")
        with mock.patch.object(ai, "status", return_value={"state": "enabled", "consent": False}):
            with self.assertRaises(PermissionError):
                ai.ask("hello")

    def test_unknown_admin_action(self):
        with self.assertRaises(ValueError):
            ai.admin("rm -rf")

    def test_consent_file(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(ai, "CONSENT", Path(d) / "ai.json"), \
             mock.patch.object(ai, "ADMIN", "/nonexistent"):
            ai.set_consent(True)
            self.assertTrue(ai._consent())
            ai.set_consent(False)
            self.assertFalse(ai._consent())


class Ki18nTest(unittest.TestCase):
    def test_substitution(self):
        try:
            from claudeos.ki18n import _subst, _trp
        except ImportError:
            self.skipTest("PySide6 not installed")
        self.assertEqual(_subst("%1 of %2", ("3", 4.0)), "3 of 4")
        self.assertEqual(_subst("%1 and %3", ("a",)), "a and %3")
        self.assertEqual(_trp(None, None, "%1 file", "%1 files", 2), "%1 files")


if __name__ == "__main__":
    os.environ.setdefault("LC_ALL", "C.UTF-8")
    unittest.main()
