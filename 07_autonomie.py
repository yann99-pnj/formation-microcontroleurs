"""Leçon Énergie : combien de temps sur batterie, selon la façon de dormir ?"""
BATTERIE = 2000 * 0.8                                     # mAh utiles
def moyenne(actif_mA, actif_s, sommeil_mA, periode_s):
    return (actif_mA * actif_s + sommeil_mA * (periode_s - actif_s)) / periode_s
cas = [("Uno, jamais endormie", 45, 60, 45), ("Uno, puce endormie (carte entière)", 45, 0.2, 30),
       ("puce seule, sommeil profond", 12, 0.2, 0.006), ("idem, mais actif 2 s", 12, 2, 0.006)]
for nom, a, ta, s in cas:
    i = moyenne(a, ta, s, 60)
    print(f"{nom:36s} {i * 1000:8.0f} uA en moyenne : {BATTERIE / i / 24:7.0f} jours")
