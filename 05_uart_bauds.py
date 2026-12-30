"""Leçon UART : quelle erreur fait-on sur la vitesse ?"""
F = 16_000_000
print(" bauds    U2X=0 : UBRR  erreur     U2X=1 : UBRR  erreur")
for b in (9600, 57600, 115200, 250000):
    ligne = f"{b:7d}"
    for div in (16, 8):
        u = max(round(F / (div * b)) - 1, 0)
        reel = F / (div * (u + 1))
        ligne += f"          {u:4d}  {100 * (reel / b - 1):+5.1f} %"
    print(ligne)
octets = 20
for b in (9600, 115200):
    print(f"{octets} octets à {b} bauds : {octets * 10 / b * 1000:.2f} ms")
