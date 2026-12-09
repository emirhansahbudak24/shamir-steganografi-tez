#!/usr/bin/env python3
"""
Adım 4.1 — BOSSbase 1.01'den taşıyıcı havuzunu ve gizli görselleri hazırlar (A3 3.2, Tablo 3).

Kullanım (proje klasöründe):
    python3 araclar/bossbase_hazirla.py ~/Masaüstü/BOSSbase_1.01

Ne yapar:
  1) Sabit tohumla (2026) 1..10000 arasından 130 FARKLI görsel kimliği seçer:
       ilk 100'ü taşıyıcı havuzu, sonraki 30'u gizli görsel kaynağı  -> iki küme AYRIK
  2) Taşıyıcılar: 512x512 gri PGM -> PNG (kayıpsız, piksel değişmez)
       input_resim/bossbase/tasiyici/tasiyici_gorsel<1..100>.png
  3) Gizli görseller: 512x512'den bicubic ile 32x32, 100x100, 320x320'ye küçültülür
       input_resim/bossbase/gizli/gizli<1..30>_<boyut>.png
  4) Kayıt: input_resim/bossbase/secim.csv  (rol, sıra, BOSSbase kimliği) ve hazirlik.txt (tohum, Pillow sürümü)
"""
import csv
import os
import random
import sys

import PIL
from PIL import Image

TOHUM = 2026
TASIYICI_SAYISI = 100
GIZLI_SAYISI = 30
BOYUTLAR = [32, 100, 320]
CIKIS = os.path.join("input_resim", "bossbase")


def main():
    if len(sys.argv) != 2:
        print("kullanım: python3 araclar/bossbase_hazirla.py <BOSSbase_1.01 klasörü>")
        sys.exit(1)
    kaynak = os.path.expanduser(sys.argv[1])

    # 0) kaynak klasör kontrolü: 1.pgm .. 10000.pgm olmalı
    eksik = [i for i in range(1, 10001) if not os.path.exists(os.path.join(kaynak, f"{i}.pgm"))]
    if eksik:
        print(f"{len(eksik)} görsel bulunamadı (ilk: {eksik[0]}.pgm). Klasörü kontrol et: {kaynak}")
        sys.exit(1)

    # 1) sabit tohumla 130 farklı kimlik: ilk 100 taşıyıcı, sonraki 30 gizli (ayrık)
    rastgele = random.Random(TOHUM)
    secilen = rastgele.sample(range(1, 10001), TASIYICI_SAYISI + GIZLI_SAYISI)
    tasiyici_idler = secilen[:TASIYICI_SAYISI]
    gizli_idler = secilen[TASIYICI_SAYISI:]
    assert not set(tasiyici_idler) & set(gizli_idler), "taşıyıcı ve gizli kümeler ayrık olmalı"

    tasiyici_klasor = os.path.join(CIKIS, "tasiyici")
    gizli_klasor = os.path.join(CIKIS, "gizli")
    os.makedirs(tasiyici_klasor, exist_ok=True)
    os.makedirs(gizli_klasor, exist_ok=True)

    # 2) taşıyıcılar: PGM -> PNG (kayıpsız)
    for sira, kimlik in enumerate(tasiyici_idler, start=1):
        g = Image.open(os.path.join(kaynak, f"{kimlik}.pgm"))
        if g.mode != "L" or g.size != (512, 512):
            print(f"{kimlik}.pgm beklenmedik biçimde: {g.mode} {g.size}")
            sys.exit(1)
        g.save(os.path.join(tasiyici_klasor, f"tasiyici_gorsel{sira}.png"))

    # 3) gizli görseller: bicubic ile üç boyuta küçült
    for sira, kimlik in enumerate(gizli_idler, start=1):
        g = Image.open(os.path.join(kaynak, f"{kimlik}.pgm"))
        if g.mode != "L" or g.size != (512, 512):
            print(f"{kimlik}.pgm beklenmedik biçimde: {g.mode} {g.size}")
            sys.exit(1)
        for boyut in BOYUTLAR:
            kucuk = g.resize((boyut, boyut), Image.Resampling.BICUBIC)
            kucuk.save(os.path.join(gizli_klasor, f"gizli{sira}_{boyut}.png"))

    # 4) kayıt: hangi BOSSbase görseli nereye gitti
    with open(os.path.join(CIKIS, "secim.csv"), "w", newline="") as f:
        yazici = csv.writer(f)
        yazici.writerow(["rol", "sira", "bossbase_kimlik"])
        for sira, kimlik in enumerate(tasiyici_idler, start=1):
            yazici.writerow(["tasiyici", sira, kimlik])
        for sira, kimlik in enumerate(gizli_idler, start=1):
            yazici.writerow(["gizli", sira, kimlik])

    with open(os.path.join(CIKIS, "hazirlik.txt"), "w") as f:
        f.write(f"kaynak: BOSSbase 1.01 (Bas vd., 2011)\n")
        f.write(f"tohum: {TOHUM} (Python random.Random(tohum).sample)\n")
        f.write(f"tasiyici: {TASIYICI_SAYISI}, gizli: {GIZLI_SAYISI}, boyutlar: {BOYUTLAR}\n")
        f.write(f"kucultme: Pillow {PIL.__version__}, Image.Resampling.BICUBIC\n")

    print(f"tohum {TOHUM}: {TASIYICI_SAYISI} taşıyıcı + {GIZLI_SAYISI} gizli görsel (ayrık)")
    print(f"ilk 5 taşıyıcı kimliği: {tasiyici_idler[:5]}")
    print(f"ilk 5 gizli kimliği:    {gizli_idler[:5]}")
    print(f"Pillow {PIL.__version__}")
    print(f"yazıldı: {tasiyici_klasor}/ ({TASIYICI_SAYISI} PNG), {gizli_klasor}/ ({GIZLI_SAYISI * len(BOYUTLAR)} PNG), "
          f"{CIKIS}/secim.csv, {CIKIS}/hazirlik.txt")


if __name__ == "__main__":
    main()
