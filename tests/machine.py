"""Executor de testes do subconjunto emitido. Modelo local da referência em codex/."""
from ctypes import c_int32
from operator import add, sub, mul, lt, eq


def quotient(a, b):
    magnitude = abs(a) // abs(b)
    return -magnitude if (a < 0) != (b < 0) else magnitude


ARITHMETIC = {"ADD": add, "SUB": sub, "MUL": mul, "DIV": quotient,
              "MOD": lambda a, b: a - quotient(a, b) * b, "SLT": lt, "SEQ": eq}


def run(source):
    code, labels = [], {}
    for line in source.splitlines():
        if line.endswith(":"):
            name = line[:-1].upper()
            assert name not in labels
            labels[name] = len(code)
        else:
            code.append(line.replace(",", " ").split())
    registers = {f"R{i}": 0 for i in range(8)}
    memory, stack = {}, []
    pc = 0
    for _ in range(50000):
        op, *args = code[pc]
        pc += 1
        if op == "LD":
            dest, value = args
            assert dest in registers
            registers[dest] = int(value[1:]) if value.startswith("#") else memory[value]
        elif op == "ST":
            dest, reg = args
            memory[dest] = registers[reg]
        elif op in ARITHMETIC:
            dest, a, b = args
            registers[dest] = c_int32(ARITHMETIC[op](registers[a], registers[b])).value
        elif op in ("BR", "CALL"):
            if op == "CALL":
                stack.append(("return", pc))
            pc = labels[args[0].upper()]
        elif op in ("BEQZ", "BNEZ"):
            reg, target = args
            if (registers[reg] == 0) == (op == "BEQZ"):
                pc = labels[target.upper()]
        elif op == "PUSH":
            stack.append(("value", registers[args[0]]))
        elif op in ("POP", "RET"):
            kind, value = stack.pop()
            if op == "POP":
                assert kind == "value"
                registers[args[0]] = value
            else:
                assert kind == "return"
                pc = value
        elif op == "HALT":
            assert memory.get("erro_passo") or not stack
            return memory
        else:
            raise ValueError(op)
        assert len(stack) <= 4096
    raise AssertionError("Limite de instruções atingido")
