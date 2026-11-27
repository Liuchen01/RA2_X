#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
《红警：中华崛起》菜单 UI 音效生成器（零依赖，只用标准库）

输出：16-bit / 44100 Hz / 单声道 PCM WAV
资产：ui_click.wav（主点击）、ui_hover.wav（焦点移动）、ui_back.wav（返回）

音色定位：老式军用控制面板 / 红警风格终端
  - 层 1：机械按键的高频噪声瞬态（"咔"）
  - 层 2：两声短促的电子确认滴声（方波味，带金属泛音）
  - 层 3：一点低频"咚"，给点击以重量感
所有音效都很短（55~160ms），避免连续操作时拖泥带水。

调音色只改本文件的参数，重跑一次即可，不需要重新导入引擎：
    python tools/generate_ui_sfx.py
"""

import math
import os
import random
import struct
import wave

SR = 44100                 # 采样率
PEAK = 0.89                # 目标峰值（留 headroom，避免多声叠加削波）
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                       "..", "RA2X", "Content", "Audio", "UI")


def env_exp(i, n, tau_s, attack_s=0.001):
    """指数衰减包络 + 极短淡入，防止起音爆音。"""
    t = i / SR
    a = min(1.0, t / attack_s) if attack_s > 0 else 1.0
    return a * math.exp(-t / tau_s)


def add_noise_click(buf, t0, dur_s, tau_s, amp, rng):
    """机械按键瞬态：白噪声经一阶高通（差分）后指数衰减。"""
    start = int(t0 * SR)
    n = int(dur_s * SR)
    prev = 0.0
    for i in range(n):
        p = start + i
        if p >= len(buf):
            break
        white = rng.uniform(-1.0, 1.0)
        hp = white - prev * 0.86          # 一阶高通，去掉低频"噗"声
        prev = white
        buf[p] += hp * amp * env_exp(i, n, tau_s)


def add_tone(buf, t0, freq, dur_s, tau_s, amp, harmonics=(1.0, 0.28, 0.12)):
    """带少量奇次谐波的电子滴声（方波味但不过刺）。"""
    start = int(t0 * SR)
    n = int(dur_s * SR)
    for i in range(n):
        p = start + i
        if p >= len(buf):
            break
        t = i / SR
        s = 0.0
        for h, weight in enumerate(harmonics, start=1):
            s += weight * math.sin(2.0 * math.pi * freq * h * t)
        buf[p] += s * amp * env_exp(i, n, tau_s)


def add_sweep(buf, t0, f0, f1, dur_s, tau_s, amp):
    """频率指数下滑，用于"返回 / 取消"。相位要积分，不能直接 sin(2π f(t) t)。"""
    start = int(t0 * SR)
    n = int(dur_s * SR)
    phase = 0.0
    for i in range(n):
        p = start + i
        if p >= len(buf):
            break
        t = i / SR
        u = t / dur_s
        f = f0 * (f1 / f0) ** u
        phase += 2.0 * math.pi * f / SR
        s = math.sin(phase) + 0.18 * math.sin(2.0 * phase)
        buf[p] += s * amp * env_exp(i, n, tau_s)


def add_body(buf, t0, freq, dur_s, tau_s, amp):
    """低频重量感。"""
    start = int(t0 * SR)
    n = int(dur_s * SR)
    for i in range(n):
        p = start + i
        if p >= len(buf):
            break
        t = i / SR
        buf[p] += math.sin(2.0 * math.pi * freq * t) * amp * env_exp(i, n, tau_s)


def prepare(buf, gain, fade_out_s=0.012):
    """应用相对音量 + 尾部淡出。归一化留给全局统一处理。"""
    for i, v in enumerate(buf):
        buf[i] = v * gain

    fade = max(1, int(fade_out_s * SR))
    for i in range(fade):
        buf[len(buf) - 1 - i] *= i / fade
    return buf


def quantize(buf, k):
    """按统一系数 k 量化为 16-bit PCM。"""
    pcm = bytearray()
    for v in buf:
        s = int(max(-1.0, min(1.0, v * k)) * 32767)
        pcm += struct.pack("<h", s)
    return bytes(pcm)


def write_wav(name, pcm):
    path = os.path.normpath(os.path.join(OUT_DIR, name))
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm)
    print(f"  {name:16s} {len(pcm) / 2 / SR * 1000:6.1f} ms  {len(pcm):6d} bytes")


def build_click():
    """主点击：机械咔哒 + 两声上行电子滴 + 低频体。"""
    dur = 0.155
    buf = [0.0] * int(dur * SR)
    rng = random.Random(20261126)
    add_noise_click(buf, 0.000, 0.020, 0.0038, 0.55, rng)   # 按下
    add_noise_click(buf, 0.024, 0.012, 0.0028, 0.26, rng)   # 扣合
    add_tone(buf, 0.002, 1046.5, 0.034, 0.012, 0.30)        # C6
    add_tone(buf, 0.030, 1568.0, 0.048, 0.015, 0.24)        # G6，上行确认感
    add_tone(buf, 0.030, 2093.0, 0.052, 0.018, 0.055)       # 极轻金属泛音
    add_body(buf, 0.000, 165.0, 0.075, 0.020, 0.22)
    return prepare(buf, 1.00)


def build_hover():
    """焦点移动：更轻更短，只有一声高频短滴 + 一点噪声。"""
    dur = 0.058
    buf = [0.0] * int(dur * SR)
    rng = random.Random(20261127)
    add_noise_click(buf, 0.000, 0.009, 0.0020, 0.22, rng)
    add_tone(buf, 0.001, 1760.0, 0.030, 0.0075, 0.20, (1.0, 0.18, 0.05))
    return prepare(buf, 0.34)          # 相对主点击明显更轻，避免频繁移动时吵


def build_back():
    """返回 / 取消：下滑音，听感与"确认"相反。"""
    dur = 0.132
    buf = [0.0] * int(dur * SR)
    rng = random.Random(20261128)
    add_noise_click(buf, 0.000, 0.014, 0.0030, 0.28, rng)
    add_sweep(buf, 0.004, 760.0, 285.0, 0.105, 0.038, 0.30)
    add_body(buf, 0.000, 110.0, 0.060, 0.022, 0.14)
    return prepare(buf, 0.62)


def main():
    os.makedirs(os.path.normpath(OUT_DIR), exist_ok=True)
    print(f"输出目录: {os.path.normpath(OUT_DIR)}")

    # 三个音效共用同一套增益系数，保留设计上的相对响度：
    # 若逐个归一化到峰值，hover/back 会被自动拉到和 click 一样响，失去层次。
    specs = [
        ("ui_click.wav", build_click()),
        ("ui_hover.wav", build_hover()),
        ("ui_back.wav", build_back()),
    ]
    global_peak = max(1e-6, max(max(abs(v) for v in buf) for _, buf in specs))
    k = PEAK / global_peak

    for name, buf in specs:
        write_wav(name, quantize(buf, k))
    print("完成。")


if __name__ == "__main__":
    main()
