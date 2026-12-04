"""Testes de integração do benchmark. Execute com make test."""
import os
import re
import subprocess
from pathlib import Path

PAGER = Path(__file__).resolve().parents[1] / "pager"
PAGE = os.sysconf("SC_PAGE_SIZE")


def pager(*args, keys="", valid=True):
    result = subprocess.run(
        [PAGER, "--benchmark", *map(str, args)], input=keys, text=True,
        capture_output=True, timeout=30,
    )
    if valid:
        assert result.returncode == 0, result.stderr
    else:
        assert result.returncode != 0 and "Uso:" in result.stderr, args
    return result.stdout


def field(label, output):
    return re.findall(r"^" + re.escape(label) + r": (.+)$", output, re.M)


def check_cli():
    for args in [
        ("--workload", "inexistente"), ("--size",), ("--size", "-1"),
        ("--size", "18446744073709551616GiB"), ("--size", "2MB"),
        ("--repetitions", "0"), ("--seed", "1x"), ("--huge", "--compare"),
        ("--visual", "--visual"), ("--algo", "lru"), ("--benchmark",),
    ]:
        pager(*args, valid=False)


def check_workloads():
    for name in ("sequencial", "pagina", "localizado", "esparso"):
        # Inclui uma última faixa incompleta nos padrões com stride.
        size = 2 * 1024 * 1024 + 1
        args = ["--size", size, "--workload", name, "--repetitions", 2, "--seed", 91]
        normal = pager(*args)
        huge = pager(*args, "--huge")
        preview = pager(*args, "--visual", keys="v\na\nv\na\nf\n")
        ops = re.findall(r"^Operação .*$", preview, re.M)
        assert ops[0] == ops[1] == ops[3] and ops[2] == ops[4]
        assert ops[0] != ops[2]
        assert ops == re.findall(r"^Operação .*$", pager(*args, "--huge", "--visual",
                                 keys="v\na\nv\na\nq\n"), re.M)
        count = {"sequencial": size, "localizado": size, "pagina": (size-1)//PAGE+1,
                 "esparso": 5}[name]
        for out in (normal, huge, preview):
            assert field("Operações por repetição", out) == [str(count)]
            assert field("Checksum", out) == field("Checksum", normal)
        assert field("Modo solicitado", normal) == ["normal"]
        assert field("Modo solicitado", huge) == ["huge"]

    args = ["--size", 2 * PAGE, "--workload", "pagina", "--visual"]
    preview = pager(*args, keys="a\na\nv\nq\n")
    assert f"Página normal 1: [0x{PAGE:x}, 0x{2*PAGE-1:x}]" in preview
    assert re.findall(r"Operação (\d)/2", preview) == ["1", "2", "2", "1"]
    assert "Preparação" not in preview and "Preparação" not in pager(*args)


def check_pair(size):
    out = pager("--compare", "--size", size, "--workload", "pagina", "--repetitions", 3)
    assert field("Modo solicitado", out) == ["normal", "huge"]
    checksums = field("Checksum", out)
    assert len(checksums) == 2 and checksums[0] == checksums[1]
    medians = [float(x.split()[0]) for x in field("Loop (mediana)", out)]
    for median, span in zip(medians, field("Loop (mínimo / máximo)", out)):
        lo, hi = re.fullmatch(r"(\d+) / (\d+) ns", span).groups()
        assert 0 <= float(lo) <= median <= float(hi)
    gain = field("Ganho percentual (normal vs. huge)", out)
    if size == 1 or "inválida" in out or medians[0] == 0:
        assert not gain and "Comparação indisponível" in out
        if size == 1:
            assert "inválida" in out
    else:
        expected = 100 * (medians[0] - medians[1]) / medians[0]
        assert abs(float(gain[0].rstrip("%")) - expected) <= 0.00501
        assert "0 bytes | swap: 0 bytes" == field("Huge Pages confirmadas (fim)", out)[0]


if __name__ == "__main__":
    check_cli()
    check_workloads()
    check_pair(1)
    check_pair(4 * 1024 * 1024)
    out = pager("--tlb", "--size", "1MiB", "--repetitions", 1)
    assert re.search(r"dTLB-load-misses:u.*: (indisponível|\d+ misses)", out)
    assert field("Loop (mediana)", out)
    print("Testes do benchmark passaram.")
