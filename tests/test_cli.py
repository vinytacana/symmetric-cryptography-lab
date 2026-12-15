import os
from pathlib import Path
import subprocess
import sys
import tempfile

cli = str(Path(sys.argv[1]).resolve())
reference = str(Path(sys.argv[2]).resolve())
key = bytes.fromhex("de ad be ef ca fe ba be")
masks = [int(x) for x in subprocess.check_output([reference], text=True).split()]


def run(*args, **kwargs):
    return subprocess.run([cli, *map(str, args)], capture_output=True, text=True, **kwargs)


def read_pgm(path, width, height):
    tokens = path.read_text().split()
    assert tokens[:4] == ["P2", str(width), str(height), "255"], tokens[:4]
    pixels = [int(token) for token in tokens[4:]]
    assert len(pixels) == width * height and all(0 <= x <= 255 for x in pixels)
    return pixels


with tempfile.TemporaryDirectory(prefix="pgm-cli-test-") as temp:
    d = Path(temp)
    source = d / "source.pgm"
    pixels = [0, 255, 1, 254, 16, 32, 64, 128, 2, 3, 4, 5, 6, 7, 8]
    contents = "P2\t# comment\r\n5\v3\f255\n" + " ".join(map(str, pixels)) + "\n# end\n"
    source.write_bytes(contents.encode())
    ecb, stream = d / "ecb.pgm", d / "stream.pgm"
    result = run(source, ecb, stream)
    assert result.returncode == 0, result.stderr
    assert source.read_bytes() == contents.encode()
    assert read_pgm(ecb, 5, 3) == [p ^ key[i % 8] for i, p in enumerate(pixels)]
    assert read_pgm(stream, 5, 3) == [p ^ masks[i] for i, p in enumerate(pixels)]
    repeat_ecb, repeat_stream = d / "repeat-ecb", d / "repeat-stream"
    assert run(source, repeat_ecb, repeat_stream).returncode == 0
    assert stream.read_bytes() == repeat_stream.read_bytes()
    print("PASS: generated P2 outputs, row crossings, tail and stream reference")

    # Exact block and an image smaller than one block.
    for count in (1, 8, 16):
        src, a, b = d / f"in-{count}", d / f"ecb-{count}", d / f"stream-{count}"
        src.write_text(f"P2 {count} 1 255\n" + " ".join(str(i) for i in range(count)))
        result = run(src, a, b)
        assert result.returncode == 0, result.stderr
        assert read_pgm(a, count, 1) == [i ^ key[i % 8] for i in range(count)]
        assert read_pgm(b, count, 1) == [i ^ masks[i] for i in range(count)]
    print("PASS: short, exact and repeated block lengths")

    existing = d / "existing"
    existing.write_text("preserve me")
    fresh = d / "fresh"
    for a, b in ((existing, fresh), (fresh, existing), (source, fresh),
                 (fresh, source), (fresh, fresh)):
        result = run(source, a, b)
        assert result.returncode != 0 and result.stderr
        assert not fresh.exists() and existing.read_text() == "preserve me"
        assert source.read_bytes() == contents.encode()
    alias = d / "alias"
    os.symlink(source, alias)
    assert run(source, alias, fresh).returncode != 0
    assert alias.is_symlink() and source.read_bytes() == contents.encode() and not fresh.exists()
    hardlink = d / "hardlink"
    os.link(source, hardlink)
    assert run(source, fresh, hardlink).returncode != 0
    assert source.read_bytes() == contents.encode() and not fresh.exists()
    assert run(source, fresh, d / "missing-dir" / "out").returncode != 0
    assert not fresh.exists()
    assert run().returncode != 0
    print("PASS: usage and existing input/output protection")

    invalid = ["P5 1 1 255 0", "P2 1 1 254 0", "P2 0 1 255 0",
               "P2 999999999999999999999999999999 2 255 0", "P2 1 1 255 256",
               "P2 2 1 255 0", "P2 1 1 255 0 1"]
    for index, text in enumerate(invalid):
        src, a, b = d / f"bad-{index}", d / f"partial-a-{index}", d / f"partial-b-{index}"
        src.write_text(text)
        result = run(src, a, b)
        assert result.returncode != 0 and result.stderr, text
        assert src.read_text() == text and not a.exists() and not b.exists(), text
    assert run(d / "missing", d / "a", d / "b").returncode != 0
    print("PASS: malformed input and partial output cleanup")

    # POSIX file size limit forces a buffered output flush failure at close.
    if os.name == "posix":
        import resource
        import signal

        def limit_output():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (0, 0))

        a, b = d / "failed-ecb", d / "failed-stream"
        result = run(source, a, b, preexec_fn=limit_output)
        assert result.returncode != 0 and result.stderr
        assert not a.exists() and not b.exists() and source.read_bytes() == contents.encode()
        print("PASS: output I/O failure and cleanup")
