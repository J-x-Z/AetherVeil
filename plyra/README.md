# Aether Veil for Plyra Mobile

[Download the ARM64 extension](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Plyra-arm64.zip) to sample the quantum fields behind all 22 Aether Veil wallpapers. The extension provides field values and timing signals through Godot and C. Your shader draws the scene.

## Quick start with Godot 4.7+

Copy the `aether_veil` folder from the release ZIP into the root of your Godot project. The extension registers `AetherVeilField` and can run alongside `PlyraVeilField`.

Attach this script to a node to sample the first band and a complete frame of Taiji.

```gdscript
extends Node

const Veil = preload("res://aether_veil/veil.gd")

func _ready() -> void:
    if Veil.available():
        var t := Time.get_ticks_msec() * 0.001
        var band := Veil.sample_band("taiji", t, 0)
        var frame := Veil.sample_frame("taiji", t)
        print(band)
        print(frame.size())  # 20
```

## GDScript API

Use `seconds` for elapsed animation time and `seconds_in_hour` for the number of seconds since the start of the current local hour, from 0 up to but excluding 3600. Keeping the clocks separate lets the animation run continuously across hour boundaries.

| Member | Behavior |
| --- | --- |
| `Veil.KEYS` | Lists all 22 scene keys in stable index order, including `taiji`, `prism`, and `sigil`. |
| `Veil.sample_band(key, seconds, band)` | Returns one signed `Vector4`. Band indices start at zero. Invalid input returns `Vector4.ZERO`. |
| `Veil.sample_frame(key, seconds)` | Returns a `PackedVector4Array` with 20 entries for 3D scenes and Proteus (`sigil`), or 4 for classic 2D scenes. Invalid input returns an empty array. |
| `Veil.time_effect(seconds_in_hour)` | Returns positive progress during the hourly effect, negative progress during the half-hour effect, and zero when idle. |
| `Veil.apply_to(material, key, seconds, seconds_in_hour)` | Sets `int veil_scene`, `vec4 veil_field[20]`, and `float veil_event` on a `ShaderMaterial`. Returns `true` on success. All 2D scenes set `veil_event` to zero. |

For 3D scenes and Proteus, the 20 vectors have the following layout.

| Band indices | Contents |
| --- | --- |
| 0–3 | Transverse coherence directions |
| 4–7 | Z expectation values and contrast |
| 8–15 | Probabilities for 32 quantum Fourier transform (QFT) bins |
| 16–19 | Eight complex Fourier coefficients |

The four bands for classic 2D scenes contain observables from a 14-qubit path graph. Consecutive samples for the same scene and time on the same thread reuse one circuit evaluation.

## Load alongside a Plyra resource pack

On ARM64 macOS or Linux, include the built `veil.gd` in `plyra-mobile.pck`. Put the extension descriptor and the library for your platform in a `native` directory next to the pack.

```text
plyra-mobile.pck
native/
  aether_veil.gdextension
  libaether_veil.dylib       # macOS
  libaether_veil.so          # Linux
```

Before sampling, call `Veil.load_for_plyra(pack_path)` with the absolute path to the pack verified by the launcher. Proceed only if the call returns `true`. The loader checks the SHA-256 digests of the descriptor and library against the values embedded in the built script. Existing Plyra extension files can stay in place.

## C API

Include [av_field.h](av_field.h). Use the zero-based scene index from `Veil.KEYS` and supply your own output buffers.

| Function | Result |
| --- | --- |
| `av_sample_frame(seconds, scene, out)` | Writes 80 floats to `float out[80]`. For classic 2D scenes, the last 64 floats are zero. |
| `av_sample_band(seconds, scene, band, out)` | Writes one band to `float out[4]`. |
| `av_time_effect(seconds_in_local_hour)` | Returns the same signed progress value as `Veil.time_effect`. |

Both sampling functions return `0` on success and leave the output buffer unchanged on failure.

## Platform support

The release includes ARM64 libraries for three platforms.

| Platform | Verification and packaging |
| --- | --- |
| macOS | Tested with Godot 4.7.2 on Apple silicon. |
| Android | Tested through the native API. Include `libaether_veil_android.so` in your Android export. |
| Linux | Expects Godot to have loaded `libc` and `libm`. This build has not been tested on a Linux device. |

## Build from source

On an Apple silicon Mac, install Godot 4.7 or later, AetherLang 0.3.2, and the Xcode Command Line Tools. For the full build, also install LLD and the Android NDK and set `ANDROID_NDK_HOME`. Run the build from the repository root.

```sh
bash plyra/build.sh build/plyra
```

For macOS only, run the following command.

```sh
VEIL_MAC_ONLY=1 bash plyra/build.sh build/plyra
```

The build generates the Godot interface header, compiles the libraries, embeds the file digests in `veil.gd`, and runs the headless Godot tests.

## License

Aether Veil is available under the MIT License. AetherLang retains its Apache-2.0 license. The Godot interface header retains Godot's MIT license notice.
