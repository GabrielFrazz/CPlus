"""Testes da interface cplus e do Assembly gerado pelos programas de exemplo."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import re
from machine import run as execute

ROOT = Path(__file__).resolve().parents[1]
EXAMPLES = ROOT / "codigosExemplos" / "parte2"


def invoke(path, expected=0, options=()):
    proc = run([ROOT / "cplus", *options, path], text=True, capture_output=True)
    assert proc.returncode == expected, (path, proc.stderr, proc.returncode)
    return proc


def check_program(path, source, expected, key="resultado"):
    path.write_text(source)
    invoke(path)
    assert path.with_suffix(".quad").stat().st_size
    memory = execute(path.with_suffix(".asm").read_text())
    assert memory.get(key) == expected, (source, memory, expected)


def main():
    for folder, status in [("validos", 0), ("invalidos_sintaticos", 2),
                           ("invalidos_lexicos", 1), ("invalidos_semanticos", 4)]:
        for path in (ROOT / "tests" / folder).glob("*.cplus"):
            expected = 2 if path.stem.startswith("L05") else status
            invoke(path, expected, () if status == 4 else ("--check",))
    for path in EXAMPLES.parent.glob("*.cplus"):
        invoke(path, options=("--check",))
    tokens = invoke(EXAMPLES / "aritmetica.cplus", options=("--tokens",)).stdout
    assert 'ID_FUNCAO\t"iniciarPrograma"' in tokens
    cases = {
        "aritmetica": [([2, 3, 4, 5], 15), ([0, 0, 4, 5], -5), ([-2, 3, 4, 0], 4)],
        "maior": [([7, 12, 5], 12), ([7, 7, 5], 7), ([-3, -3, -3], -3), ([1, 2, 3], 3)],
        "fatorial": [([0], 1), ([1], 1), ([5], 120)],
        "recursivo": [([0], 1), ([1], 1), ([4], 24), ([5], 120)],
    }
    with TemporaryDirectory() as tmp:
        path = Path(tmp) / "teste.cplus"
        for name, rows in cases.items():
            template = (EXAMPLES / f"{name}.cplus").read_text()
            for values, expected in rows:
                source = template
                for var, value in zip("n" if len(values) == 1 else "abcd", values):
                    source = re.sub(rf"var {var} = -?\d+;", f"var {var} = {value};", source)
                check_program(path, source, expected)
            print(name, "OK", rows)

        def test(body, expected, extra="", key="resultado"):
            check_program(path, "func iniciarPrograma() {" + body + "}\n" + extra, expected, key)

        test("var i; var s; for (i in 3..1 step -1) { s = s + i; } return s;", 6)
        test("var i; var s; for (i in 1..3) { s = s + i; } return s;", 6)
        test("var i; var s; for (i in 2147483647..2147483647) { s = s+1; } return s;", 1)
        test("var i; var x; for (i in 5..1) { x = 9; } return x;", 0)
        test("var i; var s; for (i in 1..3 step s) {} return 8;", 1, key="erro_passo")
        test("var x = 1; {var x = 8;} if (2) {return x;} else {return 3;}", 1)
        test("false && sideEffect(); true || sideEffect(); return G;",
             0, "var G; func sideEffect(){ G = 5; return G; }")
        test("return match (4) { 3 => 1/0, default => 8 };", 8)
        test("return match (-2) { -2 => 9, default => 1/0 };", 9)
        test("return calcularPar(3, calcularPar(1,2));", 42,
             "func calcularPar(x,y){return x*10+y;}")
        test("return G + sideEffect();", 13, "var G=3; func sideEffect(){G=10; return G;}")
        test("return -7/3 + -7%3;", -3)
        test("return -2147483648 < 2147483647 && !(2 != 2);", 1)
        test("var x; {var y;} return 0;", 0)
        path.write_text("func iniciarPrograma() { {var y;} return y; }")
        invoke(path, 4)
        for step in ["(2 - 2)", "false && true", "match (3) {3 => 0, default => 1}"]:
            path.write_text(f"func iniciarPrograma() {{ var i; for (i in 1..2 step {step}) {{}} }}")
            assert "passo zero" in invoke(path, 4).stderr
        test("return verPar(6);", 1,
             "func verPar(n){if(n==0){return 1;} return verImpar(n-1);}"
             "func verImpar(n){if(n==0){return 0;} return verPar(n-1);}")
    print("Interface, escopos, controle de fluxo e chamadas: OK")


if __name__ == "__main__":
    main()
