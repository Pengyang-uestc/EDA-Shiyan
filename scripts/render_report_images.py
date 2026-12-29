#!/usr/bin/env python3
"""Render A experiment report evidence images from real demo output and sample files.

Prerequisites: built eda_core_demo/eda_board_demo (see README), Pillow, and Qt runtime
DLLs on PATH (the script also tries --qt-bin, QT_BIN, then D:/Qt/6.11.1/msvc2022_64/bin).
Usage (from repo root): python scripts/render_report_images.py [--build-dir build] [--qt-bin DIR]
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError as error:  # pragma: no cover - dependency guidance
    print("需要 Pillow：pip install pillow", file=sys.stderr)
    raise SystemExit(1) from error


def load_font(size: int) -> ImageFont.ImageFont:
    candidates = [
        Path("C:/Windows/Fonts/msyh.ttc"),
        Path("C:/Windows/Fonts/simsun.ttc"),
        Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"),
    ]
    for candidate in candidates:
        if candidate.is_file():
            return ImageFont.truetype(str(candidate), size)
    return ImageFont.load_default()


def render(path: Path, title: str, lines: list[str], width: int = 1300) -> None:
    font = load_font(18)
    title_font = load_font(19)
    line_height = 28
    image = Image.new("RGB", (width, 70 + line_height * len(lines)), (30, 30, 30))
    draw = ImageDraw.Draw(image)
    draw.text((22, 18), title, font=title_font, fill=(156, 220, 254))
    y = 52
    for line in lines:
        draw.text((22, y), line, font=font, fill=(212, 212, 212))
        y += line_height
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path)
    print(f"saved {path}")


def run_demo(executable: Path, args: list[str], env: dict[str, str]) -> list[str]:
    completed = subprocess.run(
        [str(executable), *args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
        env=env,
    )
    if completed.returncode != 0:
        hint = ""
        if completed.returncode in (0xC000013B, 0xC0000135, 0xC000007B):
            hint = "\n可能是缺少 Qt 运行库：请把 Qt 的 bin 目录加入 PATH，或传入 --qt-bin <目录>。"
        raise SystemExit(f"{executable.name} 运行失败（{completed.returncode}）：{completed.stderr.strip()}{hint}")
    return completed.stdout.splitlines()


def main() -> int:
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default=str(root / "build"))
    parser.add_argument("--qt-bin", default="", help="包含 Qt6Core.dll 等运行库的 bin 目录")
    args = parser.parse_args()
    build_dir = Path(args.build_dir)

    env = os.environ.copy()
    qt_bin = args.qt_bin or env.get("QT_BIN", "")
    if not qt_bin:
        candidate = Path("D:/Qt/6.11.1/msvc2022_64/bin")
        if candidate.is_dir():
            qt_bin = str(candidate)
    if qt_bin:
        env["PATH"] = qt_bin + os.pathsep + env.get("PATH", "")

    with tempfile.TemporaryDirectory(prefix="eda-report-images-") as library:
        core_lines = run_demo(build_dir / "eda_core_demo.exe", [library], env)
        core_lines = [line.replace(library, "<临时库目录>") for line in core_lines]
        render(
            root / "docs/images/a-lab1/01-core-demo.png",
            "运行 eda_core_demo <临时库目录>：生成封装、写库、重建索引并重载比对 EDA-FP 编码",
            core_lines
            + ["", "临时库目录: <临时库目录>", "  footprints/example.fp", "  index.idx"],
        )

    footprint_lines = (root / "examples/footprints/example.fp").read_text(encoding="utf-8").splitlines()[:14]
    render(
        root / "docs/images/a-lab1/02-fp-format.png",
        "examples/footprints/example.fp —— EDA-FP 1 文本记录（节选）",
        footprint_lines,
    )

    board_lines = run_demo(build_dir / "eda_board_demo.exe", [str(root / "examples")], env)
    render(
        root / "docs/images/a-lab2/01-board-demo.png",
        "运行 eda_board_demo examples：解析网表、引脚映射到 PadId、加载 EDA-BRD 板文件",
        board_lines,
    )

    board_file_lines = (root / "examples/board-demo.brd").read_text(encoding="utf-8").splitlines()[:16]
    render(
        root / "docs/images/a-lab2/02-brd-format.png",
        "examples/board-demo.brd —— EDA-BRD 1 文本记录（节选）",
        board_file_lines,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
