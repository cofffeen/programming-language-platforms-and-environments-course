import re
from pathlib import Path

source = Path("legacy_expanded.c").read_text()
table = source.split("struct s*a[1024]={", 1)[1].split("};", 1)[0]
values = [len(re.findall(r"\bz\s*\(", item)) for item in table.split(",")]
values += [0] * (1024 - len(values))

decoded = []

for i, value in enumerate(values[:896]):
    position = i % 7

    if position == 0:
        byte = value ^ 99
    elif position == 1:
        byte = value ^ 48
    elif position == 2:
        assert value % 16 == 0
        byte = value // 16
    elif position == 3:
        assert value % 4 == 0
        byte = value // 4
    elif position == 4:
        assert value % 55 == 0
        byte = value // 55
    elif position == 5:
        byte = value - 97
    else:
        byte = value - 44

    assert 0 <= byte <= 127
    decoded.append(byte)

data = bytes(decoded)
flag = data.split(b"\0", 1)[0]
print(flag.decode("ascii"))