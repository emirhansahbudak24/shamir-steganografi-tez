"""Aşama 6 — istatistik analizi (A3 3.5 analiz planı ve pilot sonrası kararlar).

Girdi (deney_surucu ve tepe_bellek.sh çıktıları):
    sonuclar/deney.csv, sonuclar/deney_tasiyici.csv, sonuclar/bellek.csv
Çıktı:
    sonuclar/analiz/rapor.txt          bütün tablolar ve testler (A4 Bölüm 5 için)
    sonuclar/analiz/*.csv              aynı tablolar, makinece okunur
    sonuclar/analiz/sekil*.png         şekiller (A4 genişliği, 16 cm)
v0.8 (A4 geri bildirimi): Tablo 1'e beklenen değişen piksel (gömülen bayt × 4) sütunu; Tablo 7 ve Şekil 6
    (σ = 0,15'te hibrit BER'in iki tepeli dağılımı: çökmeyen ve çöken koşular ayrı); Tablo 8: bit hatası modeli ile ölçülen
Çalıştırma (proje klasöründe):
    ~/tez_venv/bin/python analiz/analiz.py
Gerekenler: pandas, scipy, matplotlib  (~/tez_venv/bin/pip install pandas scipy matplotlib)

Testler (iki yönlü, alfa = 0,05; A3 3.5):
    H1a gömme maliyeti: koşu başına toplam değişen piksel (σ = 0), eşleşmiş Wilcoxon işaretli sıralar
                        (A3 geri bildirimi 23: PSNR örtü başına doluluk oranıyla betimleyici raporlanır, Tablo 2)
    H1b gecikme       : gömme + çıkarma süresi (σ = 0), Mann-Whitney U
    Aile 1 (Holm)     : 2 eşik × 3 boyut × 2 ölçüt (değişen piksel, gecikme) = 12 karşılaştırma
    H1c kurtarılabilirlik: BER, eşleşmiş Wilcoxon (pilot sonrası karar), σ = 0,10 / 0,15 / 0,20
    Aile 2 (Holm)     : 2 eşik × 3 boyut × 3 σ = 18 karşılaştırma; σ = 0 kontrol, ailede değil
    Etki büyüklüğü    : medyan fark (doğrudan − hibrit) ve Cliff's delta (> 0: doğrudan büyük)
    Bellek            : tekrarlar arasında değişmediği için betimleyici (ortalama ± std; A3 3.5)
"""
from pathlib import Path

import numpy as np
import pandas as pd
from scipy import stats
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

KOK = Path(__file__).resolve().parent.parent           # proje klasörü
GIRDI = KOK / "sonuclar"
CIKTI = KOK / "sonuclar" / "analiz"
CIKTI.mkdir(parents=True, exist_ok=True)

BOYUTLAR = [32, 100, 320]
ESIKLER = [(3, 5), (5, 8)]
SIGMALAR = [0.00, 0.10, 0.15, 0.20]
YONTEMLER = ["dogrudan", "hibrit"]
YONTEM_AD = {"dogrudan": "Doğrudan", "hibrit": "Hibrit"}
RENK = {"dogrudan": "#2166ac", "hibrit": "#d6604d"}     # mavi / kiremit: renk körlüğünde ayırt edilir
COKME_ESIGI = 0.40                                      # hibritte BER > 0,40: anahtar ya da nonce bozuk
ALFA = 0.05

rapor_satirlari = []


def yaz(metin=""):
    print(metin)
    rapor_satirlari.append(metin)


def senaryo_adi(boyut, k, n):
    return f"{boyut}×{boyut} ({k},{n})"


# ---------------------------------------------------------------- yardımcı istatistikler
def cliffs_delta(x, y):
    """P(X > Y) − P(X < Y); x doğrudan, y hibrit."""
    x = np.asarray(x, float)[:, None]
    y = np.asarray(y, float)[None, :]
    return float(((x > y).sum() - (x < y).sum()) / (x.size * y.size))


def cliff_buyukluk(d):
    a = abs(d)                                           # Romano vd. (2006) eşikleri
    return "ihmal" if a < 0.147 else "küçük" if a < 0.33 else "orta" if a < 0.474 else "büyük"


def holm(pler):
    """Holm (1979) düzeltmesi: düzeltilmiş p değerleri, girdi sırasıyla."""
    p = np.asarray(pler, float)
    m = len(p)
    sira = np.argsort(p)
    duz = np.empty(m)
    enb = 0.0
    for r, i in enumerate(sira):
        enb = max(enb, (m - r) * p[i])
        duz[i] = min(1.0, enb)
    return duz


def eslesmis_wilcoxon(d, h):
    """İki yönlü Wilcoxon işaretli sıralar; sıfır farklar atılır (zero_method='wilcox').
    Bütün farklar sıfırsa test tanımsızdır: p = 1 (fark yok)."""
    fark = np.asarray(d, float) - np.asarray(h, float)
    sifir_olmayan = int((fark != 0).sum())
    if sifir_olmayan == 0:
        return np.nan, 1.0, 0
    s = stats.wilcoxon(d, h, zero_method="wilcox", alternative="two-sided")
    return float(s.statistic), float(s.pvalue), sifir_olmayan


def bit_hata_olasiligi(sigma):
    """Yuvarlanmış gürültü tek sayıysa LSB çevrilir: p = Σ_{m tek} P(m−½ ≤ |σz| < m+½)."""
    if sigma == 0:
        return 0.0
    p = 0.0
    for m in range(1, 40, 2):
        p += 2 * (stats.norm.cdf((m + 0.5) / sigma) - stats.norm.cdf((m - 0.5) / sigma))
    return p


def eslestir(df, boyut, k, n, sigma, sutun):
    """Aynı tekrardaki doğrudan ve hibrit değerleri yan yana (eşleşmiş çiftler)."""
    alt = df[(df.boyut == boyut) & (df.k == k) & (df.n == n) & np.isclose(df.sigma, sigma)]
    tablo = alt.pivot(index="tekrar", columns="yontem", values=sutun)
    return tablo["dogrudan"].to_numpy(), tablo["hibrit"].to_numpy()


def ceyrekler(x):
    q1, q2, q3 = np.percentile(x, [25, 50, 75])
    return q2, q1, q3


# ---------------------------------------------------------------- veri ve tutarlılık kontrolleri
deney = pd.read_csv(GIRDI / "deney.csv")
tasiyici = pd.read_csv(GIRDI / "deney_tasiyici.csv")
bellek = pd.read_csv(GIRDI / "bellek.csv")
assert (bellek.tohum > 1000).all(), ("bellek.csv'de tohum ve tasiyici_sayisi sütunları yer değiştirmiş: "
                                     "tepe_bellek.c düzeltmesinden sonra tepe_bellek.sh yeniden çalıştırılmalı")
deney["toplam_ms"] = deney.gomme_ms + deney.cikarma_ms
deney["cokme"] = (deney.yontem == "hibrit") & (deney.ber > COKME_ESIGI)

yaz("AŞAMA 6 — İSTATİSTİK ANALİZİ")
yaz("=" * 100)
hucre = deney.groupby(["yontem", "boyut", "k", "n", "sigma"]).size()
assert len(deney) == 1440 and (hucre == 30).all() and len(hucre) == 48, "deney.csv 48 hücre × 30 koşu olmalı"
cift = deney.pivot_table(index=["tekrar", "boyut", "k", "n", "sigma"], columns="yontem",
                         values=["ilk_tasiyici", "secilen_paylar"], aggfunc="first")
ayni_tasiyici = (cift[("ilk_tasiyici", "dogrudan")] == cift[("ilk_tasiyici", "hibrit")]).all()
ayni_pay = (cift[("secilen_paylar", "dogrudan")] == cift[("secilen_paylar", "hibrit")]).all()
assert ayni_tasiyici and ayni_pay, "eşleşmiş çiftler aynı taşıyıcı başlangıcını ve payları kullanmalı"
yaz(f"Veri: {len(deney)} koşu (48 hücre × 30 tekrar), {len(tasiyici)} taşıyıcı satırı (σ = 0), "
    f"{len(bellek)} Massif ölçümü.")
yaz("Eşleşme kontrolü: her tekrarda doğrudan ve hibrit koşu aynı taşıyıcı başlangıcını ve aynı k payı kullanıyor.")

# ---------------------------------------------------------------- T1: gömme maliyeti ve gecikme (betimleyici)
yaz()
yaz("TABLO 1. Gömme maliyeti ve işlem gecikmesi (σ = 0, 30 koşu; medyan [Ç1–Ç3])")
yaz("-" * 100)
# Rastgele baytlar LSB'ye yazıldığında her bit pikseli 1/2 olasılıkla değiştirir: beklenen değişen piksel = bayt × 8 × 1/2
gomulen = tasiyici.groupby(["yontem", "boyut", "k", "tekrar"]).gomulen_bayt.sum()
assert (gomulen.groupby(["yontem", "boyut", "k"]).nunique() == 1).all(), "gömülen bayt tekrarlar arasında sabit olmalı"
gomulen = gomulen.groupby(["yontem", "boyut", "k"]).first()
t1 = []
for boyut in BOYUTLAR:
    for k, n in ESIKLER:
        for y in YONTEMLER:
            a = deney[(deney.yontem == y) & (deney.boyut == boyut) & (deney.k == k) & (deney.sigma == 0)]
            satir = {"senaryo": senaryo_adi(boyut, k, n), "boyut": boyut, "k": k, "n": n, "yontem": y,
                     "tasiyici_sayisi": int(a.tasiyici_sayisi.iloc[0]),
                     "gomulen_bayt": int(gomulen[(y, boyut, k)]),
                     "beklenen_degisen_piksel": 4 * int(gomulen[(y, boyut, k)])}
            for s in ["degisen_piksel", "ort_psnr", "ort_mse", "gomme_ms", "cikarma_ms", "toplam_ms"]:
                m, q1, q3 = ceyrekler(a[s])
                satir[s + "_medyan"], satir[s + "_c1"], satir[s + "_c3"] = m, q1, q3
            t1.append(satir)
t1 = pd.DataFrame(t1)
t1.to_csv(CIKTI / "tablo1_gomme_gecikme.csv", index=False)
yaz(f"{'Senaryo':<16}{'Yöntem':<10}{'Taş.':>5}{'Beklenen':>11}{'Değişen piksel':>16}{'Ort. PSNR dB':>14}"
    f"{'Ort. MSE':>11}{'Gömme ms':>24}{'Çıkarma ms':>22}")
for _, r in t1.iterrows():
    yaz(f"{r.senaryo:<16}{YONTEM_AD[r.yontem]:<10}{r.tasiyici_sayisi:>5}{r.beklenen_degisen_piksel:>11,}{r.degisen_piksel_medyan:>16,.0f}"
        f"{r.ort_psnr_medyan:>14.2f}{r.ort_mse_medyan:>11.5f}"
        f"{f'{r.gomme_ms_medyan:.3f} [{r.gomme_ms_c1:.3f}–{r.gomme_ms_c3:.3f}]':>24}"
        f"{f'{r.cikarma_ms_medyan:.3f} [{r.cikarma_ms_c1:.3f}–{r.cikarma_ms_c3:.3f}]':>22}")
sapma = 100 * (t1.degisen_piksel_medyan / t1.beklenen_degisen_piksel - 1)
yaz(f"Beklenen: gömülen bayt × 4 (her gizli bit pikseli 1/2 olasılıkla değiştirir). Ölçülen medyanın beklenenden sapması "
    f"%{sapma.min():.2f} ile %{sapma.max():.2f} arasında.")

# ---------------------------------------------------------------- T2: taşıyıcı başına PSNR ve doluluk
yaz()
yaz("TABLO 2. Taşıyıcı başına PSNR ve doluluk oranı (σ = 0; ölçülen ortalama ve analitik 10·log10(255²/(0,5φ)))")
yaz("-" * 100)
tasiyici["doluluk_r"] = tasiyici.doluluk.round(4)
t2 = (tasiyici.groupby(["yontem", "rol", "doluluk_r"])
      .agg(tasiyici_adedi=("psnr", "size"), psnr_ort=("psnr", "mean"), psnr_std=("psnr", "std"),
           beklenen_psnr=("beklenen_psnr", "first"), mse_ort=("mse", "mean"))
      .reset_index().sort_values(["doluluk_r", "yontem"]))
t2["fark_db"] = t2.psnr_ort - t2.beklenen_psnr
t2.to_csv(CIKTI / "tablo2_tasiyici_psnr_doluluk.csv", index=False)
yaz(f"{'Doluluk φ':>10}  {'Yöntem':<10}{'Rol':<9}{'Taşıyıcı':>9}{'Ölçülen PSNR':>15}{'Analitik':>10}{'Fark':>8}")
for _, r in t2.iterrows():
    yaz(f"{r.doluluk_r:>10.4f}  {YONTEM_AD[r.yontem]:<10}{r.rol:<9}{r.tasiyici_adedi:>9}"
        f"{f'{r.psnr_ort:.2f} ± {0 if np.isnan(r.psnr_std) else r.psnr_std:.2f}':>15}{r.beklenen_psnr:>10.2f}{r.fark_db:>8.2f}")
yaz(f"Ölçülen ile analitik PSNR arasındaki en büyük mutlak fark: {t2.fark_db.abs().max():.2f} dB "
    f"({len(tasiyici)} taşıyıcı).")

# ---------------------------------------------------------------- Aile 1: H1a (PSNR) ve H1b (gecikme)
yaz()
yaz("TABLO 3. Aile 1 — H1a gömme maliyeti (değişen piksel, eşleşmiş Wilcoxon) ve H1b gecikme (gömme + çıkarma, "
    "Mann-Whitney U); σ = 0, 30 çift; Holm m = 12")
yaz("-" * 100)
aile1 = []
for olcut, sutun, test in [("Piksel", "degisen_piksel", "Wilcoxon"), ("Gecikme", "toplam_ms", "Mann-Whitney U")]:
    for boyut in BOYUTLAR:
        for k, n in ESIKLER:
            d, h = eslestir(deney, boyut, k, n, 0.0, sutun)
            if test == "Wilcoxon":
                ist, p, n_etkin = eslesmis_wilcoxon(d, h)
                medyan_fark = float(np.median(d - h))
            else:
                s = stats.mannwhitneyu(d, h, alternative="two-sided")
                ist, p, n_etkin = float(s.statistic), float(s.pvalue), len(d)
                medyan_fark = float(np.median(d) - np.median(h))
            aile1.append({"olcut": olcut, "test": test, "senaryo": senaryo_adi(boyut, k, n),
                          "medyan_dogrudan": np.median(d), "medyan_hibrit": np.median(h),
                          "medyan_fark": medyan_fark, "istatistik": ist, "n": n_etkin, "p": p,
                          "cliffs_delta": cliffs_delta(d, h)})
aile1 = pd.DataFrame(aile1)
aile1["p_holm"] = holm(aile1.p)
aile1["anlamli"] = aile1.p_holm < ALFA
aile1["etki"] = aile1.cliffs_delta.map(cliff_buyukluk)
aile1.to_csv(CIKTI / "tablo3_aile1_piksel_gecikme.csv", index=False)
yaz(f"{'Ölçüt':<9}{'Senaryo':<16}{'Medyan D':>11}{'Medyan H':>11}{'Fark D−H':>11}{'İstat.':>9}"
    f"{'p':>11}{'p (Holm)':>11}{'δ':>7}  Etki")
for _, r in aile1.iterrows():
    birim = 0 if r.olcut == "Piksel" else 3
    yaz(f"{r.olcut:<9}{r.senaryo:<16}{r.medyan_dogrudan:>11.{birim}f}{r.medyan_hibrit:>11.{birim}f}"
        f"{r.medyan_fark:>11.{birim}f}{r.istatistik:>9.1f}{r.p:>11.2e}{r.p_holm:>11.2e}{r.cliffs_delta:>7.2f}  {r.etki}")
yaz("(Piksel: koşu başına değişen piksel; gecikme: ms. D: doğrudan, H: hibrit. δ > 0: doğrudan büyük.)")

# ---------------------------------------------------------------- Aile 2: H1c (BER)
yaz()
yaz("TABLO 4. Aile 2 — H1c kurtarılabilirlik (BER, eşleşmiş Wilcoxon; sıfır farklar atılır); 30 çift; Holm m = 18")
yaz("-" * 100)
aile2 = []
for sigma in SIGMALAR[1:]:
    for boyut in BOYUTLAR:
        for k, n in ESIKLER:
            d, h = eslestir(deney, boyut, k, n, sigma, "ber")
            ist, p, n_etkin = eslesmis_wilcoxon(d, h)
            aile2.append({"sigma": sigma, "senaryo": senaryo_adi(boyut, k, n),
                          "medyan_ber_dogrudan": np.median(d), "medyan_ber_hibrit": np.median(h),
                          "medyan_fark": float(np.median(d - h)), "istatistik": ist,
                          "n_sifir_olmayan": n_etkin, "p": p, "cliffs_delta": cliffs_delta(d, h)})
aile2 = pd.DataFrame(aile2)
aile2["p_holm"] = holm(aile2.p)
aile2["anlamli"] = aile2.p_holm < ALFA
aile2["etki"] = aile2.cliffs_delta.map(cliff_buyukluk)
aile2.to_csv(CIKTI / "tablo4_aile2_ber.csv", index=False)
yaz(f"{'σ':>5}  {'Senaryo':<16}{'Medyan BER D':>14}{'Medyan BER H':>14}{'n≠0':>6}{'İstat.':>9}"
    f"{'p':>11}{'p (Holm)':>11}{'δ':>7}  Etki")
for _, r in aile2.iterrows():
    yaz(f"{r.sigma:>5.2f}  {r.senaryo:<16}{100 * r.medyan_ber_dogrudan:>13.3f}%{100 * r.medyan_ber_hibrit:>13.3f}%"
        f"{r.n_sifir_olmayan:>6}{r.istatistik:>9.1f}{r.p:>11.2e}{r.p_holm:>11.2e}{r.cliffs_delta:>7.2f}  {r.etki}")
yaz("(n≠0: farkı sıfır olmayan çift sayısı. δ > 0: doğrudan yöntemin BER'i büyük.)")

# ---------------------------------------------------------------- T5: birebir kurtarma, kurtarılan PSNR, çökme
yaz()
yaz("TABLO 5. Birebir kurtarma (SHA-256 eşleşmesi), medyan kurtarılan PSNR ve hibrit çökme oranı (30 koşu)")
yaz("-" * 100)
t5 = []
for sigma in SIGMALAR:
    p_bit = bit_hata_olasiligi(sigma)
    for boyut in BOYUTLAR:
        for k, n in ESIKLER:
            satir = {"sigma": sigma, "senaryo": senaryo_adi(boyut, k, n), "p_bit": p_bit}
            for y in YONTEMLER:
                a = deney[(deney.yontem == y) & (deney.boyut == boyut) & (deney.k == k) & np.isclose(deney.sigma, sigma)]
                satir[f"sha_{y}"] = int(a.sha256_esit.sum())
                satir[f"kpsnr_medyan_{y}"] = float(np.median(a.kurtarilan_psnr))
            h = deney[(deney.yontem == "hibrit") & (deney.boyut == boyut) & (deney.k == k) & np.isclose(deney.sigma, sigma)]
            satir["cokme_olculen"] = int(h.cokme.sum())
            satir["cokme_teorik"] = 1 - (1 - p_bit) ** (256 * k + 128)   # k anahtar payının y baytları + nonce
            t5.append(satir)
t5 = pd.DataFrame(t5)
t5.to_csv(CIKTI / "tablo5_kurtarma.csv", index=False)


def psnr_metni(x):
    return "sonsuz" if np.isinf(x) else f"{x:.2f}"


yaz(f"{'σ':>5}  {'Senaryo':<16}{'SHA D':>7}{'SHA H':>7}{'Kurt. PSNR D':>14}{'Kurt. PSNR H':>14}"
    f"{'Çökme (ölçülen)':>17}{'Çökme (teorik)':>16}")
for _, r in t5.iterrows():
    yaz(f"{r.sigma:>5.2f}  {r.senaryo:<16}{r.sha_dogrudan:>4}/30{r.sha_hibrit:>4}/30"
        f"{psnr_metni(r.kpsnr_medyan_dogrudan):>14}{psnr_metni(r.kpsnr_medyan_hibrit):>14}"
        f"{f'{r.cokme_olculen}/30':>17}{100 * r.cokme_teorik:>15.1f}%")
yaz("Bit hata olasılığı p(σ): " + ", ".join(f"σ = {s:.2f}: {bit_hata_olasiligi(s):.2e}" for s in SIGMALAR))
yaz(f"Çökme: hibritte BER > {COKME_ESIGI:.2f}. Teorik çökme = 1 − (1 − p)^(256k + 128) "
    "(k anahtar payının 256 y biti ve 128 nonce biti; x baytı bilinen pay numarasından alınır).")

# ---------------------------------------------------------------- T6: tepe bellek
yaz()
yaz("TABLO 6. Tepe bellek (Valgrind Massif, --stacks=yes; σ = 0, 5 tekrar; KB = 1024 bayt)")
yaz("-" * 100)
t6 = (bellek.groupby(["yontem", "boyut", "k", "n"])
      .agg(tasiyici_sayisi=("tasiyici_sayisi", "first"), tepe_ort=("tepe_bayt", "mean"),
           tepe_std=("tepe_bayt", "std"), heap_ort=("heap_bayt", "mean"), yigit_ort=("yigit_bayt", "mean"))
      .reset_index())
for s in ["tepe_ort", "tepe_std", "heap_ort", "yigit_ort"]:
    t6[s] = t6[s] / 1024
t6["senaryo"] = [senaryo_adi(b, k, n) for b, k, n in zip(t6.boyut, t6.k, t6.n)]
t6.to_csv(CIKTI / "tablo6_tepe_bellek.csv", index=False)
yaz(f"{'Senaryo':<16}{'Yöntem':<10}{'Taş.':>5}{'Tepe KB (ort ± std)':>22}{'Yığın KB':>11}{'Yığıt KB':>10}")
for boyut in BOYUTLAR:
    for k, n in ESIKLER:
        for y in YONTEMLER:
            r = t6[(t6.yontem == y) & (t6.boyut == boyut) & (t6.k == k)].iloc[0]
            yaz(f"{r.senaryo:<16}{YONTEM_AD[y]:<10}{r.tasiyici_sayisi:>5}"
                f"{f'{r.tepe_ort:,.1f} ± {r.tepe_std:.1f}':>22}{r.heap_ort:>11,.1f}{r.yigit_ort:>10.1f}")
egim, kesen = np.polyfit(t6.tasiyici_sayisi, t6.tepe_ort, 1)
r2 = np.corrcoef(t6.tasiyici_sayisi, t6.tepe_ort)[0, 1] ** 2
yaz(f"Doğrusal uyum (12 senaryo ortalaması): tepe bellek ≈ {egim:.1f} KB × taşıyıcı sayısı {kesen:+.1f} KB (R² = {r2:.4f}).")

# ---------------------------------------------------------------- T7: σ > 0'da BER dağılımı (hibrit iki tepeli)
yaz()
yaz("TABLO 7. Gürültü altında BER dağılımı: hibrit koşular çökmeyen (BER ≤ 0,40) ve çöken (BER > 0,40) olarak ayrı; "
    "doğrudan yöntem tek grup (30 koşu; medyan [en küçük–en büyük])")
yaz("-" * 100)
t7 = []
for sigma in SIGMALAR[1:]:
    for boyut in BOYUTLAR:
        for k, n in ESIKLER:
            a = deney[(deney.boyut == boyut) & (deney.k == k) & np.isclose(deney.sigma, sigma)]
            d = a[a.yontem == "dogrudan"].ber
            h = a[a.yontem == "hibrit"]
            ok, cok = h[~h.cokme].ber, h[h.cokme].ber
            f = lambda v, fn: float(fn(v)) if len(v) else np.nan
            t7.append({"sigma": sigma, "senaryo": senaryo_adi(boyut, k, n),
                       "dogrudan_medyan": f(d, np.median), "dogrudan_min": f(d, np.min), "dogrudan_max": f(d, np.max),
                       "hibrit_cokmeyen_n": len(ok), "hibrit_cokmeyen_medyan": f(ok, np.median),
                       "hibrit_cokmeyen_min": f(ok, np.min), "hibrit_cokmeyen_max": f(ok, np.max),
                       "hibrit_coken_n": len(cok), "hibrit_coken_medyan": f(cok, np.median),
                       "hibrit_coken_min": f(cok, np.min), "hibrit_coken_max": f(cok, np.max)})
t7 = pd.DataFrame(t7)
t7.to_csv(CIKTI / "tablo7_ber_dagilimi.csv", index=False)


def yuzde_araligi(m, a, b):
    return "—" if np.isnan(m) else f"{100 * m:.4f} [{100 * a:.4f}–{100 * b:.4f}]"


yaz(f"{'σ':>5}  {'Senaryo':<16}{'Doğrudan BER %':>30}{'Hibrit çökmeyen: n, BER %':>38}{'Hibrit çöken: n, BER %':>37}")
for _, r in t7.iterrows():
    yaz(f"{r.sigma:>5.2f}  {r.senaryo:<16}{yuzde_araligi(r.dogrudan_medyan, r.dogrudan_min, r.dogrudan_max):>30}"
        f"{r.hibrit_cokmeyen_n:>6}/30 {yuzde_araligi(r.hibrit_cokmeyen_medyan, r.hibrit_cokmeyen_min, r.hibrit_cokmeyen_max):>28}"
        f"{r.hibrit_coken_n:>5}/30 {yuzde_araligi(r.hibrit_coken_medyan, r.hibrit_coken_min, r.hibrit_coken_max):>28}")
h15 = deney[(deney.yontem == "hibrit") & np.isclose(deney.sigma, 0.15)]
yaz(f"σ = 0,15'te hibrit: çökmeyen koşuların en büyük BER'i %{100 * h15[~h15.cokme].ber.max():.4f}, çöken koşuların en "
    f"küçük BER'i %{100 * h15[h15.cokme].ber.min():.3f}; bu ikisi arasında hiç koşu yok.")

# ---------------------------------------------------------------- T8: bit hatası modeli ile ölçülen (A5 tartışması)
yaz()
yaz("TABLO 8. Bit hatası modelinin öngördüğü ve ölçülen değerler (30 koşu). Model: her gizli bit bağımsız olarak p(σ) "
    "olasılığıyla çevrilir. Birebir kurtarma: doğrudan (1 − p)^(8kB), hibrit (1 − p)^(8(16 + B) + 256k + 128); "
    "çökme: 1 − (1 − p)^(256k + 128); σ = 0,15'te öngörülen δ = 1 − 2 × (ölçülen çökme oranı)")
yaz("-" * 100)
t8 = []
for sigma in [0.10, 0.15]:
    p_bit = bit_hata_olasiligi(sigma)
    for boyut in BOYUTLAR:
        bayt = boyut * boyut
        for k, n in ESIKLER:
            a = deney[(deney.boyut == boyut) & (deney.k == k) & np.isclose(deney.sigma, sigma)]
            d_, h_ = a[a.yontem == "dogrudan"], a[a.yontem == "hibrit"]
            d_ber, h_ber = eslestir(deney, boyut, k, n, sigma, "ber")
            t8.append({"sigma": sigma, "senaryo": senaryo_adi(boyut, k, n),
                       "birebir_dogrudan_olculen": int(d_.sha256_esit.sum()),
                       "birebir_dogrudan_model": 30 * (1 - p_bit) ** (8 * k * bayt),
                       "birebir_hibrit_olculen": int(h_.sha256_esit.sum()),
                       "birebir_hibrit_model": 30 * (1 - p_bit) ** (8 * (16 + bayt) + 256 * k + 128),
                       "cokme_olculen": int(h_.cokme.sum()),
                       "cokme_model": 30 * (1 - (1 - p_bit) ** (256 * k + 128)),
                       "delta_olculen": cliffs_delta(d_ber, h_ber),
                       "delta_cokmeden": 1 - 2 * h_.cokme.mean() if sigma >= 0.15 else np.nan})
t8 = pd.DataFrame(t8)
t8.to_csv(CIKTI / "tablo8_model_olculen.csv", index=False)
yaz(f"{'σ':>5}  {'Senaryo':<16}{'Birebir D (ölç./model)':>24}{'Birebir H (ölç./model)':>24}{'Çökme (ölç./model)':>21}"
    f"{'δ ölçülen':>11}{'1−2·çökme':>11}")
for _, r in t8.iterrows():
    yaz(f"{r.sigma:>5.2f}  {r.senaryo:<16}{f'{r.birebir_dogrudan_olculen} / {r.birebir_dogrudan_model:.1f}':>24}"
        f"{f'{r.birebir_hibrit_olculen} / {r.birebir_hibrit_model:.1f}':>24}{f'{r.cokme_olculen} / {r.cokme_model:.1f}':>21}"
        f"{r.delta_olculen:>11.2f}{'—' if np.isnan(r.delta_cokmeden) else f'{r.delta_cokmeden:.2f}':>11}")
for k in [3, 5]:
    hedef = np.log(2) / (256 * k + 128)
    alt, ust = 0.10, 0.20
    for _ in range(60):
        orta = (alt + ust) / 2
        alt, ust = (orta, ust) if bit_hata_olasiligi(orta) < hedef else (alt, orta)
    yaz(f"Çökme olasılığının %50 olduğu gürültü (k = {k}): p = ln 2 / {256 * k + 128} = {hedef:.2e}, σ ≈ {alt:.3f}")

yaz()
yaz("ŞEKİL ALTYAZILARI (Word'de şeklin altına)")
yaz("-" * 100)
yaz("Şekil 1. Taşıyıcı başına PSNR ile doluluk oranı φ (σ = 0; 3.870 stego taşıyıcı, 30 tekrar × 12 senaryo). "
    "Gri çizgi analitik değerdir: 10·log10(255²/(0,5φ)). φ = 0,001 hibrit yöntemin anahtar payı taşıyıcılarıdır (33 bayt).")
yaz("Şekil 2. Koşu başına toplam değişen piksel sayısı (σ = 0, senaryo ve yöntem başına 30 koşu; logaritmik eksen). "
    "Noktalar koşular, kalın çizgiler medyandır.")
yaz("Şekil 3. Gömme (a) ve çıkarma (b) süreleri (σ = 0, senaryo ve yöntem başına 30 koşu; logaritmik eksen). "
    "Gömme: paylaştırma/paketleme ve LSB gömme; çıkarma: LSB çıkarma ve birleştirme/çözme. Noktalar koşular, kalın çizgiler medyandır.")
yaz("Şekil 4. Bit hata oranı (BER) ile gürültü düzeyi σ (senaryo, yöntem ve σ başına 30 koşu). "
    "Noktalar koşular, çizgiler medyandır; eşleşmiş koşular aynı gürültü dizisini kullanır.")
yaz("Şekil 5. Tepe bellek (Valgrind Massif, --stacks=yes; σ = 0, senaryo ve yöntem başına 5 tekrar, ortalama ± standart sapma; 1 MB = 1024 KB).")
yaz("Şekil 6. σ = 0,15'te koşu başına BER (senaryo ve yöntem başına 30 koşu; logaritmik eksen). Hibrit koşular iki "
    "kümeye ayrılır: çökmeyen koşular (BER < %0,14) ve çöken koşular (BER ≈ %50); kesikli çizgi çökme eşiğidir (BER = %40). "
    "Kalın çizgiler doğrudan yöntemde medyanı, hibritte her kümenin medyanını gösterir.")

(CIKTI / "rapor.txt").write_text("\n".join(rapor_satirlari) + "\n", encoding="utf-8")

# ================================================================ şekiller
# A4 metin genişliği ~16 cm = 6.3 in; en küçük yazı 8 pt
plt.rcParams.update({
    "font.size": 10, "axes.labelsize": 10, "axes.titlesize": 10, "legend.fontsize": 9,
    "xtick.labelsize": 8, "ytick.labelsize": 8, "axes.spines.top": False, "axes.spines.right": False,
    "axes.titlelocation": "left", "legend.frameon": False, "savefig.dpi": 300, "savefig.bbox": "tight",
    "xtick.direction": "out", "ytick.direction": "out",
})
GENISLIK = 6.3
SENARYOLAR = [(b, k, n) for b in BOYUTLAR for k, n in ESIKLER]
ETIKET = [f"{b}×{b}\n({k},{n})" for b, k, n in SENARYOLAR]
rng = np.random.default_rng(0)                         # yalnızca noktaların yatay dağıtımı için


def log_eksen_bicim(ax, eksen="y"):
    bicim = matplotlib.ticker.FuncFormatter(
        lambda v, _: (f"{v:g}" if v < 1e3 else f"{v / 1e3:g}k" if v < 1e6 else f"{v / 1e6:g}M"))
    (ax.yaxis if eksen == "y" else ax.xaxis).set_major_formatter(bicim)


def yontem_noktalari(ax, sutun, sigma=0.0, log=True):
    """Her senaryoda iki yöntemin 30 koşusu: noktalar ve kalın medyan çizgisi."""
    for i, (b, k, n) in enumerate(SENARYOLAR):
        for j, y in enumerate(YONTEMLER):
            v = deney[(deney.yontem == y) & (deney.boyut == b) & (deney.k == k) & np.isclose(deney.sigma, sigma)][sutun]
            x0 = i + (-0.18 if j == 0 else 0.18)
            ax.scatter(x0 + rng.uniform(-0.07, 0.07, len(v)), v, s=6, color=RENK[y], alpha=0.45, lw=0,
                       label=YONTEM_AD[y] if i == 0 else None)
            ax.hlines(np.median(v), x0 - 0.13, x0 + 0.13, color=RENK[y], lw=2)
    ax.set_xticks(range(len(SENARYOLAR)), ETIKET)
    if log:
        ax.set_yscale("log")
        log_eksen_bicim(ax)
    ax.margins(x=0.04)


# Şekil 1: taşıyıcı başına PSNR – doluluk
fig, ax = plt.subplots(figsize=(GENISLIK, 3.2))
phi = np.logspace(-3.2, 0, 200)
ax.plot(phi, 10 * np.log10(255 ** 2 / (0.5 * phi)), color="0.55", lw=1, zorder=1)
ax.text(0.0016, 10 * np.log10(255 ** 2 / (0.5 * 0.0016)) - 4.5, "analitik: 10·log₁₀(255² / 0,5φ)",
        fontsize=9, color="0.4", rotation=-14)
for y, isaret in [("dogrudan", "o"), ("hibrit", "^")]:
    a = tasiyici[tasiyici.yontem == y]
    ax.scatter(a.doluluk, a.psnr, s=12, marker=isaret, facecolor="none", edgecolor=RENK[y], lw=0.7,
               label=f"{YONTEM_AD[y]} ({len(a)} taşıyıcı)", zorder=2)
ax.set_xscale("log")
ax.set_xlabel("Doluluk oranı φ (gömülen bit / piksel)")
ax.set_ylabel("PSNR (dB)")
ax.legend(loc="upper right")
ax.margins(0.04)
fig.savefig(CIKTI / "sekil1_psnr_doluluk.png")
plt.close(fig)

# Şekil 2: toplam gömme maliyeti
fig, ax = plt.subplots(figsize=(GENISLIK, 3.0))
yontem_noktalari(ax, "degisen_piksel")
ax.set_ylabel("Değişen piksel (koşu toplamı)")
ax.legend(loc="upper left", markerscale=2.5)
fig.savefig(CIKTI / "sekil2_gomme_maliyeti.png")
plt.close(fig)

# Şekil 3: gömme ve çıkarma süresi (iki satır, ortak x ekseni)
fig, eksenler = plt.subplots(2, 1, figsize=(GENISLIK, 4.8), sharex=True)
for ax, sutun, baslik, harf in [(eksenler[0], "gomme_ms", "Gömme", "a"), (eksenler[1], "cikarma_ms", "Çıkarma", "b")]:
    yontem_noktalari(ax, sutun)
    ax.set_ylabel(f"{baslik} süresi (ms)")
    ax.text(-0.10, 1.02, harf, transform=ax.transAxes, fontweight="bold", fontsize=11)
eksenler[0].legend(loc="upper left", markerscale=2.5)
fig.subplots_adjust(hspace=0.12)
fig.savefig(CIKTI / "sekil3_gecikme.png")
plt.close(fig)

# Şekil 4: BER – σ, 2 eşik × 3 boyut
fig, eksenler = plt.subplots(2, 3, figsize=(GENISLIK, 4.2), sharex=True, sharey=True)
for satir, (k, n) in enumerate(ESIKLER):
    for sutun_i, b in enumerate(BOYUTLAR):
        ax = eksenler[satir, sutun_i]
        for j, y in enumerate(YONTEMLER):
            medyanlar = []
            for s in SIGMALAR:
                v = deney[(deney.yontem == y) & (deney.boyut == b) & (deney.k == k) & np.isclose(deney.sigma, s)].ber
                x0 = s + (-0.006 if j == 0 else 0.006)
                ax.scatter(x0 + rng.uniform(-0.003, 0.003, len(v)), 100 * v, s=5, color=RENK[y], alpha=0.35, lw=0)
                medyanlar.append(100 * np.median(v))
            ax.plot(SIGMALAR, medyanlar, color=RENK[y], lw=1.4, marker="D", ms=3.5,
                    label=YONTEM_AD[y] + " (medyan)")
        ax.set_title(f"{b}×{b}, ({k},{n})", fontsize=9)
        ax.set_xticks(SIGMALAR, ["0", "0,10", "0,15", "0,20"])
        ax.set_ylim(-3, 55)
        ax.margins(x=0.06)
for ax in eksenler[1]:
    ax.set_xlabel("Gürültü σ")
for ax in eksenler[:, 0]:
    ax.set_ylabel("BER (%)")
tutamak, ad = eksenler[0, 0].get_legend_handles_labels()
fig.legend(tutamak, ad, loc="upper center", bbox_to_anchor=(0.5, 0.0), ncol=2)
fig.subplots_adjust(wspace=0.06, hspace=0.32)
fig.savefig(CIKTI / "sekil4_ber_sigma.png")
plt.close(fig)

# Şekil 5: tepe bellek
fig, ax = plt.subplots(figsize=(GENISLIK, 2.8))
genislik = 0.36
for j, y in enumerate(YONTEMLER):
    deger, sapma = [], []
    for b, k, n in SENARYOLAR:
        r = t6[(t6.yontem == y) & (t6.boyut == b) & (t6.k == k)].iloc[0]
        deger.append(r.tepe_ort / 1024)
        sapma.append(r.tepe_std / 1024)
    x = np.arange(len(SENARYOLAR)) + (-genislik / 2 if j == 0 else genislik / 2)
    ax.bar(x, deger, genislik, yerr=sapma, color=RENK[y], label=YONTEM_AD[y], capsize=2, error_kw={"lw": 0.8})
ax.set_xticks(range(len(SENARYOLAR)), ETIKET)
ax.set_ylabel("Tepe bellek (MB)")
ax.legend(loc="upper left")
fig.savefig(CIKTI / "sekil5_tepe_bellek.png")
plt.close(fig)

# Şekil 6: σ = 0,15'te BER dağılımı (hibrit iki tepeli)
fig, ax = plt.subplots(figsize=(GENISLIK, 3.2))
for i, (b, k, n) in enumerate(SENARYOLAR):
    a = deney[(deney.boyut == b) & (deney.k == k) & np.isclose(deney.sigma, 0.15)]
    for j, y in enumerate(YONTEMLER):
        x0 = i + (-0.18 if j == 0 else 0.18)
        v = a[a.yontem == y]
        ax.scatter(x0 + rng.uniform(-0.07, 0.07, len(v)), 100 * v.ber, s=8, color=RENK[y], alpha=0.55, lw=0,
                   marker="o" if y == "dogrudan" else "^", label=YONTEM_AD[y] if i == 0 else None)
        gruplar = [v.ber] if y == "dogrudan" else [v[~v.cokme].ber, v[v.cokme].ber]
        for g in gruplar:
            if len(g):
                ax.hlines(100 * np.median(g), x0 - 0.13, x0 + 0.13, color=RENK[y], lw=2)
    sayi = int(a[(a.yontem == "hibrit")].cokme.sum())
    ax.text(i + 0.18, 95, f"{sayi}/30", ha="center", va="bottom", fontsize=8, color="0.3")
ax.axhline(100 * COKME_ESIGI, color="0.5", lw=0.8, ls="--", zorder=0)
ax.text(len(SENARYOLAR) - 0.5, 100 * COKME_ESIGI * 0.80, "çökme eşiği (BER = %40)", ha="right", va="top",
        fontsize=8, color="0.35")
ax.text(-0.62, 95, "hibrit çöken:", ha="right", va="bottom", fontsize=8, color="0.3")
ax.set_yscale("log")
ax.set_ylim(0.02, 160)
ax.yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:g}".replace(".", ",")))
ax.set_yticks([0.05, 0.1, 0.5, 1, 5, 10, 50])
ax.set_xticks(range(len(SENARYOLAR)), ETIKET)
ax.margins(x=0.04)
ax.set_ylabel("BER (%)")
ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.22), ncol=2, markerscale=1.8)
fig.savefig(CIKTI / "sekil6_ber_dagilimi_s015.png")
plt.close(fig)

print(f"\nçıktılar: {CIKTI}")
