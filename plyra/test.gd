# SPDX-License-Identifier: MIT
extends SceneTree
const Veil = preload("res://aether_veil/veil.gd")
func _initialize() -> void:
    quit(1)
    assert(Veil.available())
    assert(Veil.KEYS.size() == 22)
    for key: String in Veil.KEYS:
        var i := Veil.KEYS.find(key)
        var frame := Veil.sample_frame(key, 2.125)
        assert(frame.size() == (20 if i < 14 else 4))
        assert(frame[0] == Veil.sample_band(key, 2.125, 0))
        assert(frame[0].distance_to(Veil.sample_band(key, 3.25)) > 0.001)
        assert(frame[0].is_equal_approx(Veil.sample_band(key, 2.125 + (120.0 if i < 13 else (40.0 if i == 13 else 2048.0)))))
        if i < 14:
            var total := 0.0
            for j in range(8,16):
                total += frame[j].dot(Vector4.ONE)
            assert(absf(total - 1.0) < 0.00001)
    assert(Veil.sample_frame("unknown", 1.0).is_empty())
    assert(Veil.sample_band("veil", 1.0, 4) == Vector4.ZERO)
    assert(Veil.sample_band("taiji", NAN) == Vector4.ZERO)
    assert(is_equal_approx(Veil.time_effect(8.0), 0.5))
    assert(is_equal_approx(Veil.time_effect(1805.0), -0.5))
    assert(Veil.time_effect(16) == 0.0 and Veil.time_effect(1810) == 0.0)
    var material := ShaderMaterial.new()
    material.shader = Shader.new()
    material.shader.code = "shader_type canvas_item; uniform int veil_scene; uniform vec4 veil_field[20]; uniform float veil_event;"
    assert(Veil.apply_to(material, "taiji", 4.0, 8.0))
    assert(material.get_shader_parameter(&"veil_scene") == 12)
    assert(material.get_shader_parameter(&"veil_field").size() == 20)
    assert(is_equal_approx(material.get_shader_parameter(&"veil_event"),0.5))
    assert(Veil.apply_to(material,"sigil",4.0,8.0) and material.get_shader_parameter(&"veil_event") == 0.0)
    print("PASS AetherVeilField · 22 scenes, signed bands, QFT mass, clock, periods, ShaderMaterial")
    quit(0)
