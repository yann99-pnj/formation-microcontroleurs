"""Leçon I2C : fabriquer une trame bit par bit, la relire, et dimensionner les résistances."""

def trame(adresse, ecriture, donnees):
    """Suite de (SCL, SDA) ; chaque octet est suivi de l'acquittement (0) du récepteur."""
    s = [(1, 1), (1, 0), (0, 0)]                          # START : SDA descend pendant que SCL est haut
    for octet in [adresse << 1 | (0 if ecriture else 1)] + donnees:
        for bit in [octet >> i & 1 for i in range(7, -1, -1)] + [0]:
            s += [(0, bit), (1, bit), (0, bit)]           # SDA ne change que lorsque SCL est bas
    return s + [(0, 0), (1, 0), (1, 1)]                   # STOP : SDA monte pendant que SCL est haut

def decoder(s):
    sortie, bits = [], []
    for (c0, d0), (c1, d1) in zip(s, s[1:]):
        if c0 and c1 and d0 != d1:
            sortie.append("START" if d1 == 0 else "STOP"); bits = []
        elif not c0 and c1:
            bits.append(d1)
            if len(bits) == 9:
                v = int("".join(map(str, bits[:8])), 2)
                sortie.append(f"0x{v:02X}{'+ACK' if bits[8] == 0 else '+NACK'}"); bits = []
    return " ".join(sortie)

t = trame(0x68, True, [0x6B, 0x00])                       # réveil d'un MPU6050
print("trame décodée :", decoder(t))
print(f"premier octet : 0x68 décalé d'un bit = 0x{0x68 << 1:02X}")
print("\nTemps de montée (0,85 x R x C), limite 1000 ns à 100 kHz et 300 ns à 400 kHz")
for r in (10_000, 4_700, 2_200):
    for c in (50, 200):
        tm = 0.8473 * r * c * 1e-12 * 1e9
        print(f"R={r / 1000:4.1f} k, bus de {c:3d} pF : {tm:5.0f} ns   100 kHz {'oui' if tm <= 1000 else 'NON'}   400 kHz {'oui' if tm <= 300 else 'NON'}")
