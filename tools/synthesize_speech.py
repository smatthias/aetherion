#!/usr/bin/env python3
"""Optional offline eSpeak adapter. No shell, no model downloads, no overwrite."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile
import wave


def synthesize(text, output, executable):
    if not text.strip() or len(text.encode("utf-8")) > 512 or "\0" in text:
        raise ValueError("speech text must contain 1–512 UTF-8 bytes")
    with tempfile.TemporaryDirectory() as directory:
        temporary = pathlib.Path(directory) / "speech.wav"
        subprocess.run([executable, "-v", "en", "-s", "160", "-w", str(temporary), "--stdin"],
                       input=text.encode("utf-8"), stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL, check=True, timeout=15)
        if temporary.stat().st_size > 3 * 1024 * 1024:
            raise ValueError("speech output too large")
        with wave.open(str(temporary), "rb") as audio:
            rate, frames = audio.getframerate(), audio.getnframes()
            if (audio.getnchannels() != 1 or audio.getsampwidth() != 2 or
                not 8000 <= rate <= 48000 or not 0 < frames <= rate * 30):
                raise ValueError("unsupported synthesized audio")
        with temporary.open("rb") as source, pathlib.Path(output).open("xb") as target:
            shutil.copyfileobj(source, target)
        return rate, frames


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output")
    parser.add_argument("text")
    parser.add_argument("--engine", default=shutil.which("espeak-ng") or shutil.which("espeak"))
    args = parser.parse_args()
    if not args.engine:
        parser.error("install eSpeak or eSpeak NG first")
    rate, frames = synthesize(args.text, args.output, args.engine)
    print(f"sample_rate={rate} samples={frames}")


if __name__ == "__main__":
    main()
